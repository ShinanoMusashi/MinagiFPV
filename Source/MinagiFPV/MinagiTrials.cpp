#include "MinagiPilot.h"
#include "MinagiAudio.h"
#include "MinagiHull.h"
#include "MinagiWash.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "DynamicRHI.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

struct FMinagiSportTrial
{
    FString Root,Data;
    float Last=0; bool Crossed=false;
    int Count=0;
    FVector Hold=FVector::ZeroVector;
    FQuat Quat=FQuat::Identity;
};

void AMinagiPilot::SportTest(APlayerController* PC)
{
    if(!Trial)
    {
        Trial=MakeShared<FMinagiSportTrial>();
        Trial->Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Proof")/(Variant.IsEmpty()?TEXT("Test24"):FPaths::MakeValidFileName(Variant)));
        IFileManager::Get().MakeDirectory(*Trial->Root,true);
    }
    auto& Run=*Trial;
    constexpr float Dt=1.f/60;
    const int N=FrameCount++-52;
    auto Photo=[&](const FString& Name){FScreenshotRequest::RequestScreenshot(Run.Root/(Name+TEXT(".png")),false,false);};
    if(N<0)
    {
        Fly(FMinagiSticks{},Dt);UpdateMirror(Dt);
        if(N==-12&&Spot==14&&bOnRoad&&!bSportFilm&&!bSportPerf&&!bSportSample)Photo(TEXT("Practice"));
        return;
    }

    const auto Check=[&](bool OK,const TCHAR* Label)
    {
        ++Checks;
        if(!OK)++Failures;
        UE_LOG(LogTemp,Display,TEXT("MINAGI TRIAL %s %s"),Label,OK?TEXT("OK"):TEXT("FAIL"));
    };
    const auto Launch=[&](FVector P,float Yaw,float Tilt)
    {
        ResetFlight(10);
        SetActorLocationAndRotation(P,FRotator(Tilt,Yaw,0));
        Home=P; Heading=YawAim=Yaw; Pitch=Nose=PitchAim=Tilt;
        Acro.Aim=GetActorQuat();
        UpdateMirror(0,true);
    };
    const auto Key=[&](const FKey& K,bool Press=true)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Press?IE_Pressed:IE_Released,Press?1.f:0.f,false,FPlatformTime::Cycles64()));
    };

    if(!bSportFilm&&!bSportSample&&!bSportPerf)
    {
        // Drive actual PlayerController bindings first. No writes to the user's
        // preferences, even if this runs alongside a game already in progress.
        if(N==0&&FParse::Param(FCommandLine::Get(),TEXT("SportPractice")))
        {
            Check(bSports&&Spot==14&&bOnRoad&&Velocity.IsNearlyZero()&&!TimeAir&&bShowOSD&&bHints&&!bMotors,TEXT("sports launcher actual ground defaults"));
            SetSport(false);bHints=false;ResetFlight(2);
        }
        FMinagiSticks S=ReadSticks(PC,Dt);
        // Isolate this keyboard take from unrelated desktop mouse motion.
        // The ordinary -MinagiCheck separately exercises mouse input.
        S.Tilt=S.Yaw=0;
        if(!bGuide)Fly(S,Dt);else DriveRotors();
        UpdateMirror(Dt);
        if(N==0){Run.Hold=GetActorLocation();Key(EKeys::Tab);}
        if(N==2)
        {
            Check(bGuide&&!bSports&&PC->bShowMouseCursor,TEXT("tab opens pause in normal"));
            Key(EKeys::Tab,false);Photo(TEXT("Normal"));
        }
        if(N==4)Key(EKeys::D);
        if(N==7)
        {
            Check(bSports&&bCourse&&bGuide&&Run.Hold.Equals(GetActorLocation(),.01),TEXT("menu sports, paused position"));
            Key(EKeys::D,false);Photo(TEXT("Sports"));
        }
        if(N==9)Key(EKeys::E);
        if(N==11){Key(EKeys::E,false);Key(EKeys::Right);}
        if(N==13)
        {
            Check(Desk.Page==1&&ViewFov==108&&Cam->FieldOfView==108,TEXT("display and live FOV"));
            Key(EKeys::Right,false);Photo(TEXT("View"));
        }
        if(N==14)Key(EKeys::E);
        if(N==16){Key(EKeys::E,false);Key(EKeys::A);}
        if(N==18)
        {
            Check(Desk.Page==2&&FMath::IsNearlyEqual(Master,.95f),TEXT("audio master trim"));
            Key(EKeys::A,false);Key(EKeys::K);Photo(TEXT("Sound"));
        }
        if(N==20)
        {
            Key(EKeys::K,false);
            bSports=false;ViewFov=94;Master=.3f;
            ReadPreferences();
            Check(Desk.Saved&&bSports&&bCourse&&ViewFov==108&&FMath::IsNearlyEqual(Master,.95f),TEXT("settings persist in test slot"));
            Command(PC,21,0);Command(PC,0,-1);
            Master=1;Key(EKeys::Escape);
        }
        if(N==22)
        {
            Check(!bGuide&&!PC->bShowMouseCursor&&ViewFov==106,TEXT("escape resumes with capture"));
            Key(EKeys::Escape,false);Key(EKeys::L);
        }
        if(N==24){Key(EKeys::L,false);Key(EKeys::X);}
        if(N==26){Key(EKeys::X,false);Check(Spot==10&&Acro.Move==EMinagiMove::Invert,TEXT("L and X bindings"));}
        if(N==42)Photo(TEXT("Halfway"));
        if(N==65)
        {
            Check(GetActorUpVector().Z<-.96&&!Fall.Active(),TEXT("X leaves craft inverted"));
            Photo(TEXT("Inverted"));Run.Hold=GetActorLocation();Key(EKeys::W);
        }
        if(N==91)
        {
            Check(GetActorUpVector().Z<-.90&&FVector::Dist(Run.Hold,GetActorLocation())>210,TEXT("travels inverted"));
            Key(EKeys::W,false);Key(EKeys::P);
        }
        if(N==94)
        {
            Check(!bSports&&Acro.Release>0&&GetActorUpVector().Z<-.82&&!bCourse,TEXT("P begins return without snap"));
            Key(EKeys::P,false);
        }
        if(N==130)
        {
            Check(!bSports&&GetActorUpVector().Z>.94,TEXT("normal auto-upright"));
            Key(EKeys::P);Key(EKeys::L);
        }
        if(N==132)
        {
            Key(EKeys::P,false);Key(EKeys::L,false);
            Run.Quat=Acro.Aim;Run.Crossed=false;Key(EKeys::Z);
        }
        if(N==134)Key(EKeys::Z,false);
        if(N>=130&&N<=285&&N%12==0)
            UE_LOG(LogTemp,Display,TEXT("MINAGI ARC n=%d up=%.4f frame=%s pitch=%.2f yaw=%.2f"),N,GetActorUpVector().Z,*Acro.Aim.Rotator().ToString(),S.Tilt,S.Yaw);
        if(N>=133&&N<=205&&GetActorUpVector().Z<-.92f)Run.Crossed=true;
        if(N==205)
        {
            UE_LOG(LogTemp,Display,TEXT("MINAGI REV crossed=%d base=%s end=%s delta=%.7f slot=%d move=%d duration=%.3f max=%.1f"),int(Run.Crossed),*Run.Quat.Rotator().ToString(),*Acro.Aim.Rotator().ToString(),Acro.Aim.AngularDistance(Run.Quat),int(bSports),int(Acro.Move),Acro.Duration,RollLimit);
            Check(Run.Crossed&&Acro.Aim.AngularDistance(Run.Quat)<.0002,TEXT("Z complete 360"));
            Key(EKeys::G); Run.Crossed=false;
        }
        if(N==208)Key(EKeys::G,false);
        if(N>207&&N<285&&GetActorUpVector().Z<-.92f)Run.Crossed=true;
        if(N==285)
        {
            UE_LOG(LogTemp,Display,TEXT("MINAGI REV crossed=%d base=%s end=%s delta=%.7f slot=%d move=%d duration=%.3f max=%.1f"),int(Run.Crossed),*Run.Quat.Rotator().ToString(),*Acro.Aim.Rotator().ToString(),Acro.Aim.AngularDistance(Run.Quat),int(bSports),int(Acro.Move),Acro.Duration,RollLimit);
            Check(Run.Crossed&&Acro.Aim.AngularDistance(Run.Quat)<.0002,TEXT("G crosses vertical twice and recovers"));
            Key(EKeys::Q);
        }
        if(N==301)
        {
            Check(Acro.RollRate<-360&&Bank<-43,TEXT("Q left roll"));Key(EKeys::Q,false);Key(EKeys::E);
        }
        if(N==328)
        {
            Check(Acro.RollRate>390&&Bank>22,TEXT("E reverse"));Key(EKeys::E,false);Key(EKeys::C);
        }
        if(N==331)Key(EKeys::C,false);
        if(N==364)
        {
            Check(GetActorUpVector().Z>.997&&Velocity.Size()<35,TEXT("C level and brake"));
            Key(EKeys::SpaceBar);Key(EKeys::LeftShift);
        }
        if(N==400)
        {
            Check(Velocity.Z>1900&&Acro.Punch&&Current>30,TEXT("shift space punch"));
            Key(EKeys::SpaceBar,false);Key(EKeys::LeftShift,false);Photo(TEXT("Punch"));
        }
        if(N==404)
        {
            Launch(FVector(1530,245,420),-90,0);
            Key(EKeys::W);
        }
        if(N==460)
        {
            Check(Fall.Phase==EMinagiPhase::Fall&&Fall.Material==EMinagiSurface::Pole&&Current==0,TEXT("pole crash cuts motors"));
            Key(EKeys::W,false);Photo(TEXT("Tumble"));
        }
        if(N==521)
        {
            Check(Fall.Stopped()&&Fall.Revolutions>.53&&GetActorLocation().Z<Fall.First.Z-80&&Velocity.Size()==0,TEXT("pole tumble drops and settles"));
            Photo(TEXT("Rest"));Key(EKeys::R);
        }
        if(N==526)
        {
            Check(!Fall.Active()&&Current>0&&Spot==10&&GetActorLocation().Equals(Home,1),TEXT("R rearms"));
            Key(EKeys::R,false);
            Launch(FVector(745,96,415),-90,-4);
            Key(EKeys::W);Key(EKeys::LeftShift);
        }
        if(N==561){Key(EKeys::W,false);Key(EKeys::LeftShift,false);Photo(TEXT("Tree"));}
        if(N==684)
        {
            Check(Fall.Material==EMinagiSurface::Tree&&Fall.Stopped()&&Fall.Revolutions>.44,TEXT("camphor contact, fall and rest"));
            UE_LOG(LogTemp,Display,TEXT("MINAGI TRICK tree, phase=%d material=%d speed=%.2f rolls=%.2f bounces=%d final %s"),
                int(Fall.Phase),int(Fall.Material),Fall.Speed,Fall.Revolutions,Fall.Bounces,*GetActorLocation().ToString());
            ResetFlight(3);Key(EKeys::LeftControl);bAutoReset=true;
        }
        if(N>=717&&N<=891&&(N%30==0||N==730||N==736))
        {
            UE_LOG(LogTemp,Display,TEXT("MINAGI DIVE n=%d wet=%d t=%.3f z=%.2f vz=%.2f material=%d passes=%d"),
                N,int(Fall.Wet()),Fall.Stationary,GetActorLocation().Z,Velocity.Z,int(Submerge!=nullptr),Cam->PostProcessSettings.WeightedBlendables.Array.Num());
            if(N!=730)Photo(FString::Printf(TEXT("Under%03d"),N));
        }
        if(N==730)
        {
            Check(Fall.Phase==EMinagiPhase::Water&&Current==0,TEXT("high speed water strike"));
            Key(EKeys::LeftControl,false);Photo(TEXT("Water"));
        }
        if(N==891)
        {
            Check(Fall.Wet()&&GetActorLocation().Z<-160,TEXT("camera sinks through lake during fade"));
            for(int K=0;K<160&&Fall.Wet();K++)Drift(1.f/60.f);
            Check(!Fall.Active()&&Spot==3&&GetActorLocation().Equals(Home,1),TEXT("delayed automatic reset"));
            bAutoReset=false;
        }
        if(N==894)
        {
            const auto Probe=[&](FVector A,FVector B,EMinagiSurface Type,const TCHAR* Label)
            {
                FHitResult Hit;
                bool Found=Hull->Sweep(Hit,A,B);
                UE_LOG(LogTemp,Display,TEXT("MINAGI PROBE %s hit %d type %d xyz %s"),Label,int(Found),int(Hull->Material(Hit)),*Hit.Location.ToString());
                Check(Found&&Hull->Material(Hit)==Type,Label);
            };
            Probe({-2919,-200,440},{-2919,-481,440},EMinagiSurface::Pole,TEXT("06 post"));
            Probe({-892,-200,440},{-892,-481,440},EMinagiSurface::Pole,TEXT("07 post"));
            Probe({1530,-200,440},{1530,-481,440},EMinagiSurface::Pole,TEXT("08 post"));
            Probe({2933,-200,440},{2933,-481,440},EMinagiSurface::Pole,TEXT("09 post"));
            Probe({0,-238,865},{0,-238,661},EMinagiSurface::Line,TEXT("conductor lake side"));
            Probe({0,-383,865},{0,-383,661},EMinagiSurface::Line,TEXT("conductor grove side"));
            Probe({751,-279,374},{751,-760,374},EMinagiSurface::Tree,TEXT("camphor"));
            Probe({0,2200,142},{0,2200,618},EMinagiSurface::Gate,TEXT("torii"));
            FHitResult Empty;
            Check(!Hull->Sweep(Empty,FVector(0,-460,612),FVector(0,-135,612)),TEXT("clear below conductors"));
            for(int I=1;I<=13;++I)
            {
                ResetFlight(I);
                Check(!Hull->Sweep(Empty,Home+FVector(0,0,.3),Home-FVector(0,0,.3)),*FString::Printf(TEXT("launch %02d clear"),I));
            }
            const auto Post=[&](float Speed)
            {
                Launch({1530,-265,383},-90,0);
                Velocity=FVector(0,-Speed,0);
                FVector P=Home;
                Travel(P,100.f/Speed,GetActorQuat());
                return P;
            };
            SetSport(false);
            Post(295);
            Check(!Fall.Active()&&Contacts>0,TEXT("slow contact slides"));
            Post(820);
            Check(Fall.Active()&&Fall.Material==EMinagiSurface::Pole,TEXT("normal speed frontal crash"));
            bBreakOnHit=false;
            Post(3200);
            Check(!Fall.Active()&&Contacts>0,TEXT("practice slider retains solid hull"));
            bBreakOnHit=true;SetSport(true);
            for(int Hz:{30,60,120})
            {
                Launch({830,4500,2400},90,0);
                FMinagiSticks Spin;Spin.Move=EMinagiMove::Roll;
                const FQuat First=Acro.Aim;
                double Sum=0;
                for(int J=0;J<2*Hz;++J)
                {
                    const FQuat From=Acro.Aim;
                    MoveAcro(Spin,1.f/Hz);
                    Sum+=Acro.Aim.AngularDistance(From);
                    Spin.Move=EMinagiMove::None;
                }
                Check(FMath::IsNearlyEqual(Sum,2.*PI,.0003)&&Acro.Aim.AngularDistance(First)<.0002,
                    *FString::Printf(TEXT("frame independent full roll %d"),Hz));
            }
            ResetFlight(2);
        }
        if(N==892)Key(EKeys::Tab);
        if(N==894){Key(EKeys::Tab,false);Key(EKeys::Q);}
        if(N==895)Key(EKeys::Q,false);
        // Seven top tabs. Moving backward to practice passes weather, physics and radio.
        if(N==896)Key(EKeys::Q);
        if(N==897)Key(EKeys::Q,false);
        if(N==898)Key(EKeys::Q);
        if(N==899)Key(EKeys::Q,false);
        if(N==900)Key(EKeys::Q);
        if(N==902){Key(EKeys::Q,false);Key(EKeys::S);}
        if(N==904){Key(EKeys::S,false);Check(bGuide&&Desk.Page==3&&Desk.Row==1,TEXT("practice tab backward cycle"));Photo(TEXT("Launch"));}
        if(N==906)Key(EKeys::Enter);
        if(N==908){Key(EKeys::Enter,false);Check(!bGuide&&Spot==11&&Home.Z==93,TEXT("launch from menu"));}
        if(N==909)
        {
            Launch({0,4200,2400},0,0);
            FMinagiSticks Accelerate; Accelerate.Boost=true;Accelerate.Forward=1;
            for(int I=0;I<118;++I)Fly(Accelerate,Dt);
            Check(Velocity.X>3190&&Velocity.X<3201&&!Fall.Active(),TEXT("sports cruise at 115 km/h"));
            FMinagiSticks Brake;Brake.Move=EMinagiMove::Level;
            for(int I=0;I<60;++I){Fly(Brake,Dt);Brake.Move=EMinagiMove::None;}
            Check(Velocity.Size()<33,TEXT("C brakes from full speed"));
            ResetFlight(11);
        }
        // At each tick run a different real mesh strike. Include both wire
        // circuits, a sloping trunk, four post meshes and the torii lintel.
        if(N>=911&&N<935)
        {
            const int Case=(N-911)%8;
            const int Hz=30<<((N-911)/8);
            const float StepTime=1.f/Hz;
            const FVector Starts[]={{-2919,-200,440},{-892,-200,440},{1530,-200,440},{2933,-200,440},
                                    {0,-238,865},{0,-383,865},{751,-285,374},{0,2200,142}};
            const EMinagiSurface Want=Case<4?EMinagiSurface::Pole:Case<6?EMinagiSurface::Line:
                                      Case==6?EMinagiSurface::Tree:EMinagiSurface::Gate;
            Launch(Starts[Case],-90,0);
            Velocity=Case<4||Case==6?FVector(0,-3190,0):FVector(0,0,Case==7?1920:-1920);
            FVector P=Home;
            for(int I=0;I<Hz&&!Fall.Active();++I)Travel(P,StepTime,Acro.Aim);
            SetActorLocation(P);
            for(int I=0;I<5*Hz&&Fall.Active()&&!Fall.Stopped();++I)Drift(StepTime);
            const bool Hit=Fall.Stopped()&&Fall.Material==Want&&Fall.Revolutions>.20f&&Current==0&&(Fall.Wet()?Velocity.Z<0:Velocity.IsZero())&&
                 GetActorQuat().IsNormalized()&&!GetActorLocation().ContainsNaN();
            UE_LOG(LogTemp,Display,TEXT("MINAGI IMPACT case=%d hz=%d material=%d phase=%d seconds=%.3f turns=%.2f pose=%s"),
               Case,Hz,int(Fall.Material),int(Fall.Phase),Fall.Seconds,Fall.Revolutions,*GetActorLocation().ToString());
            Check(Hit,*FString::Printf(TEXT("swept impact / settle %d @ %d"),Case,Hz));
        }
        if(N==936)
        {
            // Fast tangent travel, gentle component towards the same flat ledge.
            ResetFlight(2);
            FVector P(0,-210,163);
            Velocity=FVector(2120,0,-171);
            Travel(P,.072f,GetActorQuat());
            Check(Contacts>0&&!Fall.Active(),TEXT("high speed skim is safe with low normal speed"));
            ResetFlight(2);
        }
        if(N==938)Key(EKeys::Tab);
        auto Click=[&](double X,double Y)
        {
            TrialCursor=FVector2D(X,Y);
            Key(EKeys::LeftMouseButton);
        };
        if(N==940){Key(EKeys::Tab,false);Click(382,164);}
        if(N==942){Key(EKeys::LeftMouseButton,false);Check(bGuide&&!bSports,TEXT("pointer normal segment"));}
        if(N==945)Click(527,164);
        if(N==947){Key(EKeys::LeftMouseButton,false);Check(bGuide&&bSports,TEXT("pointer sports segment"));}
        if(N==950)Click(396,45);
        if(N==952){Key(EKeys::LeftMouseButton,false);Check(Desk.Page==1,TEXT("pointer display tab"));}
        if(N==955)Click(344,164);
        if(N==957){Check(ViewFov==90,TEXT("pointer low endpoint"));TrialCursor.X=486;}
        if(N==959){Key(EKeys::LeftMouseButton,false);Check(ViewFov==120,TEXT("slider drag and release"));}
        if(N==962)Click(131,459);
        if(N==964){Key(EKeys::LeftMouseButton,false);Check(bHints,TEXT("enable hints"));Photo(TEXT("Hints"));}
        if(N==967)Click(576,44);
        if(N==969){Key(EKeys::LeftMouseButton,false);Check(Desk.Page==3,TEXT("pointer practice tab"));}
        if(N==972)Click(390,341);
        if(N==974){Key(EKeys::LeftMouseButton,false);Check(Spot==13&&!bGuide,TEXT("pointer launch"));}
        if(N==975)Key(EKeys::W);
        if(N==1039)
        {
            Key(EKeys::W,false);
            Check(Fall.Active()&&Fall.Material==EMinagiSurface::Pole&&!Fall.Stopped(),TEXT("training post hit"));
            Key(EKeys::R);
        }
        if(N==1042)
        {
            Key(EKeys::R,false);
            Check(!Fall.Active()&&Spot==13&&Current>0&&GetActorLocation().Equals(Home,.5),TEXT("reset mid-crash"));
        }
        if(N>=1045)
        {
            UE_LOG(LogTemp,Display,TEXT("MINAGI QA checks=%d failed=%d frames=%d"),Checks,Failures,FrameCount);
            FPlatformMisc::RequestExitWithStatus(false,Failures?2:0);
        }
        return;
    }

    // Reproducible take of the game pawn. Only stick inputs between launch
    // points, never animation of camera transforms or an impact timer.
    constexpr int Length=1860;
    const double Now=FPlatformTime::Seconds();
    if(N==0)
    {
        bHints=!bSportPerf;
        Run.Data=TEXT("frame,mode,spot,x,y,z,yaw,pitch,bank,up,vx,vy,vz,speed,amp,move,boost,punch,phase,surface,hit_kmh,into_kmh,turns,bounce,contacts,wash,paused\n");
        PrintAudio.Reserve(Length*1600);
        Costs.Reserve(Length);
        DeviceCosts.Reserve(Length);
        ResetFlight(2);
    }
    if(bSportPerf&&N>0&&N<=Length)
    {
        Costs.Add(float((Now-LastTime)*1000.));
        DeviceCosts.Add(float(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())));
    }
    LastTime=Now;
    if(N>=Length)
    {
        if(N==Length)
        {
            const bool Logged=FFileHelper::SaveStringToFile(Run.Data,*(Run.Root/TEXT("flight.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            bool Written=false;
            if(bSportPerf)
            {
                FString Csv=TEXT("frame,ms,gpu_ms\n");
                for(int I=0;I<Costs.Num();++I)Csv+=FString::Printf(TEXT("%d,%.4f,%.4f\n"),I,Costs[I],DeviceCosts[I]);
                Written=FFileHelper::SaveStringToFile(Csv,*(Run.Root+TEXT(".csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            }
            else Written=FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(reinterpret_cast<const uint8*>(PrintAudio.GetData()),PrintAudio.Num()*4),*(Run.Root/TEXT("mixer.f32")));
            UE_LOG(LogTemp,Display,TEXT("MINAGI STUNT frames %d stereo %d saved %d"),Length,PrintAudio.Num()/2,int(Written&&Logged));
            if(!Written||!Logged)++Failures;
        }
        if(N>=Length+3)FPlatformMisc::RequestExitWithStatus(false,Failures?2:0);
        return;
    }
    FMinagiSticks Input;
    if(!bSportPerf)
    {
        if(N==31){bGuide=true;Desk=FMinagiPanel{};}
        if(N==76)Command(PC,0,1);
    }
    else
    {
        if(N==42)Input.Forward=1;
        if(N>42&&N<139)Input.Forward=.77f;
        if(N==139)SetSport(true);
    }
    if(N==162){bGuide=false;ResetFlight(10);Hint=EMinagiHint::Practice;HintTime=.9f;}
    if(N>=186&&N<241)Input.Forward=1;
    if(N==196)Input.Move=EMinagiMove::Roll;
    if(N==285)Input.Move=EMinagiMove::Level;
    if(N==333)Input.Move=EMinagiMove::Invert;
    if(N>=373&&N<437)Input.Forward=.82f;
    if(N==470)Input.Move=EMinagiMove::Invert;
    if(N==558)Input.Move=EMinagiMove::Flip;
    if(N>=666&&N<684)Input.Roll=-1;
    if(N==705)Input.Move=EMinagiMove::Level;
    if(N==762)ResetFlight(11);
    if(N>=802&&N<839){Input.Forward=1;Input.Boost=true;}
    if(N>=831&&N<875){Input.Boost=true;Input.Climb=1;}
    if(N>=849&&N<913)Input.Yaw=2.77f;
    if(N>=869&&N<906)Input.Tilt=-.71f;
    if(N>=936&&N<984)Input.Forward=.72f;
    if(N==1020)ResetFlight(12);
    if(N>=1059&&N<1172){Input.Forward=1;Input.Boost=true;}
    if(N==1260)ResetFlight(13);
    if(N>=1298&&N<1388)Input.Forward=1;
    if(N==1500)ResetFlight(3);
    if(N>=1534&&N<1596){Input.Climb=-1;Input.Forward=.48f;}
    if(N==1674){SetSport(false);ResetFlight(2);}
    if(N>=1703)Input.Forward=1;
    if(!bGuide)Fly(Input,Dt);else DriveRotors();
    UpdateMirror(Dt,N==0);
    if(!bSportPerf)
    {
        RotorSound->PrintFrames(800,PrintAudio);
        if(bSportFilm||N%15==0)
            Photo(FString::Printf(TEXT("%04d"),N));
    }
    const FVector Here=GetActorLocation();
    Run.Data+=FString::Printf(TEXT("%d,%d,%d,%.2f,%.2f,%.2f,%.3f,%.3f,%.3f,%.5f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%d,%d,%.3f,%.3f,%.4f,%d,%d,%.4f,%d\n"),
        N,int(bSports),Spot,Here.X,Here.Y,Here.Z,Heading,Pitch,Bank,GetActorUpVector().Z,
        Velocity.X,Velocity.Y,Velocity.Z,Velocity.Size()*.036,Current,int(Acro.Move),int(bBoost),int(Acro.Punch),
        int(Fall.Phase),int(Fall.Material),Fall.Speed,Fall.NormalSpeed,Fall.Revolutions,Fall.Bounces,Contacts,Wash->PeakLake,int(bGuide));
    if(N%120==0||(Fall.Active()&&Fall.Seconds==0))
    {
        UE_LOG(LogTemp,Display,TEXT("MINAGI TRICK f=%d pos %s pitch %.2f bank %.2f speed %.2f phase %d object %d contacts %d"),
            N,*Here.ToString(),Pitch,Bank,Velocity.Size()*.036,int(Fall.Phase),int(Fall.Material),Contacts);
    }
}

