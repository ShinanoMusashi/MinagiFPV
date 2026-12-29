#include "MinagiPilot.h"
#include "MinagiHull.h"
#include "MinagiAudio.h"
#include "MinagiWash.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Isolated fixtures. No hardware reader, OS key injection or writes to the
// pilot's config. The recorded section only uses flight inputs and spawn views.
struct FMinagiFlightTrial
{
    FString Root,Log;
    int SplashFrame=-1,StallFrame=-1;
    uint32 FirstStrike=0;
    float StableBank=0,StablePitch=0;
    FVector Before=FVector::ZeroVector;
};

void AMinagiPilot::FlightTrial(APlayerController* PC)
{
    using namespace MinagiRX;
    constexpr float Dt=1.f/60;
    constexpr int Approach=252,Switch=720,Toss=810,End=1680;
    const int N=FrameCount++-56;
    if(!FlightRun)
    {
        FlightRun=MakeShared<FMinagiFlightTrial>();
        FlightRun->Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Proof")/
            (Variant.IsEmpty()?TEXT("Flight27"):FPaths::MakeValidFileName(Variant)));
        IFileManager::Get().MakeDirectory(*FlightRun->Root,true);
        FlightRun->Log=TEXT("frame,wing,chase,active,sports,guide,toss,x,y,z,roll,pitch,yaw,vx,vy,vz,thr,yawStick,pitchStick,rollStick,amps,phase,waterTime,energy,air,aoa,stall,contacts,motor,altHold,wash\n");
        FlightRun->Log.Reserve(500000);
        PrintAudio.Reserve(End*1600);
        bNoMusic=true;SetSport(false);ResetFlight(10);Rx.Setup.Camera=3;
    }
    auto& Run=*FlightRun;
    auto Check=[&](bool Pass,const TCHAR* Label)
    {
        ++Checks;if(!Pass)++Failures;
        UE_LOG(LogTemp,Display,TEXT("MINAGI FLIGHT TEST %s %s"),Label,Pass?TEXT("OK"):TEXT("FAIL"));
    };
    auto Photo=[&](const FString& Name)
    {
        FScreenshotRequest::RequestScreenshot(Run.Root/(Name+TEXT(".png")),false,false);
    };
    auto Key=[PC](FKey K,bool Press=true)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Press?IE_Pressed:IE_Released,
            Press?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto Signal=[&](FSticks S,bool Sport=false,bool Restart=false)
    {
        FPacket P;P.Id=P.Session=0x7500000000000027ull;P.EdgeTX=true;
        P.Good=255;P.Count=8;P.ButtonCount=24;
        FCStringAnsi::Strcpy(P.Name,"SIM AETR");
        const auto Map=FProfile::RadioMaster();
        P.Raw={0,0,-1,0,-1,-1,Sport?1.f:-1.f,Restart?1.f:-1.f};
        for(int I=0;I<4;I++)P.Raw[Map.Axes[I].Channel]=Map.Source(I,S[I]);
        Rx.List.Count=1;Rx.List.Open=true;Rx.List.Device[0]=P;
        RadioPoll(PC,Dt);
    };
    if(N<0)
    {
        Signal({});
        if(N==-38){Rx.Map=FProfile::RadioMaster();RadioEnable(true);}
        UpdateWeather(Dt);UpdateMirror(Dt);
        return;
    }
    if(N>=End)
    {
        if(N==End)
        {
            Check(FFileHelper::SaveStringToFile(Run.Log,*(Run.Root/TEXT("flight.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("path"));
            Check(PrintAudio.Num()==End*1600&&FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(
                reinterpret_cast<const uint8*>(PrintAudio.GetData()),PrintAudio.Num()*4),*(Run.Root/TEXT("mixer.f32"))),TEXT("stereo print"));
            RadioEnable(false);ResetFlight(14);bChase=false;WingCamera(0,true);
            Key(EKeys::SpaceBar);
            return;
        }
        const int StageTime=N-End;
        if(StageTime>=53&&StageTime<325)
        {
            if(StageTime<83)Signal({.88f,0,0,0});
            else if(StageTime<107)Signal({});
            else if(Run.StallFrame<0)Signal({.58f,0,-1,0},true);
            else Signal({.66f,0,StageTime-Run.StallFrame<50?.24f:0.f,0},true);
        }
        auto S=ReadSticks(PC,Dt);
        if(!bGuide)Fly(S,Dt);
        if(N==End+5)
        {
            Check(bWing&&!bOnRoad&&Wing.Speed>8&&Velocity.Size()>800,TEXT("keyboard hand launch"));
            Key(EKeys::SpaceBar,false);Key(EKeys::D);Key(EKeys::C);Key(EKeys::LeftShift);
        }
        if(N==End+9){Key(EKeys::C,false);Check(ViewWing(),TEXT("C follow camera"));}
        if(N==End+23)
        {
            Check(Bank>12&&Wing.ThrottleLever>.61&&RotorSpeed(0)>6000&&RotorSpeed(1)==0,TEXT("keyboard aileron throttle single prop"));
            Key(EKeys::D,false);Key(EKeys::LeftShift,false);Key(EKeys::LeftControl);
        }
        if(N==End+43)
        {
            Check(Wing.ThrottleLever<.57&&Wash->PeakLake==0,TEXT("throttle down no rotor wash"));
            Key(EKeys::LeftControl,false);bHints=true;Key(EKeys::L);
        }
        if(N==End+45)
        {
            Key(EKeys::L,false);
            Check(bWing&&bOnRoad&&Spot==10&&HintTime==0,TEXT("L stages wing without stuck quad hint"));
            Key(EKeys::F2);
        }
        if(N==End+47)
        {
            Key(EKeys::F2,false);
            auto* Viewport=GetWorld()->GetGameViewport();
            Check(Viewport&&Viewport->GetEngineShowFlags()->Lighting,TEXT("F2 never selects the editor Unlit view"));
            Check(!bWing&&bOnRoad&&Spot==14&&Current==0&&Cam->GetRelativeLocation().IsNearlyZero(),TEXT("F2 restores quad on pad"));
            ShowMenu(PC,true);Desk.Row=1;TrialCursor={345,205};Key(EKeys::LeftMouseButton);
        }
        if(N==End+49)
        {
            Check(bGuide&&bWing&&bOnRoad&&WingType==MinagiRX::Trainer,TEXT("click trainer in menu"));
            Key(EKeys::LeftMouseButton,false);ShowMenu(PC,false);TrialCursor={-1,-1};
            for(int I=1;I<=14;I++)
            {
                ResetFlight(I);
                bool Water=false;FHitResult Hit;
                Check(!SweepCraft(Hit,Home,Home-FVector(0,0,.15),GetActorQuat(),Water),*FString::Printf(TEXT("wing spawn %d clear"),I));
            }
            ShowMenu(PC,true);RadioSelectPage(3);Command(PC,5,1);
            Check(!bGuide&&Spot==6&&bOnRoad,TEXT("wing practice menu starts on correct shoreline"));
            // Throw through the gate with the default breeze, without autopilot.
            ResetFlight(11);
            FMinagiSticks Throw;Throw.Forward=1;
            for(int I=0;I<142&&!Fall.Active();I++){Fly(Throw,Dt);Throw.Forward=0;}
            UE_LOG(LogTemp,Display,TEXT("MINAGI WING gate pass ending %s, contacts=%d, hit=%s"),
                *GetActorLocation().ToString(),Contacts,*Fall.First.ToString());
            Check(!Fall.Active()&&!Contacts&&GetActorLocation().Y>2390.,TEXT("wing gate line clears torii"));
            ResetFlight(14);
            bOnRoad=false;Velocity={0,0,-100};
            FVector Strip(Home.X,Home.Y,204);
            Travel(Strip,.84f,GetActorQuat());
            UE_LOG(LogTemp,Display,TEXT("MINAGI WING belly %s, contacts=%d, hit=%s"),
                *Strip.ToString(),Contacts,*Fall.First.ToString());
            Check(Fall.SoftLanding&&!Fall.Wet(),TEXT("wing belly landing on floor"));
            ResetFlight(14);
            FVector Point(0,5100,34);
            bOnRoad=false;Velocity={0,0,-5};
            Travel(Point,Dt,FRotator(0,0,48).Quaternion());
            Check(Fall.Wet()&&Point.Z>30,TEXT("dipped wingtip touches before lens"));
            SelectWing(false);ResetFlight(10);
            bBreakOnHit=false;
            for(int Hz:{30,60,120,240})
            {
                ResetFlight(3);
                FVector Top(0,3800,11.001);
                Velocity=FVector(0,0,-.3);
                Travel(Top,1.f/Hz,GetActorQuat());
                Check(Fall.Wet()&&Current==0&&Fall.NormalSpeed<.02,TEXT("slow entry even in slide practice"));
                ResetFlight(3);
                Top=FVector(0,3800,21);Velocity=FVector(0,0,-3700);
                Travel(Top,1.f/Hz,GetActorQuat());
                Check(Fall.Wet()&&Fall.Splash>.99&&FMath::Abs(Top.Z-11)<.01,TEXT("swept high-speed entry"));
            }
            ResetFlight(2);
            FVector Floor(0,-650,260);Velocity={0,0,-3000};Travel(Floor,.075f,GetActorQuat());
            Check(!Fall.Wet()&&Floor.Z>100&&Contacts>0,TEXT("dry platform blocks sweep before water"));
            bBreakOnHit=true;
            ResetFlight(3);
            SetActorLocation({-700,3800,11});Velocity=FVector::ZeroVector;Fly({},Dt);
            Check(Fall.Wet(),TEXT("motionless lake contact"));
            ShowMenu(PC,true);Run.Before=GetActorLocation();
        }
        if(N==End+51)
        {
            Check(bGuide&&Fall.Wet()&&Fall.Stationary==0&&GetActorLocation().Equals(Run.Before),TEXT("menu freezes dive"));
            ShowMenu(PC,false);Key(EKeys::R);
        }
        if(N==End+52)
        {
            Key(EKeys::R,false);
            Check(!Fall.Active()&&GetActorLocation().Equals(Home,1.)&&Cam->PostProcessSettings.WeightedBlendables.Array.Num()==1,TEXT("R aborts sink and restores lens"));
            bAutoReset=true;
            SetActorLocation(FVector(-700,3800,52));Velocity={0,100,-150};
            Run.Before=GetActorLocation();
            LoseControl(Run.Before,FVector::RightVector,GetActorQuat(),EMinagiSurface::Tree,795);
            for(int I=0;I<120&&!Fall.Stopped();++I)Fly({},Dt);
            Check(Fall.Wet()&&Fall.Material==EMinagiSurface::Tree&&((Strike>>8)&255)==uint32(EMinagiSurface::Lake),TEXT("tree tumble enters water with a secondary splash"));
            for(int I=0;I<256;++I)Fly({},Dt);
            Check(Fall.Wet()&&GetActorLocation().Z< -320,TEXT("auto reset waits for full blackout"));
            for(int I=0;I<30;++I)Fly({},Dt);
            Check(!Fall.Active()&&(GetActorLocation()-Home).Size()<2,TEXT("auto reset after 4.6 seconds"));
            bAutoReset=false;
            SelectWing(true);ResetFlight(5);RadioEnable(true);
        }
        if(StageTime==82)Check(!Rx.Flying()&&bOnRoad&&TimeAir==0,TEXT("wing high throttle lock"));
        if(StageTime==106)Check(Rx.Flying()&&bOnRoad&&Current==0,TEXT("wing low unlock no spontaneous launch"));
        if(StageTime>=107&&Run.StallFrame<0&&Wing.Stalled)
        {
            Run.StallFrame=StageTime;
            if(!bFlightCapture)Photo(TEXT("Stall"));
        }
        if(StageTime==325)
        {
            Check(Run.StallFrame>107&&bSports,TEXT("over-pull leads to wing stall"));
            Check(!Fall.Active()&&!bOnRoad&&!Wing.Stalled&&Wing.Speed>FWing::StallSpeed(Rx.Setup)&&Run.StallFrame>0,TEXT("release elevator and recover airspeed"));
            // Switching away during a wet crash must not leave a dive lens.
            SetActorLocation(FVector(0,3900,11));Fly({},Dt);
            Check(Fall.Wet()&&ViewWing()==bChase&&!Current,TEXT("wing goes under with motor off"));
            SelectWing(false);
            Check(!Fall.Active()&&!Rx.Flying()&&bOnRoad&&Spot==14&&Cam->PostProcessSettings.WeightedBlendables.Array.Num()==1,TEXT("airframe swap clears immersion, retains RC guard"));

            SetSport(false);
            ShowMenu(PC,true);RadioSelectPage(4);Rx.RadioPage=1;Desk.Row=4;Rx.Notice=0;
            if(!bFlightCapture)Photo(TEXT("RateMapping"));
        }
        if(StageTime==327)
        {
            Rx.RadioPage=2;Rx.RateAxis=2;Desk.Row=2;
            if(!bFlightCapture)Photo(TEXT("NormalRates"));
        }
        if(StageTime==329)
        {
            SetSport(true);
            if(!bFlightCapture)Photo(TEXT("SportRates"));
        }
        if(StageTime==331)
        {
            SelectWing(true);RadioSelectPage(5);Rx.PhysicsPage=0;
            if(!bFlightCapture)Photo(TEXT("WingSetup"));
        }
        if(StageTime==333)
        {
            SetSport(false);Desk.Row=2;
            if(!bFlightCapture)Photo(TEXT("WingMotor"));
        }
        if(StageTime==335)
        {
            RadioSelectPage(4);Rx.RadioPage=2;Desk.Row=2;
            if(!bFlightCapture)Photo(TEXT("WingRates"));
        }
        if(StageTime==337)
        {
            bChase=false;WingCamera(0,true);
            RadioSelectPage(5);Rx.PhysicsPage=2;Desk.Row=1;
            RadioEvent(51,1,-1);
            Check(Cam->GetRelativeRotation().Equals(FRotator::ZeroRotator,.01)&&Rx.Setup.Camera>0,TEXT("quad lens menu cannot tilt a fixed wing cockpit"));
        }
        if(StageTime==339)
        {
            UE_LOG(LogTemp,Display,TEXT("MINAGI FLIGHTQA checks=%d failed=%d frames=%d sink=%d"),Checks,Failures,End,Run.SplashFrame);
            FPlatformMisc::RequestExitWithStatus(false,Failures?2:0);
        }
        UpdateWeather(Dt);UpdateMirror(Dt);
        return;
    }

    if(N<Approach)
    {
        FSticks S{.326f,0,0,0};
        if(N>=22&&N<36){S[MinagiRX::Roll]=.435f;S[MinagiRX::Pitch]=.268f;}
        if(N>=177&&N<185){S[MinagiRX::Roll]=-.422f;S[MinagiRX::Pitch]=-.258f;}
        Signal(S,N>=155);
    }
    else if(N<Switch)
    {
        if(N==Approach){ResetFlight(11);Rx.Setup.Camera=1;RadioReset();}
        const int F=N-Approach;
        // A small forward tilt, then hold a descent of roughly 34 cm/s
        // with throttle corrections through the real ESCs, including ground effect.
        float Thr=F<19?0.f:.324f;
        if(F>=24)
        {
            const float Cushion=float(Fade((82.-GetActorLocation().Z)/74.));
            Thr=Limit(.317f-.025f*Cushion+(-34.f-float(Velocity.Z))*.0013f,.225f,.353f);
        }
        if(Fall.Active())Thr=0;
        Signal({Thr,0,(F>=26&&F<37)?.16f:0.f,0},false,N>=697&&N<704);
    }
    else if(N<Toss)
    {
        Signal({});
        if(N==Switch){ShowMenu(PC,true);Desk.Row=1;}
        if(N==Switch+17)Command(PC,1,1,345);
        if(N==Switch+40){bChase=true;WingCamera(0,true);}
        if(N==Switch+53){ShowMenu(PC,false);Atmos.Hour=1;ApplyWeather(false);}
    }
    else
    {
        const int F=N-Toss;
        if(F==383){bChase=false;WingCamera(0,true);UpdateMirror(0,true);}
        // Roll into a long right turn. Ease back on the elevator, then roll
        // out parallel to the shore and let the prop wind down to a glide.
        const float ThrottleCmd=.595f+.045f*FMath::Sin(2.f*PI*Unit((F-42)/178.f))-.595f*float(Fade((F-625)/88.));
        const float Elevator=F>=120&&F<646?-.26f:F>=646&&F<701?.154f:0.f;
        const float Aileron=F>=90&&F<120?.59f:F>=649&&F<682?-.69f:0.f;
        Signal({ThrottleCmd,0,Elevator,Aileron});
    }
    if(!bGuide)Fly({},Dt);else DriveRotors();
    UpdateWeather(Dt);UpdateMirror(Dt);
    RotorSound->PrintFrames(800,PrintAudio);
    const auto P=GetActorLocation();
    if(N==20)Check(!bWing&&Rx.Flying()&&Rx.Map.BodyRates(false)&&!bSports,TEXT("radio Normal uses body rates"));
    if(N==87){Run.StableBank=Bank;Run.StablePitch=Pitch;Run.Before=P;}
    if(N==149)
    {
        Check(Bank>12&&Pitch< -4&&FMath::Abs(Run.StableBank-Bank)<.15&&FMath::Abs(Run.StablePitch-Pitch)<.15,TEXT("right stick centered bank and pitch held"));
        Check((Run.Before-P).Size2D()>175&&Rx.Live[2]==0&&Rx.Live[3]==0,TEXT("no horizontal braking while centered"));
    }
    if(N==160)Check(bSports&&Rx.Flying()&&Bank>12,TEXT("CH7 changes rates without freezing or leveling"));
    if(N==232)Check(FMath::Abs(Bank)<3&&FMath::Abs(Pitch)<2,TEXT("opposite stick corrects tilt"));
    if(Fall.Wet()&&Run.SplashFrame<0)
    {
        Run.SplashFrame=N;Run.FirstStrike=Strike;
        Check(N>Approach&&N<453&&Fall.NormalSpeed<2&&Current==0&&Submerge!=nullptr,TEXT("gentle touch enters lake"));
    }
    if(N==580)Check(Fall.Wet()&&P.Z< -35&&Fall.GroundedWet&&Velocity.IsNearlyZero()&&Strike==Run.FirstStrike,TEXT("shallow bed contact, one splash"));
    if(N==693)Check(Fall.Wet()&&Fall.Stationary>3.9&&P.Z< -35&&P.Z> -110&&Fall.GroundedWet,TEXT("blackout before reset"));
    if(N==709)Check(!Fall.Active()&&!Rx.Flying()&&P.Equals(Home,.1),TEXT("CH8 restores dry camera, low required"));
    if(N==805)Check(bWing&&bOnRoad&&Rx.Flying()&&ViewWing()&&!Current,TEXT("wing staged with radio and chase"));
    if(N==905)Check(!bOnRoad&&bWing&&Wing.Speed>8&&RotorSpeed(0)>6500&&MotorAmps(1)==0,TEXT("radio launch clear"));
    if(N==1090)Check(Bank>18&&Heading>90&&Wing.LoadFactor>1&&!Fall.Active(),TEXT("bank-to-turn lift"));
    if(N==1230)Check(!ViewWing()&&!Fall.Active()&&Cam->GetRelativeLocation().IsNearlyZero(),TEXT("return to cockpit"));
    if(N==End-1)Check(Wing.RPM()<10&&Wing.Speed>6&&!Wing.Stalled,TEXT("prop stops, wing still glides"));
    if(N==End-1)Check(!bOnRoad&&!Fall.Active()&&!Contacts&&Path>95,TEXT("continuous wing pass"));
    Run.Log+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.4f,%.4f,%.3f,%.2f,%.2f,%.2f,%.4f,%.3f,%.3f,%.3f,%.3f,%d,%.4f,%.3f,%.3f,%.3f,%d,%d,%.0f,%d,%.3f\n"),
        N,int(bWing),int(ViewWing()),int(Rx.Active()),int(bSports),int(bGuide),int(bOnRoad),P.X,P.Y,P.Z,Bank,Pitch,Heading,Velocity.X,Velocity.Y,Velocity.Z,
        Rx.Live[0],Rx.Live[1],Rx.Live[2],Rx.Live[3],Current,int(Fall.Phase),Fall.Stationary,Fall.Splash,Wing.Speed,Wing.Alpha*Degrees,int(Wing.Stalled),Contacts,
        RotorSpeed(0),int(Rx.Plant.VerticalHold),Wash->PeakLake);
    if(bFlightCapture)
    {
        if(N%2==0)Photo(FString::Printf(TEXT("%04d"),N/2));
    }
    else if(N%60==0||N==748||N==1197||(Run.SplashFrame>=0&&N-Run.SplashFrame<36&&!(N%2))||N==496||N==524||N==565||N==613)
        Photo(FString::Printf(TEXT("Frame%04d"),N));
}
