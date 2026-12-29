#pragma once
#include "CoreMinimal.h"
#include "MinagiFlight.h"
#include "Engine/HitResult.h"
#include "ProceduralMeshComponent.h"

// A two-sided narrow phase for a small, fast moving airframe. The acceleration grid
// is built only for the station's solid surfaces, never for grass, water or the sky.
struct FMinagiHull
{
    struct FTri {FVector3f A,B,C,Lo,Hi;};
    TArray<FTri> Tris;
    TArray<EMinagiSurface> Surfaces;
    TMap<FIntVector,TArray<int32>> Bins;
    static constexpr float Radius=11.f;
    static FIntVector Cell(const FVector3f& P)
    {
        return FIntVector(FMath::FloorToInt(P.X/112),FMath::FloorToInt(P.Y/112),FMath::FloorToInt(P.Z/112));
    }
    EMinagiSurface Material(const FHitResult& Hit) const
    {
        return Surfaces.IsValidIndex(Hit.FaceIndex)?Surfaces[Hit.FaceIndex]:EMinagiSurface::Structure;
    }
    void Include(const FProcMeshSection& S,EMinagiSurface Type,bool SelectLines=false)
    {
        const auto& V=S.ProcVertexBuffer;
        const auto& I=S.ProcIndexBuffer;
        for(int j=0;j<I.Num();j+=3)
        {
            const FVector3f A(V[I[j]].Position),B(V[I[j+1]].Position),C(V[I[j+2]].Position);
            EMinagiSurface Face=Type;
            if(SelectLines)
            {
                // The conductor packets are mixed with small non-collidable
                // props. Only pick the actual triangles along the two spans
                // and the four porcelain crossarms, never a wall between them.
                const auto P=(A+B+C)/3.f;
                if(P.Y < -439.f||P.Y > -208.f||P.Z<210.f||P.Z>845.f||FMath::Abs(P.X)>3010.f)continue;
                const bool OnPole=FMath::Abs(P.X+2919.f)<44||FMath::Abs(P.X+892.f)<44||
                                  FMath::Abs(P.X-1530.f)<44||FMath::Abs(P.X-2933.f)<44;
                if(!OnPole&&(Type!=EMinagiSurface::Line||P.Z<718.f||P.Z>808.f))continue;
                if(OnPole)Face=EMinagiSurface::Pole;
            }
            const FVector3f Lo=A.ComponentMin(B).ComponentMin(C)-FVector3f(Radius+.2f);
            const FVector3f Hi=A.ComponentMax(B).ComponentMax(C)+FVector3f(Radius+.2f);
            if(Hi.Z<Radius||Lo.Z>7100||Hi.X<-10500||Lo.X>10500||Hi.Y<-5200||Lo.Y>12300)continue;
            if(FVector3f::CrossProduct(B-A,C-A).SizeSquared()<.000001f)continue;
            auto Start=Cell(Lo.ComponentMax(FVector3f(-10500,-5200,0)));
            auto Stop=Cell(Hi.ComponentMin(FVector3f(10500,12300,7120)));
            const int32 Id=Tris.Add({A,B,C,Lo,Hi});
            Surfaces.Add(Face);
            for(int x=Start.X;x<=Stop.X;++x)for(int y=Start.Y;y<=Stop.Y;++y)for(int z=Start.Z;z<=Stop.Z;++z)
                Bins.FindOrAdd(FIntVector(x,y,z)).Add(Id);
        }
    }
    // A point test, not the pilot's 11 cm collision sphere. An overhead wire
    // or a neighbouring rock must not shut off a clear path to the water.
    float DistanceDown(const FVector3f& P,float MaxDrop=100.f,bool FirstOnly=false)const
    {
        FIntVector Bin=Cell(P);
        const int Bottom=FMath::Max(0,FMath::FloorToInt((P.Z-MaxDrop)/112.f));
        float Distance=MaxDrop;
        for(;Bin.Z>=Bottom;--Bin.Z)if(const auto* List=Bins.Find(Bin))for(int I:*List)
        {
            const auto& T=Tris[I];
            if(P.X<T.Lo.X||P.Y<T.Lo.Y||P.X>T.Hi.X||P.Y>T.Hi.Y||P.Z<=T.Lo.Z)continue;
            const FVector3f U=T.B-T.A,V=T.C-T.A,D=P-T.A;
            const float Den=U.X*V.Y-U.Y*V.X;
            if(FMath::Abs(Den)<.0001f)continue;
            const float A=(D.X*V.Y-D.Y*V.X)/Den;
            if(A<0||A>1)continue;
            const float B=(U.X*D.Y-U.Y*D.X)/Den;
            if(B<0||A+B>1)continue;
            const float Z=T.A.Z+A*U.Z+B*V.Z;
            if(Z>1.5f && Z<P.Z){if(FirstOnly)return P.Z-Z;Distance=FMath::Min(Distance,P.Z-Z);}
        }
        return Distance;
    }
    bool BlocksWash(const FVector3f& P)const
    {
        return DistanceDown(P,P.Z+1.f,true)<P.Z+1.f;
    }
    // The lake spans the whole play area, at Z=0. Only the part of the
    // sweep above first water contact may hit a solid (e.g. a shore rock).
    // Checking the swept interval catches both skims and fast dives.
    bool SweepToLake(FHitResult& Hit,const FVector& Start,const FVector& End,bool& Water,double R=Radius)const
    {
        Water=false;
        if(End.Z>R&&Start.Z>R)return Sweep(Hit,Start,End,R);
        const double Fraction=Start.Z<=R?0.:(Start.Z-R)/(Start.Z-End.Z);
        const FVector Entry=Start+(End-Start)*Fraction;
        if(Fraction>0&&Sweep(Hit,Start,Entry,R))
        {
            Hit.Time*=float(Fraction);
            return true;
        }
        Water=true;
        Hit.Location=Entry;Hit.Time=float(Fraction);Hit.Normal=FVector::UpVector;
        return true;
    }
    bool Sweep(FHitResult& Hit,const FVector& Start,const FVector& End,double R=Radius)const
    {
        const FVector Move=End-Start;
        // No step is larger than one third of the radius. Test both sides of
        // each triangle, including the open door rebate and the torii crossbar.
        const int Steps=FMath::Max(1,FMath::CeilToInt(Move.Size()/FMath::Min(3.5,R/3.)));
        // Find a bracket with cheap broad-phase samples. On a hit only,
        // bisect the interval, testing all nearby triangles at each candidate.
        // Choosing a normal from a point 3 cm inside a narrow post gave a
        // markedly different ricochet depending on the duration of a frame.
        auto Probe=[&](float T,bool Initial)->bool
        {
            const FVector P=Start+T*Move;
            const FVector3f Test(P);
            const auto* Bin=Bins.Find(Cell(Test));
            if(!Bin)return false;
            double MinSq=R*R;
            FVector N=FVector::ZeroVector;
            int32 Face=INDEX_NONE;
            for(int Id:*Bin)
            {
                const auto& Q=Tris[Id];
                if(Test.X<Q.Lo.X||Test.Y<Q.Lo.Y||Test.Z<Q.Lo.Z||Test.X>Q.Hi.X||Test.Y>Q.Hi.Y||Test.Z>Q.Hi.Z)continue;
                const auto Diff=P-FMath::ClosestPointOnTriangleToPoint(P,FVector(Q.A),FVector(Q.B),FVector(Q.C));
                const double S=Diff.SizeSquared();
                if(S>=MinSq||!FMath::IsFinite(S))continue;
                const FVector Dir=S<.000001?-Move.GetSafeNormal():Diff.GetSafeNormal();
                if(Initial&&FVector::DotProduct(Dir,Move)>=0)continue;
                MinSq=S;N=Dir;Face=Id;
            }
            if(Face==INDEX_NONE)return false;
            Hit=FHitResult();
            Hit.bBlockingHit=true;Hit.FaceIndex=Face;Hit.Time=T;Hit.Normal=N;Hit.ImpactNormal=N;
            Hit.Location=P+N*(R-FMath::Sqrt(MinSq));
            Hit.ImpactPoint=Hit.Location-N*R;
            return true;
        };
        for(int i=0;i<=Steps;i++)
        {
            float High=float(i)/Steps;
            if(!Probe(High,i==0))continue;
            if(i>0)
            {
                float Low=float(i-1)/Steps;
                for(int j=0;j<9;++j)
                {
                    const float Mid=(Low+High)*.5f;
                    if(Probe(Mid,false))High=Mid;else Low=Mid;
                }
            }
            return true;
        }
        return false;
    }
};
