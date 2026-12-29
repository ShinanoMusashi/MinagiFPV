#include "MinagiPilot.h"
#include "MinagiBasin.h"
#include "MinagiHull.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

// Movable flight model for the optional follow camera. All dimensions in cm.
// Build once, animate just the four hinges and the propeller in flight.
namespace MinagiAirframe
{
const FColor Ivory(227,225,193), Red(220,46,11), Charcoal(12,22,28), Glass(16,55,67),
             Pine(9,57,62), Brass(248,154,44), Steel(94,116,117);
struct FShell
{
    FProcMeshSection Mesh;
    void Face(FVector A,FVector B,FVector C,FVector D,FVector Out,FColor Tint)
    {
        FVector N=((C-A)^(D-B)).GetSafeNormal();
        if(N.IsNearlyZero())return;
        if((N|Out)<0){Swap(B,D);N=-N;}
        const uint32 V=Mesh.ProcVertexBuffer.Num();
        const FVector T=(B-A).GetSafeNormal();
        for(auto Point:{A,B,C,D})
        {
            auto& P=Mesh.ProcVertexBuffer.AddDefaulted_GetRef();
            P.Position=Point;P.Normal=N;P.Tangent=FProcMeshTangent(T,false);
            P.UV0=FVector2D(.5,.5);P.UV1=FVector2D(.72,.53);P.Color=Tint;
            Mesh.SectionLocalBox+=Point;
        }
        Mesh.ProcIndexBuffer.Append({V,V+2,V+1,V,V+3,V+2});
    }

