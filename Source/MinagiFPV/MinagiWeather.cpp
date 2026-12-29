#include "MinagiWeather.h"
#include "MinagiPilot.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkyLightComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace MinagiScene
{
    UMaterialInterface* GetMat(const TCHAR* Name);
    UProceduralMeshComponent* AddSurface(AActor*,FProcMeshSection&,UMaterialInterface*,bool);
}

namespace MinagiSeasons
{
const FVector East(-605,-2542.8,846.8),West(-1015,-2559.2,849.8);
const FVector Lanterns[2]={West,East};

// The registered centres are the measured interiors of the two existing toro.
// Do not bury posts, plinths or the bars of the iron frame in a blanket emissive.
static void PaperFaces(FProcMeshSection& Mesh,const FVector& O,double S)
{
    // Only the two faces without the old iron grate receive an inset screen.
    // Thin dividers break up the bright opening when flying up the approach steps.
    auto Slat=[&](const FVector& Mid,const FVector& Along,const FVector& Width,const FVector& Depth)
    {
        const FVector Corner[4]={-Width+Depth,Width+Depth,Width-Depth*.12,-Width-Depth*.12};
        for(int Side=0;Side<4;Side++)
        {
            const uint32 J=Mesh.ProcVertexBuffer.Num();
            for(int I=0;I<4;I++)
            {
                auto& P=Mesh.ProcVertexBuffer.AddDefaulted_GetRef();
                P.Position=Mid+(I<2?-Along:Along)+Corner[(Side+I%2)%4];
                P.Normal=Depth.GetSafeNormal();
                P.Tangent=FProcMeshTangent(Along.GetSafeNormal(),false);
                P.UV0=FVector2D(2.,Side==0?.079:.861);
                P.Color=FColor::White;
                Mesh.SectionLocalBox+=P.Position;
            }
            Mesh.ProcIndexBuffer.Append({J,J+1,J+2,J+1,J+3,J+2});
        }
    };
    for(const double Sign:{1.,-1.})
    {
        const FVector Mid=O+FVector(0,Sign*11.42*S,0);
        const FVector Depth(0,.657*S*Sign,0);
        for(int I=-1;I<=1;I++)
            Slat(Mid+FVector(I*5.48*S,0,0),FVector(0,0,16.16*S),FVector(.44*S,0,0),Depth);
        for(int I=-2;I<=2;I++)
            Slat(Mid+FVector(0,0,I*5.37*S)-Depth*.397,FVector(11.1*S,0,0),FVector(0,0,.371*S),Depth*.91);
    }
    const FVector Up(0,0,16.09*S);
    for(int Axis=0;Axis<4;Axis++)
    {
        const double Sign=Axis<2?1.:-1.;
        const FVector Normal=Axis%2?FVector(0,Sign,0):FVector(Sign,0,0);
        const FVector Across=FVector::CrossProduct(FVector::UpVector,Normal);
        const FVector Half=Across*(S*(Axis%2?10.81:9.86));
        const FVector Mid=O+Normal*(S*(Axis%2?9.86:10.81));
        const uint32 J=Mesh.ProcVertexBuffer.Num();
        for(int V=0;V<4;V++)
        {
            auto& P=Mesh.ProcVertexBuffer.AddDefaulted_GetRef();
            P.Position=Mid+Half*(V%2?1.:-1.)+Up*(V>1?-1.:1.);
            P.Normal=Normal;P.UV0=FVector2D(V%2,V/2);P.Color=FColor::White;
            P.Tangent=FProcMeshTangent(Across,false);
            Mesh.SectionLocalBox+=P.Position;
        }
        Mesh.ProcIndexBuffer.Append({J,J+1,J+2,J+2,J+1,J+3});
    }
}

static bool ReadPowder(FProcMeshSection& M)
{
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Flight/Snow.bin")))||
        Bytes.Num()<12||FMemory::Memcmp(Bytes.GetData(),"SNO1",4))return false;
    uint32 Count[2];
    FMemory::Memcpy(Count,Bytes.GetData()+4,8);
    const uint32 N=Count[0],I=Count[1];
    if(I%3||!N||!I||Bytes.Num()!=12+24ll*N+4ll*I)return false;
    M.ProcVertexBuffer.SetNum(N);
    const float* D=reinterpret_cast<const float*>(Bytes.GetData()+12);
    for(auto& P:M.ProcVertexBuffer)
    {
        P.Position=FVector(D[0],D[1],D[2]);P.Normal=FVector(D[3],D[4],D[5]);
        if(P.Normal.IsNearlyZero())P.Normal=FVector::UpVector;
        P.Tangent=FProcMeshTangent((FMath::Abs(P.Normal.Z)<.95?
            FVector(-P.Normal.Y,P.Normal.X,0):FVector(P.Normal.Z,0,-P.Normal.X)).GetSafeNormal(),false);
        P.Color=FColor::White;M.SectionLocalBox+=P.Position;D+=6;
    }
    M.ProcIndexBuffer.SetNumUninitialized(I);
    FMemory::Memcpy(M.ProcIndexBuffer.GetData(),D,I*4);
    for(auto V:M.ProcIndexBuffer)if(V>=N)return false;
    UE_LOG(LogTemp,Display,TEXT("MINAGI WEATHER fitted powder %u vertices, %u triangles"),N,I/3);
    return true;
}
}

