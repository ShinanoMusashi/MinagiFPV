#include "MinagiPilot.h"
#include "MinagiHull.h"
#include "MinagiBasin.h"
#include "MinagiWash.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "UnrealClient.h"

namespace MinagiMotion
{
constexpr double Gravity=981.;
const FVector X=FVector::ForwardVector;
const FVector Y=FVector::RightVector;
const FVector Z=FVector::UpVector;
float Smooth(float U){U=FMath::Clamp(U,0.f,1.f);return U*U*(3-2*U);}
float Follow(float A,float B,float K,float Dt){return A+(B-A)*(1.f-FMath::Exp(-K*Dt));}
// Symmetric spin-up / constant angular rate / spin-down. Integrating the
// swept angle keeps one tap exact even when a frame lands past the end.
constexpr double Ramp=.15;
double SpinArc(double U)
{
    U=FMath::Clamp(U,0.,1.);
    if(U<Ramp)return U*U/(2*Ramp*(1-Ramp));
    if(U>1-Ramp)return 1-(1-U)*(1-U)/(2*Ramp*(1-Ramp));
    return (U-Ramp*.5)/(1-Ramp);
}
void Confine(FVector& P,FVector& V)
{
    auto Clip=[](double& A,double& B,double Low,double High)
    {
        if(A<Low||A>High){A=FMath::Clamp(A,Low,High);B=0;}
    };
    Clip(P.X,V.X,-10400.,10400.);
    Clip(P.Y,V.Y,-5100.,12200.);
    if(P.Z>7000.){P.Z=7000.;V.Z=FMath::Min(0.,V.Z);}
}
}
void AMinagiPilot::SetSport(bool Enabled)
{
    if(bSports==Enabled)return;
    bSports=Enabled;
    Swap(bCourse,bOtherCourse);
    ModeNotice=1.65f;HintTime=0;
    LabelTime=0;
    if(Fall.Active()||bWing)return;
    if(Rx.Active())
    {
        // A centre-hold lever must never suddenly mean 50% direct thrust.
        // Hold the frame until the new neutral point has been acquired.
        if(Rx.Map.HoldHeight)
        {
            Rx.Rearm();
            if(bOnRoad)Current=0;
        }
        return;
    }
    const FQuat Present=GetActorQuat();
    Acro=FMinagiAcro{};
    Acro.Aim=Present;
    ReadAttitude(Present);
    YawAim=Heading;
    PitchAim=Nose=FMath::Clamp(Pitch,-83.f,75.f);
    Tip=Turn=0;
    if(!bSports)
    {
        Acro.Release=.46f;Acro.TransitionFrom=Present;
        Bank=0;
    }
}

void AMinagiPilot::ReadAttitude(const FQuat& Rotation)
{
    const FVector F=Rotation.GetAxisX();
    if(F.SizeSquared2D()>1.e-5)
    {
        Heading=float(FMath::RadiansToDegrees(FMath::Atan2(F.Y,F.X)));
        Bank=float(FMath::RadiansToDegrees(FMath::Atan2(-Rotation.GetAxisY().Z,Rotation.GetAxisZ().Z)));
    }
    Pitch=float(FMath::RadiansToDegrees(FMath::Atan2(F.Z,F.Size2D())));
}

void AMinagiPilot::SyncBody(const FVector& Position,const FQuat& Attitude,float Dt)
{
    FQuat Q=Attitude;
    if(!Fall.Active()&&bFiltered)
    {
        const float Small=.024f+.042f*Load;
        Q=Q*FRotator(Small*FMath::Sin(TimeAir*47),0,Small*FMath::Sin(TimeAir*33)).Quaternion();
    }
    SetActorLocationAndRotation(Position,Q);
    if(bWing)WingCamera(Dt);
    if(Fall.Wet())UpdateDiveLens();
    DriveRotors();
    StepAir(Dt);
}