    struct FRib{double X,Z,W,H;FColor Paint;};
    void Hull(std::initializer_list<FRib> Ribs,bool Cockpit=false)
    {
        const FRib* A=Ribs.begin();
        auto P=[&](const FRib& R,int K){
            const double T=K*PI/14.;
            return FVector(R.X,R.W*FMath::Cos(T),R.Z+R.H*FMath::Sin(T));
        };
        for(const FRib* B=A+1;B!=Ribs.end();++B,++A)
        {
            for(int K=0;K<28;K++)
            {
                const double T=(K+.5)*PI/14.;
                FColor Paint=A->Paint;
                if(!Cockpit&&Paint==Ivory&&K>=14&&K<28)Paint=K==14||K==27?Brass:Pine;
                Face(P(*A,K),P(*A,K+1),P(*B,K+1),P(*B,K),
                    FVector(0,FMath::Cos(T),FMath::Sin(T)),Paint);
            }
        }
    }
    // A cambered section, washout and dihedral towards the tip. Separate
    // ailerons have a straight pivot line and share the wing's paint bands.
    static FVector Section(double Span,double U,double Sign)
    {
        const double S=FMath::Abs(Span)/54.;
        const double X=13.-7.*S;
        const double Chord=X+12.5-1.9*S;
        const double Thick=5.*.118*(.2969*FMath::Sqrt(U)-.126*U-.3516*U*U+.2843*U*U*U-.1015*U*U*U*U);
        const double Z=1.4+S*3.1+Chord*(.068*U*(1.-U)+Sign*Thick+.021*S*U);
        return {X-Chord*U,Span,Z};
    }
    void Wing(FShell& Flap,int Side)
    {
        const double Ribs[]={0,7,12,19,22,27,32,33,36,39,41,46,49,51,53,54};
        const double Camber[]={0,.01,.035,.08,.16,.27,.41,.58,.72,1.};
        for(int K=1;K<UE_ARRAY_COUNT(Ribs);++K)
        {
            const double A=Ribs[K-1]*Side,B=Ribs[K]*Side;
            const double Span=Ribs[K];
            const bool Split=Span>19&&Span<=49;
            const FColor Band=Span>51?Pine:Span>41?Red:Span>39?Ivory:
                Span>36?Pine:Span>32&&Span<=33?Red:Ivory;
            auto U=[&](double Y,int J)
            {
                if(J!=UE_ARRAY_COUNT(Camber)-1||!Split)return Camber[J];
                return (Section(Y,0,1).X+7.12)/(Section(Y,0,1).X-Section(Y,1,1).X);
            };
            for(double Sign:{-1.,1.})
            {
                for(int J=1;J<UE_ARRAY_COUNT(Camber);++J)
                {
                    const FColor Paint=J==1?Pine:J==2?Brass:Band;
                    Face(Section(A,U(A,J-1),Sign),Section(B,U(B,J-1),Sign),Section(B,U(B,J),Sign),
                         Section(A,U(A,J),Sign),{0,0,Sign},Paint);
                }
                if(Split)
                {
                    auto Hinge=[&](double Y){
                        const double Root=(Section(Y,0,1).X+7.38)/(Section(Y,0,1).X-Section(Y,1,1).X);
                        return Section(Y,Root,Sign);
                    };
                    Flap.Face(Hinge(A),Hinge(B),Section(B,1,Sign),Section(A,1,Sign),{0,0,Sign},Band);
                }
            }
            if(Split)
            {
                Face(Section(A,U(A,9),1),Section(B,U(B,9),1),Section(B,U(B,9),-1),
                     Section(A,U(A,9),-1),{-1,0,0},Charcoal);
            }
            if(Span==54)for(int J=1;J<UE_ARRAY_COUNT(Camber);J++)
                Face(Section(B,Camber[J-1],1),Section(B,Camber[J],1),
                     Section(B,Camber[J],-1),Section(B,Camber[J-1],-1),{0,double(Side),0},Red);
        }
    }
    void Panel(FVector A,FVector B,FVector C,FVector D,FVector Normal,FColor Tint,double Width=.46)
    {
        const auto N=Normal*(.5*Width);
        Face(A+N,B+N,C+N,D+N,Normal,Tint);
        Face(A-N,B-N,C-N,D-N,-Normal,Tint);
        const auto Centre=(A+B+C+D)*.25;
        auto Edge=[&](FVector P,FVector Q){Face(P+N,Q+N,Q-N,P-N,(P+Q)*.5-Centre,Tint);};
        Edge(A,B);Edge(B,C);Edge(C,D);Edge(D,A);
    }
    void Tail(FShell& Elevator,FShell& Rudder,FShell& Prop)
    {
        const FVector Up(0,0,1),Right(0,1,0),Front(1,0,0);
        for(double S:{-1.,1.})
        {
            Panel({-32.,0,2.9},{-36.5,S*16,2.9},{-42,S*16,2.9},{-42,0,2.9},Up,Ivory);
            Panel({-36.5,S*16,2.9},{-38,S*19,2.9},{-45,S*19,2.9},{-46,S*16,2.9},Up,Red);
            Elevator.Panel({-42.23,0,2.9},{-42.23,S*15.9,2.9},{-46.,S*15.9,2.9},{-47.,0,2.9},Up,Pine);
            Prop.Panel({26.6,0,0},{26.6,S*10.,S*1.},{26.3,S*11.,S*-.65},{26.2,0,-1.*S},Front,Charcoal,.21);
            Prop.Panel({26.6,S*10.,S*1.},{26.6,S*12.,S*.68},{26.4,S*12.,S*-.5},{26.3,S*11.,S*-.65},Front,Brass,.21);
        }
        Panel({-30.,0,2.9},{-38.,0,12.6},{-43.,0,12.6},{-43.,0,2.9},Right,Pine,.65);
        Panel({-38.,0,12.6},{-39.,0,14.1},{-43.,0,14.1},{-43.,0,12.6},Right,Ivory,.65);
        Panel({-39.,0,14.1},{-40.,0,16.},{-43.,0,16.},{-43.,0,14.1},Right,Red,.65);
        Rudder.Panel({-43.22,0,3.4},{-43.22,0,16.},{-47.,0,15.4},{-48.,0,3.4},Right,Red,.58);
    }
    UProceduralMeshComponent* Attach(AActor* Owner,UMaterialInterface* Mat,FVector Pivot=FVector::ZeroVector)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(Owner);
        Part->SetupAttachment(Owner->GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(true);
        Part->SetMaterial(0,Mat);
        Part->SetRelativeLocation(Pivot);
        Part->SetVisibility(false);
        Mesh.SectionLocalBox=FBox(ForceInit);
        for(auto& P:Mesh.ProcVertexBuffer){P.Position-=Pivot;Mesh.SectionLocalBox+=P.Position;}
        Part->RegisterComponent();Part->SetProcMeshSection(0,Mesh);
        return Part;
    }
};
#include "MinagiVariants.inl"
}