float FMinagiAtmosphere::Shelter(const FVector& P) const
{
    const double Room=FMath::Max3(FMath::Abs(P.X)-348.,FMath::Abs(P.Y+512.)-231.,P.Z-412.);
    const double Hall=FMath::Max3(FMath::Abs(P.X+810.)-385.,FMath::Abs(P.Y+2900.)-366.,P.Z-1064.);
    return FMath::SmoothStep(-36.f,20.f,float(FMath::Min(Room,Hall)));
}

bool AMinagiPilot::CreateWeather(TSet<UMaterialInterface*>& Shaders)
{
    using namespace MinagiSeasons;
    using namespace MinagiScene;
    auto* Skin=GetMat(TEXT("M_Frost"));
    auto* Lantern=GetMat(TEXT("M_Lamp"));
    auto* Stream=GetMat(TEXT("M_Flurry"));
    auto* Gleam=GetMat(TEXT("M_Glow"));
    if(!Skin||!Lantern||!Stream||!Gleam||!CameraGlass)return false;
    Shaders.Add(Skin);Shaders.Add(Lantern);Shaders.Add(Stream);Shaders.Add(Gleam);
    FProcMeshSection Coat,Flame;
    if(!ReadPowder(Coat))return false;
    auto& W=*WorldSky;
    auto* Ice=UMaterialInstanceDynamic::Create(Skin,Station);
    W.Surfaces.Add(Ice);
    auto* Caps=AddSurface(Station,Coat,Ice,false);
    Caps->SetVisibility(false);W.Load=Caps;
    for(int J=0;J<2;J++)PaperFaces(Flame,Lanterns[J],J?.877:.908);
    auto* Wick=UMaterialInstanceDynamic::Create(Lantern,Station);
    W.Surfaces.Add(Wick);
    auto* Paper=AddSurface(Station,Flame,Wick,false);
    Paper->SetVisibility(false);W.Paper=Paper;
    for(int I=0;I<3;I++)
    {
        // The two broad lights approximate transmission through the paper.
        // The third, much weaker source is indirect light on the timber threshold.
        auto* L=NewObject<UPointLightComponent>(Station);
        L->SetMobility(EComponentMobility::Movable);
        L->SetupAttachment(Station->GetRootComponent());
        L->SetRelativeLocation(I<2?Lanterns[I]+FVector(0,5,1):FVector(-809,-2614,827));
        L->SetCastShadows(false);
        L->SetLightColor(I==0?FLinearColor(1,.394f,.115f):FLinearColor(1,.478f,.174f));
        L->SetIntensityUnits(ELightUnits::Lumens);
        L->SetIntensity(I==2?118.f:393.f);
        L->SetAttenuationRadius(I==2?336.f:402.f);
        L->SetSourceRadius(I==2?79.f:17.f);
        L->SetSoftSourceRadius(I==2?60.f:11.f);
        L->SetVisibility(false);L->RegisterComponent();
        W.Lamps[I]=L;
    }
    auto AddStream=[&](FMinagiWeather::FStream& Target,UMaterialInterface* Source,int N)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(Station);
        Part->SetupAttachment(Station->GetRootComponent());
        Part->SetCanEverAffectNavigation(false);Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetMobility(EComponentMobility::Movable);Part->SetCastShadow(false);
        Part->SetMaterial(0,Source);Part->SetTranslucentSortPriority(4);
        Part->RegisterComponent();
        Mirror->HideComponent(Part);Target.Mesh=Part;Target.Allocate(N);
    };
    auto* Falling=UMaterialInstanceDynamic::Create(Stream,Station);
    W.Surfaces.Add(Falling);
    AddStream(W.Flakes,Falling,2360);
    AddStream(W.Motes,Gleam,144);
    FRandomStream Rand(320191);
    W.Samples.Reserve(6300);
    for(int J=0;J<6300;J++)
    {
        FVector3f Origin(Rand.FRand(),Rand.FRand(),Rand.FRand());
        W.Samples.Add({Origin,Rand.FRand()*2.f*PI,Rand.FRand(),Rand.FRand(),Rand.FRand()});
    }
    return true;
}