void AMinagiPilot::MoveAcro(const FMinagiSticks& S,float Dt)
{
    using namespace MinagiMotion;
    FMinagiAcro& A=Acro;
    if(S.Move==EMinagiMove::Level)
    {
        A.Move=S.Move;
        A.StraightFrom=A.Aim;
        A.StraightTo=FRotator(0,Heading,0).Quaternion();
        A.Elapsed=0;
        A.Duration=FMath::Clamp(float(FMath::RadiansToDegrees(A.Aim.AngularDistance(A.StraightTo)))/450.f,.20f,.48f);
        A.Brake=FMath::Max(A.Duration+.18f,float(Velocity.Size()/6480.)+.31f);
        A.RollRate=A.PitchRate=A.YawRate=0;
    }
    else if(S.Move!=EMinagiMove::None&&A.Move==EMinagiMove::None)
    {
        A.Move=S.Move;
        A.Elapsed=0;
        A.Rotation=(S.Move==EMinagiMove::Invert?180.f:360.f);
        if(S.Move!=EMinagiMove::Flip&&S.Right<-.25f)A.Rotation=-A.Rotation;
        const float Speed=S.Move==EMinagiMove::Flip?RollLimit*.88f:RollLimit;
        A.Duration=FMath::Abs(A.Rotation)/(Speed*(1.f-float(Ramp)));
        A.Brake=0;
    }
    if(A.Move!=EMinagiMove::None)
    {
        const double Last=A.Elapsed/A.Duration;
        A.Elapsed=FMath::Min(A.Duration,A.Elapsed+Dt);
        const double T=A.Elapsed/A.Duration;
        const double ArcStep=A.Rotation*(SpinArc(T)-SpinArc(Last));
        if(A.Move==EMinagiMove::Level)
        {
            A.Aim=FQuat::Slerp(A.StraightFrom,A.StraightTo,Smooth(float(T)));
        }
        else
        {
            const bool Flip=A.Move==EMinagiMove::Flip;
            A.RollRate=Flip?0.f:float(ArcStep/Dt);
            A.PitchRate=Flip?float(ArcStep/Dt):0.f;
            A.YawRate=Follow(A.YawRate,FMath::Clamp(S.Yaw,-360.f,360.f),17,Dt);
            A.Aim=FQuat(Z,FMath::DegreesToRadians(double(A.YawRate*Dt)))*A.Aim*
                  FQuat(Flip?Y:X,-FMath::DegreesToRadians(ArcStep));
        }
        if(A.Elapsed>=A.Duration)
        {
            A.Move=EMinagiMove::None;
            A.PitchRate=A.RollRate=0;
        }
    }
    else
    {
        // Yaw around the world vertical. Pitch and roll are local axes.
        // There is no Euler clamp at the poles or levelling on stick release.
        A.RollRate=Follow(A.RollRate,S.Roll*RollLimit,18,Dt);
        A.PitchRate=Follow(A.PitchRate,FMath::Clamp(S.Tilt,-470.f,470.f),21,Dt);
        A.YawRate=Follow(A.YawRate,FMath::Clamp(S.Yaw,-360.f,360.f),19,Dt);
        const double H=FMath::DegreesToRadians(double(Dt));
        A.Aim=FQuat(Z,H*A.YawRate)*A.Aim*FQuat(Y,-H*A.PitchRate)*FQuat(X,-H*A.RollRate);
    }
    A.Aim.Normalize();
    A.Brake=FMath::Max(0.f,A.Brake-Dt);
}