struct FMinagiWingRig
{
    TWeakObjectPtr<UProceduralMeshComponent> Parts[8];
    FVector Axis[8]{};
    FVector Heading=FVector::ForwardVector;
    float PropAngle=0;
    bool Visible=false,Submerged=false;
    void Build(AMinagiPilot& Pilot)
    {
        using namespace MinagiAirframe;
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Station.M_Station"));
        if(!Base)return;
        auto* Skin=UMaterialInstanceDynamic::Create(Base,&Pilot);
        Pilot.WorldSky->Surfaces.Add(Skin);
        Skin->SetVectorParameterValue(TEXT("Season"),Pilot.Atmos.Season());
        Skin->SetVectorParameterValue(TEXT("Hour"),Pilot.Atmos.Time());
        if(Pilot.WingType!=MinagiRX::Trainer)
        {
            FWorkshop Shop(Pilot.WingType);
            Shop.Make();
            for(int I=0;I<8;I++)
            {
                Axis[I]=Shop.Axis[I];
                if(Shop.Parts[I].Mesh.ProcVertexBuffer.Num())
                    Parts[I]=Shop.Parts[I].Attach(&Pilot,Skin,Shop.Pivot[I]);
            }
            return;
        }
        for(auto& A:Axis)A=FVector::RightVector;
        Axis[4]=FVector::UpVector;
        FShell Body,Port,Starboard,Elevator,Rudder,Prop;
        Body.Hull({{-48,1.8,.08,.1,Red},{-44,1.8,1.22,1.52,Ivory},{-32,1.6,1.66,2.05,Ivory},
            {-18,1.46,2.61,3.26,Red},{-16,1.4,2.84,3.51,Ivory},{-8,1.3,3.26,4.12,Ivory},
            {6,1.,3.75,4.67,Ivory},{14,.65,3.51,4.36,Red},{20,.3,3.22,3.62,Pine},
            {24,.05,2.57,2.87,Charcoal},{25.8,0,1.07,1.1,Steel},{27.2,0,1.05,1.05,Red},{29,0,.07,.08,Red}});
        Body.Hull({{-10.,4.5,.04,.04,Pine},{-5.,4.6,2.56,1.71,Glass},{1.5,4.6,3.0,3.15,Steel},
            {2.,4.6,3.0,3.16,Glass},{7.,4.5,2.61,3.,Glass},{12.,4.2,1.70,1.7,Pine},{14.,3.9,.01,.01,Pine}},true);
        Body.Wing(Port,-1);Body.Wing(Starboard,1);
        Body.Tail(Elevator,Rudder,Prop);
        Parts[0]=Body.Attach(&Pilot,Skin);
        Parts[1]=Port.Attach(&Pilot,Skin,{-7.25,-33,4.});
        Parts[2]=Starboard.Attach(&Pilot,Skin,{-7.25,33,4.});
        Parts[3]=Elevator.Attach(&Pilot,Skin,{-42.15,0,2.9});
        Parts[4]=Rudder.Attach(&Pilot,Skin,{-43.1,0,3.5});
        Parts[5]=Prop.Attach(&Pilot,Skin,{26.4,0,0});
    }
    void Show(bool On)
    {
        if(On==Visible)return;
        for(auto Part:Parts)if(Part.IsValid())Part->SetVisibility(On);
        Visible=On;
    }
};