void FMinagiWeather::FStream::Allocate(int N)
{
    Verts.Init(FVector::ZeroVector,N*4);
    Attr.Init(FVector2D::ZeroVector,N*4);
    UV.Reserve(N*4);Indices.Reserve(N*6);
    for(int32 I=0;I<N*4;I+=4)
    {
        UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(0,1),FVector2D(1,1)});
        Indices.Append({I,I+1,I+2,I+2,I+1,I+3});
    }
}
void FMinagiWeather::FStream::Quad(FVector P,FVector R,FVector U,float Style,float Power)
{
    if(Num+4>Verts.Num())return;
    const int I=Num;
    Verts[I]=P-R+U;Verts[I+1]=P+R+U;Verts[I+2]=P-R-U;Verts[I+3]=P+R-U;
    Attr[I]=Attr[I+1]=Attr[I+2]=Attr[I+3]=FVector2D(Style,Power);
    Num+=4;
}
void FMinagiWeather::FStream::Upload()
{
    if(!Mesh.IsValid())return;
    if(!Num){if(Last&&Mesh->IsVisible())Mesh->SetVisibility(false);return;}
    for(int J=Num;J<Last;J++){Verts[J]=Verts[0];Attr[J]=FVector2D::ZeroVector;}
    if(!Last)Mesh->CreateMeshSection(0,Verts,Indices,{},UV,Attr,{},{},{},{},false);
    else Mesh->UpdateMeshSection(0,Verts,{},UV,Attr,{},{},{},{});
    if(!Mesh->IsVisible())Mesh->SetVisibility(true);
    Last=Num;Num=0;
}

