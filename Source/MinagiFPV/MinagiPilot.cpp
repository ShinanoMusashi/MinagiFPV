#include "MinagiPilot.h"
#include "MinagiHull.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"

AMinagiMode::AMinagiMode()
{
    DefaultPawnClass=AMinagiPilot::StaticClass();
    HUDClass=AMinagiOSD::StaticClass();
    bStartPlayersAsSpectators=false;
}

AMinagiPilot::AMinagiPilot()
{
    PrimaryActorTick.bCanEverTick=true;
    auto* Body=CreateDefaultSubobject<USceneComponent>(TEXT("Airframe"));
    SetRootComponent(Body);
    Cam=CreateDefaultSubobject<UCameraComponent>(TEXT("Lens"));
    Cam->SetupAttachment(Body);
    Cam->SetFieldOfView(106);
    Cam->bConstrainAspectRatio=false;
    Cam->bOverrideAspectRatioAxisConstraint=true;
    Cam->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    Cam->bUsePawnControlRotation=false;
    Cam->PostProcessBlendWeight=1;
}

void AMinagiPilot::BeginPlay()
{
    Super::BeginPlay();
    bCheck=FParse::Param(FCommandLine::Get(),TEXT("MinagiCheck"));
    bTour=FParse::Param(FCommandLine::Get(),TEXT("MinagiTour"));
    bFilm=FParse::Param(FCommandLine::Get(),TEXT("MinagiFilm"));
    bProfile=FParse::Param(FCommandLine::Get(),TEXT("MinagiProfile"));
    bGroveRun=(bFilm||bTour||bProfile)&&FParse::Param(FCommandLine::Get(),TEXT("MinagiGrove"));
    bPlates=FParse::Param(FCommandLine::Get(),TEXT("MinagiViews"));
    FParse::Value(FCommandLine::Get(),TEXT("Variant="),Variant);
    if(bPlates||(bGroveRun&&!bProfile)){bFiltered=false;bShowOSD=false;}
    bReady=BuildLake();
    if(!bReady)
    {
        UE_LOG(LogTemp,Error,TEXT("MINAGI missing or malformed station data"));
        if(bCheck||bTour||bFilm||bProfile||bPlates)FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    ApplyLink();
    ResetFlight(bCheck||bTour?1:2);
    if(auto* PC=Cast<APlayerController>(GetController()))
    {
        PC->bShowMouseCursor=false;
        PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
        PC->SetViewTarget(this);
    }
}

void AMinagiPilot::ApplyLink()
{
    auto& V=Cam->PostProcessSettings;
    V.bOverride_AutoExposureMethod=true;
    V.AutoExposureMethod=AEM_Manual;
    V.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    V.AutoExposureApplyPhysicalCameraExposure=false;
    V.bOverride_AutoExposureBias=true;
    V.AutoExposureBias=0.f;
    // Recover the deep warm leaf shadows of the original AgX view without crushing the HUD.
    V.bOverride_ColorContrastShadows=true;
    V.ColorContrastShadows=FVector4(1.047f,1.046f,1.075f,1.f);
    V.bOverride_ColorSaturationShadows=true;
    V.ColorSaturationShadows=FVector4(1.f,1.f,.98f,1.024f);
    V.bOverride_VignetteIntensity=true;
    V.VignetteIntensity=bFiltered?.33f:.12f;
    V.bOverride_SceneFringeIntensity=true;
    V.SceneFringeIntensity=bFiltered?.78f:0;
    V.bOverride_MotionBlurAmount=true;
    V.MotionBlurAmount=bFiltered?.23f:.05f;
    V.bOverride_MotionBlurMax=true;
    V.MotionBlurMax=2;
    V.bOverride_BloomIntensity=true;
    V.BloomIntensity=bFiltered?.38f:.18f;
    V.WeightedBlendables.Array.Reset();
    if(bFiltered&&Link)V.WeightedBlendables.Array.Emplace(1.f,Link.Get());
}

void AMinagiPilot::ResetFlight(int Index)
{
    Spot=Index;
    switch(Spot)
    {
        case 2:Home=FVector(0,-648,285);Heading=90;Pitch=-2.8f;break;
        case 3:Home=FVector(-700,3400,380);Heading=-80;Pitch=-4;break;
        case 4:Home=FVector(2776,-304,274);Heading=155;Pitch=-3;break;
        case 5:Home=FVector(-1780,1810,1330);Heading=-49;Pitch=-25;break;
        default:Home=FVector(-2783,-329,286);Heading=22;Pitch=-3;break;
    }
    Velocity=FVector::ZeroVector;
    Bank=Nose=Turn=Tip=Path=TimeAir=Used=Load=0;
    Contacts=0;
    Current=6.6f;
    Nose=Pitch;
    YawAim=Heading;
    PitchAim=Pitch;
    SetActorLocationAndRotation(Home,FRotator(Pitch,Heading,0));
    if(auto* PC=Cast<APlayerController>(GetController()))PC->SetControlRotation(GetActorRotation());
    UpdateMirror(0,true);
}

FMinagiSticks AMinagiPilot::ReadSticks(APlayerController* PC,float Dt)
{
    auto Key=[PC](const FKey& K)->float{return PC->IsInputKeyDown(K)?1.f:0.f;};
    FMinagiSticks S;
    if(PC->WasInputKeyJustPressed(EKeys::Escape)&&!GetWorld()->IsPlayInEditor())
        UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
    if(PC->WasInputKeyJustPressed(EKeys::R))ResetFlight(Spot);
    if(PC->WasInputKeyJustPressed(EKeys::One))ResetFlight(1);
    if(PC->WasInputKeyJustPressed(EKeys::Two))ResetFlight(2);
    if(PC->WasInputKeyJustPressed(EKeys::Three))ResetFlight(3);
    if(PC->WasInputKeyJustPressed(EKeys::Four))ResetFlight(4);
    if(PC->WasInputKeyJustPressed(EKeys::Five))ResetFlight(5);
    if(PC->WasInputKeyJustPressed(EKeys::H))bShowOSD=!bShowOSD;
    if(PC->WasInputKeyJustPressed(EKeys::F)){bFiltered=!bFiltered;ApplyLink();}
    if(PC->WasInputKeyJustPressed(EKeys::Tab))bGuide=!bGuide;
    if(PC->WasInputKeyJustPressed(EKeys::T))bMotors=!bMotors;
    if(PC->WasInputKeyJustPressed(EKeys::M))bCourse=!bCourse;
    if(bGuide)return S;
    S.Forward=Key(EKeys::W)-Key(EKeys::S);
    S.Right=Key(EKeys::D)-Key(EKeys::A);
    S.Climb=Key(EKeys::SpaceBar)-FMath::Max(Key(EKeys::LeftControl),Key(EKeys::RightControl));
    S.Boost=Key(EKeys::LeftShift)||Key(EKeys::RightShift);
    float DX=0,DY=0;
    PC->GetInputMouseDelta(DX,DY);
    S.Yaw=FMath::Clamp(DX*.127f,-34.f,34.f)+Dt*103.f*(Key(EKeys::Right)-Key(EKeys::Left));
    S.Tilt=FMath::Clamp(DY*.105f,-28.f,28.f)+Dt*70.f*(Key(EKeys::Up)-Key(EKeys::Down));
    return S;
}

void AMinagiPilot::Fly(const FMinagiSticks& S,float Dt)
{
    TimeAir+=Dt;
    bBoost=S.Boost;
    YawAim=FMath::UnwindDegrees(YawAim+S.Yaw);
    PitchAim=FMath::Clamp(PitchAim+S.Tilt,-84.f,76.f);
    const float Err=FMath::FindDeltaAngleDegrees(Heading,YawAim);
    Heading=FMath::UnwindDegrees(Heading+Err*(1-FMath::Exp(-Dt*18)));
    Turn=FMath::FInterpTo(Turn,FMath::Clamp(Err*.094f,-1.f,1.f),Dt,8.5f);
    FVector Flat(S.Forward,S.Right,0);
    Flat=Flat.GetClampedToMaxSize(1.);
    const FRotator Axes(bCourse?PitchAim:0,Heading,0);
    const FVector Request=Axes.RotateVector(Flat)*(bBoost?2075.:830.)+FVector(0,0,S.Climb*(bBoost?820.:370.));
    const float Rate=Flat.IsNearlyZero()&&S.Climb==0?4.65f:3.4f;
    const FVector DV=(Request-Velocity)*(1.f-FMath::Exp(-Rate*Dt));
    Velocity+=DV;
    Load=FMath::FInterpTo(Load,FMath::Min(1.,DV.Size()/FMath::Max(.01f,Dt)/4100.),Dt,6);
    Bank=FMath::FInterpTo(Bank, S.Right*(bBoost?25.f:16.f)+Turn*18.f,Dt,6.6f);
    Tip=FMath::FInterpTo(Tip,S.Forward*(bBoost?9.8f:5.f),Dt,5.4f);
    Nose=FMath::FInterpTo(Nose,PitchAim,Dt,14.f);
    Pitch=Nose-Tip;
    FVector Pos=GetActorLocation();
    const FVector Before=Pos;
    float Remaining=Dt;
    for(int i=0;i<3&&Remaining>.0001f&&Velocity.SizeSquared()>1;++i)
    {
        FHitResult Hit;
        const FVector End=Pos+Velocity*Remaining;
        if(!Hull->Sweep(Hit,Pos,End))
        { Pos=End; break; }
        ++Contacts;
        Pos=Hit.Location+Hit.Normal*(Hit.bStartPenetrating?FMath::Min(15.f,Hit.PenetrationDepth+.6f):.6f);
        Velocity=FVector::VectorPlaneProject(Velocity,Hit.Normal)*.84f;
        Remaining*=1-Hit.Time;
    }
    auto Clip=[](double& P,double& V,double A,double B){if(P<A||P>B){P=FMath::Clamp(P,A,B);V=0;}};
    Clip(Pos.X,Velocity.X,-10400,10400);
    Clip(Pos.Y,Velocity.Y,-5100,12200);
    Clip(Pos.Z,Velocity.Z,23,7000);
    Path+=FVector::Dist(Pos,Before)*.01;
    Current=FMath::FInterpTo(Current,float(6.6+Velocity.Size2D()*.0054+FMath::Max(0.,Velocity.Z)*.013+Load*13.),Dt,4.8f);
    Used+=Current*Dt/3.6f;
    const float Tremor=bFiltered?.024f+.042f*Load:0;
    SetActorLocationAndRotation(Pos,FRotator(Pitch+Tremor*FMath::Sin(TimeAir*47),Heading,Bank+Tremor*FMath::Sin(TimeAir*33)));
}

void AMinagiPilot::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!bReady)return;
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC)return;
    if(bProfile){Benchmark();return;}
    if(bPlates){Plates();return;}
    if(bGroveRun){RecordGrove();return;}
    float Dt=FMath::Clamp(DeltaSeconds,.0001f,.075f);
    FMinagiSticks S;
    if(bFilm){Dt=1.f/30;RecordPass(S);}
    else if(bCheck&&Stage>=15){S=ReadSticks(PC,Dt);CheckInput(PC,Dt);}
    else if(bCheck||bTour)FlightTest(S,Dt);
    else S=ReadSticks(PC,Dt);
    if(!bGuide)Fly(S,Dt);
    UpdateMirror(Dt);
}