void AMinagiPilot::WingCamera(float Dt,bool Cut)
{
    if(!ViewWing())
    {
        if(WingRig)WingRig->Show(false);
        Cam->SetRelativeLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
    }
    else
    {
        if(WingRig&&WingRig!=Hangar[WingType])WingRig->Show(false);
        if(!Hangar[WingType])
        {
            Hangar[WingType]=MakeShared<FMinagiWingRig>();
            Hangar[WingType]->Build(*this);
        }
        WingRig=Hangar[WingType];
        auto& Rig=*WingRig;
        const FVector Pos=GetActorLocation(),NoseAxis=GetActorForwardVector();
        const FVector Trail=(NoseAxis*.75+Velocity.GetSafeNormal()*.25).GetSafeNormal();
        Rig.Heading=Cut?Trail:FMath::Lerp(Rig.Heading,Trail,1.-FMath::Exp(-Dt*9.)).GetSafeNormal();
        if(Rig.Heading.IsNearlyZero())Rig.Heading=Trail;
        // The same span fills a similar part of the image on each aircraft.
        constexpr double Length[]={143.,86.,220.,108.};
        const double Boom=Length[WingType];
        FVector Behind=Pos-Rig.Heading*Boom+FVector(0,0,.32*Boom);
        FHitResult Hit;
        bool Lake=false;
        if(!Fall.Wet())
        {
            if(Hull->SweepToLake(Hit,Pos,Behind,Lake))Behind=Hit.Location+Hit.Normal*1.2;
        }
        else
        {
            // No switch back to the nose on splashdown. Carry the follow
            // camera under on the same boom, with its own water crossing.
            // Settle into the wake. A diving nose must not pull the boom
            // back UP through the waterline when the craft pitches down.
            const double Settle=MinagiRX::Fade(Fall.Stationary/1.18);
            const FVector Wet=-Fall.EntryDirection*(Boom*.92)+FVector(0,0,3.);
            Behind=Pos+FMath::Lerp(Fall.Boom,Wet,Settle);
            FVector Dummy=FVector::ZeroVector;
            FMinagiBasin::SlidePastPiles(Behind,Dummy,5.);
            const double Floor=Basin->Bottom(Behind.X,Behind.Y);
            Behind.Z=FMath::Max(Behind.Z,Floor+8.);
        }
        const bool Room=Fall.Wet()?Fall.Boom.SizeSquared()>1.:FVector::DistSquared(Behind,Pos)>FMath::Square(.48*Boom);
        Rig.Show(Room);
        if(Fall.Wet()!=Rig.Submerged)
        {
            Rig.Submerged=Fall.Wet();
            for(auto& Piece:Rig.Parts)if(Piece.IsValid())Piece->SetHiddenInSceneCapture(Rig.Submerged);
        }
        if(Room)
        {
            const auto Sight=Fall.Wet()?FQuat::Slerp(Fall.EntryView,(Pos-Behind).Rotation().Quaternion(),MinagiRX::Fade(Fall.Stationary/.9)):
                (Pos+Rig.Heading*(.51*Boom)-Behind).Rotation().Quaternion();
            Cam->SetWorldLocationAndRotation(Behind,Sight);
        }
        else Cam->SetRelativeLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
        if(Rig.Parts[5].IsValid())
        {
            Rig.PropAngle=FMath::Fmod(Rig.PropAngle+RotorSpeed(0)*6.f*Dt,360.f);
            const auto Hinge=[&](int I,double Degrees)
            {
                if(Rig.Parts[I].IsValid())Rig.Parts[I]->SetRelativeRotation(FQuat(Rig.Axis[I],FMath::DegreesToRadians(-Degrees)));
            };
            Hinge(1,Wing.LeftDeg);Hinge(2,Wing.RightDeg);
            Hinge(3,Wing.ElevatorDeg);
            if(Rig.Parts[4].IsValid())Rig.Parts[4]->SetRelativeRotation(FRotator(0,Wing.RudderDeg,0));
            if(WingType==MinagiRX::Bush){Hinge(6,36.*Wing.Devices);Hinge(7,36.*Wing.Devices);}
            const auto Spin=FRotator(0,0,Rig.PropAngle).Quaternion();
            if(WingType==MinagiRX::Sail)
            {
                const double Fold=(bOnRoad||Fall.Active()?1.:Wing.Fold)*76.;
                for(int I:{5,7})if(Rig.Parts[I].IsValid())
                    Rig.Parts[I]->SetRelativeRotation(Spin*FRotator(0,I==5?-Fold:Fold,0).Quaternion());
            }
            else Rig.Parts[5]->SetRelativeRotation(Spin);
        }
    }
    if(Cut)if(auto* PC=Cast<APlayerController>(GetController());PC&&PC->PlayerCameraManager)
        PC->PlayerCameraManager->SetGameCameraCutThisFrame();
}
