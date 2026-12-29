#include "MinagiPilot.h"
#include "MinagiRadioPath.h"
#include "MinagiAudio.h"
#include "MinagiHull.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "DynamicRHI.h"

struct FMinagiRadioTest
{
    FString Root,Data;
    FVector Position=FVector::ZeroVector;
    bool Sparse=false;
};

void AMinagiPilot::RadioTrial(APlayerController* PC)
{
    using namespace MinagiRX;
    if(!RadioTest)
    {
        RadioTest=MakeShared<FMinagiRadioTest>();
        auto& T=*RadioTest;
        T.Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Proof")/FPaths::MakeValidFileName(Variant));
        IFileManager::Get().MakeDirectory(*T.Root,true);
        T.Sparse=FParse::Param(FCommandLine::Get(),TEXT("RadioFramesOnly"));
        T.Data=TEXT("frame,spot,source,active,sports,armed,paused,stage,axis,x,y,z,vx,vy,vz,bank,pitch,yaw,up,throttle,stick_yaw,stick_pitch,stick_roll,amps,volts,airspeed,windx,windy,windz,r0,r1,r2,r3,phase,contacts,menu,subpage,view,agl\n");
        T.Data.Reserve(700000);
        if(!bRadioLive)
        {
            SetSport(false);ResetFlight(10);ShowMenu(PC,true);RadioSelectPage(4);
        }
        if(bRadioFilm&&!T.Sparse)PrintAudio.Reserve(MinagiDemo::Total*1600);
        Costs.Reserve(MinagiDemo::Total);DeviceCosts.Reserve(MinagiDemo::Total);
    }
    auto& Run=*RadioTest;
    constexpr float Dt=1.f/60.f;
    const int N=FrameCount++-55;
    auto Photo=[&](const TCHAR* Name)
    {
        if(!bRadioTiming)FScreenshotRequest::RequestScreenshot(Run.Root/(FString(Name)+TEXT(".png")),false,false);
    };
    auto Check=[&](bool Pass,const TCHAR* Label)
    {
        ++Checks;if(!Pass)++Failures;
        UE_LOG(LogTemp,Display,TEXT("MINAGI RC TEST %s %s"),Label,Pass?TEXT("OK"):TEXT("FAIL"));
    };
    auto Key=[PC](FKey K,bool Press=true)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Press?IE_Pressed:IE_Released,Press?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    if(N<0){if(bRadioLive)RadioPoll(PC,Dt);UpdateMirror(Dt);return;}
    if(bRadioLive)
    {
        RadioPoll(PC,Dt);
        if(N==15)
        {
            Check(bGuide&&Desk.Page==4&&Spot==14&&bOnRoad,TEXT("actual RC launcher opens ground setup"));
            Check(RadioReader.IsValid(),TEXT("live receiver created"));
            UE_LOG(LogTemp,Display,TEXT("MINAGI RADIO API open=%d count=%d age=%.3f"),int(Rx.List.Open),Rx.List.Count,Rx.List.Age);
            Photo(TEXT("Receiver"));
        }
        if(N==38)
        {
            Rx.RadioPage=3;Desk.Row=0;Photo(TEXT("Switches"));
            UE_LOG(LogTemp,Display,TEXT("MINAGI RADIO INPUT edge=%d axes=%d buttons=%d good=%u spring=%d live %.3f %.3f %.3f %.3f aux=%d/%d/%d"),
                int(Rx.Packet.EdgeTX),Rx.Packet.Count,Rx.Packet.ButtonCount,Rx.Packet.Good,int(Rx.Map.Spring),
                Rx.Live[0],Rx.Live[1],Rx.Live[2],Rx.Live[3],Rx.Map.Boost,Rx.Map.Mode,Rx.Map.Reset);
        }
        if(N==62){Rx.RadioPage=1;Desk.Row=2;Photo(TEXT("Mapping"));}
        if(N==84){Rx.RadioPage=0;Desk.Row=3;}
        if(N==106){Check(!Rx.Active(),TEXT("no automatic takeover"));Photo(TEXT("Live"));}
        if(N>=124)
        {
            UE_LOG(LogTemp,Display,TEXT("MINAGI RCQA hardware checks=%d failed=%d"),Checks,Failures);
            FPlatformMisc::RequestExitWithStatus(false,Failures?2:0);
        }
        return;
    }
    if(!bRadioFilm&&!bRadioTiming)
    {
        const auto Click=[&](float X,float Y)
        {
            TrialCursor=FVector2D(X,Y);Key(EKeys::LeftMouseButton);
        };
        if(N<20||N>=885)Rx.List={};
        else
        {
            Rx.List.Count=1;
            // The menu demo has a curve sweep at 750. Keep the right stick centered during the independent motor-start test.
            FSticks Signal=N<750?MinagiDemo::Teach(N):FSticks{};
            if(N>=659&&N<722)Signal[0]=.96f;
            if(N>=734&&N<743)Signal[0]=.42f;
            if(N>=743&&N<850)Signal[0]=.32f;
            if(N>=775&&N<810)Signal[0]=.92f;
            if(N>=850)Signal[0]=.34f;
            Rx.List.Device[0]=MinagiDemo::Raw(Signal);
            if(N>=830&&N<840)Rx.List.Device[0].Buttons=1;
            if(N>=848&&N<854)Rx.List.Device[0].Buttons=2;
        }
        if(N==1){Check(!Rx.Connected()&&!Rx.Active(),TEXT("no phantom RC"));Photo(TEXT("Offline"));}
        if(N==3)Click(485,347);
        if(N==6){Key(EKeys::LeftMouseButton,false);Check(!Rx.Wizard(),TEXT("no calibration without input"));}
        if(N==12)Rx.Notice=0;
        if(N==21)Check(Rx.Packet.Count==8&&!Rx.Active(),TEXT("plug in without automatic control"));
        if(N==25)
        {
            Rx.Map=FProfile::Standard();Rx.Notice=0;
            Click(276,124);
        }
        if(N==28){Key(EKeys::LeftMouseButton,false);Check(Rx.RadioPage==1,TEXT("map pointer"));}
        if(N==31)Click(542,190);
        if(N==34){Key(EKeys::LeftMouseButton,false);Check(Rx.Map.Axes[0].Reverse,TEXT("reverse pointer"));}
        if(N==36)Click(438,189);
        if(N==39){Key(EKeys::LeftMouseButton,false);Check(Rx.Map.Axes[0].Channel==3&&Rx.Map.Axes[1].Channel==2,TEXT("duplicate swaps"));}
        if(N==41)Key(EKeys::Z);
        if(N==43){Key(EKeys::Z,false);Check(Rx.RadioPage==0,TEXT("subpage key"));}
        if(N==44)Click(394,346);
        if(N==47){Key(EKeys::LeftMouseButton,false);Check(Rx.Wizard(),TEXT("start calibration pointer"));Key(EKeys::Escape);}
        if(N==50){Key(EKeys::Escape,false);Check(!Rx.Wizard()&&bGuide&&Rx.Map.Axes[0].Channel==3,TEXT("cancel preserves map"));}
        if(N==60){Rx.Map=FProfile::Standard();Click(380,347);}
        if(N==63){Key(EKeys::LeftMouseButton,false);Check(Rx.Wizard(),TEXT("start second calibration"));}
        if(N==100)Check(Rx.Teach.Stage==EStage::Positive,TEXT("neutral stable"));
        if(N==149||N==265||N==381||N==497)
        {
            const int I=(N-149)/116;
            Check(Rx.Teach.Axis==I&&Rx.Teach.Found==MinagiDemo::Order[I],*FString::Printf(TEXT("detect axis %d"),I));
            Photo(*FString::Printf(TEXT("Wizard%d"),I));
        }
        if(N==583)
        {
            Check(Rx.Teach.Stage==EStage::Review,TEXT("complete calibration"));
            for(int I=0;I<4;I++)
            {
                const auto& A=Rx.Teach.Candidate.Axes[I];
                Check(A.Channel==MinagiDemo::Order[I]&&A.Reverse==(I==0||I==2)&&A.Low<-.72f&&A.High>.78f,
                    *FString::Printf(TEXT("channel range and polarity %d"),I));
            }
            Photo(TEXT("Confirm"));
        }
        if(N==606)Check(Rx.Live[2]>.4f&&Rx.Live[0]<.02f,TEXT("mapped pitch positive"));
        if(N==622)Key(EKeys::Enter);
        if(N==625)
        {
            Key(EKeys::Enter,false);
            Check(Rx.Active()&&!Rx.Flying()&&Rx.Map.Learned&&!Rx.Wizard(),TEXT("apply enters throttle guard"));
            Rx.Map.Mode=17;Rx.Map.Reset=18;Rx.Map.Rates[0]={85,530,.29f};Rx.Map.Dead=.017f;Rx.Map.EdgeGuard=.015f;
            Rx.Setup.Camera=18;Rx.Setup.Wind=2.7f;Key(EKeys::K);
        }
        if(N==628)
        {
            Key(EKeys::K,false);Check(Desk.Saved,TEXT("save test slot"));
            RadioEnable(false);
            const auto Sample=Rx.Packet;
            RadioDevice({});Rx.Memory.Empty();Rx.Setup={};
            LoadSetup();RadioDevice(Sample);
            Check(Rx.Map.Learned&&Rx.Map.Rates[0].MaxRate==530&&Rx.Map.Axes[0].Channel==4&&Rx.Map.Axes[2].Reverse&&Rx.Map.Reset==18,TEXT("reload mapping and rates"));
            Check(FMath::IsNearlyEqual(Rx.Map.EdgeGuard,.015f),TEXT("reload endpoint cross-axis setting"));
            Check(Rx.Setup.Camera==18&&FMath::IsNearlyEqual(Rx.Setup.Wind,2.7f),TEXT("reload physical config"));
            Rx.Setup={};RadioEnable(true);
        }
        if(N==632){Click(249,126);}
        if(N==634){Key(EKeys::LeftMouseButton,false);Check(Rx.RadioPage==1,TEXT("second subpage"));Photo(TEXT("Mapping"));}
        if(N==635)Click(398,124);
        if(N==637){Key(EKeys::LeftMouseButton,false);Check(Rx.RadioPage==2,TEXT("third subpage"));}
        if(N==640)Click(321,347);
        if(N==642){Check(Rx.Map.Rates[2].Expo==0,TEXT("slider minimum"));TrialCursor.X=495;}
        if(N==644){Check(Rx.Map.Rates[2].Expo==1,TEXT("slider maximum"));Key(EKeys::LeftMouseButton,false);}
        if(N==647){Rx.Map.Rates[2].Expo=.37f;TrialCursor={-1,-1};Photo(TEXT("Rates"));}
        if(N==649)Key(EKeys::E);
        if(N==651){Key(EKeys::E,false);Check(Desk.Page==5,TEXT("physics tab"));Photo(TEXT("Frame"));Key(EKeys::X);}
        if(N==653){Key(EKeys::X,false);Check(Rx.PhysicsPage==1,TEXT("wind page"));Photo(TEXT("Wind"));Key(EKeys::X);}
        if(N==655){Key(EKeys::X,false);Check(Rx.PhysicsPage==2,TEXT("lens page"));Photo(TEXT("Lens"));}
        if(N==661)Key(EKeys::Tab);
        if(N==663){Key(EKeys::Tab,false);Run.Position=GetActorLocation();}
        if(N==713)Check(!bGuide&&Rx.Active()&&!Rx.Flying()&&GetActorLocation().Equals(Run.Position,.01),TEXT("high throttle remains stationary"));
        if(N==730)Check(Rx.Phase==ERadioPhase::Neutral,TEXT("uncentered yaw cannot arm"));
        if(N==754)Check(!Rx.Flying(),TEXT("short center or advancing too early stays safe"));
        if(N>=755&&N<=770)Rx.List.Device[0]=MinagiDemo::Raw({});
        if(N==771)Check(Rx.Phase==ERadioPhase::Advance,TEXT("low throttle unlock"));
        if(N==773)Check(Rx.Flying()&&Current>0,TEXT("start motors"));
        if(N==774)Key(EKeys::Tab);
        if(N==776){Key(EKeys::Tab,false);Run.Position=GetActorLocation();}
        if(N==783)Key(EKeys::Tab);
        if(N==786){Key(EKeys::Tab,false);Check(!bGuide&&Rx.Phase==ERadioPhase::Resume,TEXT("pause throttle mismatch"));Photo(TEXT("PauseGuard"));}
        if(N==804)Check(Run.Position.Equals(GetActorLocation(),.01),TEXT("pause and reacquire hold"));
        if(N==825)Check(Rx.Flying(),TEXT("throttle pickup restores flight"));
        if(N==844)Check(bSports,TEXT("mode switch high edge only"));
        if(N==858)Check(!Rx.Flying()&&!Fall.Active()&&TimeAir==0,TEXT("aux reset returns to neutral"));
        if(N==878){Rx.Teach.Begin(Rx.Map,Rx.Packet);}
        if(N==887)
        {
            Check(bGuide&&!Rx.Active()&&!Rx.Connected()&&!Rx.Wizard()&&Desk.Page==4,TEXT("unplug pauses and returns keyboard"));
            Photo(TEXT("Lost"));
        }
        if(N==893){Rx.List.Count=1;Rx.List.Device[0]=MinagiDemo::Raw({});Rx.List.Device[0].Session=0xbeef;}
        if(N==894)Check(!Rx.Active()&&Rx.Map.Learned,TEXT("reconnect restores mapping but never arms"));
        if(N==896){Rx.Loss=Rx.Notice=0;Rx.RadioPage=0;RadioEvent(4,1);SetSport(false);ResetFlight(10);Photo(TEXT("Trainer"));}
        if(N==897)Key(EKeys::Tab);
        if(N==899)Key(EKeys::Tab,false);
        if(N==922){Check(Rx.VirtualInput()&&Rx.Phase==ERadioPhase::Advance,TEXT("trainer neutral"));Photo(TEXT("Raise"));Rx.Virtual[0]=.326f;}
        if(N==945){Check(Rx.Flying()&&Current>0,TEXT("trainer advances"));Photo(TEXT("Hover"));Key(EKeys::U);}
        if(N==947){Key(EKeys::U,false);Check(!Rx.Active()&&Cam->GetRelativeRotation().IsNearlyZero(),TEXT("return key and lens"));Key(EKeys::W);}
        if(N==967){Key(EKeys::W,false);Check(!Rx.Active()&&Velocity.Size()>100,TEXT("original keyboard after release"));Key(EKeys::I);}
        if(N==970){Key(EKeys::I,false);Check(bGuide&&Desk.Page==4,TEXT("keyboard direct radio page"));}
        if(N>=974&&N<1390)
        {
            // Replay the observed Zorro channel layout. This is synthetic
            // input. Hardware is sampled only by the explicit hardware check.
            FPacket Z;
            Z.EdgeTX=true;Z.Id=0x7500000000000025ull;Z.Session=N<1361?9:10;
            Z.Count=8;Z.ButtonCount=24;Z.Good=255;
            FCStringAnsi::Strcpy(Z.Name,"TEST AETR");
            Z.Raw={0,0,-1,0,-1,-1,-1,-1};
            Rx.List.Count=1;
            if(N>=983&&N<=988)Z.Raw[5]=1;
            if(N>=1000&&N<=1007)Z.Buttons=1u<<23;
            if(N>=1064&&N<1180)Z.Raw[2]=0;
            if(N>=1094&&N<1116)Z.Raw[4]=1;
            if(N>=1119&&N<1127)Z.Raw[0]=.55f;
            if(N>=1150&&N<1260)Z.Raw[6]=1;
            if(N>=1203&&N<1233)Z.Raw[2]=-.32f;
            if(N>=1240&&N<1254)Z.Raw[7]=1;
            if(N>=1302)Z.Raw[2]=0;
            Rx.List.Device[0]=Z;
            if(N>=1331&&N<1349)Rx.List.Device[0].Good&=~8u;
        }
        if(N==976)
        {
            Check(!Rx.Active()&&Rx.Packet.EdgeTX&&!Rx.Map.Spring&&Rx.Map.BottomThrottle(false)&&Rx.Live[0]==0,TEXT("Zorro defaults to bottom throttle, inactive, zero"));
            Click(532,126);
        }
        if(N==979){Key(EKeys::LeftMouseButton,false);Check(Rx.RadioPage==3,TEXT("switch subpage pointer"));Click(538,189);}
        if(N==981){Key(EKeys::LeftMouseButton,false);Check(Rx.LearnSwitch==0,TEXT("arm switch discovery"));}
        if(N==985)
        {
            Check(Rx.Map.Boost==6&&Rx.LearnSwitch<0&&!bBoost,TEXT("learn CH6 without action in menu"));
            Photo(TEXT("BindSwitch"));
        }
        if(N==992){Key(EKeys::S);}
        if(N==995){Key(EKeys::S,false);Key(EKeys::SpaceBar);}
        if(N==997)Key(EKeys::SpaceBar,false);
        if(N==1004)
        {
            Check(Rx.Map.Mode==40&&!bSports,TEXT("last button CH32 learned by key"));
            RadioEvent(64,1);
            Check(Rx.Map.ModeLatch&&Rx.Map.Boost==5&&Rx.Map.Mode==7&&Rx.Map.Reset==8,TEXT("reapply user switch layout"));
            RadioEvent(63,1);
            Check(!Rx.Map.ModeLatch,TEXT("edge switch option"));
            RadioEvent(63,1);
        }
        if(N==1006)
        {
            RadioEvent(15,-1,0.f);
            Check(Rx.Map.EdgeGuard==0,TEXT("endpoint guard can be disabled"));
            RadioEvent(15,1,.5f);
            Check(FMath::IsNearlyEqual(Rx.Map.EdgeGuard,.025f),TEXT("endpoint guard slider"));
        }
        if(N==1012)
        {
            Check(Rx.Map.BodyRates(false)&&Rx.Map.BodyRates(true),TEXT("default Zorro dual rate"));
            RadioEvent(14,1);
            Check(!Rx.Map.BodyRates(false)&&Rx.Map.BodyRates(true)&&Rx.Map.BottomThrottle(false),TEXT("optional Angle with direct throttle"));
            RadioEvent(14,1);
            Check(Rx.Map.Assisted(false)&&!Rx.Map.Assisted(true),TEXT("optional Normal height hold"));
            RadioSelectPage(4);Rx.RadioPage=0;
            RadioEvent(1,1);ResetFlight(10);Key(EKeys::Tab);
        }
        if(N==1015){Key(EKeys::Tab,false);Run.Position=GetActorLocation();}
        if(N==1051)
        {
            Check(!bGuide&&!Rx.Flying()&&GetActorLocation().Equals(Run.Position,.01),TEXT("Zorro Normal at bottom waits, no dive"));
            Photo(TEXT("Hold50"));
        }
        if(N==1093)
        {
            Check(Rx.Flying()&&Rx.Plant.VerticalHold&&FMath::Abs(GetActorLocation().Z-Run.Position.Z)<1.5,TEXT("Normal mid engages altitude control"));
            Photo(TEXT("Mid"));
        }
        if(N==1109)Check(bBoost,TEXT("CH5 boost held"));
        if(N==1118)Check(!bBoost,TEXT("CH5 release"));
        if(N==1130)Check(Bank>2,TEXT("positive CH1 banks right"));
        if(N==1157){Check(bSports&&!Rx.Flying(),TEXT("CH7 high requests Sports and gates mid throttle"));Run.Position=GetActorLocation();}
        if(N==1177)Check(GetActorLocation().Equals(Run.Position,.01),TEXT("no full power on mode change"));
        if(N==1201)Check(Rx.Phase==ERadioPhase::Advance,TEXT("Zorro Acro bottom then advance"));
        if(N==1223)Check(bSports&&Rx.Flying()&&!Rx.Plant.VerticalHold,TEXT("Acro direct thrust"));
        if(N==1246)Check(Spot==10&&TimeAir==0&&!Rx.Flying()&&GetActorLocation().Equals(Home,.01),TEXT("CH8 edge restarts and protects"));
        if(N==1288)Check(!bSports&&!Rx.Flying()&&Rx.Phase==ERadioPhase::Neutral,TEXT("CH7 low returns Normal, requires middle"));
        if(N==1326)Check(Rx.Flying(),TEXT("reengage Normal"));
        if(N==1354)Check(bGuide&&!Rx.Active()&&Desk.Page==4,TEXT("partial channel loss pauses flight"));
        if(N==1365)Check(Rx.Packet.Session==10&&!Rx.Active(),TEXT("new session never arms"));
        RadioPoll(PC,Dt);
        auto Sticks=ReadSticks(PC,Dt);Sticks.Yaw=Sticks.Tilt=0;
        if(!bGuide)Fly(Sticks,Dt);else DriveRotors();
        UpdateMirror(Dt);
        if(N>=1394)
        {
            UE_LOG(LogTemp,Display,TEXT("MINAGI RCQA interaction checks=%d failed=%d"),Checks,Failures);
            FPlatformMisc::RequestExitWithStatus(false,Failures?2:0);
        }
        return;
    }

    const double Now=FPlatformTime::Seconds();
    constexpr int Length=MinagiDemo::Total;
    if(bRadioTiming&&N>0&&N<=Length)
    {
        Costs.Add(float((Now-LastTime)*1000.));
        DeviceCosts.Add(float(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())));
    }
    LastTime=Now;
    if(N>=Length)
    {
        if(N==Length)
        {
            Check(FFileHelper::SaveStringToFile(Run.Data,*(Run.Root/TEXT("flight.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("save path"));
            if(bRadioTiming)
            {
                FString Text=TEXT("frame,ms,gpu_ms\n");
                for(int J=0;J<Costs.Num();J++)Text+=FString::Printf(TEXT("%d,%.4f,%.4f\n"),J,Costs[J],DeviceCosts[J]);
                Check(FFileHelper::SaveStringToFile(Text,*(Run.Root/TEXT("timing.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("save pacing"));
            }
            else if(!Run.Sparse)Check(FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(reinterpret_cast<const uint8*>(PrintAudio.GetData()),PrintAudio.Num()*4),*(Run.Root/TEXT("mixer.f32"))),TEXT("save game mixer"));
            UE_LOG(LogTemp,Display,TEXT("MINAGI RCQA flight checks=%d failed=%d samples=%d"),Checks,Failures,PrintAudio.Num()/2);
        }
        if(N>=Length+2)FPlatformMisc::RequestExitWithStatus(false,Failures?2:0);
        return;
    }
    if(N==0){Rx.Setup=FSetup{};Rx.Map=MinagiDemo::FilmProfile();Rx.Loss=Rx.Notice=0;}
    if(N<MinagiDemo::End)
    {
        Rx.List.Count=1;Rx.List.Open=true;
        Rx.List.Device[0]=MinagiDemo::Sample(N,Rx.Map);
    }
    else Rx.List.Count=0;
    if(N==MinagiDemo::Free)ResetFlight(10); // CH7 goes high in RadioPoll
    if(N==MinagiDemo::Wind){Rx.Map.HoldHeight=false;Rx.Climate=2;Rx.Setup.Weather(2);ResetFlight(10);}
    // The CH8 pulse at frame 2304 requests the actual in-game reflight.
    RadioPoll(PC,Dt);
    if(N==0){Rx.Map=MinagiDemo::FilmProfile();Rx.Map.Read(Rx.Packet,Rx.Live);Desk.Row=3;}
    if(N==60)RadioEvent(3,1);
    if(N==MinagiDemo::Apply)
    {
        Check(Rx.Teach.Stage==EStage::Review,TEXT("finished live four-axis sweep"));
        Rx.Map=Rx.Teach.Candidate;Rx.Teach={};Rx.Map.Read(Rx.Packet,Rx.Live);Rx.Good=true;
        for(int I=0;I<4;I++)Check(Rx.Map.Axes[I].Channel==MinagiDemo::AETR[I],TEXT("channel order"));
        RadioEnable(true);Rx.RadioPage=1;Desk.Row=0;Rx.Notice=0;
    }
    if(N==749){Rx.RadioPage=2;Rx.RateAxis=2;Desk.Row=3;}
    if(N==824){Rx.RadioPage=3;Desk.Row=0;}
    if(N==842)Desk.Row=1;
    if(N==860)Desk.Row=2;
    if(N==882){RadioSelectPage(5);Desk.Row=1;}
    if(N==960){Rx.PhysicsPage=1;Desk.Row=2;}
    if(N==MinagiDemo::Launch){ShowMenu(PC,false);}
    if(N==1100)Check(Rx.Flying()&&!bSports&&Rx.Plant.VerticalHold&&Rx.Map.Learned,TEXT("angle takeover"));
    if(N==1650)Check(Rx.Flying()&&bSports&&GetActorUpVector().Z<-.8,TEXT("roll on stick"));
    if(N==1899)Check(Rx.Flying()&&bSports&&!Fall.Active()&&GetActorUpVector().Z>.7,TEXT("acro restored"));
    if(N==2160)Check(Rx.Flying()&&!bSports&&!Rx.Plant.VerticalHold&&GetActorLocation().X<-850,TEXT("east wind drifts west"));
    if(N==2299)Check(Fall.Phase==EMinagiPhase::Water,TEXT("contact after cutting throttle"));
    if(N==2380)Check(Rx.Flying()&&!Fall.Active(),TEXT("rearm after immersion"));
    if(N==2395)Check(bGuide&&!Rx.Active()&&!Rx.Connected(),TEXT("signal loss during flight"));
    if(!bGuide)Fly({},Dt);else DriveRotors();
    UpdateMirror(Dt);
    if(bRadioFilm)
    {
        if(!Run.Sparse)RotorSound->PrintFrames(800,PrintAudio);
        if(!Run.Sparse||N%24==0||N==1650||N==2299)Photo(*FString::Printf(TEXT("%04d"),N));
    }
    const auto P=GetActorLocation();const auto& F=Rx.Plant;const auto Wind=F.AirWind;
    const FVector V=Velocity*.01;
    const double Airspeed=(V-FVector(Wind.X,Wind.Y,Wind.Z)).Size();
    Run.Data+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.5f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.4f,%.4f,%.4f,%.1f,%.1f,%.1f,%.1f,%d,%d,%d,%d,%.3f,%.2f\n"),
        N,Spot,int(Rx.Connected()),int(Rx.Active()),int(bSports),int(Rx.Flying()&&!Fall.Active()),int(bGuide),int(Rx.Teach.Stage),Rx.Teach.Axis,
        P.X*.01,P.Y*.01,P.Z*.01,V.X,V.Y,V.Z,Bank,Pitch,Heading,GetActorUpVector().Z,
        Rx.Live[0],Rx.Live[1],Rx.Live[2],Rx.Live[3],Current,Volts(),Airspeed,Wind.X,Wind.Y,Wind.Z,
        RotorSpeed(0),RotorSpeed(1),RotorSpeed(2),RotorSpeed(3),int(Fall.Phase),Contacts,bGuide?Desk.Page:-1,
        Desk.Page==4?Rx.RadioPage:Rx.PhysicsPage,Cam->GetComponentRotation().Pitch,FMath::Min(P.Z,double(Hull->DistanceDown(FVector3f(P),float(P.Z))))*.01);
    if(N%300==0)
        UE_LOG(LogTemp,Display,TEXT("MINAGI RADIO F %d mode=%d hold=%d pos %s roll=%.2f thr=%.3f hit=%d"),N,int(bSports),int(Rx.Phase),*P.ToString(),Bank,Rx.Live[0],int(Fall.Phase));
}