void AMinagiPilot::FlightTest(FMinagiSticks& S,float Dt)
{
    // Recorded with the same pawn, input integrator, HUD, water and collision as live play.
    TestClock+=Dt;
    if(FrameCount++==0)TestStart=FPlatformTime::Seconds();
    auto Snap=[this](const TCHAR* Key)
    {
        const FString P=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Preview")/(FString(Key)+TEXT(".png")));
        FScreenshotRequest::RequestScreenshot(P,false,false);
        UE_LOG(LogTemp,Display,TEXT("MINAGI FRAME %s yaw %.1f pitch %.1f bank %.1f pos %s speed %.1f hit %d"),Key,Heading,Pitch,Bank,*GetActorLocation().ToString(),Velocity.Size()*.036,Contacts);
    };
    switch(Stage)
    {
        case 0: if(TestClock>2.0f){Snap(TEXT("01-West"));Stage++;}break;
        case 1: if(TestClock>2.22f){ResetFlight(2);Stage++;}break;
        case 2: if(TestClock>3.05f){Snap(TEXT("02-Door"));Stage++;}break;
        case 3: if(TestClock>3.27f){ResetFlight(3);Stage++;}break;
        case 4: if(TestClock>4.13f){Snap(TEXT("03-Lake"));Stage++;}break;
        case 5: if(TestClock>4.36f){ResetFlight(4);Stage++;}break;
        case 6: if(TestClock>5.14f){Snap(TEXT("04-East"));Stage++;}break;
        case 7: if(TestClock>5.36f){ResetFlight(5);Stage++;}break;
        case 8: if(TestClock>6.16f){Snap(TEXT("05-Overlook"));Stage++;}break;
        case 9: if(TestClock>6.4f){ResetFlight(2);Stage++;}break;
        case 10:S.Forward=1;if(TimeAir>1.72f){Snap(TEXT("06-Line"));Stage++;}break;
        case 11:S.Forward=1;S.Climb=0;if(TimeAir>3.05f){Snap(TEXT("07-Gate"));Stage++;}break;
        case 12:S.Forward=1;S.Boost=true;if(TimeAir>4.23f){Snap(TEXT("08-Exit"));Stage++;
            Checks++;
            if(GetActorLocation().Y<2350||Contacts)Failures++;
        }break;
        case 13:S.Forward=1;S.Right=.72f;S.Climb=1;S.Yaw=Dt*100;if(TimeAir>5.77f){Snap(TEXT("09-Bank"));Stage++;}break;
        case 14: if(TimeAir>6.5f){UE_LOG(LogTemp,Display,TEXT("MINAGI TEST completed %.2fs; path %.2fm, hits %d"),TestClock,Path,Contacts);if(!bCheck)FPlatformMisc::RequestExit(false);Stage++;}break;
    }
}

