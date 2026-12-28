#include "MinagiPilot.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "HAL/FileManager.h"
#include "Engine/World.h"
#include "DynamicRHI.h"
#include "HAL/IConsoleManager.h"
#include "Engine/TextureRenderTarget2D.h"

namespace
{
struct FViewAnchor
{
    int Id;
    double X,Y,Z,Azimuth,Elevation,FOV;
};
constexpr FViewAnchor Views[]={
#include "BlenderViews.inl"
#include "FlightViews.inl"
};
}

void AMinagiPilot::Plates()
{
    constexpr int Hold=35;
    const int N=FrameCount++-100, J=FMath::Max(0,N/Hold);
    if(J>=int(UE_ARRAY_COUNT(Views))) {FPlatformMisc::RequestExit(false);return;}
    const auto& A=Views[J];
    if(N==0)IFileManager::Get().MakeDirectory(*(FPaths::ProjectDir()/TEXT("Proof")/Variant),true);
    if(N==-100||!(N%Hold))
    {
        Cam->SetFieldOfView(A.FOV);
        Mirror->FOVAngle=A.FOV;
        SetActorLocationAndRotation(FVector(A.X,A.Y,A.Z),FRotator(A.Elevation,A.Azimuth,0));
    }
    UpdateMirror(1.f/60.f,N%Hold==0);
    if(N%Hold==Hold-4)
    {
        const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Proof")/Variant/FString::Printf(TEXT("B%03d.png"),A.Id));
        FScreenshotRequest::RequestScreenshot(File,false,false);
    }
}

// Matched input over a fixed number of simulation steps. Time with a real wall clock.
// No capture or file writes during sample collection. A warm-up precedes each run.
void AMinagiPilot::Benchmark()
{
    constexpr int Warm=240, Lap=1860;
    static int Repeats=1;
    const double Now=FPlatformTime::Seconds();
    const int Index=FrameCount++-Warm;
    if(Index==-Warm)
    {
        FParse::Value(FCommandLine::Get(),TEXT("Laps="),Repeats);
        Repeats=FMath::Clamp(Repeats,1,12);
        Costs.Reserve(Lap*Repeats);DeviceCosts.Reserve(Lap*Repeats);
    }
    if(Index==0)
    {
        for (const TCHAR* Name : {TEXT("r.ScreenPercentage"),TEXT("t.MaxFPS"),TEXT("r.VSync"),TEXT("r.Shadow.MaxCSMResolution"),TEXT("r.Shadow.CSM.MaxCascades")})
            if(const auto* CVar=IConsoleManager::Get().FindConsoleVariable(Name))
                UE_LOG(LogTemp,Display,TEXT("MINAGI SETTING %s %s"), Name,*CVar->GetString());
    }
    const int Frames=Lap*Repeats;
    if(Index>0&&Index<=Frames)
    {
        Costs.Add((Now-LastTime)*1000.);
        DeviceCosts.Add(float(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())));
    }
    LastTime=Now;
    if(Index>=Frames)
    {
        if(Index==Frames)
        {
            double Total=0; FString Csv=TEXT("frame,ms,gpu_ms\n");
            for(int i=0;i<Costs.Num();++i)
            {
                Total+=Costs[i];
                Csv+=FString::Printf(TEXT("%d,%.4f,%.4f\n"),i,Costs[i],DeviceCosts[i]);
            }
            FFileHelper::SaveStringToFile(Csv,*(FPaths::ProjectDir()/TEXT("Proof")/(Variant+TEXT(".csv"))),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            Costs.Sort();
            UE_LOG(LogTemp,Display,TEXT("MINAGI PROFILE %s frames %d fps %.1f median %.2f ms p95 %.2f p99 %.2f"),*Variant,Frames,1000*Frames/Total,Costs[Frames/2],Costs[Frames*95/100],Costs[Frames*99/100]);
        }
        FPlatformMisc::RequestExit(false);return;
    }
    const int N=Index%Lap;
    constexpr float Dt=1.f/60.f;
    FMinagiSticks I;
    if(bGroveRun)
    {
        GroveInput(N,I);
    }
    else if(N<0)
    {
        if(N%60==0)ResetFlight(1+((-N/60)%5));
        I.Yaw=.13f;I.Forward=.32f;
    }
    else if(N<780)
    {
        if(N==0)ResetFlight(2);
        PassInput(I,N*Dt);
    }
    else if(N<1200)
    {
        if(N==780)
        {
            ResetFlight(1);YawAim=Heading=0;PitchAim=Nose=0;
            SetActorLocation(FVector(-2750,-147,341));
        }
        I.Forward=.95f;I.Right=.09f*FMath::Cos((N-780)*.045f);
        I.Climb=.19f*FMath::Sin((N-780)*.015f);
    }
    else if(N<1560)
    {
        if(N==1200)
        {
            ResetFlight(4);YawAim=Heading=180;PitchAim=Nose=1;
            SetActorLocation(FVector(2720,578,127));
        }
        I.Forward=.99f;I.Climb=.29f*FMath::Sin((N-1200)*.021f);
        I.Yaw=.33f*FMath::Cos((N-1200)*.052f);
    }
    else
    {
        if(N==1560)ResetFlight(5);
        I.Forward=.59f;I.Yaw=.171f*FMath::Sin((N-1560)*.019f);I.Right=.2f;
        I.Climb=.29f;
    }
    Fly(I,Dt);
    UpdateMirror(Dt);
    if(N==779||N==1199||N==1559||N==1859)UE_LOG(LogTemp,Display,TEXT("MINAGI ROUTE %d %s contacts %d"),N,*GetActorLocation().ToString(),Contacts);
}

