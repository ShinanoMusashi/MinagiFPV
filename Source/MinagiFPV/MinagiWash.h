#pragma once
#include "CoreMinimal.h"
class UTexture2D;
class UMaterialInstanceDynamic;
struct FProcMeshSection;

// Persistent world-space fields. Grass is indexed by its original root. Water
// uses a moving integer lattice so the wake cannot slide with the drone.
struct FMinagiWash
{
    static constexpr int32 Grains=256, Side=160;
    static constexpr float Dx=4.25f;
    struct FTuft
    {
        FVector3f Foot=FVector3f::ZeroVector;
        FVector3f Bend=FVector3f::ZeroVector,Speed=FVector3f::ZeroVector;
        float Phase=0,Spring=0;
        int32 Count=0;
        bool bMoving=false;
    };
    struct FRotor
    {
        FVector3f Location=FVector3f::ZeroVector;
        FVector2f Slip=FVector2f::ZeroVector;
        FVector2f Hub[4]{};
        float Weight[4]{};
        float Power=0, Open=1, Splash=0;
    };
    struct FRipple
    {
        float H=0,V=0,Chop=0;
    };
    TMap<FIntVector,int32> RootIds;
    TMap<FIntPoint,TArray<int32>> Beds;
    TArray<FTuft> Roots;
    TArray<int32> Active;
    TArray<FRipple> Waves,Next;
    TArray<FColor> LeafData,LakeData;
    FIntPoint Centre{0,0};
    FVector3f Last=FVector3f::ZeroVector;
    int32 Islands=0, Anchored=0;
    float Time=0, Life=0, PeakGrass=0, PeakLake=0;
    bool bValid=false,bAtRest=true;
    void Prepare(UTexture2D*& Grass,UTexture2D*& Water);
    void IndexRoots(FProcMeshSection& Section,bool bCard);
    void FinishRoots();
    void Reset(UTexture2D* Grass,UTexture2D* Water);
    void Advance(const FRotor& R,float Dt,UTexture2D* Grass,UTexture2D* Water,UMaterialInstanceDynamic* Lake);
private:
    void StirGrass(const FRotor& R,float Dt);
    void Scroll(FIntPoint Tile);
    void StirWater(const FRotor& R,float Dt);
    void DrawWater();
};
