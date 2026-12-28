#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "GameFramework/GameModeBase.h"
#include "MinagiPilot.generated.h"

class UCameraComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UFont;

UCLASS()
class AMinagiMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AMinagiMode();
};

// Axes are intentionally independent of hardware. Only this adapter knows about keys.
struct FMinagiSticks
{
    float Forward=0, Right=0, Climb=0, Yaw=0, Tilt=0;
    bool Boost=false;
};

UCLASS()
class AMinagiPilot : public APawn
{
    GENERATED_BODY()
public:
    AMinagiPilot();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    virtual FVector GetVelocity() const override { return Velocity; }
    FVector Velocity=FVector::ZeroVector, Home=FVector::ZeroVector;
    float Bank=0, Heading=0, Pitch=0, TimeAir=0, Path=0, Current=0, Used=0, Load=0, Turn=0, Tip=0;
    float Volts() const { return FMath::Max(19.8f,25.16f-Current*.032f-4.2f*Used/1550); }
    bool bShowOSD=true, bFiltered=true, bBoost=false, bGuide=false, bCourse=false, bReady=false, bMotors=false;
    int Spot=1, Contacts=0;
    UPROPERTY() TObjectPtr<UCameraComponent> Cam;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Mirror;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> WaterRT;
    UPROPERTY() TObjectPtr<UMaterialInterface> Link;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> LakeShader;
    UPROPERTY() TObjectPtr<AActor> Station;

private:
    TSharedPtr<struct FMinagiHull> Hull;
    bool BuildLake();
    void UpdateMirror(float Dt,bool bForce=false);
    void ResetFlight(int Index);
    FMinagiSticks ReadSticks(APlayerController* PC,float Dt);
    void Fly(const FMinagiSticks& Keys,float Dt);
    void ApplyLink();
    void FlightTest(FMinagiSticks& Input,float Dt);
    void CheckInput(APlayerController* PC, float Dt);
    int Step=0, StepFrames=0, Checks=0, Failures=0, FrameCount=0;
    float YawAim=0, PitchAim=0, Nose=0, MirrorDelay=0, TestClock=0;
    double TestStart=0;
    int Stage=0;
    bool bCheck=false, bTour=false, bFilm=false;
    void RecordPass(FMinagiSticks& Input);
    void PassInput(FMinagiSticks& Input,float Clock);
    bool bProfile=false, bPlates=false;
    FString Variant;
    double LastTime=0;
    TArray<float> Costs, DeviceCosts;
    bool bGroveRun=false;
    void GroveInput(int N,FMinagiSticks& S);
    void RecordGrove();
    void Benchmark();
    void Plates();
    FTransform LastView;
    FVector Prev=FVector::ZeroVector;
};

UCLASS()
class AMinagiOSD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    UPROPERTY() TObjectPtr<UFont> Mono;
};