void AMinagiPilot::FlySport(const FMinagiSticks& S,float Dt)
{
    using namespace MinagiMotion;
    bBoost=S.Boost;
    Acro.Punch=S.Climb>.7f&&bBoost;
    FMinagiSticks Input=S;
    Input.Yaw=S.Yaw/FMath::Max(.0001f,Dt);
    Input.Tilt=S.Tilt/FMath::Max(.0001f,Dt);
    const int Count=FMath::Clamp(FMath::CeilToInt(Dt*120.f-.0001f),1,12);
    const float H=Dt/Count;
    FVector Pos=GetActorLocation();
    FQuat Frame=Acro.Aim;
    for(int N=0;N<Count;++N)
    {
        MoveAcro(Input,H);
        Input.Move=EMinagiMove::None;
        const bool Brake=Acro.Brake>0;
        const FQuat Course=bCourse?Acro.Aim:FRotator(0,Heading,0).Quaternion();
        const FVector XY=FVector(S.Forward,S.Right,0).GetClampedToMaxSize(1.);
        FVector Target=Brake?FVector::ZeroVector:Course.RotateVector(XY)*(bBoost?3200.:1720.);
        if(Brake)Acro.Punch=false;
        else if(Acro.Punch)Target.Z=2050.;
        else Target.Z+=S.Climb*(S.Climb>=0?940.:(bBoost?1920.:950.));
        Target=Target.GetClampedToMaxSize(3660.);
        const bool Passive=Target.IsNearlyZero();
        const double Rate=Brake?8.3:Passive?2.85:3.65;
        FVector Accel=(Target-Velocity)*((1.-FMath::Exp(-Rate*H))/H);
        const double Cap=Brake?6480.:bBoost?4950.:3320.;
        FVector Plane(Accel.X,Accel.Y,0);
        Plane=Plane.GetClampedToMaxSize(Cap);
        // Reversible 3D assist redirects lift when inverted. Thrust drops
        // through knife-edge; gravity and lateral drift continue during rolls.
        const FVector Up=Acro.Aim.GetAxisZ();
        const double Effective=Smooth(float(FMath::Abs(Up.Z))/.91f);
        const double SideForce=FMath::Clamp(Up.Z*3.,-1.,1.)*Gravity*.69;
        const FVector Right=Acro.Aim.GetAxisY();
        const FVector HeadingAxis=FRotator(0,Heading,0).Quaternion().GetAxisY();
        Plane+=HeadingAxis*(FVector::DotProduct(Up,HeadingAxis)*SideForce);
        const double Lift=FMath::Clamp(Accel.Z*(Acro.Punch?1.65:Brake?1.32:1.15),-3900.,Acro.Punch?6990.:4490.);
        const double Support=Acro.Punch?FMath::Max(Effective,.72):Effective;
        // In a vertical dive keep the velocity command along the nose active.
        const double Vertical=Lift*(.47+.53*Support)-(1.-Support)*(Rx.Setup.KeysWind?100.*Rx.Setup.Gravity:Gravity);
        Accel=FVector(Plane.X,Plane.Y,Vertical).GetClampedToMaxSize(Acro.Punch?7280.:6280.);
        Velocity+=Accel*H;
        Velocity=Velocity.GetClampedToMaxSize(3790.);
        Load=Follow(Load,FMath::Min(1.f,float(Accel.Size()/4400)),9,H);
        Turn=Follow(Turn,FMath::Clamp(Acro.YawRate/171.f,-1.f,1.f),10,H);
        const bool AutoSpin=Acro.Move!=EMinagiMove::None;
        const float Lean=AutoSpin||Brake?0.f:float((Accel|Right)*.0042)+Turn*13.f+S.Right*10.f;
        Acro.Lean=Follow(Acro.Lean,FMath::Clamp(Lean,-30.f,30.f),8,H);
        Tip=Follow(Tip,AutoSpin||Brake?0.f:float(Accel|Acro.Aim.GetAxisX())*.0018f+S.Forward*4.5f-(Acro.Punch?3.f:0.f),7,H);
        Frame=Acro.Aim*FRotator(-Tip,0,Acro.Lean).Quaternion();
        Frame.Normalize();
        ReadAttitude(Frame);
        if(Travel(Pos,H,Frame))break;
        const float Spin=FMath::Min(1.f,(FMath::Abs(Acro.PitchRate)+FMath::Abs(Acro.RollRate))/410.f);
        const float Sink=FMath::Clamp(-float(Velocity.Z)/890.f,0.f,1.f);
        const float Demand=6.6f+float(Velocity.Size2D())*.0047f+float(FMath::Max(0.,Velocity.Z))*.014f+
            Load*15.f*(1-.67f*Sink)+Spin*9.4f+FMath::Abs(Turn)*1.8f-Sink*3.28f;
        Current=Follow(Current,FMath::Clamp(Demand,2.8f,54.f),8.5f,H);
        Used+=Current*H/3.6f;
    }
    SyncBody(Pos,Frame,Dt);
}

