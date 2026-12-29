#include "MinagiPilot.h"
#include "MinagiHull.h"
#include "MinagiAudio.h"
#include "MinagiWash.h"
#include "Engine/Texture2D.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "HAL/FileManager.h"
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
    RotorSound=CreateDefaultSubobject<UMinagiAudio>(TEXT("RotorSound"));
    RotorSound->SetupAttachment(Body);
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
    bClimateFilm=FParse::Param(FCommandLine::Get(),TEXT("WeatherFilm"));
    bClimateBench=FParse::Param(FCommandLine::Get(),TEXT("WeatherBench"));
    bClimateTest=bClimateBench||bClimateFilm||FParse::Param(FCommandLine::Get(),TEXT("WeatherViews"))||FParse::Param(FCommandLine::Get(),TEXT("WeatherCheck"));
    bRadioFilm=FParse::Param(FCommandLine::Get(),TEXT("RadioFilm"));
    bRadioTiming=FParse::Param(FCommandLine::Get(),TEXT("RadioTiming"));
    bRadioLive=FParse::Param(FCommandLine::Get(),TEXT("RadioHardware"));
    bFlightCapture=FParse::Param(FCommandLine::Get(),TEXT("FlightCapture"));
    bFleetCapture=FParse::Param(FCommandLine::Get(),TEXT("FleetCapture"));
    bFleetCheck=bFleetCapture||FParse::Param(FCommandLine::Get(),TEXT("FleetCheck"));
    bFlightCheck=bFleetCheck||bFlightCapture||FParse::Param(FCommandLine::Get(),TEXT("FlightCheck"));
    bRadioCheck=bFlightCheck||bRadioFilm||bRadioTiming||bRadioLive||FParse::Param(FCommandLine::Get(),TEXT("RadioCheck"));
    bSportTest=FParse::Param(FCommandLine::Get(),TEXT("MinagiTrials"));
    bSportFilm=FParse::Param(FCommandLine::Get(),TEXT("MinagiStuntFilm"));
    bSportSample=FParse::Param(FCommandLine::Get(),TEXT("MinagiStuntPreview"));
    bSportPerf=FParse::Param(FCommandLine::Get(),TEXT("MinagiStuntPerf"));
    bSportTest|=bSportFilm||bSportSample||bSportPerf;
    bCheck=FParse::Param(FCommandLine::Get(),TEXT("MinagiCheck"));
    bTour=FParse::Param(FCommandLine::Get(),TEXT("MinagiTour"));
    bFilm=FParse::Param(FCommandLine::Get(),TEXT("MinagiFilm"));
    bProfile=FParse::Param(FCommandLine::Get(),TEXT("MinagiProfile"));
    bFloorRun=(bFilm||bTour||bProfile)&&FParse::Param(FCommandLine::Get(),TEXT("MinagiPaving"));
    bGroveRun=bFloorRun||((bFilm||bTour||bProfile)&&FParse::Param(FCommandLine::Get(),TEXT("MinagiGrove")));
    bPlates=FParse::Param(FCommandLine::Get(),TEXT("MinagiViews"));
    FParse::Value(FCommandLine::Get(),TEXT("Variant="),Variant);
    const bool bRadioMovie=bFloorRun&&FParse::Param(FCommandLine::Get(),TEXT("PavingLink"));
    if(bPlates||(bGroveRun&&!bProfile&&!bRadioMovie)){bFiltered=false;bShowOSD=false;}
    bReady=BuildLake();
    if(!bReady)
    {
        UE_LOG(LogTemp,Error,TEXT("MINAGI missing or malformed station data"));
        if(bCheck||bTour||bFilm||bProfile||bPlates||bSportTest||bRadioCheck||bClimateTest)FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    bAirRun=(bTour||bFilm||bProfile)&&FParse::Param(FCommandLine::Get(),TEXT("MinagiDownwash"));
    bAirTone=bAirRun && FParse::Param(FCommandLine::Get(),TEXT("MinagiThrottle"));
    bAirBench=!bAirTone && bAirRun && FParse::Param(FCommandLine::Get(),TEXT("MinagiHold"));
    if(bAirBench||FParse::Param(FCommandLine::Get(),TEXT("MinagiClean"))){bShowOSD=bFiltered=false;}
    if(!bCheck&&!bTour&&!bFilm&&!bProfile&&!bPlates&&!bSportTest&&!bRadioCheck&&!bClimateTest)ReadPreferences();
    FParse::Value(FCommandLine::Get(),TEXT("SkySet="),Atmos.Weather);
    FParse::Value(FCommandLine::Get(),TEXT("DayPart="),Atmos.Hour);
    Atmos.Weather=FMath::Clamp(Atmos.Weather,0,2);Atmos.Hour=FMath::Clamp(Atmos.Hour,0,2);
    if(FParse::Param(FCommandLine::Get(),TEXT("MinagiStill")))bWash=false;
    if(FParse::Param(FCommandLine::Get(),TEXT("Sports")))SetSport(true);
    if(FParse::Param(FCommandLine::Get(),TEXT("Normal")))SetSport(false);
    const bool Training=FParse::Param(FCommandLine::Get(),TEXT("SportPractice"));
    if(FParse::Param(FCommandLine::Get(),TEXT("Wing")))bWing=true;
    int FleetIndex=0;
    if(FParse::Value(FCommandLine::Get(),TEXT("WingType="),FleetIndex)&&
       FleetIndex>=0&&FleetIndex<MinagiRX::FleetSize){WingType=FleetIndex;bWing=true;}
    if(Training||FParse::Param(FCommandLine::Get(),TEXT("Quad")))bWing=false;
    if(FParse::Param(FCommandLine::Get(),TEXT("Chase")))bChase=true;
    if(Training)
    {
        SetSport(true);
        bHints=bShowOSD=true;bMotors=false;
    }
    Cam->SetFieldOfView(ViewFov);
    auto Fader=[](const TCHAR* Option,float& Value){
        FParse::Value(FCommandLine::Get(),Option,Value);
        Value=FMath::IsFinite(Value)?FMath::Clamp(Value,0.f,1.f):0.f;
    };
    Fader(TEXT("RotorGain="),Level);
    Fader(TEXT("NatureGain="),Ambience);
    Fader(TEXT("MusicGain="),Music);
    Fader(TEXT("MasterGain="),Master);
    bListeningRun=bAirRun&&!bProfile&&!bAirBench&&!bAirTone&&FParse::Param(FCommandLine::Get(),TEXT("MinagiFieldTour"));
    if(bAirRun&&!bProfile&&!bListeningRun&&!FParse::Param(FCommandLine::Get(),TEXT("MinagiListen")))
    {
        // Match the original 02.2 motor-only takes when rerunning their tools.
        Level=.70f;
        Fader(TEXT("RotorGain="),Level);
    }
    const bool bMotorTest=bProfile&&FParse::Param(FCommandLine::Get(),TEXT("MinagiMotorOnly"));
    bFieldPrint=!bMotorTest&&(bListeningRun||!bAirRun||bProfile||FParse::Param(FCommandLine::Get(),TEXT("MinagiListen")));
    bAudible=RotorSound->Arm(FParse::Param(FCommandLine::Get(),TEXT("MinagiMeter")),bFlightCheck||(bAirRun&&!bProfile)||bSportFilm||bSportSample||bClimateFilm||bClimateTest||(bRadioFilm&&!FParse::Param(FCommandLine::Get(),TEXT("RadioFramesOnly"))));
    bFieldAvailable=RotorSound->HasField();
    // Practice and its automated startup check use the same grounded launch.
    // Keep the old, airborne starting views for the legacy capture scripts.
    const bool ScriptView=bFilm||bProfile||bPlates||bSportTest||bRadioCheck;
    ResetFlight(Training?14:((bCheck||bTour)?1:(ScriptView?2:14)));
    UE_LOG(LogTemp,Display,TEXT("MINAGI READY %s spot=%d osd=%d hints=%d impacts=%d"),
        bSports?TEXT("SPORTS"):TEXT("NORMAL"),Spot,int(bShowOSD),int(bHints),int(bBreakOnHit));
    if(auto* PC=Cast<APlayerController>(GetController()))
    {
        PC->bShowMouseCursor=false;
        PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
        PC->SetViewTarget(this);
        RadioBegin(PC);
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
    V.AutoExposureBias=Atmos.Night()?(Atmos.Rain()?.611f:.426f):Atmos.Dusk()?.041f:.0f;
    // Recover the deep warm leaf shadows of the original AgX view without crushing the HUD.
    V.bOverride_ColorContrastShadows=true;
    V.ColorContrastShadows=Atmos.Night()?FVector4(1.006f,1.007f,1.018f,1.f):FVector4(1.047f,1.046f,1.075f,1.f);
    V.bOverride_ColorGammaShadows=true;
    V.ColorGammaShadows=Atmos.Night()?FVector4(1.f,1.013f,1.021f,1.049f):FVector4(1.f,1.f,1.f,Atmos.Dusk()?1.024f:1.f);
    V.bOverride_ColorSaturationShadows=true;
    V.ColorSaturationShadows=Atmos.Night()?FVector4(1.f,.94f,1.f,.927f):FVector4(1.f,1.f,.98f,1.024f);
    V.bOverride_VignetteIntensity=true;
    V.VignetteIntensity=bFiltered?.33f:.12f;
    V.bOverride_SceneFringeIntensity=true;
    V.SceneFringeIntensity=bFiltered?.43f:0;
    V.bOverride_MotionBlurAmount=true;
    V.MotionBlurAmount=bFiltered?.23f:.05f;
    V.bOverride_MotionBlurMax=true;
    V.MotionBlurMax=2;
    V.bOverride_BloomIntensity=true;
    V.BloomIntensity=Atmos.Night()?.54f:Atmos.Dusk()?.43f:(bFiltered?.38f:.266f);
    V.bOverride_LensFlareIntensity=true;
    V.LensFlareIntensity=.0f; // use the occluded solar glare, never a duplicate ghost from lights
    V.WeightedBlendables.Array.Reset();
    if(CameraGlass)V.WeightedBlendables.Array.Emplace(1.f,CameraGlass.Get());
    if(Submerge&&(Fall.Wet()||LensWarmup))
    {
        // Compile/bind this view's post pass before a first splash. A dry
        // lens returns the original image and incurs no pass once warmed.
        if(!Fall.Wet())Submerge->SetVectorParameterValue(TEXT("Dive"),FLinearColor(-1.f,0,0));
        V.WeightedBlendables.Array.Emplace(1.f,Submerge.Get());
    }
}

void AMinagiPilot::ResetFlight(int Index)
{
    Spot=Index;bOnRoad=(Spot==14);
    const bool RecoverLens=Fall.Wet();
    Fall=FMinagiFall{};
    if(RecoverLens){LakeVisibility(false,false);ApplyLink();}
    Acro=FMinagiAcro{};
    bBoost=false;
    HitTime=HitSize=ModeNotice=LabelTime=HintTime=0;Hint=EMinagiHint::None;
    if(Wash)Wash->Reset(StemField,WakeField);
    switch(Spot)
    {
        case 14:
        {
            const FVector3f Probe(-702,-269,217);
            const float Dist=Hull->DistanceDown(Probe,97.f);
            Home=FVector(Probe.X,Probe.Y,Probe.Z-Dist+FMinagiHull::Radius+.046f);
            Heading=37.f;Pitch=5.5f;
            UE_LOG(LogTemp,Display,TEXT("MINAGI WEATHER road Z=%.3fcm clearance %.3fcm"),Home.Z,Home.Z-(Probe.Z-Dist));
            break;
        }
        case 2:Home=FVector(0,-648,285);Heading=90;Pitch=-2.8f;break;
        case 3:Home=FVector(-700,3400,380);Heading=-80;Pitch=-4;break;
        case 4:Home=FVector(2776,-304,274);Heading=155;Pitch=-3;break;
        case 6:Home=FVector(-1844,132,151);Heading=191;Pitch=-64;break;
        case 7:Home=FVector(60,1860,63);Heading=96;Pitch=-69;break;
        case 8:Home=FVector(847,-280,330);Heading=-123;Pitch=3;break;
        case 9:Home=FVector(-842,-1480,660);Heading=-89;Pitch=4;break;
        case 5:Home=FVector(-1780,1810,1330);Heading=-49;Pitch=-25;break;
        case 10:Home=FVector(-620,4940,1060);Heading=-80;Pitch=-10.5f;break;
        case 11:Home=FVector(0,492,93);Heading=90;Pitch=0;break;
        case 12:Home=FVector(749,740,415);Heading=-90;Pitch=-1.2f;break;
        case 13:Home=FVector(1530,690,421);Heading=-90;Pitch=0;break;
        default:Home=FVector(-2783,-329,286);Heading=22;Pitch=-3;break;
    }
    FieldNotice=0;
    Wing=MinagiRX::FWing{};Wing.Kind=WingType;
    if(bWing)WingStart();
    Velocity=FVector::ZeroVector;
    Bank=Nose=Turn=Tip=Path=TimeAir=Used=Load=0;
    Contacts=0;
    Current=bOnRoad?0.f:6.6f;
    Nose=Pitch;
    YawAim=Heading;
    PitchAim=Pitch;
    Acro.Aim=FRotator(Pitch,Heading,0).Quaternion();
    SetActorLocationAndRotation(Home,FRotator(Pitch,Heading,0));
    if(auto* PC=Cast<APlayerController>(GetController()))
    {
        PC->SetControlRotation(GetActorRotation());
        if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
    if(bOnRoad)CaptureGuard=.175f;
    if(bWing||WingRig)WingCamera(0,true);
    if(Rx.Active())RadioReset();else UpdateMirror(0,true);
}

FMinagiSticks AMinagiPilot::ReadSticks(APlayerController* PC,float Dt)
{
    auto Key=[PC](const FKey& K)->float{return PC->IsInputKeyDown(K)?1.f:0.f;};
    FMinagiSticks S;
    if(PC->WasInputKeyJustPressed(EKeys::I))
    {
        if(!bGuide)ShowMenu(PC,true);
        Rx.RadioPage=0;RadioSelectPage(4);
        return S;
    }
    if(PC->WasInputKeyJustPressed(EKeys::U)&&Rx.Active())
    {
        const bool LeavingTrainer=Rx.VirtualInput();
        RadioEnable(false);
        if(LeavingTrainer)RadioDevice(Rx.List.Count?Rx.List.Device[0]:MinagiRX::FPacket{});
        return S;
    }
    if(PC->WasInputKeyJustPressed(EKeys::Escape)&&bGuide&&Rx.LearnSwitch>=0)
    {
        Rx.LearnSwitch=-1;Rx.Notify(TEXT("已取消拨杆识别"));return S;
    }
    if(PC->WasInputKeyJustPressed(EKeys::Escape)&&bGuide&&Rx.Wizard())
    {
        Rx.Teach={};Rx.Notify(TEXT("取消校准，已保留原映射"));return S;
    }
    if(PC->WasInputKeyJustPressed(EKeys::Escape)||PC->WasInputKeyJustPressed(EKeys::Tab))
    {
        ShowMenu(PC,!bGuide);
        return S;
    }
    if(bGuide){ReadMenu(PC,Dt);return S;}
    if(PC->WasInputKeyJustPressed(EKeys::Y)){Atmos.Weather=(Atmos.Weather+1)%3;ApplyWeather(true);}
    if(PC->WasInputKeyJustPressed(EKeys::O)){Atmos.Hour=(Atmos.Hour+1)%3;ApplyWeather(true);}
    if(PC->WasInputKeyJustPressed(EKeys::Backslash)){ShowMenu(PC,true);RadioSelectPage(6);return S;}
    if(PC->WasInputKeyJustPressed(EKeys::F2)){SelectWing(!bWing);return S;}
    if(PC->WasInputKeyJustPressed(EKeys::Home))ResetFlight(14);
    if(PC->WasInputKeyJustPressed(EKeys::P))SetSport(!bSports);
    if(PC->WasInputKeyJustPressed(EKeys::L))
    {
        ResetFlight(10);
        // Only the assisted keyboard quad runs the stunt hint timer.
        if(!bWing&&!Rx.Active()&&bHints){Hint=EMinagiHint::Practice;HintTime=1.15f;}
    }
    if(PC->WasInputKeyJustPressed(EKeys::R))ResetFlight(Spot);
    if(PC->WasInputKeyJustPressed(EKeys::One))ResetFlight(1);
    if(PC->WasInputKeyJustPressed(EKeys::Two))ResetFlight(2);
    if(PC->WasInputKeyJustPressed(EKeys::Three))ResetFlight(3);
    if(PC->WasInputKeyJustPressed(EKeys::Four))ResetFlight(4);
    if(PC->WasInputKeyJustPressed(EKeys::Five))ResetFlight(5);
    if(PC->WasInputKeyJustPressed(EKeys::Six))ResetFlight(6);
    if(PC->WasInputKeyJustPressed(EKeys::Seven))ResetFlight(7);
    if(PC->WasInputKeyJustPressed(EKeys::Eight))ResetFlight(8);
    if(PC->WasInputKeyJustPressed(EKeys::Nine))ResetFlight(9);
    if(PC->WasInputKeyJustPressed(EKeys::H))bShowOSD=!bShowOSD;
    if(PC->WasInputKeyJustPressed(EKeys::F)){bFiltered=!bFiltered;ApplyLink();}
    if(PC->WasInputKeyJustPressed(EKeys::T))bMotors=!bMotors;
    if(PC->WasInputKeyJustPressed(EKeys::M))bCourse=!bCourse;
    if(PC->WasInputKeyJustPressed(EKeys::V)){bMuted=!bMuted;LabelTime=1.7f;}
    if(PC->WasInputKeyJustPressed(EKeys::J)){bWash=!bWash;LabelTime=1.7f;}
    const int Fader=int(PC->WasInputKeyJustPressed(EKeys::Equals)||PC->WasInputKeyJustPressed(EKeys::Add))
                  -int(PC->WasInputKeyJustPressed(EKeys::Hyphen)||PC->WasInputKeyJustPressed(EKeys::Subtract));
    if(Fader){Level=FMath::Clamp(Level+.10f*Fader,0.f,1.f);bMuted=false;LabelTime=1.7f;}
    auto MixerKeys=[&](FKey Toggle,FKey Down,FKey Up,float& Gain,bool& Off)
    {
        if(PC->WasInputKeyJustPressed(Toggle)){Off=!Off;LabelTime=2.2f;}
        int Nudge=int(PC->WasInputKeyJustPressed(Up))-int(PC->WasInputKeyJustPressed(Down));
        if(Nudge)
        {
            Gain=FMath::Clamp(Gain+.05f*Nudge,0.f,1.f);
            Off=false; LabelTime=2.2f;
        }
    };
    MixerKeys(EKeys::N,EKeys::LeftBracket,EKeys::RightBracket,Ambience,bNoNature);
    MixerKeys(EKeys::B,EKeys::Comma,EKeys::Period,Music,bNoMusic);
    if(PC->WasInputKeyJustPressed(EKeys::Zero)){bHush=!bHush;LabelTime=2.2f;}
    if(bWing&&!Fall.Active()&&PC->WasInputKeyJustPressed(EKeys::C))
    {
        bChase=!bChase;WingCamera(0,true);UpdateMirror(0,true);
    }
    if(HasDevices()&&DeviceStage()<0&&!Fall.Active()&&PC->WasInputKeyJustPressed(EKeys::G))
    {
        Wing.LandingStep=(Wing.LandingStep+1)%3;
        if(bOnRoad)Wing.Devices=Wing.LandingStep*.5;
    }
    if(Fall.Active()||Rx.Active())return S;
    if(bWing)
    {
        float DX=0,DY=0;
        PC->GetInputMouseDelta(DX,DY);
        if(bSkipMouse||CaptureGuard>0){DX=DY=0;bSkipMouse=false;}
        CaptureGuard=FMath::Max(0.f,CaptureGuard-Dt);
        const float K=.00085f*StickScale/FMath::Max(.003f,Dt);
        S.Roll=FMath::Clamp(Key(EKeys::D)-Key(EKeys::A)+DX*K,-1.f,1.f);
        S.Tilt=FMath::Clamp((Key(EKeys::W)-Key(EKeys::S))*(bInvertElevator?-1.f:1.f)
                  +Key(EKeys::Down)-Key(EKeys::Up)-DY*K,-1.f,1.f);
        S.Yaw=Key(EKeys::E)-Key(EKeys::Q);
        S.Climb=FMath::Max(Key(EKeys::LeftShift),Key(EKeys::RightShift))-FMath::Max(Key(EKeys::LeftControl),Key(EKeys::RightControl));
        S.Forward=Key(EKeys::SpaceBar);
        return S;
    }
    if(bSports)
    {
        S.Roll=Key(EKeys::E)-Key(EKeys::Q);
        if(PC->WasInputKeyJustPressed(EKeys::Z))S.Move=EMinagiMove::Roll;
        if(PC->WasInputKeyJustPressed(EKeys::X))S.Move=EMinagiMove::Invert;
        if(PC->WasInputKeyJustPressed(EKeys::G))S.Move=EMinagiMove::Flip;
        if(PC->WasInputKeyJustPressed(EKeys::C))S.Move=EMinagiMove::Level;
    }
    S.Forward=Key(EKeys::W)-Key(EKeys::S);
    S.Right=Key(EKeys::D)-Key(EKeys::A);
    S.Climb=Key(EKeys::SpaceBar)-FMath::Max(Key(EKeys::LeftControl),Key(EKeys::RightControl));
    S.Boost=Key(EKeys::LeftShift)||Key(EKeys::RightShift);
    float DX=0,DY=0;
    PC->GetInputMouseDelta(DX,DY);
    // macOS can report the initial capture warp as one full-stick mouse delta.
    // Ignore only that initial capture interval. Keyboard stick axes stay live.
    if(bSkipMouse||CaptureGuard>0){DX=DY=0;bSkipMouse=false;}
    CaptureGuard=FMath::Max(0.f,CaptureGuard-Dt);
    const float Gain=bSports?1.42f:1.f;
    S.Yaw=FMath::Clamp(DX*.127f*StickScale*Gain,-34.f,34.f)+Dt*(bSports?165.f:103.f)*(Key(EKeys::Right)-Key(EKeys::Left));
    S.Tilt=FMath::Clamp(DY*.105f*StickScale*Gain,-28.f,28.f)+Dt*(bSports?212.f:70.f)*(Key(EKeys::Up)-Key(EKeys::Down));
    return S;
}

float AMinagiPilot::LiftAt()const
{
    return FMath::Min(.94f,Rx.Hover(Volts(),bSports)+(Rx.Map.Assisted(bSports)?.061f:.036f));
}

void AMinagiPilot::Fly(const FMinagiSticks& S,float Dt)
{
    HitTime=FMath::Max(0.f,HitTime-Dt);
    ModeNotice=FMath::Max(0.f,ModeNotice-Dt);
    if(Rx.Active()&&!Fall.Active()&&(!Rx.Flying()||!Rx.Good)){DriveRotors();return;}
    if(bWing)
    {
        FieldNotice=FMath::Max(0.f,FieldNotice-Dt);
        if(Fall.Active()){TimeAir+=Dt;Drift(Dt);}
        else FlyWing(S,Dt);
        return;
    }
    if(PadPowered()){FlyRadio(Dt);return;}
    if(bOnRoad)
    {
        const bool Raise=Rx.Active()?Rx.Live[0]>LiftAt():S.Climb>.1f;
        if(!Raise)
        {
            // Free look on the pad. No movement, airborne timer, rotor wash or thrust until liftoff.
            if(!Rx.Active()&&(S.Tilt!=0||S.Yaw!=0))
            {
                Heading=YawAim=FMath::UnwindDegrees(Heading+S.Yaw);
                Pitch=Nose=PitchAim=FMath::Clamp(Pitch+S.Tilt,-66.f,74.f);
                Acro.Aim=FRotator(Pitch,Heading,0).Quaternion();SetActorRotation(Acro.Aim);
            }
            Velocity=FVector::ZeroVector;Current=0;DriveRotors();return;
        }
        bOnRoad=false;
        if(Rx.Active())Rx.Plant.Input=Rx.Live;
    }
    TimeAir+=Dt;
    if(Fall.Active()){Drift(Dt);return;}
    if(Rx.Active()){FlyRadio(Dt);return;}
    if(bSports)FlySport(S,Dt);else FlyNormal(S,Dt);
    if(bHints&&!Fall.Active())UpdateHint(S,Dt);
}

void AMinagiPilot::FlyNormal(const FMinagiSticks& S,float Dt)
{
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
    FQuat Orientation=FRotator(Pitch,Heading,Bank).Quaternion();
    if(Acro.Release>0)
    {
        Acro.Release=FMath::Max(0.f,Acro.Release-Dt);
        const float U=1.f-Acro.Release/.46f;
        Orientation=FQuat::Slerp(Acro.TransitionFrom,Orientation,U*U*(3.f-2.f*U));
    }
    if(Travel(Pos,Dt,Orientation)){SyncBody(Pos,Orientation,Dt);return;}
    // Cutting collective to descend is different from pulling out of the
    // same dive. Use signed vertical acceleration, not just |delta v|.
    const float Cut=FMath::Clamp(float(-DV.Z)/FMath::Max(.01f,Dt)/740.f,0.f,1.f);
    const float Sink=FMath::Clamp(float(-Velocity.Z)/465.f,0.f,1.f);
    const float Demand=6.6f+float(Velocity.Size2D())*.0054f+float(FMath::Max(0.,Velocity.Z))*.013f
        +Load*13.f*(1.f-.84f*Cut)-Sink*2.91f-Cut*2.36f+FMath::Abs(Turn)*1.25f;
    Current=FMath::FInterpTo(Current,FMath::Max(2.8f,Demand),Dt,6.8f);
    Used+=Current*Dt/3.6f;
    SyncBody(Pos,Orientation,Dt);
}

float AMinagiPilot::MotorAmps(int J) const
{
    if((bOnRoad&&!PadPowered())||Fall.Active())return 0;
    if(bWing)return J==0?Current:0;
    if(Rx.Active())return Rx.Flying()?float(Rx.Plant.Amps[J]):0.f;
    const float Roll=bSports?FMath::Clamp(Acro.RollRate*.00047f+Acro.Lean*.004f,-.36f,.36f):FMath::Clamp(Bank*.010f,-.36f,.36f);
    const float Lean=bSports?FMath::Clamp(Tip*.01f+Acro.PitchRate*.00048f,-.31f,.31f):Tip*.015f;
    const float Spin=.078f*Turn;
    return Current*.25f*(1.f+(J%2?-Roll:Roll)+(J<2?-Lean:Lean)+((J==0||J==3)?Spin:-Spin));
}

void AMinagiPilot::DriveRotors()
{
    if(!bAudible)return;
    FMinagiDrive S;
    for(int J=0;J<4;J++)S.RPM[J]=RotorSpeed(J);
    S.AirSpeed=float(Velocity.Size())*.01f;
    if(bWing&&!Fall.Active())S.AirSpeed=float(Wing.Speed);
    else if(Rx.Flying()&&!Fall.Active())
    {
        const auto& Env=Rx.Plant.AirWind;
        S.AirSpeed=float((Velocity*.01-FVector(Env.X,Env.Y,Env.Z)).Size());
    }
    S.Sink=FMath::Max(0.f,float(-Velocity.Z)*.01f);
    S.Surge=Load;
    S.Gain=bMuted||bGuide||bHush||(bOnRoad&&!PadPowered())?0.f:Level*Master;
    const FVector P=GetActorLocation()*.01;
    FMinagiListener Ear;
    Ear.X=P.X;Ear.Y=P.Y;Ear.Z=P.Z;Ear.Yaw=Heading;
    if(bWing||bSports||Rx.Active()||Fall.Active()||Acro.Release>0)
    {
        const FVector Right=GetActorRightVector();
        Ear.RX=Right.X;Ear.RY=Right.Y;Ear.RZ=Right.Z;
    }
    Ear.Nature=bNoNature?0.f:Ambience*Master;
    Ear.Wildlife=(Atmos.Night()||Atmos.Snow())?0.f:(Atmos.Dusk()?.48f:1.f)*(Atmos.Rain()?.164f:1.f);
    Ear.Forest=Atmos.Snow()?.447f:Atmos.Rain()?.846f:1.f;
    Ear.Rain=Atmos.Rain()?Atmos.RainGain*FMath::Sqrt(Atmos.Amount)*.834f:0.f;
    Ear.Exposure=Atmos.Shelter(GetActorLocation())*(.69f+.31f/(1.f+FMath::Square(Ear.Z/19.f)));
    Ear.Music=bNoMusic?0.f:Music*Master;
    Ear.Pause=bGuide||bHush||!bFieldPrint;
    S.Impact=Strike;
    S.LensDepth=Fall.Wet()?-float(Cam->GetComponentLocation().Z)*.01f:0.f;
    S.WetAge=Fall.Wet()?Fall.Stationary:-1.f;
    S.MenuPause=bGuide;S.SingleProp=bWing;
    S.Spin=Fall.Wet()?0.f:bOnRoad?FMath::Clamp(S.RPM[0]/8000.f,0.f,1.f):Fall.Active()?FMath::Clamp(1.f-Fall.Seconds*3.65f,0.f,1.f):Rx.Active()&&!Rx.Flying()?0.f:1.f;
    RotorSound->SetFlight(S,Ear);
}

void AMinagiPilot::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!bReady)return;
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC)return;
    if(!WorldSky->Fill.IsValid())PrimeSkylights();
    if(LensWarmup&&--LensWarmup==0&&!Fall.Wet())ApplyLink();
    if(bClimateTest){WeatherTrial(PC,DeltaSeconds);return;}
    if(bFleetCheck){FleetTrial(PC);return;}
    if(bFlightCheck){FlightTrial(PC);return;}
    if(bRadioCheck){RadioTrial(PC);return;}
    if(bSportTest){SportTest(PC);return;}
    if(bProfile){Benchmark();return;}
    if(bPlates){Plates();return;}
    if(bAirRun){RecordAir();return;}
    if(bGroveRun){RecordGrove();return;}
    float Dt=FMath::Clamp(DeltaSeconds,.0001f,.075f);
    LabelTime=FMath::Max(0.f,LabelTime-Dt);
    if(RadioReader||Rx.NoRemote)RadioPoll(PC,Dt);
    FMinagiSticks S;
    if(bFilm){Dt=1.f/30;RecordPass(S);}
    else if(bCheck&&Stage>=15){S=ReadSticks(PC,Dt);CheckInput(PC,Dt);}
    else if(bCheck||bTour)FlightTest(S,Dt);
    else S=ReadSticks(PC,Dt);
    if(!bGuide)Fly(S,Dt); else DriveRotors();
    UpdateWeather(Dt);
    UpdateMirror(Dt);
}

