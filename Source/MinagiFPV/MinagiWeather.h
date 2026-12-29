#pragma once
#include "CoreMinimal.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class USkyLightComponent;
class UPointLightComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class AMinagiPilot;

// Artist settings are separate from the transmitter's measured wind and gravity.
struct FMinagiAtmosphere
{
    int Weather=0,Hour=0; // clear / rain / snow, morning / sunset / night
    float Amount=1.f,Glass=1.f,Glare=1.f,Fireflies=1.f,RainGain=.74f;
    float Notice=0;
    bool Port=false;
    bool Rain()const{return Weather==1;}
    bool Snow()const{return Weather==2;}
    bool Dusk()const{return Hour==1;}
    bool Night()const{return Hour==2;}
    FLinearColor Season()const{return FLinearColor(float(Rain()),float(Snow()),Amount,1);}
    FLinearColor Time()const{return FLinearColor(float(Dusk()),float(Night()),.27f+.73f*Glare,1);}
    static const TCHAR* SkyTitle(int W){return W==0?TEXT("晴天"):W==1?TEXT("雨天"):TEXT("雪天");}
    static const TCHAR* HourTitle(int T){return T==0?TEXT("早晨"):T==1?TEXT("黄昏"):TEXT("夜晚");}
    float Shelter(const FVector& P) const;
};

struct FMinagiWeather
{
    // Weak references only. The actors/components or the pilot own all of these objects.
    TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Surfaces,Decks;
    TWeakObjectPtr<USkyLightComponent> Fill;
    // One filtered sky per weather/time, with at most one visible in play.
    TWeakObjectPtr<USkyLightComponent> Skylights[9];
    TWeakObjectPtr<UDirectionalLightComponent> Beam;
    TWeakObjectPtr<UExponentialHeightFogComponent> Fog;
    TWeakObjectPtr<UProceduralMeshComponent> Load,Paper;
    TWeakObjectPtr<UPointLightComponent> Lamps[3];
    struct FStream
    {
        TWeakObjectPtr<UProceduralMeshComponent> Mesh;
        TArray<FVector> Verts;
        TArray<FVector2D> UV,Attr;
        TArray<int32> Indices;
        int Num=0,Last=0;
        void Allocate(int N);
        void Quad(FVector P,FVector R,FVector U,float Style,float Power);
        void Upload();
    } Flakes,Motes;
    struct FSeed {FVector3f Offset;float Phase,Size,Rate,Patch;};
    TArray<FSeed> Samples;
    FVector ToSun=FVector(-.78,-.101,.74).GetSafeNormal();
    FVector ToMoon=FVector(-.263,.91,.352).GetSafeNormal();
    double Seconds=0;
    FVector2D Advection=FVector2D::ZeroVector;
    // Travel is in viewport-height units, with X spanning the full aspect.
    // Integrating it avoids retiming all moving drops on throttle changes.
    FVector2D LensTravel=FVector2D::ZeroVector;
    void StepGlass(double Dt,FVector2D Gravity,float Speed)
    {
        LensTravel+=Gravity*(Dt*(.84+.824*Speed)/4.08);
    }
    float WetLens=0;
    void Draw(AMinagiPilot& Pilot,float Dt);
    int CurrentWeather=-1,CurrentHour=-1;
};

struct FMinagiClimateTest;