// Resolve glancing contact on the tangent instead of keying a crash to total
// speed. Reuse the mesh sweep on the rebound, including conductors and rails.
bool AMinagiPilot::Travel(FVector& Pos,float Dt,const FQuat& Attitude)
{
    const FVector Start=Pos;
    if(!bWing&&!Rx.Active()&&Rx.Setup.KeysWind)
    {
        const auto Wind=MinagiRX::WindAt(Rx.Setup,{Pos.X*.01,Pos.Y*.01,Pos.Z*.01},TimeAir);
        const auto Drift=MinagiRX::DragForce(Rx.Setup,Wind*(-1.),{},.45);
        Velocity+=FVector(Drift.X,Drift.Y,Drift.Z)*(Dt*100./Rx.Setup.Mass);
    }
    if(Pos.Z<=(bWing?0.:FMinagiHull::Radius)){EnterWater(Pos,Attitude);return true;}
    float Remain=Dt;
    for(int J=0;J<3&&Remain>.00001f&&!Velocity.IsNearlyZero();++J)
    {
        FHitResult Hit;
        const FVector Goal=Pos+Velocity*Remain;
        bool Water=false;
        if(!SweepCraft(Hit,Pos,Goal,Attitude,Water)){Pos=Goal;break;}
        if(Water){Pos=Hit.Location;EnterWater(Pos,Attitude);break;}
        ++Contacts;
        const FVector N=Hit.Normal;
        Pos=Hit.Location+N*.54;
        const float Into=float(FMath::Max(0.,-(Velocity|N)));
        const auto Surface=Hull->Material(Hit);
        const float Limit=N.Z>.68?540.f:Surface==EMinagiSurface::Line?350.f:430.f;
        if(bWing&&bBreakOnHit&&N.Z>.88&&Into<185.f&&FMath::Abs(Bank)<14.f&&Pitch>-9.f&&Pitch<22.f)
        {
            Fall.First=Pos;Fall.Material=Surface;Fall.Attitude=Attitude;
            Fall.Speed=float(Velocity.Size())*.036f;Fall.SoftLanding=true;
            Current=Load=0;bBoost=false;Land(N);Impact(Surface,.16f);
            break;
        }
        if(bBreakOnHit&&Into>=(bWing?FMath::Min(175.f,Limit):Limit))
        {
            LoseControl(Pos,N,Attitude,Surface,Into);
            break;
        }
        if(Into>185.f&&HitTime<=0)Impact(Surface,.13f);
        Velocity=FVector::VectorPlaneProject(Velocity,N)*.84;
        Remain*=1.f-Hit.Time;
    }
    MinagiMotion::Confine(Pos,Velocity);
    if(Pos.Z<=(bWing?0.:FMinagiHull::Radius)&&!Fall.Wet())EnterWater(Pos,Attitude);
    Path+=float(FVector::Dist(Start,Pos))*.01f;
    return Fall.Active();
}

void AMinagiPilot::Impact(EMinagiSurface Kind,float Strength)
{
    HitTime=.19f;
    HitSize=FMath::Clamp(Strength,0.f,1.f);
    // One atomic event. A serial lets the mixer distinguish two equally hard
    // contacts without locking the audio thread or re-triggering a held value.
    Strike=((Strike+0x10000u)&0xffff0000u)|(uint32(Kind)<<8)|uint32(HitSize*255.f+.5f);
}

void AMinagiPilot::LoseControl(FVector& Pos,const FVector& N,const FQuat& Q,EMinagiSurface Kind,float Into)
{
    using namespace MinagiMotion;
    Fall=FMinagiFall{};
    Fall.First=Pos;Fall.Material=Kind;Fall.Phase=EMinagiPhase::Fall;
    Fall.Attitude=Q;
    Fall.Speed=float(Velocity.Size())*.036f;
    Fall.NormalSpeed=Into*.036f;
    ModeNotice=LabelTime=0;
    const float Energy=FMath::Clamp(Into/2075.f,0.f,1.f);
    Impact(Kind,.54f+.46f*Energy);
    // Off-axis impulses at the motor booms. A glancing strike carries more
    // of its tangential momentum. Preserve a fraction of the pilot's spin.
    const FVector Forward=Q.GetAxisX(),Right=Q.GetAxisY(),Up=Q.GetAxisZ();
    const double Side=(N|Right)>.035?1.:-1.;
    const double NoseSide=(N|Forward)>0.?1.:-1.;
    const FVector Lever=Forward*(NoseSide*6.7)+Right*(Side*7.9)+Up*3.7;
    const FVector Tangent=FVector::VectorPlaneProject(Velocity,N);
    const FVector Torque=FVector::CrossProduct(Lever,N-.00029*Tangent);
    FVector Axis=Torque.GetSafeNormal()*.76+Forward*(Side*.87)+Right*(NoseSide*.64);
    Fall.Spin=Axis.GetSafeNormal()*(6.6+Energy*7.8)-
        (Acro.RollRate*Forward+Acro.PitchRate*Right)*.006;
    Fall.Spin=Fall.Spin.GetClampedToMaxSize(16.);
    // Fibrous bark and branch forks catch a guard much more than a
    // glancing blow against a smooth post. Limit the release velocity.
    const bool Snag=Kind==EMinagiSurface::Tree;
    const double Bounce=Snag?.148:Kind==EMinagiSurface::Line?.12:.23;
    Velocity=Tangent*(Snag?.192:.43)+N*FMath::Clamp(Into*Bounce,98.,Snag?343.:545.);
    if(Snag)Velocity=Velocity.GetClampedToMaxSize(403.);
    if(FMath::Abs(N.Z)<.55)Velocity.Z+=(Snag?69.:95.)+Energy*58.;
    Current=Load=Tip=Turn=0;
    bBoost=false;
    Acro=FMinagiAcro{};
}

