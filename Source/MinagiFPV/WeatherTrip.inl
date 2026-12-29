// Deterministic Unreal camera route. Timing uses wall-clock frames without readback.
// Screenshot mode exports one stereo mixer block for every recorded video frame.
namespace MinagiWeatherTour
{
struct FPass
{
    const TCHAR* Name;
    int Weather,Time,Length;
    FVector From,To,EyeA,EyeB;
    float FOV;
};
static const FPass Shots[]={
    {TEXT("Departure"),0,0,240,{-702,-269,166.05},{-310,-164,303},{-37,267,245},{4,1778,221},106},
    {TEXT("Light"),0,0,174,{-612,1263,318},{-935,992,481},{-1688,871,799},{-1698,905,1187},90},
    {TEXT("Platform"),1,0,270,{-611,-267,223},{-148,-234,189},{317,-371,173},{378,-313,83},91},
    {TEXT("Rain"),1,0,192,{-104,697,229},{28,1107,124},{63,2341,257},{6,2269,210},78},
    {TEXT("Drops"),1,0,192,{-46,1708,132},{125,2071,54},{213,2205,24},{175,2209,-20},77},
    {TEXT("January"),2,0,246,{-1102,564,335},{-406,486,540},{-51,-385,302},{14,-421,329},76},
    {TEXT("Torii"),2,0,204,{-330,1668,296},{95,1849,521},{-34,2223,365},{22,2174,382},83},
    {TEXT("Sunset"),0,1,282,{-83,31,143},{203,556,217},{608,2332,270},{352,2152,264},80},
    {TEXT("Shower"),1,1,192,{-413,64,266},{-144,664,189},{220,2211,322},{290,2155,281},84},
    {TEXT("Violet"),2,1,202,{-1163,553,297},{-686,341,402},{4,-345,299},{3,-422,307},74},
    {TEXT("Moon"),0,2,264,{207,415,121},{-126,1050,184},{-282,2102,729},{-258,2122,327},81},
    {TEXT("AfterDark"),1,2,186,{-538,-241,211},{-216,-217,199},{339,-277,244},{490,-316,261},90},
    {TEXT("Fireflies"),0,2,252,{238,-149,216},{527,-202,253},{681,-513,212},{823,-521,278},84},
    {TEXT("Lanterns"),2,2,290,{-805,-1919,733},{-693,-2368,842},{-795,-2769,956},{-700,-2695,875},83}
};
}
void AMinagiPilot::SkyTrip(APlayerController* PC,float Runtime)
{
    using namespace MinagiWeatherTour;
    auto& A=*ClimateTest;
    const bool Timing=bClimateBench;
    const bool Sample=FParse::Param(FCommandLine::Get(),TEXT("WeatherSample"));
    const int N=A.Index;
    const int Count=UE_ARRAY_COUNT(Shots);
    const double Now=FPlatformTime::Seconds();
    const float Millis=float((Now-A.B0)*1000);
    A.B0=Now;
    const int Lead=N==0?68:22;
    const int J=A.Elapsed-Lead;
    if(N>=Count)
    {
        // Measure hotkey latency separately. No cuts, readbacks, or discarded
        // frames within the nine transitions. The camera uses normal flight.
        constexpr int Before=52,Interval=44,Steps=9;
        if(Timing&&A.Elapsed<=Before+Interval*Steps)
        {
            const int Elapsed=A.Elapsed++-Before;
            if(Elapsed==-Before)
            {
                A.SwitchLog=TEXT("change,after,weather,time,ms,gpu_ms,airtime_msec,contacts,spot\n");
                SetSport(false);
                Atmos={};ApplyWeather();ResetFlight(3);
            }
            if(Elapsed>0)
            {
                const int StepIndex=(Elapsed-1)/Interval;
                const int Frame=(Elapsed-1)%Interval+1;
                const float GPU=float(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
                A.SwitchLog+=FString::Printf(TEXT("%d,%d,%d,%d,%.3f,%.3f,%.3f,%d,%d\n"),
                    StepIndex,Frame,Atmos.Weather,Atmos.Hour,Millis,GPU,TimeAir*1000.f,Contacts,Spot);
                if(Elapsed==Interval*Steps)
                {
                    bool Wrote=FFileHelper::SaveStringToFile(A.SwitchLog,*(A.Folder/TEXT("switches.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
                    UE_LOG(LogTemp,Display,TEXT("WEATHER SWITCH finished=%d frames=%d"),int(Wrote),Elapsed);
                    if(!Wrote)++Failures;
                    return;
                }
            }
            if(Elapsed>=0&&Elapsed%Interval<2)
            {
                const FKey Which=(Elapsed/Interval)%3==2?EKeys::O:EKeys::Y;
                PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Which,
                    Elapsed%Interval?IE_Released:IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
            }
            float Dt=FMath::Clamp(Runtime,.0001f,.075f);
            auto Sticks=ReadSticks(PC,Dt);Sticks.Forward=.117f;
            Fly(Sticks,Dt);UpdateWeather(Dt);UpdateMirror(Dt);
            return;
        }
        if(!A.Close)
        {
            A.Close=true;
            bool Saved=FFileHelper::SaveStringToFile(A.Record,*(A.Folder/TEXT("route.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            if(!Timing&&!Sample)Saved&=FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(
                reinterpret_cast<const uint8*>(PrintAudio.GetData()),PrintAudio.Num()*4),*(A.Folder/TEXT("mixer.f32")));
            UE_LOG(LogTemp,Display,TEXT("WEATHER TRIP shots=%d frames=%d samples=%d written=%d"),N,FrameCount,PrintAudio.Num()/2,int(Saved));
            if(!Saved)++Failures;
        }
        if(++A.Elapsed>(Timing?Before+Interval*Steps+6:5))FPlatformMisc::RequestExitWithStatus(false,Failures?2:0);
        return;
    }
    const auto& S=Shots[N];
    const int Length=S.Length;
    const bool Pad=(N==0);
    if(!A.Elapsed)
    {
        if(!N)
        {
            A.Record=TEXT("frame,pass,weather,time,shotframe,ms,gpu_ms,x,y,z,pitch,yaw,fov,aground,precipitation,fireflies\n");
            A.Record.Reserve(530000);
            if(!Timing&&!Sample)PrintAudio.Reserve(5700000);
            if(!Timing){bNoMusic=true;Level=.114f;}
        }
        if(Pad)ResetFlight(14);
        bOnRoad=Pad;
        Atmos.Weather=S.Weather;Atmos.Hour=S.Time;Atmos.Glass=(N==4?.174f:.867f);
        bFiltered=Timing||Pad;bShowOSD=Timing||Pad;
        ViewFov=Timing?106:S.FOV;Cam->SetFieldOfView(ViewFov);
        Bank=0;
        WorldSky->WetLens=Atmos.Rain()?1.f:0.f;
        ApplyWeather();
        if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        UE_LOG(LogTemp,Display,TEXT("WEATHER TRIP shot %s first=%d"),S.Name,FrameCount);
    }
    const float T=FMath::Clamp(J/float(Length-1),0.f,1.f);
    const double K=Pad?FMath::SmoothStep(.1875,1.,double(T)):.32*T+.68*T*T*(3.-2.*T);
    const FVector P=FMath::Lerp(S.From,S.To,K);
    const FVector Target=FMath::Lerp(S.EyeA,S.EyeB,K);
    FRotator Rotation=(Target-P).Rotation();
    const float Dt=1.f/60.f;
    Velocity=J>0?(P-GetActorLocation())/Dt:FVector::ZeroVector;
    bOnRoad=Pad&&K<.0000001;
    if(!bOnRoad&&J>=0)
    {
        TimeAir+=Dt;Path+=Velocity.Size()*Dt*.01;
        Current=6.6f+.0062f*float(Velocity.Size());
        Load=FMath::Clamp(float(Velocity.Size()/934.),0.f,.49f);
        Used+=Current*Dt/3.6f;
    }
    Pitch=Rotation.Pitch;Heading=Rotation.Yaw;
    SetActorLocationAndRotation(P,Rotation);
    DriveRotors();
    StepAir(Dt);
    UpdateWeather(Dt);
    UpdateMirror(Dt,!A.Elapsed);
    if(J>=0)
    {
        if(!Timing&&((Sample&&(J==14||J==Length/2||J==Length-8))||(!Sample&&!(J%2))))
        {
            const FString Stem=Sample?FString::Printf(TEXT("%02d-%03d"),N,J):FString::Printf(TEXT("W%05d"),FrameCount/2);
            FScreenshotRequest::RequestScreenshot(A.Folder/(Stem+TEXT(".png")),false,false);
        }
        if(!Timing&&!Sample)RotorSound->PrintFrames(800,PrintAudio);
        const float GPU=Timing?float(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())):0.f;
        A.Record+=FString::Printf(TEXT("%d,%s,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.1f,%d,%d,%d\n"),
            FrameCount,S.Name,S.Weather,S.Time,J,Millis,GPU,P.X,P.Y,P.Z,Pitch,Heading,ViewFov,int(bOnRoad),Atmos.Weather?WorldSky->Flakes.Last/4:0,Atmos.Hour?WorldSky->Motes.Last/4:0);
        ++FrameCount;
    }
    if(++A.Elapsed>=Length+Lead){A.Elapsed=0;A.Index++;}
}