// A second route, reserved for foliage and shallow-water tests. Interpolated targets feed the
// usual sticks, inertia, collision and bank. No teleporting the camera after the initial spawn.
namespace {
struct FTrailPoint {double T,X,Y,Z,Yaw,Pitch;};
constexpr FTrailPoint Trail[]={
    { 0.0,  -8.45,-24.4, 9.31,  64.,-18.},
    { 0.5,  -8.30,-24.1, 9.24,  65.,-18.},
    { 1.5,  -6.31,-21.4, 8.51,  76.,-18.},
    { 2.45, -5.84,-18.7, 7.56,  97.,-15.},
    { 3.65, -6.96,-14.6, 5.99, 103.,-14.},
    { 4.74, -7.49,-10.9, 4.56,  78.,-11.},
    { 5.95, -5.93, -7.2, 3.32,  62., -4.},
    { 7.12, -5.08, -3.1, 2.93,  27.,  1.},
    { 8.23, -2.22, -2.4, 2.66,   3.,  3.},
    { 9.38,  2.95, -2.23,2.51, -11.,  6.},
    {10.5,   5.92, -2.01,2.95, -41., 12.},
    {11.8,   8.70,   .07,4.88, -88., 10.},
    {13.8,  10.43,  3.99,11.08,-113.,-14.},
    {15.6,  14.1,   7.32,15.3, -142.,-30.},
    {17.2,  18.3,  11.78,12.4, -147.,-23.},
    {19.6,  16.82,  9.91,4.86, -152.,-13.},
    {21.1,  12.34,  6.65,1.59, -165.,-11.},
    {22.4,   6.11,  5.41,1.06, -178.,-16.},
    {23.7,   -.38,  4.62,1.38, -184.,-14.},
    {25.0,  -7.48,  5.28,1.36, -162., -6.},
    {26.4, -13.58,  6.34,1.23, -138.,  1.},
    {28.5, -19.10,  8.73,1.43,  -67.,  7.},
    {30.4, -20.52, 10.84,1.94,  -38.,  8.},
    {31.0, -20.57, 10.91,1.98,  -37.,  8.}
};
FVector TrailLocation(double T, double& Yaw, double& Tilt)
{
    constexpr int M=int(UE_ARRAY_COUNT(Trail))-1;
    int i=0; while(i<M-1&&Trail[i+1].T<T)++i;
    const auto& A=Trail[FMath::Max(0,i-1)];const auto& B=Trail[i];
    const auto& C=Trail[i+1];const auto& D=Trail[FMath::Min(M,i+2)];
    const double Dt=C.T-B.T,F=FMath::Clamp((T-B.T)/Dt,0.,1.);
    const auto Mix=[&](double FTrailPoint::*K)
    {
        return FMath::CubicInterp(B.*K,(C.*K-A.*K)*Dt/(C.T-A.T),
            C.*K,(D.*K-B.*K)*Dt/(D.T-B.T),F);
    };
    Yaw=Mix(&FTrailPoint::Yaw);Tilt=Mix(&FTrailPoint::Pitch);
    return 100.*FVector(Mix(&FTrailPoint::X),Mix(&FTrailPoint::Y),Mix(&FTrailPoint::Z));
}
}

void AMinagiPilot::GroveInput(int N,FMinagiSticks& S)
{
    if(N<=0)
    {
        if(N==-240||N==-52||N==0)
        {
            double Y,T;
            ResetFlight(1);Home=TrailLocation(0,Y,T);
            YawAim=Heading=float(Y);PitchAim=Nose=Pitch=float(T);
            SetActorLocationAndRotation(Home,FRotator(T,Y,0.));
        }
        return;
    }
    const double T=FMath::Min(31.,double(N)/60.);
    double Y,P,Temp1,Temp2;
    const FVector Goal=TrailLocation(T,Y,P);
    const FVector A=TrailLocation(T+.084,Temp1,Temp2);
    const FVector B=TrailLocation(T-.084,Temp1,Temp2);
    const FVector Vel=(A-B)/.168;
    const FVector Acc=(A+B-Goal*2.)/(.084*.084);
    const FVector Drive=Vel+Acc.GetClampedToMaxSize(840.)*.19+(Goal-GetActorLocation())*2.26;
    const FVector Axes=FRotator(0,Heading,0).UnrotateVector(Drive);
    S.Forward=FMath::Clamp(Axes.X/830.,-1.,1.);
    S.Right=FMath::Clamp(Axes.Y/830.,-1.,1.);
    S.Climb=FMath::Clamp(Drive.Z/370.,-1.,1.);
    S.Yaw=FMath::FindDeltaAngleDegrees(YawAim,float(Y));
    S.Tilt=float(P)+S.Forward*4.46f-PitchAim;
}

void AMinagiPilot::RecordGrove()
{
    const int N=FrameCount++-52;
    const FString Folder=bFilm?FPaths::ProjectSavedDir()/TEXT("GroveFrames"):FPaths::ProjectDir()/TEXT("Proof")/Variant;
    if(N==-52)IFileManager::Get().MakeDirectory(*Folder,true);
    constexpr float StepTime=1.f/60.f;
    FMinagiSticks Sticks;
    GroveInput(N,Sticks);
    Fly(Sticks,StepTime);
    UpdateMirror(StepTime,N==0);
    if(N>=0&&N<1860&&(bFilm||(N%30==0)))
    {
        const FString PathName=FPaths::ConvertRelativePathToFull(Folder/FString::Printf(TEXT("%04d.png"),N));
        FScreenshotRequest::RequestScreenshot(PathName,false,false);
    }
    if(N>=0&&N%60==0)
        UE_LOG(LogTemp,Display,TEXT("MINAGI TRAIL %04d %s heading %.2f hits %d"),N,*GetActorLocation().ToString(),Heading,Contacts);
    if(N>=1863)FPlatformMisc::RequestExit(false);
}