void AMinagiPilot::EnterWater(const FVector& Pos,const FQuat& Q)
{
    if(Fall.Wet())return;
    // Capture incoming momentum before cutting thrust. A secondary splash
    // after a tree strike keeps the original cause in the crash log.
    if(!Fall.Active())
    {
        Fall=FMinagiFall{};
        Fall.Material=EMinagiSurface::Lake;Fall.First=Pos;
        Fall.Speed=float(Velocity.Size())*.036f;
        Fall.NormalSpeed=float(FMath::Max(0.,-Velocity.Z))*.036f;
    }
    ++Contacts;
    Fall.Phase=EMinagiPhase::Water;
    Fall.Stationary=0;
    Fall.EntryPoint=Pos;
    Fall.ImpactVelocity=Velocity*.01;
    Fall.Boom=Cam->GetComponentLocation()-GetActorLocation();
    Fall.EntryView=Cam->GetComponentQuat();
    Fall.EntryDirection=Cam->GetForwardVector().GetSafeNormal2D();
    if(Fall.EntryDirection.IsNearlyZero())Fall.EntryDirection=FVector::ForwardVector;
    Fall.Splash=FMath::Clamp(float((FMath::Max(0.,-Velocity.Z)+Velocity.Size2D()*.24)/1250.),0.f,1.f);
    Impact(EMinagiSurface::Lake,.46f+.54f*FMath::Sqrt(Fall.Splash));
    Fall.Attitude=Fall.RestFrom=Q;
    // Carry the entry vector into the first wet step, including a sliding
    // impact or a one-tip strike. Drag acts continuously from this instant.
    const double Side=FMath::Clamp(Q.GetAxisY().Z*-2.4+(Velocity|Q.GetAxisY())*.001
                      +.34*FMath::Sin(Pos.X*.061+Pos.Y*.027),-1.,1.);
    const double DivePitch=-(bWing?11.:15.)-12.*Fall.Splash;
    Fall.RestTo=Q*FRotator(DivePitch,7.*Side,Side*(20.+30.*Fall.Splash)).Quaternion();
    Fall.Spin=Fall.Spin.GetClampedToMaxSize(3.2);
    Velocity.Z=FMath::Min(-5.,Velocity.Z);
    Velocity=Velocity.GetClampedToMaxSize(1120.);
    Current=Load=Turn=Tip=0;HintTime=LabelTime=ModeNotice=0;
    bBoost=false;Acro=FMinagiAcro{};
    ApplyLink();
}

void AMinagiPilot::UpdateDiveLens()
{
    const auto Lens=Cam->GetComponentLocation();
    LakeVisibility(true,Lens.Z<=0.);
    if(LakeShader&&Lens.Z>0.)
    {
        LakeShader->SetVectorParameterValue(TEXT("SplashAt"),FLinearColor(Fall.EntryPoint.X*.01,Fall.EntryPoint.Y*.01,FMath::Max(.001f,Fall.Stationary)));
        LakeShader->SetVectorParameterValue(TEXT("DiveFlow"),FLinearColor(Fall.ImpactVelocity.X,Fall.ImpactVelocity.Y,Fall.Splash));
    }
    if(!Submerge)return;
    const FQuat Q=Cam->GetComponentQuat();
    float Ratio=16.f/9;
    if(auto* Client=GetWorld()->GetGameViewport(); Client&&Client->Viewport)
    {
        const auto D=Client->Viewport->GetSizeXY();
        if(D.Y>0&&D.X>0)Ratio=float(D.X)/D.Y;
    }
    const float Sky=(Atmos.Night()?.37f:Atmos.Dusk()?.70f:1.f)*(Atmos.Rain()?.84f:1.f);
    auto Set=[&](const TCHAR* Name,FVector V){
        Submerge->SetVectorParameterValue(Name,FLinearColor(float(V.X),float(V.Y),float(V.Z)));};
    Set(TEXT("Dive"),{Fall.Stationary,Sky,Fall.Splash});
    Set(TEXT("Pool"),{FMath::Tan(FMath::DegreesToRadians(Cam->FieldOfView*.5)),Ratio,GNearClippingPlane*.01});
    Set(TEXT("LensMetres"),Lens*.01);
    Set(TEXT("LookDir"),Q.GetAxisX());Set(TEXT("RightDir"),Q.GetAxisY());Set(TEXT("UpDir"),Q.GetAxisZ());
    Set(TEXT("Entry"),Fall.EntryPoint*.01);Set(TEXT("TrailAxis"),Fall.EntryDirection);
}

