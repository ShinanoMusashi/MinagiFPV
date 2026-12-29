#include "MinagiAudio.h"
#include "AudioDevice.h"
#include "Engine/World.h"
#include "ISubmixBufferListener.h"
#include "Misc/FileHelper.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include <atomic>

// Only independent continuous controls cross between the game and audio
// clocks. The immutable bank stays alive until the last audio callback.
struct FMinagiAudioFeed
{
    FMinagiRotorBank Bank;
    FMinagiFieldBank Field;
    std::atomic<float> East{0}, Lake{-6.48f}, Elevation{2.85f}, Heading{90}, Nature{0}, Music{0};
    std::atomic<bool> Paused{true};
    std::atomic<float> Rain{0},Exposure{1},Wildlife{1},Forest{1};
    std::atomic<float> Spin{1},RX{0},RY{0},RZ{0};
    std::atomic<uint32> Impact{0};
    std::atomic<float> WetAge{-1},LensDepth{0};
    std::atomic<bool> MenuPause{false},SingleProp{false};
    std::atomic<int> Birds{0}, Insects{0}, Songs{0};
    FMinagiListener Listen() const
    {
        return {East.load(),Lake.load(),Elevation.load(),Heading.load(),Nature.load(),Music.load(),Paused.load(),RX.load(),RY.load(),RZ.load(),
                Rain.load(),Exposure.load(),Wildlife.load(),Forest.load()};
    }
    void Mix(FMinagiRotorDSP& Voice,FMinagiFieldDSP& FieldVoice,float Rate,float* Out,int Frames)
    {
        const FMinagiDrive State=Get();
        Voice.Render(Bank,State,Rate,Out,Frames);
        if(Field.Valid)FieldVoice.Render(Field,Listen(),Rate,Out,Frames);
        FieldVoice.Immersion.Process(Field,State.WetAge,State.Impact,State.Gain,State.MenuPause,Rate,Out,Frames,State.LensDepth);
        // Only affect exceptional peaks at high user fader levels.
        for(int J=0;J<2*Frames;J++)
        {
            const float X=std::abs(Out[J])-.79f;
            if(X>0)Out[J]=std::copysign(.79f+.185f*X/(.185f+X),Out[J]);
        }
        if(bMeasure)
        {
            Birds=FieldVoice.BirdCalls;
            Insects=FieldVoice.CicadaCalls;
            Songs=FieldVoice.Starts;
        }
    }
    bool bMeasure=false;
    std::atomic<int> Called{0}, Hot{0};
    std::atomic<float> RPM[4]{}, AirSpeed{0}, Sink{0}, Surge{0}, Gain{0};
    FMinagiDrive Get() const
    {
        FMinagiDrive S;
        for(int J=0;J<4;J++)S.RPM[J]=RPM[J].load(std::memory_order_relaxed);
        S.AirSpeed=AirSpeed.load(std::memory_order_relaxed);
        S.Sink=Sink.load(std::memory_order_relaxed);
        S.Surge=Surge.load(std::memory_order_relaxed);
        S.Gain=Gain.load(std::memory_order_relaxed);
        S.Spin=Spin.load();S.WetAge=WetAge.load();S.LensDepth=LensDepth.load();S.Impact=Impact.load();S.MenuPause=MenuPause.load();S.SingleProp=SingleProp.load();
        return S;
    }
};
struct FMinagiGenerator final : ISoundGenerator
{
    TSharedRef<FMinagiAudioFeed, ESPMode::ThreadSafe> Feed;
    FMinagiRotorDSP Voice;
    FMinagiFieldDSP FieldVoice;
    const float Rate;
    FMinagiGenerator(TSharedRef<FMinagiAudioFeed, ESPMode::ThreadSafe> InFeed,float InRate):Feed(InFeed),Rate(InRate){}
    virtual int32 GetNumChannels() const override {return 2;}
    virtual int32 GetDesiredNumSamplesToRenderPerCallback() const override {return 1024;}
    virtual int32 OnGenerateAudio(float* Out,int32 Count) override
    {
        Feed->Mix(Voice,FieldVoice,Rate,Out,Count/2);
        if(Count&1)Out[Count-1]=0;
        if(Feed->bMeasure)
        {
            Feed->Called++;
            for(int J=0;J<Count;++J)if(FMath::Abs(Out[J])>1.e-5f){Feed->Hot++;break;}
        }
        return Count;
    }
};