FString AMinagiPilot::SurveyFolder() const
{
    // Air checks must not replace the original gallery screenshots.
    if(bCheck&&FParse::Param(FCommandLine::Get(),TEXT("MinagiAirCheck")))
    {
        const FString Folder=FPaths::ProjectDir()/(FParse::Param(FCommandLine::Get(),TEXT("MinagiSoundCheck"))?TEXT("Proof/SoundInputs"):TEXT("Proof/AirInputs"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        return Folder;
    }
    return FPaths::ProjectDir()/TEXT("Preview");
}

void AMinagiPilot::FlightTest(FMinagiSticks& S,float Dt)
{
    // Recorded with the same pawn, input integrator, HUD, water and collision as live play.
    TestClock+=Dt;
    if(FrameCount++==0)TestStart=FPlatformTime::Seconds();
    auto Snap=[this](const TCHAR* Key)
    {
        const FString P=FPaths::ConvertRelativePathToFull(SurveyFolder()/(FString(Key)+TEXT(".png")));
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
    const auto Done=[this]()
    {
        UE_LOG(LogTemp,Display,TEXT("MINAGI QA checks=%d failed=%d frames=%d duration=%.2f"),Checks,Failures,FrameCount,FPlatformTime::Seconds()-TestStart);
        FPlatformMisc::RequestExitWithStatus(false,Failures?2:0);
    };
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
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(SurveyFolder()/TEXT("10-Data.png")),false,false);break;
        case 8: Key(EKeys::Tab);break;
        case 9: Check(bGuide,TEXT("guide"));Key(EKeys::Tab,false);
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(SurveyFolder()/TEXT("11-Help.png")),false,false);break;
        case 10:
        {
            FHitResult Test;
            Check(Hull->Sweep(Test,FVector(0,-330,410),FVector(0,-330,-20)),TEXT("platform collision"));
            Check(Hull->Sweep(Test,FVector(0,2200,140),FVector(0,2200,600)),TEXT("torii collision"));
            ShowMenu(PC,false);
            ResetFlight(3);SetActorLocation(FVector(-860,3600,24));Velocity=FVector(0,0,-600);
            break;
        }
        case 11:
            Check(Fall.Wet()&&GetActorLocation().Z<=FMinagiHull::Radius&&Current==0,TEXT("water contact cuts the motors"));
            ResetFlight(2);
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::MouseX,IE_Axis,38.f,false,FPlatformTime::Cycles64()));
            break;
        case 12:
            Check(Heading>90.f,TEXT("mouse yaw"));
            if(!FParse::Param(FCommandLine::Get(),TEXT("MinagiAirCheck"))){Done();break;}
            Key(EKeys::Six);Key(EKeys::V);break;
        case 13:
            Check(Spot==6&&bMuted&&Wash->Active.Num()>0&&Wash->PeakGrass>.01f,TEXT("mute,grass launch,active bend"));
            Key(EKeys::Six,false);Key(EKeys::V,false);Key(EKeys::Hyphen);Key(EKeys::J);break;
        case 14:
            Check(!bMuted&&!bWash&&Level<.99f,TEXT("volume down,unmute,stop jet"));
            Key(EKeys::Hyphen,false);Key(EKeys::J,false);Key(EKeys::Equals);break;
        case 15:
            Check(Level>=.099f,TEXT("volume up"));
            Key(EKeys::Equals,false);Key(EKeys::J);Key(EKeys::Seven);break;
        case 16:
            Check(Spot==7&&bWash&&Wash->Active.IsEmpty()&&Wash->PeakLake>.001f,TEXT("water launch,ripples,old field cleared"));
            Key(EKeys::J,false);Key(EKeys::Seven,false);Key(EKeys::LeftControl);break;
        case 17:Check(Velocity.Z<0&&Current<6.6f,TEXT("reduced collective on sink"));Key(EKeys::LeftControl,false);break;
        case 18:Key(EKeys::SpaceBar);Key(EKeys::LeftShift);break;
        case 19:
            Check(Current>7.f&&Velocity.Z>0,TEXT("powered recovery"));
            Key(EKeys::D);break;
        case 20:
            Check(FMath::IsNearlyEqual(Current,MotorAmps(0)+MotorAmps(1)+MotorAmps(2)+MotorAmps(3),.001f)&&MotorAmps(0)>MotorAmps(1),TEXT("motor balance"));
            Key(EKeys::D,false);Key(EKeys::LeftShift,false);Key(EKeys::SpaceBar,false);Key(EKeys::Five);break;
        case 21:
            Check(Spot==5&&Wash->Life==0&&Wash->Active.IsEmpty(),TEXT("no high-altitude wake"));
            Key(EKeys::Five,false);
            if(!FParse::Param(FCommandLine::Get(),TEXT("MinagiSoundCheck"))){Done();break;}
            Key(EKeys::N);Key(EKeys::Eight);break;
        case 22:
            Check(bFieldAvailable&&bNoNature&&Spot==8,TEXT("environment bank, mute and tree"));
            Key(EKeys::N,false);Key(EKeys::Eight,false);Key(EKeys::LeftBracket);Key(EKeys::B);break;
        case 23:
            Check(!bNoNature&&Ambience<.649f&&bNoMusic,TEXT("bed trim, music off"));
            Key(EKeys::LeftBracket,false);Key(EKeys::B,false);Key(EKeys::RightBracket);Key(EKeys::Comma);break;
        case 24:
            Check(!bNoMusic&&Music<.399f&&Ambience>=.649f,TEXT("bed restore and cue trim"));
            Key(EKeys::RightBracket,false);Key(EKeys::Comma,false);Key(EKeys::Period);Key(EKeys::Zero);break;
        case 25:
            Check(Music>=.399f&&bHush,TEXT("music restore and global mute"));
            Key(EKeys::Period,false);Key(EKeys::Zero,false);break;
        case 26:
            Key(EKeys::Zero);break;
        case 27:
            Check(!bHush&&!bNoMusic&&!bNoNature&&!bMuted,TEXT("unmute preserves buses"));
            Key(EKeys::Zero,false);break;
        case 35:case 45:
        {
            FHitResult Hit;
            Check(!Hull->Sweep(Hit,Home,Home+FVector(0,0,.02)),Spot==8?TEXT("camphor clearance"):TEXT("forest clearance"));
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(SurveyFolder()/
                (Spot==8?TEXT("12-Camphor.png"):TEXT("13-Grove.png"))),false,false);
            break;
        }
        case 36:Key(EKeys::Nine);break;
        case 37:Key(EKeys::Nine,false);Check(Spot==9,TEXT("forest viewpoint"));break;
        case 46:Done();break;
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