void AMinagiPilot::Land(const FVector& N)
{
    using namespace MinagiMotion;
    Fall.Phase=EMinagiPhase::Landed;
    Fall.RestFrom=Fall.Attitude;
    FVector Front=FVector::VectorPlaneProject(Fall.Attitude.GetAxisX(),N).GetSafeNormal();
    if(Front.IsNearlyZero())Front=FVector::VectorPlaneProject(X,N).GetSafeNormal();
    const auto Base=FRotationMatrix::MakeFromXZ(Front,N).ToQuat();
    // Rest on a prop guard, with the lens clear of the floor. Resolve the
    // nearest side using the actual attitude at touchdown.
    const double Edge=(Fall.Attitude.GetAxisY()|N)<0.?1.:-1.;
    const double Roll=Edge*((Fall.Attitude.GetAxisZ()|N)<.16?81.:19.);
    // A belly landing should leave the trainer level on the platform.
    Fall.RestTo=Base*(bWing?FRotator(1.8,0.,Fall.SoftLanding?0.:Edge*8.):FRotator(8.,0,Roll)).Quaternion();
    Velocity=Fall.Spin=FVector::ZeroVector;
    Fall.Stationary=0;
}

void AMinagiPilot::Drift(float Dt)
{
    using namespace MinagiMotion;
    FVector Pos=GetActorLocation();
    const FVector Start=Pos;
    const int Count=FMath::Clamp(FMath::CeilToInt(Dt*120-.0001f),1,12);
    const float H=Dt/Count;
    for(int J=0;J<Count;++J)
    {
        Fall.Seconds+=H;
        if(Fall.Stopped())
        {
            Fall.Stationary+=H;
            if(Fall.Wet())
            {
                const double T=Fall.Stationary;
                if(T<4.5&&!Fall.GroundedWet)
                {
                    const double Lateral=FMath::Exp(-H*(bWing?3.2:3.95));
                    Velocity.X*=Lateral;Velocity.Y*=Lateral;
                    const double Sink=bWing?80.:100.;
                    // Quadratic resistance at high entry speeds. A slow
                    // descent still accelerates smoothly to the terminal rate.
                    const double Relative=Velocity.Z+Sink;
                    const double Decay=FMath::Exp(-3.7*H);
                    const double Drag=Relative<0.?(bWing?.022:.043):0.;
                    const double OldZ=Pos.Z;
                    Velocity.Z=-Sink+Relative*Decay/(1.+Drag*FMath::Abs(Relative)*(1.-Decay)/3.7);
                    Pos+=Velocity*H;
                    Basin->SlidePastPiles(Pos,Velocity,bWing?6.:9.);
                    const double Floor=FMath::Min(-4.,Basin->Bottom(Pos.X,Pos.Y)+(bWing?15.:9.));
                    if(Pos.Z<=Floor)
                    {
                        Pos.Z=FMath::Min(OldZ,Floor);Velocity=FVector::ZeroVector;
                        Fall.GroundedWet=true;
                    }
                    Fall.Attitude=FQuat::Slerp(Fall.RestFrom,Fall.RestTo,Smooth(T/1.24))*
                        FRotator(-3.4*T,0,4.*FMath::Sin(2.7*T)).Quaternion();
                    const double Rate=Fall.Spin.Size();
                    if(Rate>.001)Fall.Attitude=FQuat(Fall.Spin/Rate,Rate*(1.-FMath::Exp(-3.*T))/3.)*Fall.Attitude;
                    Fall.Attitude.Normalize();
                }
                else Velocity=FVector::ZeroVector;
            }
            else Fall.Attitude=FQuat::Slerp(Fall.RestFrom,Fall.RestTo,Smooth(Fall.Stationary/.32f));
            continue;
        }
        const double Rate=Fall.Spin.Size();
        if(Rate>.001)
        {
            Fall.Attitude=FQuat(Fall.Spin/Rate,Rate*H)*Fall.Attitude;
            Fall.Attitude.Normalize();
            Fall.Revolutions+=float(Rate*H/(2.*PI));
        }
        Fall.Spin*=FMath::Exp(-.89*H);
        Velocity.Z-=100.*Rx.Setup.Gravity*H;
        if(bWing||Rx.Active()||Rx.Setup.KeysWind)
        {
            const auto Wind=MinagiRX::WindAt(Rx.Setup,{Pos.X*.01,Pos.Y*.01,Pos.Z*.01},TimeAir);
            Velocity+=FVector(Wind.X,Wind.Y,Wind.Z)*(H*28.5);
        }
        Velocity*=FMath::Exp(-.285*H);
        float Remaining=H;
        for(int K=0;K<4&&Remaining>.00001f;++K)
        {
            FHitResult Hit;
            const FVector Goal=Pos+Velocity*Remaining;
            bool Water=false;
            if(!SweepCraft(Hit,Pos,Goal,Fall.Attitude,Water)){Pos=Goal;break;}
            if(Water){Pos=Hit.Location;EnterWater(Pos,Fall.Attitude);break;}
            const FVector N=Hit.Normal;
            Pos=Hit.Location+N*.37;
            const double Into=FMath::Max(0.,-(Velocity|N));
            const FVector Slide=FVector::VectorPlaneProject(Velocity,N);
            if(Into>104.)
            {
                if(HitTime<.06f)Impact(Hull->Material(Hit),float(FMath::Clamp(Into/1460.,.14,.56)));
                ++Fall.Bounces;
            }
            ++Contacts;
            if(N.Z>.43 && Into<148. && Slide.Size()<132.)
            {
                Land(N);
                break;
            }
            Velocity=Slide*(N.Z>.43?.56:.73)+N*(Into*.246);
            Fall.Spin=Fall.Spin*.54+FVector::CrossProduct(N,Slide)*.007;
            Fall.Spin=Fall.Spin.GetClampedToMaxSize(11.);
            Remaining*=1.f-Hit.Time;
        }
        Confine(Pos,Velocity);
        if(!Fall.Wet()&&Pos.Z<=(bWing?0.:FMinagiHull::Radius))EnterWater(Pos,Fall.Attitude);
    }
    if(bAutoReset&&Fall.Stopped()&&Fall.Stationary>=Fall.ResetDelay()){ResetFlight(Spot);DriveRotors();return;}
    Path+=float(FVector::Dist(Pos,Start))*.01f;
    ReadAttitude(Fall.Attitude);
    SyncBody(Pos,Fall.Attitude,Dt);
}