// Optional test meter on the UE main output. Does not capture any device,
// microphone or audio outside this instance of the game.
struct FMinagiOutputProbe final : ISubmixBufferListener
{
    std::atomic<int32> Hz{0}, Channels{0}, Blocks{0}, Audible{0}, MaxLevel{0}, NonFinite{0};
    virtual void OnNewSubmixBuffer(const USoundSubmix*,float* Data,int32 N,int32 C,const int32 Rate,double) override
    {
        float Peak=0;
        for(int32 I=0;I<N;I++)
        {
            if(!FMath::IsFinite(Data[I])){NonFinite++;continue;}
            Peak=FMath::Max(Peak,FMath::Abs(Data[I]));
        }
        Channels=C;Hz=Rate;
        if(Peak>.0001f) Audible++;
        MaxLevel=FMath::Max(MaxLevel.load(),FMath::RoundToInt(Peak*1000000));
        Blocks++;
    }
};
bool UMinagiAudio::Arm(bool Measure,bool Recording)
{
    const bool Live=GetWorld() && GetWorld()->AllowAudioPlayback() && GetWorld()->GetAudioDevice().IsValid();
    if(!Live&&!Recording) return false;
    Feed=MakeShared<FMinagiAudioFeed,ESPMode::ThreadSafe>();
    TArray<uint8> Raw;
    if(!FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("Flight/Rotors.bin"))) ||
       !Feed->Bank.Decode(Raw.GetData(),Raw.Num()))
    {
        UE_LOG(LogTemp,Warning,TEXT("MINAGI ROTORS bank unavailable, continuing silently"));
        Feed.Reset();return false;
    }
    Feed->bMeasure=Measure;
    const int RotorBytes=Raw.Num();
    Raw.Reset();
    if(!FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("Flight/Field.bin"))) ||
       !Feed->Field.Decode(Raw.GetData(),Raw.Num()))
    {
        UE_LOG(LogTemp,Warning,TEXT("MINAGI soundscape missing or invalid, rotors only"));
    }
    else
    {
        UE_LOG(LogTemp,Display,TEXT("MINAGI STEREO bank %d bytes %d sources"),Raw.Num(),Feed->Field.Count);
    }
    Raw.Reset();
    if(FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("Flight/Rain.bin"))) &&
        Feed->Field.DecodeRain(Raw.GetData(),Raw.Num()))
    {
        UE_LOG(LogTemp,Display,TEXT("MINAGI WEATHER stereo rain %u frames"),Feed->Field.Rain.Length);
    }
    else UE_LOG(LogTemp,Warning,TEXT("MINAGI WEATHER no stereo rain bank"));
    Raw.Reset();
    if(FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("Flight/Plunge.bin"))) &&
        Feed->Field.DecodePlunge(Raw.GetData(),Raw.Num()))
    {
        UE_LOG(LogTemp,Display,TEXT("MINAGI PLUNGE stereo %u frames"),Feed->Field.Plunge.Length);
    }
    else UE_LOG(LogTemp,Warning,TEXT("MINAGI PLUNGE missing one-shot, using impact only"));
    FMinagiListener StartListener;
    StartListener.Pause=true;
    SetFlight(FMinagiDrive{},StartListener);
    if(Live)
    {
        bAllowSpatialization=false;
        if(Measure)
        {
            auto Device=GetWorld()->GetAudioDevice();
            Probe=MakeShared<FMinagiOutputProbe,ESPMode::ThreadSafe>();
            Device->RegisterSubmixBufferListener(Probe.ToSharedRef(),Device->GetMainSubmixObject());
        }
        Start();
        if(Measure)
            UE_LOG(LogTemp,Display,TEXT("MINAGI AUDIO started %d volume %.3f focus %.3f"),int(IsPlaying()),FApp::GetVolumeMultiplier(),FApp::GetUnfocusedVolumeMultiplier());
    }
    UE_LOG(LogTemp,Display,TEXT("MINAGI ROTORS bank %d live %d take %d"),RotorBytes,int(Live),int(Recording));
    return Live || Recording;
}
bool UMinagiAudio::HasField() const {return Feed&&Feed->Field.Valid;}
void UMinagiAudio::SetFlight(const FMinagiDrive& S,const FMinagiListener& P)
{
    if(!Feed)return;
    for(int J=0;J<4;J++)Feed->RPM[J].store(S.RPM[J],std::memory_order_relaxed);
    Feed->AirSpeed.store(S.AirSpeed,std::memory_order_relaxed);
    Feed->Sink.store(S.Sink,std::memory_order_relaxed);
    Feed->Surge.store(S.Surge,std::memory_order_relaxed);
    Feed->Gain.store(S.Gain,std::memory_order_relaxed);
    Feed->Spin=S.Spin;Feed->Impact=S.Impact;Feed->MenuPause=S.MenuPause;Feed->SingleProp=S.SingleProp;Feed->LensDepth=S.LensDepth;Feed->WetAge=S.WetAge;
    Feed->RX=P.RX; Feed->RY=P.RY; Feed->RZ=P.RZ;
    Feed->East=P.X; Feed->Lake=P.Y; Feed->Elevation=P.Z; Feed->Heading=P.Yaw;
    Feed->Rain=P.Rain;Feed->Exposure=P.Exposure;Feed->Wildlife=P.Wildlife;Feed->Forest=P.Forest;
    Feed->Nature=P.Nature; Feed->Music=P.Music; Feed->Paused=P.Pause;
}
ISoundGeneratorPtr UMinagiAudio::CreateSoundGenerator(const FSoundGeneratorInitParams& Params)
{
    if(Feed&&Feed->bMeasure)
        UE_LOG(LogTemp,Display,TEXT("MINAGI AUDIO creating %d ch @ %.1f Hz"),Params.NumChannels,double(Params.SampleRate));
    if(!Feed||Params.NumChannels!=2||Params.SampleRate<8000)return nullptr;
    return MakeShared<FMinagiGenerator,ESPMode::ThreadSafe>(Feed.ToSharedRef(),Params.SampleRate);
}
void UMinagiAudio::PrintFrames(int Frames,TArray<float>& Samples)
{
    const int Index=Samples.AddZeroed(Frames*2);
    if(Feed)Feed->Mix(Film,Landscape,48000,Samples.GetData()+Index,Frames);
}
void UMinagiAudio::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Probe)
    {
        UE_LOG(LogTemp,Display,TEXT("MINAGI AUDIO generated %d hot %d playing %d gamelevel %.3f fader %.3f"),
            Feed->Called.load(),Feed->Hot.load(),int(IsPlaying()),FApp::GetVolumeMultiplier(),Feed->Gain.load());
        UE_LOG(LogTemp,Display,TEXT("MINAGI HABITAT birds %d cicadas %d music %d nature %.2f score %.2f"),
            Feed->Birds.load(),Feed->Insects.load(),Feed->Songs.load(),Feed->Nature.load(),Feed->Music.load());
        if(auto Device=GetWorld()->GetAudioDevice();Device.IsValid())
            Device->UnregisterSubmixBufferListener(Probe.ToSharedRef(),Device->GetMainSubmixObject());
        UE_LOG(LogTemp,Display,TEXT("MINAGI MIXER hz %d channels %d blocks %d audible %d peak %.6f nonfinite %d"),
            Probe->Hz.load(),Probe->Channels.load(),Probe->Blocks.load(),Probe->Audible.load(),Probe->MaxLevel.load()*.000001,Probe->NonFinite.load());
        Probe.Reset();
    }
    Super::EndPlay(Reason);
}