void AMinagiPilot::CheckInput(APlayerController* PC,float Dt)
{
    // Send actual engine input events, leaving time between steps for the controller to consume them.
    const auto Key=[PC](const FKey& K,bool bDown=true)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,bDown?IE_Pressed:IE_Released,bDown?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    const auto Check=[this](bool Ok,const TCHAR* Label)
    {
        ++Checks;
        if(!Ok)++Failures;
        UE_LOG(LogTemp,Display,TEXT("MINAGI KEY %s %s"),Label,Ok?TEXT("OK"):TEXT("FAIL"));
    };
    if(++StepFrames<5)return;
    StepFrames=0;
    switch(Step++)
    {
        case 0: ResetFlight(3);Key(EKeys::W);Key(EKeys::SpaceBar);break;
        case 1: Check(Velocity.Z>0&&Velocity.Y<0,TEXT("forward,ascend"));Key(EKeys::W,false);Key(EKeys::SpaceBar,false);
                ResetFlight(3);Key(EKeys::S);Key(EKeys::LeftControl);break;
        case 2: Check(Velocity.Z<0&&Velocity.Y>0,TEXT("back,descend"));Key(EKeys::S,false);Key(EKeys::LeftControl,false);
                ResetFlight(3);Key(EKeys::D);Key(EKeys::LeftShift);break;
        case 3: Check(bBoost&&Velocity.X>0&&Bank>0,TEXT("right,boost,bank"));Key(EKeys::D,false);Key(EKeys::LeftShift,false);
                ResetFlight(3);Key(EKeys::A);Key(EKeys::Up);Key(EKeys::Right);break;
        case 4: Check(Velocity.X<0&&Bank<0&&Heading>-80&&Pitch>-4,TEXT("left,pitch,yaw"));Key(EKeys::A,false);Key(EKeys::Up,false);Key(EKeys::Right,false);
                Key(EKeys::H);Key(EKeys::F);Key(EKeys::Two);break;
        case 5: Check(!bShowOSD&&!bFiltered&&Spot==2,TEXT("hud,link,spawn"));Key(EKeys::H,false);Key(EKeys::F,false);Key(EKeys::Two,false);
                Key(EKeys::T);Key(EKeys::M);Key(EKeys::R);break;
        case 6: Check(bMotors&&bCourse&&FVector::Dist(Home,GetActorLocation())<1.0,TEXT("motors,dive,reset"));Key(EKeys::T,false);Key(EKeys::M,false);Key(EKeys::R,false);
                Key(EKeys::H);Key(EKeys::F);break;
        case 7: Key(EKeys::H,false);Key(EKeys::F,false);
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Preview/10-Data.png")),false,false);break;
        case 8: Key(EKeys::Tab);break;
        case 9: Check(bGuide,TEXT("guide"));Key(EKeys::Tab,false);
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Preview/11-Help.png")),false,false);break;
        case 10:
        {
            FHitResult Test;
            Check(Hull->Sweep(Test,FVector(0,-330,410),FVector(0,-330,-20)),TEXT("platform collision"));
            Check(Hull->Sweep(Test,FVector(0,2200,140),FVector(0,2200,600)),TEXT("torii collision"));
            bGuide=false;
            ResetFlight(3);SetActorLocation(FVector(-860,3600,24));Velocity=FVector(0,0,-600);
            break;
        }
        case 11:
            Check(GetActorLocation().Z>=22.99&&GetActorLocation().Z<24.,TEXT("lake floor"));
            ResetFlight(2);
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::MouseX,IE_Axis,38.f,false,FPlatformTime::Cycles64()));
            break;
        case 12:
            Check(Heading>90.f,TEXT("mouse yaw"));
            UE_LOG(LogTemp,Display,TEXT("MINAGI QA checks=%d failed=%d frames=%d duration=%.2f"),Checks,Failures,FrameCount,FPlatformTime::Seconds()-TestStart);
            FPlatformMisc::RequestExitWithStatus(false,Failures?2:0);
            break;
        default:break;
    }
}

