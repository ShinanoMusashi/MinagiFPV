#include "MinagiWing.h"
#include "MinagiPilot.h"
#include "MinagiHull.h"
#include "Camera/CameraComponent.h"

const TCHAR* AMinagiPilot::WingName()const
{
    static const TCHAR* Names[]={TEXT("湖岸教练机"),TEXT("短距高翼机"),TEXT("电动滑翔机"),TEXT("后推三角翼")};
    return Names[WingType];
}
void AMinagiPilot::SelectAircraft(int Selection)
{
    const bool Enable=Selection>0;
    if(Selection<0||Selection>MinagiRX::FleetSize||
       (bWing==Enable&&(!Enable||WingType==Selection-1)))return;
    if(Enable)WingType=Selection-1;
    bWing=Enable;
    ResetFlight(14);
    ModeNotice=2.25f;
}
void AMinagiPilot::SelectWing(bool Enable)
{
    SelectAircraft(Enable?WingType+1:0);
}

void AMinagiPilot::WingStart()
{
    // Hold for an explicit hand launch or for throttle pickup at a practice
    // start. The station pad is at 1.55 m and the pilot holds it at 1.50 m.
    bOnRoad=true;
    switch(Spot)
    {
        case 1:case 10:Home={-4980,5170,1140};Heading=8;Pitch=2;break;
        case 2:case 11:
        {
            Home={0,463,184};Pitch=1.35f;
            // Point slightly into the breeze on this practice line only.
            // After release there is no steering or position correction.
            const auto Wind=MinagiRX::WindAt(Rx.Setup,{0.,4.63,1.84},0.);
            const auto Air=MinagiRX::FWing::TrimSpeed(WingSettings(),WingType)*(WingType==MinagiRX::Delta?.85:1.03);
            Heading=90.f+float(MinagiRX::Degrees*std::asin(MinagiRX::Bound(Wind.X/Air,-.6,.6)));
            break;
        }
        case 3:Home={-1820,9870,1560};Heading=-68;Pitch=0;break;
        case 4:case 13:Home={4210,-163,545};Heading=175;Pitch=1.6f;break;
        case 5:case 12:Home={-3850,-2800,3180};Heading=32;Pitch=-1.5f;break;
        case 6:Home={-4640,776,419};Heading=3;Pitch=1.7f;break;
        case 7:Home={3280,5230,430};Heading=177;Pitch=1.7f;break;
        case 8:Home={-5500,6900,2190};Heading=-32;Pitch=1;break;
        case 9:Home={3650,-2190,2960};Heading=140;Pitch=1;break;
        default:Home={-702,-269,305};Heading=42;Pitch=6.5f;break;
    }
}

bool AMinagiPilot::NearBoundary()const
{
    if(!bWing||bOnRoad||Fall.Active())return false;
    const FVector Look=GetActorLocation()+Velocity*3.6;
    return FMath::Abs(Look.X)>10400.||Look.Y< -5100.||Look.Y>12200.||Look.Z>7000.;
}

bool AMinagiPilot::SweepCraft(FHitResult& Hit,const FVector& Start,const FVector& End,const FQuat& Q,bool& Water)const
{
    if(!bWing)return Hull->SweepToLake(Hit,Start,End,Water);
    // Multiple swept spheres along the span and fuselage. Resolve the
    // earliest contact back at the centre of mass, including a dipped tip.
    // All probes have radius <= the hull grid padding. At full bank the
    // tip can be nearly a metre below the glider's centre of mass.
    const FVector Keel=Q.GetAxisX(),Span=Q.GetAxisY(),Up=Q.GetAxisZ();
    bool Found=false;
    auto Probe=[&](const FVector& Offset,double Radius)
    {
        FHitResult Candidate;
        bool Wet=false;
        if(!Hull->SweepToLake(Candidate,Start+Offset,End+Offset,Wet,Radius))return;
        if(Found&&Candidate.Time>=Hit.Time)return;
        Found=true;Water=Wet;Hit=Candidate;
        Hit.Location-=Offset;
    };
    constexpr double FrontLength[]={26.,16.7,33.5,43.};
    constexpr double Root[]={4.,3.5,2.,.9};
    constexpr double Rise[]={1.8,1.3,6.,.45};
    constexpr double Radius[]={5.4,3.2,4.6,4.5};
    const double R=Radius[WingType],SemiSpan=50.*Airplane().Span-R;
    const int N=FMath::CeilToInt(SemiSpan/(1.88*R));
    const double Aft=100.*Airplane().Length-FrontLength[WingType];
    const double CG=WingType==MinagiRX::Bush?4.1:6.1;
    Probe(FVector::ZeroVector,CG);
    for(int Side:{-1,1})
    {
        for(int J=1;J<=N;J++)
        {
            const double U=double(J)/N;
            Probe(Span*(Side*SemiSpan*U)+Up*(Root[WingType]+Rise[WingType]*U*U)-
                Keel*(WingType==MinagiRX::Delta?14.*U:3.*U),R);
        }
        if(WingType==MinagiRX::Bush)Probe(4.1*Keel+Side*7.8*Span-7.3*Up,3.45);
    }
    for(double Sign:{-1.,1.})
    {
        const double Range=(Sign<0?Aft:FrontLength[WingType])-CG;
        const int Samples=FMath::CeilToInt(Range/(1.9*CG));
        for(int J=1;J<=Samples;J++)Probe(Keel*(Sign*Range*J/Samples),CG);
    }
    return Found;
}

