#pragma once
#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "MinagiRotorDSP.h"
#include "MinagiFieldDSP.h"
#include "MinagiAudio.generated.h"

struct FMinagiAudioFeed;
struct FMinagiOutputProbe;

UCLASS(ClassGroup=Audio)
class UMinagiAudio : public USynthComponent
{
    GENERATED_BODY()
public:
    bool Arm(bool Measure,bool Recording);
    void SetFlight(const FMinagiDrive& State,const FMinagiListener& Listener);
    bool HasField() const;
    // Fixed-step image export only: render at the simulation clock rather
    // than record a machine-dependent, paused GPU readback.
    void PrintFrames(int Frames,TArray<float>& Samples);
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
protected:
    virtual bool Init(int32& Rate) override {NumChannels=2;PreferredBufferLength=1024;return Rate>=8000;}
    virtual ISoundGeneratorPtr CreateSoundGenerator(const FSoundGeneratorInitParams& Params) override;
private:
    TSharedPtr<FMinagiAudioFeed, ESPMode::ThreadSafe> Feed;
    TSharedPtr<FMinagiOutputProbe, ESPMode::ThreadSafe> Probe;
    FMinagiRotorDSP Film;
    FMinagiFieldDSP Landscape;
};
