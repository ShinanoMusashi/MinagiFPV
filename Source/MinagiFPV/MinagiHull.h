#pragma once
#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "ProceduralMeshComponent.h"

// A two-sided narrow phase for a small, fast moving airframe. The acceleration grid
// is built only for the station's solid surfaces, never for grass, water or the sky.
struct FMinagiHull
{
    struct FTri {FVector3f A,B,C,Lo,Hi;};
    TArray<FTri> Tris;
    TMap<FIntVector,TArray<int32>> Bins;
    static constexpr float Radius=11.f;
    static FIntVector Cell(const FVector3f& P)
    {
        return FIntVector(FMath::FloorToInt(P.X/112),FMath::FloorToInt(P.Y/112),FMath::FloorToInt(P.Z/112));
    }
    void Include(const FProcMeshSection& S)
    {
        const auto& V=S.ProcVertexBuffer;
        const auto& I=S.ProcIndexBuffer;
        for(int j=0;j<I.Num();j+=3)
        {
            const FVector3f A(V[I[j]].Position),B(V[I[j+1]].Position),C(V[I[j+2]].Position);
            const FVector3f Lo=A.ComponentMin(B).ComponentMin(C)-FVector3f(Radius+.2f);
            const FVector3f Hi=A.ComponentMax(B).ComponentMax(C)+FVector3f(Radius+.2f);
            if(Hi.Z<18||Lo.Z>7100||Hi.X<-10500||Lo.X>10500||Hi.Y<-5200||Lo.Y>12300)continue;
            if(FVector3f::CrossProduct(B-A,C-A).SizeSquared()<.000001f)continue;
            auto Start=Cell(Lo.ComponentMax(FVector3f(-10500,-5200,18)));
            auto Stop=Cell(Hi.ComponentMin(FVector3f(10500,12300,7120)));
            const int32 Id=Tris.Add({A,B,C,Lo,Hi});
            for(int x=Start.X;x<=Stop.X;++x)for(int y=Start.Y;y<=Stop.Y;++y)for(int z=Start.Z;z<=Stop.Z;++z)
                Bins.FindOrAdd(FIntVector(x,y,z)).Add(Id);
        }
    }
    bool Sweep(FHitResult& Hit,const FVector& Start,const FVector& End)const
    {
        const FVector Move=End-Start;
        // No step is larger than one third of the radius. Test both sides of
        // each triangle, including the open door rebate and the torii crossbar.
        const int Steps=FMath::Max(1,FMath::CeilToInt(Move.Size()/3.5));
        for(int i=0;i<=Steps;i++)
        {
            const float T=float(i)/Steps;
            const FVector3f P(Start+T*Move);
            auto* Bin=Bins.Find(Cell(P));
            if(!Bin)continue;
            float MinSq=Radius*Radius;FVector N=FVector::ZeroVector;
            for(int Id:*Bin)
            {
                auto& Q=Tris[Id];
                if(P.X<Q.Lo.X||P.Y<Q.Lo.Y||P.Z<Q.Lo.Z||P.X>Q.Hi.X||P.Y>Q.Hi.Y||P.Z>Q.Hi.Z)continue;
                const auto Diff=FVector(P)-FMath::ClosestPointOnTriangleToPoint(FVector(P),FVector(Q.A),FVector(Q.B),FVector(Q.C));
                const auto S=Diff.SizeSquared();
                if(S>=MinSq||!FMath::IsFinite(S))continue;
                FVector Dir=S<.000001f?-Move.GetSafeNormal():FVector(Diff).GetSafeNormal();
                if(i==0&&FVector::DotProduct(Dir,Move)>=0)continue;
                MinSq=S;N=Dir;
            }
            if(MinSq>=Radius*Radius)continue;
            Hit=FHitResult();
            Hit.bBlockingHit=true;Hit.Time=T;Hit.Normal=N;Hit.ImpactNormal=N;
            Hit.Location=FVector(P)+N*(Radius-FMath::Sqrt(MinSq));
            Hit.ImpactPoint=Hit.Location-N*Radius;
            return true;
        }
        return false;
    }
};