void AMinagiPilot::RecordPass(FMinagiSticks& I)
{
    // Fixed-step playback of stick inputs for a repeatable, uncut video proof.
    // Motion and collision are the same as when flying with the keyboard.
    const int N=FrameCount++-52;
    if(N<0)return;
    if(N==0)ResetFlight(2);
    PassInput(I,N/30.f);
    if(N<390)
    {
        const FString Out=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("FlightFrames")/FString::Printf(TEXT("%04d.png"),N));
        FScreenshotRequest::RequestScreenshot(Out,false,false);
    }
    if(!(N%30))UE_LOG(LogTemp,Display,TEXT("MINAGI FILM %03d %s yaw %.1f pitch %.1f hits %d"),N,*GetActorLocation().ToString(),Heading,Pitch,Contacts);
    if(N>=392)FPlatformMisc::RequestExit(false);
}

void AMinagiPilot::PassInput(FMinagiSticks& I,float T)
{
    auto Ease=[T](float A,float B)
    {
        const float K=FMath::Clamp((T-A)/(B-A),0.f,1.f);
        return K*K*(3-2*K);
    };
    const float TurnIn=Ease(5.18f,8.85f);
    I.Forward=(.94f-.27f*Ease(4.9f,6.1f)+.25f*Ease(8.7f,9.7f))*Ease(.38f,1.12f)*(1-Ease(11.70f,12.77f));
    I.Climb=.61f*Ease(5.0f,6.25f)*(1-Ease(7.4f,8.55f))-.22f*Ease(9.4f,10.6f)*(1-Ease(11.4f,12.5f));
    I.Right=.18f*Ease(5.0f,6.0f)*(1-Ease(7.5f,8.88f));
    I.Yaw=FMath::FindDeltaAngleDegrees(Heading,90.f+199.f*TurnIn-8.f*Ease(10.3f,12.9f))-FMath::FindDeltaAngleDegrees(Heading,YawAim);
    I.Tilt=(-2.8f+6.9f*Ease(.51f,2.6f)-8.f*Ease(4.5f,6.6f)-4.f*TurnIn-5.7f*Ease(10.3f,12.86f))-PitchAim;
}
