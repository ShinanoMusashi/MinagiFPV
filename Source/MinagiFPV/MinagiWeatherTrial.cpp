#include "MinagiPilot.h"
#include "MinagiHull.h"
#include "MinagiAudio.h"
#include "ProceduralMeshComponent.h"
#include "InputKeyEventArgs.h"
#include "DynamicRHI.h"
#include "Camera/CameraComponent.h"
#include "Components/SkyLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

struct FMinagiClimateTest
{
    struct FShot
    {
        FString File;
        int W,T;
        FVector At;
        FRotator Rotation;
        float FOV;
        bool Filter,Hud;
        float Glass;
    };
    TArray<FShot> Frames;
    FString Folder;
    int Elapsed=0,Index=0;
    bool Close=false;
    FString Record,SwitchLog;
    double B0=0;
    float LowRPM=0;
    int WarmCount=0;
    FVector Freeze=FVector::ZeroVector;
    void List(const FString& Where)
    {
        Folder=FPaths::ConvertRelativePathToFull(Where);
        IFileManager::Get().MakeDirectory(*Folder,true);
        FString Only;
        FParse::Value(FCommandLine::Get(),TEXT("WeatherOnly="),Only,false);
        auto Add=[&](FString Tag,int W,int T,FVector P,FVector Target,float FOV=94.f,bool Filter=false,bool Hud=false,float Lens=1.f)
        {
            if(!Only.IsEmpty()&&!Only.Contains(TEXT(",")+Tag+TEXT(","))&&!Only.Equals(Tag))return;
            Frames.Add({Tag,W,T,P,(Target-P).Rotation(),FOV,Filter,Hud,Lens});
        };
        Add(TEXT("Start"),0,0,{-548,-267,166.05},{350,171,255},106,true,true);
        Add(TEXT("Road"),0,0,{-548,-267,166.05},{350,171,255},106);
        for(int W=0;W<3;W++)for(int T=0;T<3;T++)
        {
            const FString Id=FString::Printf(TEXT("%d%d"),W,T);
            Add(TEXT("Lake")+Id,W,T,{0,-212,297},{34,2192,331},79);
            Add(TEXT("Garden")+Id,W,T,{-790,-1988,721},{-800,-2721,915},76);
            Add(TEXT("Station")+Id,W,T,{-820,525,372},{4,-448,281},75);
            Add(TEXT("Door")+Id,W,T,{0,-648,285},{0,2200,215},88);
        }
        Add(TEXT("Focus"),0,0,{-743,-259,172},{9,303,279},106);
        Add(TEXT("Approach"),0,1,{-608,-260,233},{4,404,252},96);
        Add(TEXT("Platform"),1,0,{-547,-267,174},{620,-279,204},88);
        Add(TEXT("InsideRain"),1,0,{15,-618,249},{35,2104,214},112);
        Add(TEXT("SnowStorm"),2,0,{-405,-280,291},{481,-362,270},94);
        Add(TEXT("CedarSnow"),2,1,{-779,-1624,609},{-818,-2684,830},76);
        Add(TEXT("Solar"),0,0,{-985,1213,544},{-1765,1112,1284},85);
        Add(TEXT("Glint"),0,0,{-1342,774,274},{-2078,664,656},96);
        Add(TEXT("Sunset"),0,1,{171,38,143},{539,2117,254},78);
        Add(TEXT("Moon"),0,2,{45,87,144},{-370,2019,544},71);
        Add(TEXT("Stars"),0,2,{0,775,219},{355,1738,943},95);
        Add(TEXT("Fireflies"),0,2,{304,-231,206},{815,-496,253},76);
        Add(TEXT("Hall"),0,2,{-735,-2248,822},{-815,-2727,896},94);
        Add(TEXT("Lamp"),0,2,{-684,-2378,835},{-605,-2543,850},63);
        Add(TEXT("SnowLamp"),2,2,{-684,-2378,835},{-605,-2543,850},63);
        Add(TEXT("GardenSnow"),2,0,{-786,-2042,711},{-803,-2633,883},88);
        Add(TEXT("Storm"),1,0,{-522,-262,226},{621,-281,198},106,true,true);
        Add(TEXT("Glass"),1,0,{0,458,197},{0,2200,182},95);
        Add(TEXT("DryLens"),1,0,{0,458,197},{0,2200,182},95,false,false,0);
        Add(TEXT("Pool"),1,0,{-454,-255,192},{157,-303,128},81,false,false,.35);
        Add(TEXT("PoolClose"),1,0,{533,-247,187},{628,-314,132},76,false,false,0);
        Add(TEXT("Ripple"),1,0,{51,1964,88},{169,2194,-11},75,false,false,.19);
        Add(TEXT("Shore"),1,0,{45,465,106},{76,810,-99},75,false,false,0);
        Add(TEXT("Gate"),2,0,{-238,1645,388},{10,2200,353},76);
        Add(TEXT("Ice"),2,0,{304,2042,501},{43,2208,448},73);
        Add(TEXT("Roof"),2,0,{-561,77,596},{-8,-417,399},75);
        Add(TEXT("Temple"),2,0,{-346,-1986,1254},{-848,-2831,1008},71);
        Add(TEXT("Bough"),2,0,{71,-65,422},{718,-621,430},78);
        Add(TEXT("Paving"),2,0,{206,-231,237},{751,-276,162},98);
        Add(TEXT("NightFPV"),0,2,{142,-209,239},{-17,2200,231},106,true,true);
        Add(TEXT("SnowFPV"),2,1,{-820,525,372},{4,-448,281},106,true,true);
    }
};
void AMinagiPilot::WeatherTrial(APlayerController* PC,float Dt)
{
    if(!ClimateTest)
    {
        ClimateTest=MakeShared<FMinagiClimateTest>();
        ClimateTest->List(FPaths::ProjectDir()/TEXT("Proof")/FPaths::MakeValidFileName(Variant));
    }
    auto& A=*ClimateTest;
    if(FParse::Param(FCommandLine::Get(),TEXT("WeatherCheck"))){CheckSky(PC);return;}
    if(bClimateFilm||bClimateBench){SkyTrip(PC,Dt);return;}
    if(A.Index>=A.Frames.Num())
    {
        if(++A.Elapsed>9&&!A.Close)
        {
            A.Close=true;
            UE_LOG(LogTemp,Display,TEXT("WEATHER VIEWS END %d"),A.Index);
            FPlatformMisc::RequestExitWithStatus(false,A.Index==0?1:0);
        }
        return;
    }
    const auto& Shot=A.Frames[A.Index];
    if(A.Elapsed==0)
    {
        Atmos.Weather=Shot.W;Atmos.Hour=Shot.T;Atmos.Glass=Shot.Glass;
        bFiltered=Shot.Filter;bShowOSD=Shot.Hud;ViewFov=Shot.FOV;Cam->SetFieldOfView(ViewFov);
        if(Shot.File==TEXT("Start")||Shot.File==TEXT("Road"))ResetFlight(14);
        else
        {
            bOnRoad=false;
            Heading=Shot.Rotation.Yaw;Pitch=Shot.Rotation.Pitch;Bank=0;
            SetActorLocationAndRotation(Shot.At,Shot.Rotation);
            PC->SetControlRotation(Shot.Rotation);
        }
        WorldSky->WetLens=Atmos.Shelter(GetActorLocation())*float(Atmos.Rain());
        WorldSky->Seconds=8.104;WorldSky->Advection=FVector2D(412,-139);WorldSky->LensTravel=FVector2D::ZeroVector;
        ApplyWeather();UpdateMirror(0,true);
        if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
    UpdateWeather(1.f/60.f);UpdateMirror(1.f/60.f);
    const int Hold=A.Index==0?60:27;
    if(A.Elapsed==Hold)
    {
        FScreenshotRequest::RequestScreenshot(A.Folder/(Shot.File+TEXT(".png")),false,false);
        const auto LightSH=WorldSky->Fill->GetIrradianceEnvironmentMap();
        UE_LOG(LogTemp,Display,TEXT("WEATHER VIEW %s %.6f %.6f %.6f"),*Shot.File,LightSH.R.V[0],LightSH.G.V[0],LightSH.B.V[0]);
    }
    if(++A.Elapsed>Hold+3){A.Elapsed=0;A.Index++;}
}

void AMinagiPilot::CheckSky(APlayerController* PC)
{
    auto& A=*ClimateTest;
    constexpr float Dt=1.f/60.f;
    const int N=FrameCount++-45;
    auto Check=[&](bool Good,const TCHAR* Name)
    {
        ++Checks;Failures+=!Good;
        UE_LOG(LogTemp,Display,TEXT("WEATHER QA %s %s [%d]"),Good?TEXT("OK"):TEXT("FAIL"),Name,N);
    };
    auto Key=[&](FKey K,bool On=true){
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,On?IE_Pressed:IE_Released,On?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto Photo=[&](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(A.Folder/(FString(Name)+TEXT(".png")),false,false);};
    auto Click=[&](double X,double Y){TrialCursor=FVector2D(X,Y);Key(EKeys::LeftMouseButton);};
    if(N==0)
    {
        Check(bOnRoad&&Spot==14&&GetActorLocation().Equals(Home,.001)&&Velocity.IsNearlyZero()&&!Current,TEXT("ground initial position"));
        const float Gap=Hull->DistanceDown(FVector3f(Home),20)-FMinagiHull::Radius;
        Check(Gap>=0&&Gap<.125f,TEXT("hull rests within 1.25mm of deck"));
        Check(bAudible&&bFieldAvailable,TEXT("offline mixer loaded"));
        TSet<const FTexture*> Probes;
        for(const auto& Light:WorldSky->Skylights)if(Light.IsValid()&&Light->GetProcessedSkyTexture())Probes.Add(Light->GetProcessedSkyTexture());
        Check(Probes.Num()==9,TEXT("nine independent cached sky maps"));
        // Nine texture handles alone do not prove the initial render kept
        // the right irradiance. Validate actual low-frequency light energy.
        FVector3f Sky[9]{};
        for(int Slot=0;Slot<9;++Slot)
        {
            if(auto* Light=WorldSky->Skylights[Slot].Get())
            {
                const auto SH=Light->GetIrradianceEnvironmentMap();
                Sky[Slot]=FVector3f(SH.R.V[0],SH.G.V[0],SH.B.V[0]);
            }
        }
        Check(Sky[0].Y>1.f&&Sky[0].Z>Sky[0].X&&Sky[1].X>1.8f*Sky[1].Y,TEXT("cool open morning and warm sunset probes"));
        Check(Sky[3].Y<Sky[0].Y*.8f&&Sky[6].Y>Sky[3].Y*1.25f,TEXT("rain overcast darker than clear or snow"));
        for(int Day=0;Day<9;Day+=3)
        {
            const auto& Moon=Sky[Day+2];
            Check(Moon.Z>Moon.X*1.5f&&Moon.X>.01f&&Moon.Y<Sky[Day+1].Y*.65f&&Sky[Day+1].Y<Sky[Day].Y*.83f,TEXT("night blue and dimmer than dusk, dusk dimmer than morning"));
        }
        FMinagiWeather Lens;
        Lens.Seconds=3600;
        Lens.StepGlass(1.,FVector2D(0,1),0.f);
        const auto Start=Lens.LensTravel;
        Lens.StepGlass(0.,FVector2D(-1,0),1.f);
        Check(Start.Equals(Lens.LensTravel,1.e-7),TEXT("throttle alone never jumps the lens after a long flight"));
        Lens.StepGlass(Dt,FVector2D(-1,0),1.f);
        Check(FMath::IsNearlyEqual(Lens.LensTravel.Y,Start.Y,1.e-7)&&Lens.LensTravel.X<0&&Lens.LensTravel.X>-.01,TEXT("bank steers running droplets continuously"));
        Lens.StepGlass(1.,FVector2D(0,-1),0.f);
        Check(FMath::Abs(Lens.LensTravel.Y)<1.e-7,TEXT("inverted flight reverses droplet travel"));
        Key(EKeys::W);
    }
    if(N==18)
    {
        Key(EKeys::W,false);
        Check(!Contacts&&bOnRoad&&!RotorSpeed(0)&&!TimeAir&&GetActorLocation().Equals(Home),TEXT("no sliding before takeoff"));
        Check(FMath::Abs(Pitch-5.5f)<.05f&&FMath::Abs(Heading-37.f)<.05f,TEXT("launch view holds despite capture warp"));
        Photo(TEXT("Ground"));
    }
    if(N==19)Key(EKeys::Left);
    if(N==21){Key(EKeys::Left,false);Check(Heading<36.f,TEXT("ground look enabled"));Key(EKeys::Y);}
    if(N==23){Key(EKeys::Y,false);Check(Atmos.Weather==1,TEXT("weather quick key"));}
    if(N==36)Key(EKeys::O);
    if(N==38){Key(EKeys::O,false);Check(Atmos.Hour==1&&Atmos.Weather==1,TEXT("time quick key"));}
    if(N==50)Key(EKeys::Tab);
    if(N==52){Key(EKeys::Tab,false);Click(849,51);}
    if(N==54){Key(EKeys::LeftMouseButton,false);Check(bGuide&&Desk.Page==6,TEXT("tab entry"));}
    if(N>=56&&N<92)
    {
        const int Cell=(N-56)/4;
        if(N%4==0)Click(161+(Cell%3)*168,195+(Cell/3)*96);
        if(N%4==2)
        {
            Key(EKeys::LeftMouseButton,false);
            Check(Atmos.Hour==Cell%3&&Atmos.Weather==Cell/3&&bOnRoad,TEXT("weather grid pointer"));
            int Visible=0;
            for(const auto& Light:WorldSky->Skylights)Visible+=Light.IsValid()&&Light->IsVisible();
            Check(Visible==1&&WorldSky->Skylights[Cell].Get()==WorldSky->Fill.Get()&&WorldSky->Fill->IsVisible(),TEXT("only selected sky light is active"));
            Check(WorldSky->Load->IsVisible()==Atmos.Snow()&&WorldSky->Paper->IsVisible()==(Atmos.Hour!=0),TEXT("powder and lantern visibility"));
        }
    }
    if(N==94)Click(790,251);
    if(N==96){Check(!Atmos.Glass,TEXT("wet optics zero"));TrialCursor.X=931;}
    if(N==98){Key(EKeys::LeftMouseButton,false);Check(Atmos.Glass>1.f,TEXT("wet optics drag"));}
    if(N==102)Key(EKeys::K);
    if(N==105)
    {
        Key(EKeys::K,false);Check(Desk.Saved,TEXT("preferences written to test slot"));
        const float Seen=Atmos.Glass;
        Atmos={};ReadPreferences();
        Check(Atmos.Hour==2&&Atmos.Weather==2&&FMath::IsNearlyEqual(Seen,Atmos.Glass,.001f),TEXT("weather preference roundtrip"));
        Photo(TEXT("Menu"));
    }
    if(N==115)Key(EKeys::Q);
    if(N==117){Key(EKeys::Q,false);Check(Desk.Page==5,TEXT("physics tab"));Key(EKeys::E);}
    if(N==119){Key(EKeys::E,false);Check(Desk.Page==6,TEXT("back from physics"));}
    if(N==120)Key(EKeys::D);
    if(N==122){Key(EKeys::D,false);Check(Atmos.Hour==0&&Atmos.Weather==2,TEXT("keyboard wraps time"));}
    if(N==124)Key(EKeys::W);
    if(N==126){Key(EKeys::W,false);Check(Atmos.Hour==0&&Atmos.Rain(),TEXT("keyboard weather"));}
    if(N==138)Photo(TEXT("MenuRain"));
    if(N==144)Click(812,492);
    if(N==146)
    {
        Key(EKeys::LeftMouseButton,false);Check(bOnRoad&&!bGuide&&!TimeAir&&Spot==14,TEXT("return to launch button"));
        Key(EKeys::SpaceBar);
    }
    if(N==186)
    {
        Key(EKeys::SpaceBar,false);Check(!bOnRoad&&!Contacts&&GetActorLocation().Z>Home.Z+80.,TEXT("keyboard liftoff"));
        Photo(TEXT("LaunchRain"));
    }
    if(N==194)Key(EKeys::R);
    if(N==196)
    {
        Key(EKeys::R,false);Check(bOnRoad&&Atmos.Rain()&&!TimeAir&&!Current,TEXT("restart keeps weather and stops motors"));Key(EKeys::P);
    }
    if(N==199){Key(EKeys::P,false);Key(EKeys::SpaceBar);}
    if(N==237)
    {
        Key(EKeys::SpaceBar,false);
        Check(bSports&&!bOnRoad&&!Contacts&&!Fall.Active()&&GetActorLocation().Z>Home.Z+90,TEXT("sports road launch"));
        Key(EKeys::L);
    }
    if(N==240){Key(EKeys::L,false);Check(Spot==10&&!bOnRoad,TEXT("manual lake practice"));Key(EKeys::Home);}
    if(N==244)
    {
        Key(EKeys::Home,false);Check(bOnRoad&&Spot==14,TEXT("home button"));Key(EKeys::Backslash);
    }
    if(N==246)
    {
        Key(EKeys::Backslash,false);Check(bGuide&&Desk.Page==6,TEXT("weather menu shortcut"));
        Key(EKeys::Escape);
    }
    if(N==248)
    {
        Key(EKeys::Escape,false);Check(!bGuide,TEXT("close panel"));
        Atmos={};ApplyWeather();
    }
    // Ground liftoff via the real transmitter path with a synthetic calibrated
    // Mode 2 packet. This script never opens or writes to the physical HID.
    if(N==254||N==370)
    {
        RadioEnable(false);SetSport(N==370);ResetFlight(14);
        MinagiRX::FPacket Z;
        Z.Id=Z.Session=0x7500000000000026ull;Z.EdgeTX=true;Z.Count=8;Z.Good=255;
        Z.Raw={0,0,1,0,-1,-1,-1,-1};
        Rx.List.Count=1;Rx.List.Device[0]=Z;RadioDevice(Z);
        Check(Rx.Map.BottomThrottle(bSports),TEXT("Zorro direct CH3 in both stock modes"));
        RadioEnable(true);
    }
    if(N>=254&&N<485)
    {
        const int I=(N>=370)?N-370:N-254;
        // High and middle must both stay locked. Then run the motors at
        // low stick without lifting, take off below halfway and cut power.
        const float Stick=I<12?1.f:I<30?.5f:I<48?0.f:I<58?.05f:I<68?.2f:I<88?.44f:0.f;
        Rx.List.Device[0].DecodeEdge(2,FMath::RoundToInt(Stick*2047.f));
        RadioPoll(PC,Dt);
        if(I==28)Check(!Rx.Flying()&&bOnRoad&&!Current&&GetActorLocation().Equals(Home,.001),TEXT("high or mid cannot unlock"));
        if(I==47)Check(PadPowered()&&!TimeAir&&!Current&&!RotorSpeed(0),TEXT("bottom unlocks at zero RPM"));
        if(I==57||I==67)
        {
            UE_LOG(LogTemp,Display,TEXT("PAD RUNUP sports=%d ch3=%.3f rpm=%.0f amps=%.2f support=%.3f"),int(bSports),Rx.Live[0],RotorSpeed(0),Current,Rx.Plant.Support);
            Check(PadPowered()&&!TimeAir&&Current>0&&MotorAmps(0)>0&&RotorSpeed(0)>0&&
                GetActorLocation().Equals(Home,.001)&&!Contacts,TEXT("sub-hover motors live without motion"));
            if(I==57)ClimateTest->LowRPM=RotorSpeed(0);
            else
            {
                Check(RotorSpeed(0)>ClimateTest->LowRPM,TEXT("RPM increases between 5 and 20 percent"));
                Photo(bSports?TEXT("AcroRunUp"):TEXT("AngleRunUp"));
            }
        }
        if(I==94||I==111)
        {
            UE_LOG(LogTemp,Display,TEXT("PAD CUT sports=%d dt=%.3f support=%.3f vz=%.3f m/s"),int(bSports),(I-88)/60.,Rx.Plant.Support,Velocity.Z*.01);
            if(I==94)Check(Velocity.Z>0&&Rx.Plant.Acceleration.Z<-6.,TEXT("cut decelerates without cancelling upward momentum"));
            else Check(!Rx.Plant.VerticalHold&&Rx.Plant.Support<.1&&Velocity.Z<0,TEXT("cut throttle loses height in both modes"));
        }
        if(I==87)
        {
            UE_LOG(LogTemp,Display,TEXT("WEATHER STICKS mode=%d state=%d z=%.2f speed=%.2f throttle=%.2f contacts=%d"),int(bSports),int(Rx.Phase),GetActorLocation().Z,Velocity.Z,Rx.Live[0],Contacts);
            Check(Rx.Flying()&&!bOnRoad&&!Fall.Active()&&GetActorLocation().Z>Home.Z+7&&Contacts==0,TEXT("Mode 2 stick liftoff"));
            Photo(bSports?TEXT("AcroPad"):TEXT("AnglePad"));
        }
    }
    if(N==485){RadioEnable(false);Rx.List={};RadioDevice({});SetSport(false);ResetFlight(14);Atmos.Weather=1;ApplyWeather();}
    if(N==538){Check(WorldSky->WetLens>.91f,TEXT("lens wet in open"));ResetFlight(2);}
    if(N==738)
    {
        Check(WorldSky->WetLens<.31f,TEXT("rain clears under station roof"));
        Photo(TEXT("UnderRoof"));
    }
    if(N==745)
    {
        UE_LOG(LogTemp,Display,TEXT("WEATHER CHECK END checks=%d failed=%d"),Checks,Failures);
        FPlatformMisc::RequestExitWithStatus(false,Failures?2:0);
    }
    auto S=ReadSticks(PC,Dt);
    if(!bGuide)Fly(S,Dt);else DriveRotors();
    UpdateWeather(Dt);UpdateMirror(Dt);
}
#include "WeatherTrip.inl"
