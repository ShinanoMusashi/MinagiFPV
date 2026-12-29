#include "MinagiPilot.h"
#include "MinagiAudio.h"
#include "MinagiBasin.h"
#include "MinagiHull.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Seven uncut, deterministic hands-on examples. Only reset/placement at
// clip boundaries. Each tick afterwards runs the real packet and flight path.
struct FMinagiFleetTrial
{
    FString Root,CSV;
    int Wet=-1,Cross=-1;
    float Aux=-1;
    bool Raw=false,Quick=false,Timing=false;
    double Previous=0;
    uint32 Strike=0;
};
void AMinagiPilot::FleetTrial(APlayerController* PC)
{
    using namespace MinagiRX;
    constexpr float Dt=1.f/60;
    constexpr int Cuts[]={0,450,900,1320,1680,2040,2400,2760};
    constexpr int End=Cuts[7];
    const int N=FrameCount++-54;
    if(!FleetTest)
    {
        FleetTest=MakeShared<FMinagiFleetTrial>();
        auto& T=*FleetTest;
        T.Raw=FParse::Param(FCommandLine::Get(),TEXT("BareLake"));
        T.Quick=FParse::Param(FCommandLine::Get(),TEXT("DiveCheck"));
        T.Timing=FParse::Param(FCommandLine::Get(),TEXT("FleetTiming"));
        T.Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Proof")/
               (Variant.IsEmpty()?TEXT("Fleet28"):FPaths::MakeValidFileName(Variant)));
        IFileManager::Get().MakeDirectory(*T.Root,true);
        T.CSV=TEXT("frame,shot,local,type,phase,waterTime,grounded,x,y,z,cx,cy,cz,roll,pitch,yaw,angle,lensPitch,lensYaw,speed,air,bankRate,vz,volts,amps,rpm,throttle,aileron,elevator,rudder,left,right,elevDef,rudDef,device,fold,brake,contacts,strike,path,depth,stall,camcut,load,ms\n");
        T.CSV.Reserve(960000);PrintAudio.Reserve(End*1600);
        bNoMusic=true;bAutoReset=false;bSports=false;bChase=false;
        bShowOSD=true;bFiltered=true;bMotors=false;
        Rx.Setup=FSetup{};Rx.Setup.Camera=1.f;Rx.Setup.Overlay=false;
        ResetFlight(11);
    }
    auto& T=*FleetTest;
    const double Now=FPlatformTime::Seconds();
    const double Elapsed=(Now-T.Previous)*1000.;
    T.Previous=Now;
    auto Check=[&](bool Pass,const TCHAR* Label)
    {
        ++Checks;if(!Pass)++Failures;
        UE_LOG(LogTemp,Display,TEXT("MINAGI FLEET TEST %d %s %s"),N,Label,Pass?TEXT("OK"):TEXT("FAIL"));
    };
    auto Photo=[&](const FString& Name)
    {
        if(T.Timing)return;
        FScreenshotRequest::RequestScreenshot(T.Root/(Name+TEXT(".png")),false,false);
    };
    auto PushKey=[&](FKey K,bool Down=true)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Down?IE_Pressed:IE_Released,
               Down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto Signal=[&](FSticks S,bool Sport=false)
    {
        FPacket P;P.Id=P.Session=0x7500000000000028ull;P.EdgeTX=true;
        P.Good=255;P.Count=8;P.ButtonCount=24;
        FCStringAnsi::Strcpy(P.Name,"MINAGI TEST AETR");
        const auto Map=FProfile::RadioMaster();
        P.Raw={0,0,-1,0,-1,T.Aux,Sport?1.f:-1.f,-1};
        for(int I=0;I<4;I++)P.Raw[Map.Axes[I].Channel]=Map.Source(I,S[I]);
        Rx.List.Count=1;Rx.List.Open=true;Rx.List.Device[0]=P;
        RadioPoll(PC,Dt);
    };
    if(N<0)
    {
        Signal({});
        if(N==-51)
        {
            RadioEnable(false);
            ResetFlight(11);
            const FVector Entry(0.,2142.,FMinagiHull::Radius);
            SetActorLocation(Entry);
            Velocity=FVector(140.,525.,-3700.);
            EnterWater(Entry,GetActorQuat());
            Drift(Dt);
            const FVector First=GetActorLocation();
            Check(First.Y>Entry.Y&&First.Z<Entry.Z&&First.Z>Entry.Z-13.&&Velocity.Z<0.,
                  TEXT("vertical impact preserves forward travel and resolves the waterline"));
            for(int TickIndex=0;TickIndex<234;++TickIndex)Drift(Dt);
            Check(Fall.GroundedWet&&FMath::Abs(GetActorLocation().Z-Basin->Bottom(GetActorLocation().X,GetActorLocation().Y)-9.)<.1,
                  TEXT("high speed dive stops at the bed"));
            for(double Sign:{-1.,1.})
            {
                FVector Pillar(Sign*185.5,2200.,-100.);
                FVector Point=Pillar+FVector(0.,-21.,0.);
                FVector Speed(25.,355.,-70.);
                Basin->SlidePastPiles(Point,Speed,9.);
                Check((Point-Pillar).Size()>=31.7&&Speed.Y<.01&&Speed.X>24.99&&Speed.Z==-70.,
                      TEXT("torii pile rejects inward travel while retaining slide"));
            }
            bool Rock=false;
            for(const auto& Stone:Basin->Gravel)
            {
                const auto P=Stone.Centre;
                if(Basin->Bottom(P.X,P.Y)>Basin->ShelfDepth(P.X,P.Y)+3.&&P.Z<-50.){Rock=true;break;}
            }
            Check(Rock,TEXT("submerged rocks raise the contact floor"));
            for(int I=0;I<FleetSize;++I)
            {
                SelectAircraft(I+1);
                for(int Site:{14,11})
                {
                    ResetFlight(Site);
                    FMinagiSticks Keys;Keys.Forward=1;
                    for(int TickIndex=0;TickIndex<245&&!Fall.Active();++TickIndex)
                    {
                        Fly(Keys,Dt);
                        if(TickIndex==4)Keys.Forward=0.f;
                        if(Site==11?GetActorLocation().Y>2415:Path>=17.8f)break;
                    }
                    UE_LOG(LogTemp,Display,TEXT("MINAGI FLEET keyboard type=%d spot=%d pos=%s path=%.2f contacts=%d"),
                           I,Site,*GetActorLocation().ToString(),Path,Contacts);
                    Check(!Fall.Active()&&!Contacts&&(Site==11?GetActorLocation().Y>2410:Path>17.7f),
                          Site==11?TEXT("keyboard gate traverse"):TEXT("keyboard station departure"));
                }
            }
            SelectAircraft(0);
        }
        if(N==-47)
        {
            Rx.Map=FProfile::RadioMaster();RadioEnable(true);
            for(int I=0;I<FleetSize;++I)
            {
                SelectAircraft(I+1);
                bool Clear=true;
                for(int J=1;J<=14;J++)
                {
                    ResetFlight(J);bool Wet=false;FHitResult Hit;
                    if(SweepCraft(Hit,Home,Home-FVector(0,0,.3),GetActorQuat(),Wet))
                    {
                        UE_LOG(LogTemp,Warning,TEXT("MINAGI FLEET start blocked type=%d start=%d"),I,J);
                        Clear=false;
                    }
                }
                Check(Clear,TEXT("14 starts clear"));
                ResetFlight(14);
                const auto Original=Rx.Setup;
                RadioEvent(31,1,-1);RadioEvent(32,-1,-1);RadioEvent(33,1,-1);RadioEvent(34,-1,-1);
                const auto Settings=WingSettings();
                Check(Settings.Mass>.68f&&Settings.Thrust<34.f&&Settings.RotorMs>31.f&&Settings.Drag<1.f&&
                      Rx.Setup.Mass==Original.Mass&&Rx.Setup.Thrust==Original.Thrust&&Rx.Setup.RotorMs==Original.RotorMs&&
                      Rx.Setup.Drag==Original.Drag,TEXT("independent airframe tuning"));
                RadioEvent(55,1,-1);
                Check(WingSettings().Mass==.68f&&WingSettings().Thrust==34.f&&WingSettings().Drag==1.f,TEXT("airframe reset"));
            }
            SelectAircraft(0);
        }
        if(N==-35)
        {
            ResetFlight(11);Home=FVector(9,1790,93);Heading=90;
            SetActorLocation(Home);RadioReset();
        }
        UpdateWeather(Dt);UpdateMirror(Dt);
        return;
    }
    if(N>=End)
    {
        const int J=N-End;
        if(!J)
        {
            Check(FFileHelper::SaveStringToFile(T.CSV,*(T.Root/TEXT("fleet.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("write trajectory"));
            Check(PrintAudio.Num()==End*1600&&FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(
                reinterpret_cast<const uint8*>(PrintAudio.GetData()),PrintAudio.Num()*4),*(T.Root/TEXT("mixer.f32"))),TEXT("stereo mix"));
            ShowMenu(PC,true);RadioSelectPage(0);Desk.Row=1;Rx.Notice=0;
        }
        if(J<16)
        {
            const int I=J/4;
            if(J%4==0)
            {
                RadioSelectPage(0);Desk.Row=1;Command(PC,1,1,332+I*75);Rx.Notice=0;
                Check(bWing&&WingType==I&&Wing.Kind==I&&bOnRoad,TEXT("direct menu selection"));
            }
            if(J%4==1)Photo(FString::Printf(TEXT("Menu%d"),I));
            if(J%4==2){RadioSelectPage(5);Rx.PhysicsPage=0;Desk.Row=1;}
            if(J%4==3)Photo(FString::Printf(TEXT("Specs%d"),I));
        }
        if(J==16)
        {
            RadioEvent(30,1,-1);Check(WingType==0,TEXT("airframe page wraps to trainer"));
            RadioEvent(30,-1,-1);Check(WingType==3,TEXT("airframe page wraps to pusher"));
            for(int I=0;I<FleetSize;++I)WingTune[I].Mass=.52f+.09f*I;
            Check(SavePreferences(),TEXT("save in test profile"));
            for(auto& Tune:WingTune)Tune={};
            WingType=1;ReadPreferences();
            bool Retained=WingType==3&&bChase;
            for(int I=0;I<FleetSize;++I)Retained&=FMath::Abs(WingTune[I].Mass-(.52f+.09f*I))<.0001f;
            Check(Retained,TEXT("reloaded four independent setups"));
            Check(SurfacesInput[Sail].Receiver==Rx.Packet.Id&&SurfacesInput[Sail].Channel==6,TEXT("surface switch restored for same device"));
            RadioSelectPage(0);Command(PC,1,1,253);
            Check(!bWing&&!ViewWing()&&!Fall.Active()&&CellCount()==6,TEXT("dry quad restored"));
            UE_LOG(LogTemp,Display,TEXT("MINAGI FLEET END checks=%d failed=%d frames=%d"),Checks,Failures,End);
            FPlatformMisc::RequestExitWithStatus(false,Failures?2:0);
        }
        UpdateWeather(Dt);UpdateMirror(Dt);return;
    }

    int Shot=0;
    while(N>=Cuts[Shot+1])++Shot;
    const int F=N-Cuts[Shot];
    if(F==0)
    {
        T.Wet=T.Cross=-1;
        if(Shot==1)
        {
            ResetFlight(11);Home=FVector(-495,849,93);Heading=-80;
            SetActorLocation(Home);RadioReset();
        }
        if(Shot>=2)
        {
            bChase=true;
            SelectAircraft(Shot==2?2:Shot-2);
            constexpr int Starts[]={11,11,11,14,11,10,10};
            ResetFlight(Starts[Shot]);
            T.Aux=-1;
            if(Shot==5)
            {
                RadioEvent(14,1,-1);
                Check(SurfacesInput[Sail].Channel==6&&Rx.Map.Boost==5&&Rx.Map.Mode==7&&Rx.Map.Reset==8&&Rx.Map.BodyRates(false),TEXT("free channel 6 and existing switches retained"));
            }
            if(!T.Quick)Atmos.Hour=Shot==5?1:0;
            ApplyWeather(false);
        }
    }
    auto During=[&](int A,int B){return F>=A&&F<B;};
    FSticks Sticks{};
    if(Shot<2)
    {
        float Thr=F<19?0.f:.324f;
        if(F>=24)
        {
            const float Cushion=float(Fade((82.-GetActorLocation().Z)/74.));
            Thr=Limit(.317f-.025f*Cushion+(-34.f-float(Velocity.Z))*.0013f,.225f,.353f);
        }
        Sticks={Thr,0,During(26,37)?.16f:0.f,Shot==1&&During(110,119)?.22f:0.f};
    }
    if(Shot==2)Sticks={F<28?0.f:F<54?.61f:.13f,0.f,During(44,105)?.82f:0.f,During(46,72)?.33f:0.f};
    if(Shot==3)Sticks={F<26?0.f:F<133?.62f:.515f,0.f,During(145,252)?-.172f:0.f,
                       During(128,157)?.57f:During(238,266)?-.57f:0.f};
    if(Shot==4)
    {
        Sticks={F<26?0.f:F<76?.61f:F<146?.3f:F<217?.46f:.442f,During(245,281)?-.16f:0.f,
                During(70,113)?.51f:During(232,315)?-.16f:0.f,
                During(231,264)?-.52f:During(307,338)?.52f:0.f};
        if(F==201||F==278)PushKey(EKeys::G);
        if(F==203||F==280)PushKey(EKeys::G,false);
    }
    if(Shot==5)
    {
        Sticks={F<26?0.f:F<115?.68f:0.f,.0f,During(136,189)?.085f:0.f,
                During(36,92)?-.54f:During(147,203)?.54f:0.f};
        T.Aux=F<232?-1.f:F<304?0.f:1.f;
    }
    if(Shot==6)
    {
        Sticks={F<26?0.f:F<145?.79f:.50f,.0f,
                During(129,212)?-.095f:0.f,During(102,121)?-.54f:During(192,211)?.54f:0.f};
    }
    if(Fall.Active())Sticks={};
    Signal(Sticks,Shot==6);
    auto S=ReadSticks(PC,Dt);
    Fly(S,Dt);
    UpdateWeather(Dt);UpdateMirror(Dt);
    RotorSound->PrintFrames(800,PrintAudio);

    // Optional diagnostic pass: show the exact same bed and trajectory
    // with water optics disabled. The normal flight and capture never use it.
    if(T.Raw&&Fall.Wet())Cam->PostProcessSettings.WeightedBlendables.Array.Reset();
    const auto P=GetActorLocation(),L=Cam->GetComponentLocation();
    const auto R=Cam->GetComponentRotation();
    if(Fall.Wet())
    {
        if(T.Wet<0)
        {
            T.Wet=F;T.Strike=Strike;
            Check(!Current&&!RotorSpeed(0)&&Submerge!=nullptr&&Contacts==1,TEXT("single water strike cuts motor"));
        }
        if(T.Cross<0&&L.Z<0.)T.Cross=F;
    }
    if(Shot==5&&(F==88||F==251||F==337))Check(Wing.LandingStep==(F==88?0:F==251?1:2),TEXT("radio spoiler step"));
    if(F==45&&Shot>=2)
        Check(bWing&&ViewWing()&&!bOnRoad&&Wing.Kind==WingType&&Rx.Flying()&&Wing.Speed>4,TEXT("radio release and chase camera"));
    if(N+1==Cuts[Shot+1])
    {
        UE_LOG(LogTemp,Display,TEXT("MINAGI FLEET shot=%d contact=%d cross=%d bodyZ=%.1f lensZ=%.1f path=%.2f pos=%s"),Shot,T.Wet,T.Cross,P.Z,L.Z,Path,*P.ToString());
        if(Shot<3)
        {
            Check(Fall.Wet()&&T.Wet>30&&T.Wet<T.Cross&&Fall.Stationary>=3.9&&T.Strike==Strike,TEXT("lens enters after hull, one splash"));
            Check(P.Z<0&&L.Z<0,TEXT("submerged body and lens"));
            if(Shot<2)Check(Fall.GroundedWet&&FMath::Abs(P.Z-Basin->Bottom(P.X,P.Y)-9.)<.1,TEXT("settled against local bottom"));
            else Check(ViewWing()&&(L-P).Size()>35,TEXT("chase remains attached under water"));
        }
        else
        {
            Check(!Fall.Active()&&!Contacts&&!bOnRoad&&Path>20,TEXT("unbroken airframe route"));
            if(HasDevices())Check(Wing.LandingStep==2&&Wing.Devices>.89,TEXT("three stage surfaces"));
            if(WingType==Sail)Check(Wing.Fold>.94&&RotorSpeed(0)<10,TEXT("prop folded on glide"));
        }
    }
    T.CSV+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%.4f,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.4f,%.3f,%.4f,%.3f,%.3f,%.1f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.3f,%.4f,%.4f,%d,%d,%u,%.3f,%.4f,%d,%d,%.3f,%.4f\n"),
        N,Shot,F,bWing?WingType+1:0,int(Fall.Phase),Fall.Stationary,int(Fall.GroundedWet),
        P.X,P.Y,P.Z,L.X,L.Y,L.Z,Bank,Pitch,Heading,R.Roll,R.Pitch,R.Yaw,Velocity.Size()*.01,Wing.Speed,
        Acro.RollRate,Velocity.Z,Volts(),Current,RotorSpeed(0),Rx.Live[0],Rx.Live[3],Rx.Live[2],Rx.Live[1],
        Wing.LeftDeg,Wing.RightDeg,Wing.ElevatorDeg,Wing.RudderDeg,Wing.Devices,Wing.Fold,Wing.LandingStep,
        Contacts,Strike,Path,Basin->Bottom(P.X,P.Y),int(Wing.Stalled),int(PC->PlayerCameraManager->bGameCameraCutThisFrame),Wing.LoadFactor,Elapsed);
    if(T.Quick&&N+1==Cuts[3])
    {
        Check(FFileHelper::SaveStringToFile(T.CSV,*(T.Root/TEXT("fleet.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("diagnostic log"));
        UE_LOG(LogTemp,Display,TEXT("MINAGI DIP END checks=%d failed=%d frames=%d"),Checks,Failures,N+1);
        FPlatformMisc::RequestExitWithStatus(false,Failures?2:0);
        return;
    }
    if(bFleetCapture||(F%40==0)||F==5||F==28||F==Cuts[Shot+1]-Cuts[Shot]-1||
       (T.Wet>=0&&F<=T.Wet+95&&((F-T.Wet)%5==0||FMath::Abs(L.Z)<7.)))
        Photo(FString::Printf(TEXT("Frame%04d"),N));
}