void AMinagiPilot::ApplyWeather(bool Announce,bool Prime)
{
    if(!WorldSky)return;
    auto& W=*WorldSky;
    const bool Rain=Atmos.Rain(),Snow=Atmos.Snow(),Night=Atmos.Night(),Dusk=Atmos.Dusk();
    const bool Cloud=Rain||Snow;
    const bool Change=W.CurrentHour!=Atmos.Hour||W.CurrentWeather!=Atmos.Weather;
    W.ToSun=(Dusk?FVector(.353,.931,.174):FVector(-.78,-.101,.74)).GetSafeNormal();
    W.ToMoon=(Dusk?FVector(-.407,.892,.362):FVector(-.263,.91,.369)).GetSafeNormal();
    const auto Axis=[](const FVector& V){return FLinearColor(V.X,V.Y,V.Z,1);};
    for(auto& Mat:W.Surfaces)if(Mat.IsValid())
    {
        Mat->SetVectorParameterValue(TEXT("Season"),Atmos.Season());
        Mat->SetVectorParameterValue(TEXT("Hour"),Atmos.Time());
        if(Change)
        {
            Mat->SetVectorParameterValue(TEXT("Solar"),Axis(W.ToSun));
            Mat->SetVectorParameterValue(TEXT("Lunar"),Axis(W.ToMoon));
        }
    }
    if(Change)
    {
        if(!Rain){W.WetLens=0;W.LensTravel=FVector2D::ZeroVector;}
        else if(W.CurrentWeather!=1)W.WetLens=Atmos.Shelter(GetActorLocation());
        W.CurrentHour=Atmos.Hour;W.CurrentWeather=Atmos.Weather;
        W.Paper->SetVisibility(Night||Dusk);W.Load->SetVisibility(Snow);
        for(auto L:W.Lamps)L->SetVisibility(Night||Dusk);
        // Keep shadow direction physically tied to the bright body in the sky.
        const FVector Beam=(Night?W.ToMoon:W.ToSun);
        W.Beam->GetOwner()->SetActorRotation((-Beam).Rotation());
        FLinearColor Diffuse(1,.879f,.699f),Ambient(.981f,.942f,.805f),Haze(.36f,.52f,.65f);
        float Key=5.4f,Bounce=.892f,Angle=2.1f,Smog=.00121f,Opacity=.19f;
        if(Dusk)
        {
            Key=4.42f;Bounce=.621f;Angle=1.47f;Diffuse=FLinearColor(1,.391f,.146f);
            Ambient=FLinearColor(.799f,.864f,1);Haze=FLinearColor(.344f,.123f,.116f);
            Smog=.00226f;Opacity=.267f;
        }
        if(Night)
        {
            Key=1.813f;Bounce=1.328f;Angle=4.12f;Diffuse=FLinearColor(.469f,.627f,1);
            Ambient=FLinearColor(.752f,.87f,1);Haze=FLinearColor(.04f,.064f,.129f);
            Smog=.00253f;Opacity=.327f;
        }
        if(Cloud)
        {
            Key*=Night?.497f:(Rain?.247f:.302f);Bounce*=Night?1.21f:(Snow?1.123f:1.27f);Angle=16.f;
            Diffuse=FMath::Lerp(Diffuse,FLinearColor(.71f,.835f,1.f),Dusk?.26f:.561f);
            Haze=Dusk?FLinearColor(.223f,.154f,.17f):Night?FLinearColor(.048f,.079f,.145f):
                Snow?FLinearColor(.582f,.68f,.762f):FLinearColor(.217f,.282f,.339f);
            Smog=Snow?.00718f:.00551f;Opacity=Snow?.642f:.519f;
        }
        W.Fog->SetFogDensity(Smog);W.Fog->SetFogMaxOpacity(Opacity);
        W.Fog->SetFogInscatteringColor(Haze);
        W.Fog->SetStartDistance(Cloud?475.f:840.f);
        auto* Next=W.Skylights[Atmos.Weather*3+Atmos.Hour].Get();
        if(!Next)return;
        if(Next!=W.Fill.Get())
        {
            W.Fill->SetVisibility(false);
            W.Fill=Next;
            Next->SetVisibility(true);
        }
        W.Fill->SetLightColor(Ambient);W.Fill->SetIntensity(Bounce);
        W.Beam->SetLightColor(Diffuse);W.Beam->SetIntensity(Key);
        W.Beam->SetLightSourceAngle(Angle);
        // A live recapture is an opt-in image comparison for offscreen QA only.
        const bool CompareLive=bClimateTest&&FParse::Param(FCommandLine::Get(),TEXT("SkyFresh"));
        if(Prime||!W.Fill->GetProcessedSkyTexture()||CompareLive)W.Fill->RecaptureSky();
        if(Prime)return;
        UE_LOG(LogTemp,Display,TEXT("MINAGI WEATHER set=%d hour=%d mats=%d decks=%d key=%.2f bounce=%.2f"),Atmos.Weather,Atmos.Hour,W.Surfaces.Num(),W.Decks.Num(),Key,Bounce);
    }
    if(Announce)Atmos.Notice=1.85f;
    ApplyLink();
    UpdateWeather(0);
    if(Change&&Mirror)UpdateMirror(0,true);
}