void AMinagiPilot::UpdateHint(const FMinagiSticks& S,float Dt)
{
    HintTime=FMath::Max(0.f,HintTime-Dt);
    auto Show=[this](EMinagiHint H,float T){Hint=H;HintTime=T;};
    using H=EMinagiHint;
    if(bSports)
    {
        if(Acro.Move==EMinagiMove::Roll){Show(Acro.Rotation<0?H::RollLeft:H::Roll,.42f);return;}
        if(Acro.Move==EMinagiMove::Flip){Show(H::Flip,.4f);return;}
        if(Acro.Move==EMinagiMove::Level){Show(H::Level,.72f);return;}
        if(Acro.Move==EMinagiMove::Invert)
        {
            if(S.Move==Acro.Move)Show(GetActorUpVector().Z<0?H::Upright:H::Invert,.76f);
            return;
        }
        if(FMath::Abs(S.Roll)>.3f){Show(S.Roll<0?H::Left:H::Right,.6f);return;}
        if(Acro.Punch){Show(H::Punch,.79f);return;}
        if(GetActorUpVector().Z<-.86&&S.Forward>.1f){Show(H::Inverted,.43f);return;}
    }
    if(HintTime>0&&Hint!=H::Rush&&Hint!=H::Dive&&Hint!=H::Cruise)return;
    if(S.Climb<-.5f)Show(H::Dive,.39f);
    else if(S.Forward>.1f)Show(S.Boost?H::Rush:H::Cruise,.27f);
}

