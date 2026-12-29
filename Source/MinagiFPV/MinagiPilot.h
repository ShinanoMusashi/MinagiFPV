#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "GameFramework/GameModeBase.h"
#include "MinagiFlight.h"
#include "MinagiRadio.h"
#include "MinagiWeather.h"
#include "MinagiWing.h"
#include "MinagiPilot.generated.h"

class UCameraComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UTexture2D;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UFont;
class UMinagiAudio;

UCLASS()
class AMinagiMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AMinagiMode();
};

UCLASS()
class AMinagiPilot : public APawn
{
    GENERATED_BODY()
public:
    AMinagiPilot();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual FVector GetVelocity() const override { return Velocity; }
    FVector Velocity=FVector::ZeroVector, Home=FVector::ZeroVector;
    float Bank=0, Heading=0, Pitch=0, TimeAir=0, Path=0, Current=0, Used=0, Load=0, Turn=0, Tip=0;
    int CellCount()const{return bWing?int(MinagiRX::Spec(WingType).Cells):6;}
    float Volts() const { return bWing?float(MinagiRX::Spec(WingType).Volts(Current,Used)):FMath::Max(19.8f,25.16f-Current*.032f-4.2f*Used/1550); }
    bool bShowOSD=true, bFiltered=true, bBoost=false, bGuide=false, bCourse=false, bReady=false, bMotors=false;
    int Spot=1, Contacts=0;
    float MotorAmps(int Index) const;
    bool bSports=false, bOtherCourse=true, bBreakOnHit=true, bAutoReset=false;
    EMinagiHint Hint=EMinagiHint::None;
    float HintTime=0;
    bool bHints=false;
    float StickScale=1, RollLimit=420, ViewFov=106, ModeNotice=0, HitTime=0, HitSize=0;
    FMinagiAcro Acro;
    FMinagiFall Fall;
    FMinagiPanel Desk;
    FMinagiAtmosphere Atmos;
    bool bOnRoad=false;
    bool bWing=false,bChase=false,bInvertElevator=false;
    float FieldNotice=0;
    MinagiRX::FWing Wing;
    int WingType=MinagiRX::Trainer;
    MinagiRX::FWingTune WingTune[MinagiRX::FleetSize];
    MinagiRX::FSurfaceSwitch SurfacesInput[MinagiRX::FleetSize];
    int DeviceStage()const
    {
        return HasDevices()&&Rx.Active()&&Rx.Good?
            SurfacesInput[WingType].Read(Rx.Map,Rx.Packet,Wing.LandingStep):-1;
    }
    MinagiRX::FSetup WingSettings()const{return WingTune[WingType].Apply(Rx.Setup);}
    const MinagiRX::FWingSpec& Airplane()const{return MinagiRX::Spec(WingType);}
    bool HasDevices()const{return bWing&&(WingType==MinagiRX::Bush||WingType==MinagiRX::Sail);}
    const TCHAR* WingName()const;
    void SelectAircraft(int Selection);
    bool ViewWing()const{return bWing&&bChase;}
    bool NearBoundary()const;
    bool PadPowered()const{return !bWing&&bOnRoad&&Rx.Flying()&&Rx.Good&&Rx.Map.BottomThrottle(bSports);}
    float LiftAt()const;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CameraGlass;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Submerge;
    uint8 LensWarmup=5;
    FMinagiRadio Rx;
    float RotorSpeed(int Index) const;
    float Level=.30f, LabelTime=0;
    float Ambience=.65f, Music=.40f, Master=1.f;
    bool bHush=false, bNoNature=false, bNoMusic=false, bFieldAvailable=false, bFieldPrint=false;
    bool bMuted=false, bAudible=false, bWash=true;
    UPROPERTY() TObjectPtr<UMinagiAudio> RotorSound;
    UPROPERTY() TObjectPtr<UCameraComponent> Cam;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Mirror;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> WaterRT;
    UPROPERTY() TObjectPtr<UMaterialInterface> Link;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> LakeShader;
    UPROPERTY() TObjectPtr<AActor> Station;

private:
    TSharedPtr<struct FMinagiHull> Hull;
    TSharedPtr<struct FMinagiBasin> Basin;
    TWeakObjectPtr<UPrimitiveComponent> LakePlane,DeepBed;
    void LakeVisibility(bool Wet,bool Below);
    TSharedPtr<struct FMinagiWash> Wash;
    UPROPERTY() TObjectPtr<UTexture2D> StemField;
    UPROPERTY() TObjectPtr<UTexture2D> WakeField;
    void StepAir(float Dt);
    bool BuildLake();
    void PrimeSkylights();
    TSharedPtr<FMinagiWeather> WorldSky;
    bool CreateWeather(TSet<UMaterialInterface*>& Shaders);
    void ApplyWeather(bool Announce=false,bool Prime=false);
    void UpdateWeather(float Dt);
    void WeatherMenu(APlayerController* PC,float Dt,float X,float Y,bool Inside);
    void WeatherAction(int Id,int Direction,float Slider=-1);
    bool bClimateTest=false,bClimateFilm=false,bClimateBench=false;
    TSharedPtr<FMinagiClimateTest> ClimateTest;
    void WeatherTrial(APlayerController* PC,float Dt);
    void CheckSky(APlayerController* PC);
    void SkyTrip(APlayerController* PC,float Dt);
    void UpdateMirror(float Dt,bool bForce=false);
    void ResetFlight(int Index);
    FMinagiSticks ReadSticks(APlayerController* PC,float Dt);
    void Fly(const FMinagiSticks& Keys,float Dt);
    void FlyNormal(const FMinagiSticks& Keys,float Dt);
    void FlySport(const FMinagiSticks& Keys,float Dt);
    void SelectWing(bool Enable);
    void WingStart();
    void WingCamera(float Dt,bool Cut=false);
    void FlyWing(const FMinagiSticks& Keys,float Dt);
    bool SweepCraft(FHitResult& Hit,const FVector& Start,const FVector& End,const FQuat& Q,bool& Water)const;
    friend struct FMinagiWingRig;
    TSharedPtr<struct FMinagiWingRig> WingRig;
    TSharedPtr<struct FMinagiWingRig> Hangar[MinagiRX::FleetSize];
    void SetSport(bool Enabled);
    void MoveAcro(const FMinagiSticks& Keys,float Dt);
    void ReadAttitude(const FQuat& Rotation);
    void UpdateHint(const FMinagiSticks& Keys,float Dt);
    bool Travel(FVector& Pos,float Dt,const FQuat& Attitude);
    void LoseControl(FVector& Pos,const FVector& Normal,const FQuat& Attitude,EMinagiSurface Kind,float Into);
    void Drift(float Dt);
    void Land(const FVector& Normal);
    void EnterWater(const FVector& Pos,const FQuat& Attitude);
    void UpdateDiveLens();
    void Impact(EMinagiSurface Kind,float Strength);
    void SyncBody(const FVector& Position,const FQuat& Attitude,float Dt);
    void ShowMenu(APlayerController* PC,bool bOpen);
    void ReadMenu(APlayerController* PC,float Dt);
    void Command(APlayerController* PC,int Id,int Direction,float Mouse=-1.f);
    bool SavePreferences() const;
    void ReadPreferences();
    TSharedPtr<MinagiRX::FMacHID> RadioReader;
    void RadioBegin(APlayerController* PC);
    void RadioPoll(APlayerController* PC,float Dt);
    void RadioDevice(const MinagiRX::FPacket& Packet);
    void RadioEvent(int Action,int Direction,float Slider=-1);
    void RadioPage(APlayerController* PC,float Dt,float X,float Y,bool Inside);
    void RadioEnable(bool Enable);
    void RadioReset();
    void RadioGuard();
    void FlyRadio(float Dt);
    void VirtualSticks(APlayerController* PC,float Dt);
    void RadioSelectPage(int Page);
    void LoadSetup();
    bool StoreSetup()const;
    bool bFleetCheck=false,bFleetCapture=false;
    TSharedPtr<struct FMinagiFleetTrial> FleetTest;
    void FleetTrial(APlayerController* PC);
    bool bFlightCheck=false,bFlightCapture=false;
    TSharedPtr<struct FMinagiFlightTrial> FlightRun;
    void FlightTrial(APlayerController* PC);
    bool bRadioCheck=false,bRadioFilm=false,bRadioTiming=false,bRadioLive=false;
    TSharedPtr<struct FMinagiRadioTest> RadioTest;
    void RadioTrial(APlayerController* PC);
    uint32 Strike=0;
    bool bSkipMouse=false;
    float CaptureGuard=.18f;
    bool bSportTest=false, bSportFilm=false, bSportSample=false, bSportPerf=false;
    void SportTest(APlayerController* PC);
    TSharedPtr<struct FMinagiSportTrial> Trial;
    FVector2D TrialCursor=FVector2D(-1,-1);
    void ApplyLink();
    void DriveRotors();
    bool bAirRun=false, bAirBench=false, bAirTone=false, bListeningRun=false;
    TArray<float> PrintAudio;
    FString AirLog;
    void AirTrial(int Frame,FMinagiSticks& I);
    void RecordAir();
    void FlightTest(FMinagiSticks& Input,float Dt);
    void CheckInput(APlayerController* PC, float Dt);
    FString SurveyFolder() const;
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
    bool bGroveRun=false, bFloorRun=false;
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
    UPROPERTY() TObjectPtr<UFont> Sans;
    UPROPERTY() TObjectPtr<UTexture2D> SkyAtlas;
    void DrawPanel(const AMinagiPilot& Pilot,float Unit,float W,float H);
    void DrawTransmitter(const AMinagiPilot& Pilot,float Unit,float W,float H);
    void DrawClimate(const AMinagiPilot& Pilot,float Unit,float W,float H);
    void DrawRadioMenu(const AMinagiPilot& Pilot,float Unit,float W,float H);
    void DrawAlerts(const AMinagiPilot& Pilot,float Unit,float W,float H);
};