void AMinagiPilot::UpdateWeather(float Dt)
{
    if(!WorldSky||!CameraGlass)return;
    auto& W=*WorldSky;
    W.Seconds+=Dt;
    if(!bGuide)Atmos.Notice=FMath::Max(0.f,Atmos.Notice-Dt);
    const FQuat Q=Cam->GetComponentQuat();
    const FVector F=Q.GetAxisX(),R=Q.GetAxisY(),U=Q.GetAxisZ();
    float Aspect=16.f/9;
    if(auto* GV=GetWorld()->GetGameViewport();GV&&GV->Viewport)
    {
        const auto D=GV->Viewport->GetSizeXY();
        if(D.X>0&&D.Y>0)Aspect=float(D.X)/D.Y;
    }
    const double Ratio=.5/FMath::Tan(FMath::DegreesToRadians(Cam->FieldOfView*.5));
    const double Z=FVector::DotProduct(W.ToSun,F);
    FLinearColor Sun(.5f,.5f,0);
    if(Atmos.Weather==0&&!Atmos.Night()&&Z>.03)
    {
        const double X=FVector::DotProduct(W.ToSun,R)*Ratio/Z;
        const double Y=-FVector::DotProduct(W.ToSun,U)*Ratio*Aspect/Z;
        const float Gate=1.f-FMath::SmoothStep(.431f,.506f,float(FMath::Max(FMath::Abs(X),FMath::Abs(Y))));
        Sun=FLinearColor(.5+X,.5+Y,Gate*Atmos.Glare*(Atmos.Dusk()?.67f:1.08f));
    }
    const float Rain=Atmos.Rain()?Atmos.Shelter(Cam->GetComponentLocation()):0.f;
    const float Speed=FMath::Min(1.f,float(Velocity.Size())/1730);
    W.WetLens=FMath::Lerp(W.WetLens,Rain,1.f-FMath::Exp(-Dt*(Rain>.04f?2.381f:.426f)));
    const float AmountEdge=FMath::SmoothStep(0.f,.29f,Atmos.Amount);
    const float DryLens=Fall.Wet()?FMath::SmoothStep(-5.f,4.f,float(Cam->GetComponentLocation().Z)):1.f;
    Sun.B*=DryLens;
    const float Wet=DryLens*AmountEdge*W.WetLens*Atmos.Glass*FMath::Clamp(.61f*Atmos.Amount+.24f+.19f*Speed+.14f*float(F.Z),.0f,1.35f);
    if(Wet>.001f)
    {
        W.StepGlass(Dt,FVector2D(-R.Z,U.Z),Speed);
        CameraGlass->SetVectorParameterValue(TEXT("BeadTravel"),FLinearColor(W.LensTravel.X,W.LensTravel.Y,0));
    }
    CameraGlass->SetVectorParameterValue(TEXT("SunUV"),Sun);
    CameraGlass->SetVectorParameterValue(TEXT("LinkMode"),FLinearColor(bFiltered?(Fall.Wet()?1.f-FMath::SmoothStep(2.5f,3.85f,Fall.Stationary):1.f):0.f,Aspect,Wet));
    CameraGlass->SetVectorParameterValue(TEXT("Gravity"),FLinearColor(-R.Z,U.Z,Speed));
    W.Draw(*this,Dt);
}


