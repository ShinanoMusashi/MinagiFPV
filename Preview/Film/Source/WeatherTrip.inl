// 02.6 film capture, isolated build only. Rows: mode, weather, hour, osd, link,
// x,y,z (cm), yaw,pitch, lens, boost, forward,right,climb,roll,move,glass,wind.
// Mode 0 closed-loop pilot, 1 Sports, 2 simulated AETR, 3 ground start, 4 menu.
// OSD 2 enables the four ESC values. Mode 5 resets to a stock practice pad. +10 on a tour row starts a new take.
// Only the first frame of each take places the aircraft. All motion uses Fly().
#include "MinagiRadioPath.h"
#include "Engine/GameViewportClient.h"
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
    static int Delivered=0;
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
        A.Record=TEXT("frame,x,y,z,yaw,pitch,bank,kph,path,amps,contacts,fall,material,weather,hour,agl,boost,sport,wind,radio,forward,right,climb,turn,tilt,roll,move,osd,link,onroad,snowrain,fireflies,throttle,stickYaw,stickPitch,stickRoll\n");
        if(Replay){
            for(int J=0;J<Rows.Num();J++)if(FCString::Atof(*Rows[J])>=10.f)Starts.Add(J);
            if(Starts.IsEmpty()||Starts[0]!=0){FPlatformMisc::RequestExitWithStatus(false,4);return;}
            Stride=0;
        }else PrintAudio.Reserve(Rows.Num()*1600);
        bNoMusic=!Replay;Level=.165f;Ambience=.88f;bWash=true;
        bBreakOnHit=true;RollLimit=362;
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
                if(std::fclose(Sink)!=0 || Delivered!=Rows.Num())Failures++;
                UE_LOG(LogTemp,Display,TEXT("FILM emitted=%d expected=%d"),Delivered,Rows.Num());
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
    if(Fields.Num()!=19){FPlatformMisc::RequestExitWithStatus(false,4);return;}
    float R[19];for(int J=0;J<19;J++)R[J]=FCString::Atof(*Fields[J]);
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
            Rx.Setup=MinagiRX::FSetup{};if(Type==2)Rx.Setup.Camera=4;Rx.Map=MinagiRX::FProfile::RadioMaster();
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
    if(N<0){DriveRotors();}
    else if(Type==2||Type==4)
    {
        const int K=int(R[12]);
        Rx.List.Count=1;Rx.List.Open=true;
        Rx.List.Device[0]=MinagiDemo::Sample(K,Rx.Map);
        RadioPoll(PC,Dt);
        // The recorded Normal segment uses the optional centre-hold curve.
        if(First){Rx.Map=MinagiRX::FProfile::RadioMaster();Rx.Map.HoldHeight=true;Rx.Map.Read(Rx.Packet,Rx.Live);Desk.Row=3;}
        if(Type==2){
            if(First){RadioEnable(true);ShowMenu(PC,false);}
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
        if(Type==5)ResetFlight(int(R[12]));
        SetSport(Type==1);
        Rx.Setup.KeysWind=R[18]>0;
        if(Rx.Setup.KeysWind)Rx.Setup.Wind=R[18];
        S.Boost=bool(R[11]);
        if(Type==1){
            S.Forward=R[12];S.Right=R[13];S.Climb=R[14];S.Roll=R[15];S.Move=EMinagiMove(int(R[16]));
            S.Yaw=Y*Dt;S.Tilt=P*Dt;
            if(First){Heading=YawAim=float(GetActorRotation().Yaw);S.Yaw=S.Tilt=0;}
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
    UpdateWeather(Dt);UpdateMirror(Dt,Init);
    if(N<0||(Replay&&!Audit))return;
    if(Stride>0&&N>=From&&N<Until&&N%Stride==0)
        FScreenshotRequest::RequestScreenshot(A.Folder/FString::Printf(TEXT("f%05d.png"),N),false,false);
    if(!Replay)RotorSound->PrintFrames(800,PrintAudio);
    const FVector L=GetActorLocation();
    const float Floor=FMath::Min(L.Z,double(Hull->DistanceDown(FVector3f(L),float(L.Z))));
    A.Record+=FString::Printf(TEXT("%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%d,%d,%.3f,%d,%d,%.2f,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f\n"),
        N,L.X,L.Y,L.Z,Heading,Pitch,Bank,Velocity.Size()*.036,Path,Current,Contacts,int(Fall.Phase),int(Fall.Material),
        Atmos.Weather,Atmos.Hour,Floor,int(bBoost),int(bSports),R[18],int(Rx.Flying()),S.Forward,S.Right,S.Climb,S.Yaw,S.Tilt,S.Roll,int(S.Move),int(bShowOSD),int(bFiltered),int(bOnRoad),
        Atmos.Weather?WorldSky->Flakes.Last/4:0,Atmos.Hour?WorldSky->Motes.Last/4:0,Rx.Live[0],Rx.Live[1],Rx.Live[2],Rx.Live[3]);
}
