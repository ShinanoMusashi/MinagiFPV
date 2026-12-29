// 02.6 V3 continuous sorties, isolated build only. Rows: mode, weather, hour, osd, link,
// x,y,z (cm), yaw,pitch, lens, boost, forward,right,climb,roll,move,glass,wind.
// Mode 0 closed-loop pilot, 1 Sports, 2 simulated AETR, 3 ground start, 4 menu.
// OSD 2 enables the four ESC values. Mode 5 resets to a stock practice pad. +10 on a tour row starts a new take.
// Mode 6 uses assisted Sports sticks. Fields 12..15 give reference velocity (cm/s) and bank.
// Field 19 can gate the temporal handles of a weather pickup.
// Both pilot runs use Fly(). Type 7 is the separate, non-flying art camera for the epilogue.
#include "MinagiRadioPath.h"
#include "Engine/GameViewportClient.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Study.inl"
#include <cstdio>
void AMinagiPilot::SkyTrip(APlayerController* PC,float Runtime)
{
    auto& A=*ClimateTest;
    static TArray<FString> Rows;
    static const bool Replay=FParse::Param(FCommandLine::Get(),TEXT("FlyAlong"));
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("CheckRoute"));
    static TArray<int> Starts;
    static int Segment=0;
    static double Last=0;
    static FILE* Sink=nullptr;
    static int Delivered=0,Expected=0;
    static const bool Scout=FParse::Param(FCommandLine::Get(),TEXT("BatchFlight"));
    static bool More=false;
    static bool Carry=false;
    if(!More&&Scout){
        More=true;
        for(int J=0;J<90;J++){
            Carry=false;SkyTrip(PC,Runtime);
            if(!Carry||A.Close)break;
        }
        More=false;
        return;
    }
    static FDelegateHandle Tap;
    static int Stride=1,From=0,Until=100000;
    constexpr float Dt=1.f/60.f;
    if(A.Elapsed==0)
    {
        const auto File=Replay?FPaths::ProjectDir()/TEXT("Live.csv"):A.Folder/TEXT("input.csv");
        if(!FFileHelper::LoadFileToStringArray(Rows,*File)||Rows.IsEmpty()){UE_LOG(LogTemp,Error,TEXT("FILM missing input"));FPlatformMisc::RequestExitWithStatus(false,3);return;}
        FParse::Value(FCommandLine::Get(),TEXT("Stride="),Stride);
        FParse::Value(FCommandLine::Get(),TEXT("FromFrame="),From);
        FParse::Value(FCommandLine::Get(),TEXT("EndFrame="),Until);
        if(FParse::Param(FCommandLine::Get(),TEXT("StreamFrames")))
        {
            const FString Pipe=A.Folder/TEXT("frames.fifo");
            Sink=std::fopen(TCHAR_TO_UTF8(*Pipe),"wb");
            if(!Sink){FPlatformMisc::RequestExitWithStatus(false,5);return;}
            Tap=UGameViewportClient::OnScreenshotCaptured().AddLambda([](int32 W,int32 H,const TArray<FColor>& Pixels){
                if(!Sink||Pixels.Num()!=W*H||std::fwrite(Pixels.GetData(),sizeof(FColor),Pixels.Num(),Sink)!=size_t(Pixels.Num()))
                {
                    UE_LOG(LogTemp,Error,TEXT("FILM stream failed"));FPlatformMisc::RequestExitWithStatus(false,6);return;
                }
                if(++Delivered%120==0)UE_LOG(LogTemp,Display,TEXT("FILM delivered %d"),Delivered);
            });
        }
        A.Record=TEXT("frame,x,y,z,yaw,pitch,bank,kph,path,amps,contacts,fall,material,weather,hour,agl,boost,sport,wind,radio,forward,right,climb,turn,tilt,roll,move,osd,link,onroad,snowrain,fireflies,throttle,stickYaw,stickPitch,stickRoll,recorded\n");
        if(Replay){
            for(int J=0;J<Rows.Num();J++)if(FCString::Atof(*Rows[J])>=10.f)Starts.Add(J);
            if(Starts.IsEmpty()||Starts[0]!=0){FPlatformMisc::RequestExitWithStatus(false,4);return;}
            Stride=0;
        }else PrintAudio.Reserve(Rows.Num()*1600);
        bNoMusic=!Replay;Level=.165f;Ambience=.88f;bWash=true;
        bBreakOnHit=true;RollLimit=414;
    }
    if(Replay&&!Audit){
        if(PC->WasInputKeyJustPressed(EKeys::Escape)){FPlatformMisc::RequestExit(false);return;}
        const bool Next=PC->WasInputKeyJustPressed(EKeys::Right);
        if(Next||PC->WasInputKeyJustPressed(EKeys::Left)){
            Segment=(Segment+(Next?1:Starts.Num()-1))%Starts.Num();A.Elapsed=Starts[Segment]+50;
        }
        // Pace the fixed simulation when run without a frame-limiting display.
        const double Wait=Last+1./60.-FPlatformTime::Seconds();
        if(Wait>0)FPlatformProcess::SleepNoStats(float(Wait));
        Last=FPlatformTime::Seconds();
    }
    const int N=A.Elapsed++-50;
    if(N>=Rows.Num())
    {
        if(Replay&&!Audit){FPlatformMisc::RequestExit(false);return;}
        if(!A.Close){
            A.Close=true;
            if(Sink){
                UGameViewportClient::OnScreenshotCaptured().Remove(Tap);
                if(std::fclose(Sink)!=0 || Delivered!=Expected)Failures++;
                UE_LOG(LogTemp,Display,TEXT("FILM emitted=%d expected=%d"),Delivered,Expected);
                Sink=nullptr;
            }
            bool Ok=FFileHelper::SaveStringToFile(A.Record,*(A.Folder/TEXT("flight.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            if(!Replay)Ok&=FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(reinterpret_cast<const uint8*>(PrintAudio.GetData()),PrintAudio.Num()*4),*(A.Folder/TEXT("mixer.f32")));
            UE_LOG(LogTemp,Display,TEXT("FILM frames %d samples %d ok %d"),N,PrintAudio.Num()/2,int(Ok));
            if(!Ok)Failures++;
        }
        if(N>=Rows.Num()+5)FPlatformMisc::RequestExitWithStatus(false,Failures?2:0);
        return;
    }
    const int I=FMath::Max(0,N);
    TArray<FString> Fields;
    Rows[I].ParseIntoArray(Fields,TEXT(","),false);
    if(Fields.Num()!=20){FPlatformMisc::RequestExitWithStatus(false,4);return;}
    float R[20];for(int J=0;J<20;J++)R[J]=FCString::Atof(*Fields[J]);
    const bool First=N==0||(Replay&&N>0&&R[0]>=10.f);
    const int Type=int(R[0])%10;
    const FVector Way(R[5],R[6],R[7]);
    const float Y=R[8],P=R[9];
    const bool Init=N==-50||(Replay&&First);
    if(Replay&&Init){
        Segment=FMath::Max(0,Starts.IndexOfByKey(I));
        if(Rx.Active())RadioEnable(false);
        Rx=FMinagiRadio{};SetSport(false);bCourse=false;bOtherCourse=true;
        Cam->SetRelativeRotation(FRotator::ZeroRotator);
        UE_LOG(LogTemp,Display,TEXT("TOUR cut=%d row=%d"),Segment,N);
    }
    if(Init)
    {
        ResetFlight(Type==3?14:Type==2?10:2);
        if(Type!=3)
        {
            Home=Way;Heading=YawAim=Y;Pitch=Nose=PitchAim=P;
            Acro.Aim=FRotator(P,Y,0).Quaternion();
            SetActorLocationAndRotation(Home,Acro.Aim);
            PC->SetControlRotation(GetActorRotation());
        }
        if(Type==2||Type==4){
            Rx.Setup=MinagiRX::FSetup{};if(Type==2)Rx.Setup.Camera=3;Rx.Map=MinagiRX::FProfile::RadioMaster();
            Rx.Loss=Rx.Notice=0;
            ShowMenu(PC,true);RadioSelectPage(4);
        }
    }
    const bool Change=Init||Atmos.Weather!=int(R[1])||Atmos.Hour!=int(R[2]);
    const bool Filter=bFiltered!=bool(R[4]);
    bShowOSD=bool(R[3]);bMotors=R[3]>1.5f;bFiltered=bool(R[4]);
    ViewFov=R[10];Cam->SetFieldOfView(ViewFov);
    Atmos.Glass=R[17];Atmos.Amount=.88f;Atmos.Fireflies=1.2f;
    if(Change){
        Atmos.Weather=int(R[1]);Atmos.Hour=int(R[2]);
        WorldSky->WetLens=Atmos.Rain()?.85f:0.f;
        ApplyWeather();
        if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    }else if(Filter)ApplyLink();
    FMinagiSticks S;
    if(Type==7){
        if(Init&&!MinagiStudy::Build(Station,Cam,int(R[16]))){
            FPlatformMisc::RequestExitWithStatus(false,11);return;
        }
        Heading=YawAim=Y;Pitch=PitchAim=Nose=P;Bank=R[15];
        Velocity=FVector(R[12],R[13],R[14]);
        SetActorLocationAndRotation(Way,FRotator(P,Y,Bank));
        PC->SetControlRotation(GetActorRotation());
        // Only the original location-dependent soundscape. No motors or wake on this dolly.
        bOnRoad=true;bWash=false;Current=0;DriveRotors();
    }
    else if(N<0){DriveRotors();}
    else if(Type==2||Type==4)
    {
        const int K=int(R[12]);
        Rx.List.Count=1;Rx.List.Open=true;
        Rx.List.Device[0]=MinagiDemo::Sample((First&&Type==2)?MinagiDemo::Launch:K,Rx.Map);
        RadioPoll(PC,Dt);
        // The recorded Normal segment uses the optional centre-hold curve.
        if(First){Rx.Map=MinagiRX::FProfile::RadioMaster();Rx.Map.HoldHeight=true;Rx.Map.Read(Rx.Packet,Rx.Live);Desk.Row=3;}
        if(Type==2){
            if(First){
                RadioEnable(true);ShowMenu(PC,false);
                // A new battery after impact. Run the real neutral gate and
                // the spool-up before rolling, rather than showing a floating
                // craft with 0 A. Physics remains live throughout pre-roll.
                for(int J=MinagiDemo::Launch;J<K;J++){
                    Rx.List.Device[0]=MinagiDemo::Sample(J,Rx.Map);
                    RadioPoll(PC,Dt); Fly({},Dt);
                }
                Rx.List.Device[0]=MinagiDemo::Sample(K,Rx.Map);
                RadioPoll(PC,Dt);Rx.Notice=0;ModeNotice=0;
            }
            Fly({},Dt);
        }else{
            if(K==60)RadioEvent(3,1);
            if(K==646){Rx.Map=Rx.Teach.Candidate;Rx.Teach={};Rx.Map.Read(Rx.Packet,Rx.Live);Rx.Good=true;RadioEnable(true);Rx.Notice=0;}
            if(K==646||K==749||K==824){Rx.RadioPage=K==646?1:K==749?2:3;Rx.RateAxis=2;Desk.Row=K==749?3:0;}
            if(K==882){RadioSelectPage(5);Desk.Row=1;}
            if(K==960){Rx.PhysicsPage=1;Desk.Row=2;}
            if(K==1032){Desk.Page=6;Desk.Row=0;}
            DriveRotors();
        }
    }else{
        if(Rx.Active()){
            // Release the simulated radio without the stationary training reset.
            // Transfer the actual instantaneous momentum and camera basis to the
            // assisted pilot. Leave position, attitude and the rotor phase intact.
            const FVector ExitVelocity=Velocity;
            const float ExitAmps=Current;
            const float Mount=float(Rx.Setup.Camera);
            RadioEnable(false);
            Velocity=ExitVelocity;Current=ExitAmps;
            Rx.Notice=ModeNotice=0;
            Acro.TransitionFrom=Acro.TransitionFrom*FRotator(Mount,0,0).Quaternion();
            Acro.Release=.46f;
        }
        if(Type==5)ResetFlight(int(R[12]));
        SetSport(Type==1||Type==6);
        Rx.Setup.KeysWind=R[18]>0;
        if(Rx.Setup.KeysWind)Rx.Setup.Wind=R[18];
        S.Boost=bool(R[11]);
        if(Type==1){
            S.Forward=R[12];S.Right=R[13];S.Climb=R[14];S.Roll=R[15];S.Move=EMinagiMove(int(R[16]));
            S.Yaw=Y*Dt;S.Tilt=P*Dt;
            if(First){Heading=YawAim=float(GetActorRotation().Yaw);S.Yaw=S.Tilt=0;}
        }else if(Type==6){
            // Use horizontal course lock (M) to carry lateral velocity during a
            // flip. The original FlySport integrates forces and swept contacts.
            bCourse=false;
            const FRotator Aimer=Acro.Aim.Rotator();
            const FVector Line=FRotator(0,Heading,0).Quaternion().GetAxisY();
            const FVector Up=Acro.Aim.GetAxisZ();
            const FVector Ref(R[12],R[13],R[14]);
            const FVector Err=(Way-GetActorLocation()-Ref*Dt).GetClampedToMaxSize(74.);
            const FVector Plan=Ref+Err*5.3;
            FVector Demand=Velocity+(Plan-Velocity)/(1.-FMath::Exp(-3.65*Dt));
            Demand-=Line*(FVector::DotProduct(Up,Line)*FMath::Clamp(Up.Z*3.,-1.,1.)*(981.*.69/3.65));
            FVector Stick=FRotator(0,Heading,0).UnrotateVector(Demand);
            const double Limit=S.Boost?3200.:1720.;
            Stick=Stick.GetClampedToMaxSize2D(Limit);
            S.Forward=Stick.X/Limit; S.Right=Stick.Y/Limit;
            const double Vertical=Velocity.Z+(Plan.Z-Velocity.Z)/(1.-FMath::Exp(-4.19*Dt));
            S.Climb=R[11]>1.5f?1.f:FMath::Clamp(float(Vertical/(Vertical<0?(S.Boost?1920.:950.):940.)),-1.f,S.Boost?.693f:1.f);
            const float DesiredPitch=FMath::Clamp(P,-69.f,59.f);
            const float ErrorYaw=FMath::FindDeltaAngleDegrees(float(Aimer.Yaw),Y);
            const float ActionYaw=Acro.Move==EMinagiMove::Flip?0.f:FMath::Clamp(ErrorYaw*9.f,-168.f,168.f);
            S.Yaw=ActionYaw*Dt;
            if(Acro.Move==EMinagiMove::None){
                // Correct camera pitch about body Y (sign changes when inverted)
                // and share the residual yaw with the vertical-rate channel.
                const float AimBank=R[15]-.58f*Acro.Lean;
                const auto Target=FRotator(DesiredPitch,Aimer.Yaw,AimBank).Quaternion();
                FQuat Correction=Acro.Aim.Inverse()*Target;
                if(Correction.W<0)Correction*=-1.;
                S.Tilt=FMath::Clamp(float(-Correction.Y*114.59156*9.),-140.f,140.f)*Dt;
                S.Roll=FMath::Clamp(float(-Correction.X*114.59156*10./RollLimit),-.69f,.69f);
                S.Yaw+=FMath::Clamp(float(Correction.Z*114.59156*7.),-56.f,56.f)*Dt;
            }
            S.Move=EMinagiMove(int(R[16]));
        }else if(Type!=5){
            const float Err=FMath::FindDeltaAngleDegrees(Heading,Y);
            const float Aim=Heading+Err/(1-FMath::Exp(-Dt*18));
            S.Yaw=FMath::Clamp(FMath::FindDeltaAngleDegrees(YawAim,Aim),-4.7f,4.7f);
            const float Future=Heading+FMath::FindDeltaAngleDegrees(Heading,YawAim+S.Yaw)*(1-FMath::Exp(-Dt*18));
            const FVector Requested=Velocity+((Way-GetActorLocation())/Dt-Velocity)/(1-FMath::Exp(-3.4f*Dt));
            const FVector Local=FRotator(0,Future,0).UnrotateVector(Requested);
            const FVector Plane=FVector(Local.X,Local.Y,0).GetClampedToMaxSize(S.Boost?2075.:830.)/(S.Boost?2075.:830.);
            S.Forward=Plane.X;S.Right=Plane.Y;
            S.Climb=FMath::Clamp(float(Local.Z)/(S.Boost?820.f:370.f),-1.f,1.f);
            S.Tilt=FMath::Clamp(P+Tip-PitchAim,-3.8f,3.8f);
            if(Type==3){S={};}
        }
        Fly(S,Dt);
    }
    const bool Emit=Stride>0&&N>=From&&N<Until&&N%Stride==0&&R[19]>.5f;
    Carry=Scout&&N>=0&&!Emit&&R[19]!=0.f;
    UpdateWeather(Dt);
    // Keep the shore readable in the snow without a flat, screen-space
    // wash. Both the direct and reflected views see the same depth falloff.
    if(Atmos.Hour==0 && WorldSky->Fog.IsValid()){
        auto* Air=WorldSky->Fog.Get();
        const FVector Here=GetActorLocation();
        const float X=float(Here.X),Yw=float(Here.Y),Z=float(Here.Z);
        if(Atmos.Snow()){
            // Only the high exposed part of the lake is inside the squall.
            const float OverWater=FMath::SmoothStep(700.f,2360.f,Yw);
            const float Veil=OverWater*FMath::SmoothStep(330.f,1420.f,Z);
            Air->SetFogDensity(.00718f+.040f*Veil);
            Air->SetStartDistance(475.f+1050.f*Veil);
        }else if(!Atmos.Rain()){
            // Slight humid haze around the east end of the causeway.
            const float East=Type==6?FMath::SmoothStep(-1050.f,1350.f,X):0.f;
            Air->SetFogDensity(.00121f+.016f*East);
            Air->SetStartDistance(840.f+1200.f*East);
        }
    }
    if(!Carry)UpdateMirror(Dt,Init);
    // Camera exposure time in 60 Hz playback. Don't smear the HUD.
    Cam->PostProcessSettings.MotionBlurAmount=Type==7?.052f:(bFiltered?.31f:.235f);
    Cam->PostProcessSettings.MotionBlurMax=2.7f;
    Cam->PostProcessSettings.bOverride_MotionBlurTargetFPS=true;
    Cam->PostProcessSettings.MotionBlurTargetFPS=60;
    if(N<0||(Replay&&!Audit))return;
    if(Emit)++Expected;
    if(Emit)
        FScreenshotRequest::RequestScreenshot(A.Folder/FString::Printf(TEXT("f%05d.png"),N),false,false);
    if(!Replay)RotorSound->PrintFrames(800,PrintAudio);
    const FVector L=GetActorLocation();
    const float Floor=FMath::Min(L.Z,double(Hull->DistanceDown(FVector3f(L),float(L.Z))));
    A.Record+=FString::Printf(TEXT("%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%d,%d,%.3f,%d,%d,%.2f,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%d\n"),
        N,L.X,L.Y,L.Z,Heading,Pitch,Bank,Velocity.Size()*.036,Path,Current,Contacts,int(Fall.Phase),int(Fall.Material),
        Atmos.Weather,Atmos.Hour,Floor,int(bBoost),int(bSports),R[18],int(Rx.Flying()),S.Forward,S.Right,S.Climb,S.Yaw,S.Tilt,S.Roll,int(S.Move),int(bShowOSD),int(bFiltered),int(bOnRoad),
        Atmos.Weather?WorldSky->Flakes.Last/4:0,Atmos.Hour?WorldSky->Motes.Last/4:0,Rx.Live[0],Rx.Live[1],Rx.Live[2],Rx.Live[3],int(Emit));
}