void FMinagiWeather::Draw(AMinagiPilot& Pilot,float Dt)
{
    using namespace MinagiSeasons;
    const auto& C=Pilot.Atmos;
    const FQuat Lens=Pilot.Cam->GetComponentQuat();
    const FVector Observer=Pilot.Cam->GetComponentLocation();
    const FVector Right=Lens.GetAxisY(),Up=Lens.GetAxisZ(),Forward=Lens.GetAxisX();
    const float Clock=float(Seconds);
    if(C.Weather!=0&&C.Amount>.005f)
    {
        const bool Rain=C.Rain();
        const int N=FMath::Clamp(FMath::RoundToInt((Rain?4300:4170)*C.Amount),1,Samples.Num());
        const auto Wrap=[](double D,double Max)
        {
            return D-Max*FMath::FloorToDouble(D/Max+.5);
        };
        // Integrate shared wind once per frame. Offsets wrap relative to the camera,
        // not the flight path. Turning the aircraft never drags the storm with it.
        const double RainSpeed=Rain?1.:.17;
        const auto DriftWind=MinagiRX::WindAt(Pilot.Rx.Setup,{Observer.X*.01,Observer.Y*.01,Observer.Z*.01},Seconds);
        const double Coupling=Rain?74.:63.;
        const double WindX=FMath::Clamp(DriftWind.X*Coupling,-681.,681.);
        const double WindY=FMath::Clamp(DriftWind.Y*Coupling,-681.,681.);
        // Integrate instead of multiplying the current gust by accumulated time.
        // A new wind bearing therefore bends falling streaks without teleporting them.
        Advection+=FVector2D(WindX,WindY)*Dt;
        const FVector Vel=(FVector(WindX,WindY,-941.)-Pilot.Velocity*.41).GetSafeNormal();
        const FVector Side=FVector::CrossProduct(Vel,Forward).GetSafeNormal();
        const FVector Slant=(-Vel+(Vel|Forward)*Forward);
        for(int J=0;J<N;J++)
        {
            const auto& S=Samples[J];
            const bool Near=S.Patch<.204f;
            const double Size=Near?1310.:3620.;
            const double Height=Size*.928;
            const float Cycle=Clock*(.73f+.51f*S.Rate);
            const float Drift=FMath::Sin(Cycle*1.83f+S.Phase);
            const float Gust=FMath::Cos(Cycle*.965f+S.Phase);
            const double X=S.Offset.X*Size+Advection.X*(.73+.51*S.Rate)+(Rain?6.:24.)*Drift;
            const double Y=S.Offset.Y*Size+Advection.Y*(.73+.51*S.Rate)+Gust*(Rain?4.:35.);
            const double Z=S.Offset.Z*Height-RainSpeed*Cycle*(777.+S.Size*279.);
            const FVector Local(Wrap(X-Observer.X,Size),Wrap(Y-Observer.Y,Size),Wrap(Z-Observer.Z,Height));
            const double D=Local|Forward;
            if(D<23.||D>Size*.51||FMath::Abs(Local|Right)>D*2.27||FMath::Abs(Local|Up)>D*1.89)continue;
            const FVector P=Observer+Local;
            if(P.Z<3.||C.Shelter(P)<.57f)continue;
            if(FMath::Abs(P.X)<3000&&P.Y< -177&&P.Y> -610&&P.Z<156.)continue;
            if(FMath::Abs(P.Y)<135&&P.Z<71.)continue;
            const double Range=Local.Size();
            const double Fade=FMath::SmoothStep(25.,92.,Range)*(1.-FMath::SmoothStep(.341,.493,Range/Size));
            if(Fade<.04)continue;
            if(Rain)
            {
                const double Width=FMath::Max(.161+S.Size*.122,D*.00221);
                const double Length=7.+S.Size*13.+FMath::Min(13.,Pilot.Velocity.Size()*.003);
                Flakes.Quad(P,Side*Width,Slant*Length,1.f,Fade*(.317+.428*S.Size)*FMath::Clamp(327./Range,.416,1.));
            }
            else
            {
                // Larger, slow flakes nearest the pilot, without a screen-space overlay.
                const double SizeCM=1.28+S.Size*S.Size*4.26;
                const double Radius=FMath::Clamp(SizeCM*(.963+.151*Gust),Range*.00293,Range*.0195);
                Flakes.Quad(P,Right*Radius,Up*(Radius*(.859+.285*Drift)),0.f,Fade*(.706+.671*S.Size));
            }
        }
    }
    Flakes.Upload();
    if(C.Night()||C.Dusk())
    {
        const float Dim=C.Night()?1.f:.571f;
        for(int J=0;J<2;J++)
        {
            const FVector P=Lanterns[J];
            const FVector D=Observer-P;
            const double Range=D.Size();
            const float F=.962f+.047f*FMath::Sin(Clock*4.3f+J)+.032f*FMath::Cos(Clock*7.77f+J*1.2f);
            Lamps[J]->SetIntensity((J?214.f:238.f)*Dim*F);
            if(Range>46.&&Range<4400.)
            {
                const double Radius=48.+Range*.018;
                Motes.Quad(P+D.GetSafeNormal()*26.,Right*Radius,Up*Radius,1.f,Dim*F*.316f);
            }
        }
        Lamps[2]->SetIntensity(89.f*Dim);
        if(C.Night()&&!C.Snow()&&C.Fireflies>.008f)
        {
            // Bounded habitats, varying height and independent double-pulse periods.
            static const FVector Patches[]={{-1269,-434,176},{-686,-516,176},{-428,-605,197},
                {678,-462,190},{983,-405,177},{1581,-495,175},{813,159,94},{-1541,177,99},
                {-622,-1155,245},{-868,-1649,414},{-524,-2139,590},{-1123,-2384,735}};
            for(int J=0;J<132;J++)
            {
                auto& S=Samples[213+J];
                if(S.Patch>FMath::Min(1.f,C.Fireflies*(C.Rain()?.247f:.896f)))continue;
                const float T=Clock*(.628f+.83f*S.Rate)+S.Phase;
                const FVector Cluster=Patches[J%UE_ARRAY_COUNT(Patches)];
                FVector P=Cluster+FVector((S.Offset.X-.5)*431.+42.*FMath::Sin(T),(S.Offset.Y-.5)*98.+31.*FMath::Cos(.61*T),
                    9.+85.*S.Offset.Z+13.*FMath::Cos(1.41*T));
                const FVector D=P-Observer;
                if((D|Forward)<24.||D.SizeSquared()>4200.*4200.)continue;
                const float Pulse=FMath::Max(0.f,FMath::Cos(T*1.232f));
                const float Alt=FMath::Max(0.f,FMath::Sin(T*4.211f));
                const double Energy=(.033+Pulse*Pulse*(.65+.61*Alt))*(.522+.524*S.Size);
                const double Radius=(4.22+4.92*S.Size+.012*D.Size())*(.866+.19*Alt);
                Motes.Quad(P,Right*Radius,Up*Radius,0.f,Energy*C.Fireflies);
            }
        }
    }
    Motes.Upload();
}