void AMinagiPilot::FlyWing(const FMinagiSticks& S,float Dt)
{
    using namespace MinagiRX;
    const auto Setup=WingSettings();
    const bool Remote=Rx.Active();
    // A connected but unselected device cannot affect the keyboard aircraft.
    const FProfile Keyboard=FProfile::Standard();
    const FProfile& Profile=Remote?Rx.Map:Keyboard;
    FVector Pos=GetActorLocation();
    FQuat Body=GetActorQuat();
    Vec V{Velocity.X*.01,Velocity.Y*.01,Velocity.Z*.01};
    const float CruiseLever=float(FWing::Cruise(Setup,WingType));
    FSticks Input=Rx.Live;
    if(Remote)
    {
        Rx.Last=Rx.Live;
        const int Switch=DeviceStage();
        if(Switch>=0)
        {
            Wing.LandingStep=Switch;
            if(bOnRoad)Wing.Devices=Switch*.5;
        }
    }
    else
    {
        bBoost=false;
        const float Release=WingType==Delta?.71f:WingType==Sail?.485f:.53f;
        const float Power=S.Forward>.5f?(bOnRoad?FMath::Max(Release,CruiseLever):CruiseLever):Unit(Wing.ThrottleLever+.53f*Dt*S.Climb);
        Input={Power,S.Yaw,S.Tilt,S.Roll};
    }
    if(bOnRoad)
    {
        if(Remote?Input[0]<.56f:S.Forward<.5f)
        {
            Current=0;Velocity=FVector::ZeroVector;
            DriveRotors();return;
        }
        Wing.Launch(Setup,{Body.X,Body.Y,Body.Z,Body.W},{Pos.X*.01,Pos.Y*.01,Pos.Z*.01},V,Input[0]);
        bOnRoad=false;
    }
    const int Steps=FMath::Clamp(FMath::CeilToInt(Dt*240.f-.0001f),1,20);
    const double H=double(Dt)/Steps;
    for(int K=0;K<Steps;++K)
    {
        Wing.Step(Setup,Profile,Input,bSports,{Pos.X*.01,Pos.Y*.01,Pos.Z*.01},V,H,Used,bBoost,Remote?1.:RollLimit/420.);
        Velocity=FVector(V.X,V.Y,V.Z)*100.;
        const auto& Q=Wing.Q;
        Body=FQuat(Q.X,Q.Y,Q.Z,Q.W);
        ReadAttitude(Body);
        TimeAir+=float(H);
        Current=float(Wing.Amps);
        Used+=float(Current*H/3.6);
        Turn=float(Bound(Wing.Omega.Z,-1.,1.));
        Load=float(Bound(Wing.Acceleration.Length()/22.,0.,1.));
        Acro.RollRate=float(-Wing.Omega.X*Degrees);Acro.PitchRate=float(-Wing.Omega.Y*Degrees);
        if(Travel(Pos,float(H),Body))break;
        if(FMath::Abs(Pos.X)>=10400.||Pos.Y<=-5100.||Pos.Y>=12200.||Pos.Z>=7000.)
        {
            // Fixed wings cannot park against the quad's map boundary.
            ResetFlight(Spot);FieldNotice=3.2f;DriveRotors();return;
        }
        V={Velocity.X*.01,Velocity.Y*.01,Velocity.Z*.01};
    }
    SyncBody(Pos,Body,Dt);
}
