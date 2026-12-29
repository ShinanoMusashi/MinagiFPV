#pragma once
#include "CoreMinimal.h"
struct FProcMeshSection;

// Align the collision surface under the water with the original station
// shelf. Only this thin coastal strip needs a sampled height field.
struct FMinagiBasin
{
    static constexpr int Pitch=8,Half=750,Rows=241,Width=Half*2+1;
    TArray<float> Shelf;
    struct FStone
    {
        FVector Centre,Radius;
    };
    TArray<FStone> Gravel;
    TMap<FIntPoint,TArray<int>> Bins;
    static FIntPoint Cell(double X,double Y){return {FMath::FloorToInt(X/100.),FMath::FloorToInt(Y/100.)};}
    static void SlidePastPiles(FVector& P,FVector& Speed,double Radius);
    FMinagiBasin(){Shelf.Init(-2000.f,Width*Rows);}
    void Survey(const FProcMeshSection& Mesh);
    static float Sounding(double X,double Y);
    float ShelfDepth(double X,double Y)const;
    float Bottom(double X,double Y)const;
    void Build(FProcMeshSection& Out);
};
