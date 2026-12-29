#include "MinagiWash.h"
#include "MinagiPilot.h"
#include "MinagiHull.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace MinagiWash
{
const FColor Rest(128,128,0,0);
inline float Sat(float X){return FMath::Clamp(X,0.f,1.f);}
inline float Square(float X){return X*X;}
inline float Ease(float X){X=Sat(X);return X*X*(3-2*X);}
inline uint8 Pack(float X){return uint8(FMath::Clamp(FMath::RoundToInt(128+X*127),1,255));}
inline uint8 Unit(float X){return uint8(FMath::RoundToInt(Sat(X)*255));}
inline FIntPoint BedKey(float X,float Y){return {FMath::FloorToInt(X/128),FMath::FloorToInt(Y/128)};}
UTexture2D* Field(int32 N,TArray<FColor>& Pixels,TextureFilter Filter)
{
    Pixels.Init(Rest,N*N);
    auto* T=UTexture2D::CreateTransient(N,N,PF_B8G8R8A8,NAME_None,
        TConstArrayView64<uint8>((const uint8*)Pixels.GetData(),Pixels.Num()*4));
    T->SRGB=false;
    T->NeverStream=true;
    T->Filter=Filter;
    T->AddressX=T->AddressY=TA_Clamp;
    T->UpdateResource();
    return T;
}
void Upload(UTexture2D* T,const TArray<FColor>& Pixels,int N)
{
    // Submit a snapshot. The render thread can still be reading last frame.
    auto* Data=static_cast<uint8*>(FMemory::Malloc(Pixels.Num()*sizeof(FColor)));
    FMemory::Memcpy(Data,Pixels.GetData(),Pixels.Num()*sizeof(FColor));
    auto* Region=new FUpdateTextureRegion2D(0,0,0,0,N,N);
    T->UpdateTextureRegions(0,1,Region,N*4,4,Data,[](uint8* P,const FUpdateTextureRegion2D* R){FMemory::Free(P);delete R;});
}
}

void FMinagiWash::Prepare(UTexture2D*& Grass,UTexture2D*& Water)
{
    Grass=MinagiWash::Field(Grains,LeafData,TF_Nearest);
    Water=MinagiWash::Field(Side,LakeData,TF_Bilinear);
    Waves.SetNumZeroed(Side*Side);
    Next.SetNumZeroed(Side*Side);
    Roots.Reserve(45000);
}

namespace MinagiWash
{
// Add columns to wide tuft cards. Interpolate the original UVs, normals,
// irradiance, colour and sway weights. Partial cards on a tile boundary
// retain their authored triangles and use the fallback pivot calculation.
void SplitWideCards(FProcMeshSection& Section)
{
    auto& V=Section.ProcVertexBuffer;
    auto& Old=Section.ProcIndexBuffer;
    TArray<uint32> Tri;
    Tri.Reserve(Old.Num()*2);
    constexpr uint32 Layout[]={0,1,2, 2,1,3, 2,3,4, 4,3,5};
    for(int32 I=0;I<Old.Num();)
    {
        const uint32 A=Old[I];
        bool Full=I+12<=Old.Num() && A+5<uint32(V.Num()) && V[A].Color.A==0;
        for(int K=0;K<12 && Full;K++)Full=Old[I+K]==A+Layout[K];
        if(!Full){Tri.Append(Old.GetData()+I,3);I+=3;continue;}
        const float Width=float(FVector::Dist(V[A].Position,V[A+1].Position));
        const int Span=FMath::Clamp(FMath::CeilToInt(Width/26.f),1,4);
        uint32 Prev[3]={A,A+2,A+4};
        for(int Col=1;Col<=Span;Col++)
        {
            uint32 Next[3]={A+1,A+3,A+5};
            if(Col<Span)for(int J=0;J<3;J++)
            {
                const auto& L=V[A+J*2];
                const auto& R=V[A+J*2+1];
                const double U=double(Col)/Span;
                FProcMeshVertex M=L;
                M.Position=FMath::Lerp(L.Position,R.Position,U);
                M.Normal=FMath::Lerp(L.Normal,R.Normal,U).GetSafeNormal();
                M.UV0=FMath::Lerp(L.UV0,R.UV0,U);
                M.UV1=FMath::Lerp(L.UV1,R.UV1,U);
                // Left and right have the same authored pigment and stem weight.
                Next[J]=V.Add(M);
            }
            for(int J=0;J<2;J++)Tri.Append({Prev[J],Next[J],Prev[J+1],Prev[J+1],Next[J],Next[J+1]});
            for(int J=0;J<3;J++)Prev[J]=Next[J];
        }
        I+=12;
    }
    Old=MoveTemp(Tri);
}
}

void FMinagiWash::IndexRoots(FProcMeshSection& Section,bool bCard)
{
    using namespace MinagiWash;
    if(bCard)SplitWideCards(Section);
    // The final Blender stream is partitioned for visibility. Find connected
    // strips after that partition instead of assuming a fixed vertex stride.
    auto& V=Section.ProcVertexBuffer;
    const auto& Ix=Section.ProcIndexBuffer;
    TArray<int32> Link;
    Link.SetNumUninitialized(V.Num());
    for(int32 I=0;I<V.Num();I++)Link[I]=I;
    auto Root=[&Link](int32 A)
    {
        while(A!=Link[A]){Link[A]=Link[Link[A]];A=Link[A];}
        return A;
    };
    for(int32 K=0;K<Ix.Num();K+=3)
    {
        const int32 A=Root(Ix[K]);
        Link[Root(Ix[K+1])]=A;
        Link[Root(Ix[K+2])]=A;
    }
    struct FPivot
    {
        FVector3f P=FVector3f::ZeroVector,Start=FVector3f::ZeroVector,Side=FVector3f::ZeroVector;
        float Width=0;
        float Low=FLT_MAX,High=-FLT_MAX;
        int Count=0, Id=-1;
    };
    TArray<FPivot> Tips;
    Tips.SetNum(V.Num());
    for(int32 I=0;I<V.Num();I++)
    {
        FPivot& Tip=Tips[Link[I]=Root(I)];
        const float Z=float(V[I].Position.Z);
        Tip.Low=FMath::Min(Tip.Low,Z);
        Tip.High=FMath::Max(Tip.High,Z);
    }
    for(int32 I=0;I<V.Num();I++)
    {
        FPivot& Tip=Tips[Link[I]];
        if(bCard?V[I].Color.A==0:V[I].Position.Z<=Tip.Low+.32)
        {
            const auto Q=FVector3f(V[I].Position);
            if(Tip.Count==0)Tip.Start=Q;
            else if((Q-Tip.Start).SizeSquared()>Tip.Side.SizeSquared())Tip.Side=Q-Tip.Start;
            Tip.P+=Q;
            Tip.Count++;
        }
    }
    auto RootSample=[this](FVector3f P,float Height)
    {
        const FIntVector Cell(FMath::RoundToInt(P.X/9),FMath::RoundToInt(P.Y/9),FMath::RoundToInt(P.Z/16));
        int32 Id;
        if(const int32* Known=RootIds.Find(Cell))Id=*Known;
        else
        {
            if(Roots.Num()>=Grains*Grains)return int32(-1);
            Id=Roots.AddDefaulted();
            RootIds.Add(Cell,Id);
        }
        auto& Sample=Roots[Id];
        Sample.Foot+=P+FVector3f(0,0,FMath::Clamp(Height*.45f,2.f,27.f));
        Sample.Count++;
        return Id;
    };
    for(auto& Tip:Tips)
    {
        if(!Tip.Count||Tip.High-Tip.Low<1.25f)continue;
        Tip.P/=float(Tip.Count);
        Tip.Width=Tip.Side.Size();
        Tip.Side=Tip.Side.GetSafeNormal();
        Tip.Id=RootSample(Tip.P,Tip.High-Tip.Low);
        Islands++;
    }
    for(int32 I=0;I<V.Num();I++)
    {
        const auto& Tip=Tips[Link[I]];
        if(Tip.Id<0)continue;
        auto& P=V[I];
        const float H=Tip.High-Tip.Low;
        const float F=bCard?P.Color.A/255.f:Sat((float(P.Position.Z)-Tip.Low-.32f)/(H-.32f));
        // UV1 remains the baked sun/shade pair. UV2 selects a physical patch.
        // UV3 stores a nonlinear lever arm in centimetres and tip flexibility.
        int32 Id=Tip.Id;
        const float Lateral=(FVector3f(P.Position)-Tip.P)|Tip.Side;
        if(bCard&&Tip.Width>24)
        {
            const auto Patch=RootSample(Tip.P+Tip.Side*FMath::Clamp(.57f*Lateral,-26.f,26.f),H);
            if(Patch>=0)Id=Patch;
        }
        if(!bCard)P.UV0=FVector2D(Tip.Width>.12f?Sat(.5f+Lateral/Tip.Width):.5f,F);
        P.UV2=FVector2D((Id%Grains+.5f)/Grains,(Id/Grains+.5f)/Grains);
        P.UV3=FVector2D(FMath::Min(bCard?48.f:38.f,H)*F*FMath::Sqrt(F)*(bCard?.79f:1.f),F);
        if(F==0)Anchored++;
    }
    Section.SectionLocalBox=Section.SectionLocalBox.ExpandBy(45.);
}
void FMinagiWash::FinishRoots()
{
    RootIds.Empty();
    for(int32 I=0;I<Roots.Num();I++)
    {
        auto& T=Roots[I];
        T.Foot/=float(T.Count);
        T.Phase=FMath::Fmod(float(I)*2.39996f,6.283185f);
        T.Spring=24.f+6.f*FMath::Sin(.73f*T.Phase+T.Foot.X*.021f);
        Beds.FindOrAdd(MinagiWash::BedKey(T.Foot.X,T.Foot.Y)).Add(I);
    }
    UE_LOG(LogTemp,Display,TEXT("MINAGI FIELD %d strips %d roots %d pinned %d cells"),Islands,Roots.Num(),Anchored,Beds.Num());
}

void FMinagiWash::Reset(UTexture2D* Grass,UTexture2D* Water)
{
    bValid=false;
    Time=0;PeakGrass=PeakLake=0;
    if(Active.Num()||!bAtRest)
    {
        for(int32 I:Active)
        {
            auto& T=Roots[I];
            T.Speed=T.Bend=FVector3f::ZeroVector;
            T.bMoving=false;
        }
        Active.Reset();
        LeafData.Init(MinagiWash::Rest,Grains*Grains);
        MinagiWash::Upload(Grass,LeafData,Grains);
        bAtRest=true;
    }
    if(Life>0)
    {
        Life=0;
        Waves.Init(FRipple{},Side*Side);
        LakeData.Init(MinagiWash::Rest,Side*Side);
        MinagiWash::Upload(Water,LakeData,Side);
    }
}

void FMinagiWash::StirGrass(const FRotor& R,float Dt)
{
    using namespace MinagiWash;
    const FVector3f P=R.Location;
    const FIntPoint Key=BedKey(P.X,P.Y);
    // The tight jet hits the tips first. A shallower sheet runs out along
    // the surface and pushes adjoining stems away from the impact point.
    if(R.Power>.001f)for(int Y=Key.Y-1;Y<=Key.Y+1;Y++)for(int X=Key.X-1;X<=Key.X+1;X++)
    {
        if(auto* Bin=Beds.Find(FIntPoint(X,Y)))for(int32 Id:*Bin)
        {
            auto& T=Roots[Id];
            if(T.bMoving)continue;
            const FVector3f D=P-T.Foot;
            if(D.Z< -15||D.Z>190||D.X*D.X+D.Y*D.Y>124*124)continue;
            T.bMoving=true;
            Active.Add(Id);
        }
    }
    if(Active.IsEmpty())return;
    bAtRest=false;
    for(int32 I=Active.Num()-1;I>=0;I--)
    {
        const int32 Id=Active[I];
        auto& T=Roots[Id];
        const float Z=P.Z-T.Foot.Z;
        const float H=FMath::Clamp(Z,5.f,190.f);
        const FVector2f A=FVector2f(T.Foot.X-P.X,T.Foot.Y-P.Y)+R.Slip*(H*.155f);
        const float Radius=61.f+.268f*H;
        const float Rad2=A.SizeSquared();
        FVector3f Goal=FVector3f::ZeroVector;
        if(R.Power>.001f && Z>-15 && Z<190 && Rad2<Square(Radius))
        {
            const float Strength=(1-Ease((H-19)/171))*Ease((Z+15)/19);
            const float Weight=Square(1-Rad2/Square(Radius))*Strength*R.Power;
            const float Local=FMath::Sin(T.Phase+Time*22);
            const float Wind=FMath::Sin(.071f*A.X-.063f*A.Y+15.3f*Time);
            const float Flutter=.96f+.115f*Wind+.075f*Local+.072f*FMath::Sin(31.5f*Time+T.Phase*.3f);
            FVector2f Flow=A*FMath::InvSqrt(48.f+Rad2);
            const float Split=1-Ease((H-20)/64);
            for(int J=0;J<4&&Split>.001f;J++)
            {
                const FVector2f Offset=A-R.Hub[J];
                const float R2=Offset.SizeSquared();
                const float Jet=Square(Sat(1.f-R2/630.f));
                Flow+=Offset*(Jet*R.Weight[J]*Split*FMath::InvSqrt(R2+9.f)*.87f);
            }
            const float Spin=.083f+.133f*Wind+.095f*Local;
            Flow+=FVector2f(-Flow.Y,Flow.X)*Spin+R.Slip*.21f;
            Flow*=Weight*Flutter;
            const float Length2=Flow.SizeSquared();
            if(Length2>.8136f)Flow*=.902f*FMath::InvSqrt(Length2);
            Goal=FVector3f(Flow.X,Flow.Y,Sat(Weight*Flutter*(1.f-.72f*Sat(Rad2/1068.f))));
        }
        const float K=T.Spring;
        // Damped spring, with a small overshoot on release. Each patch has its
        // own frequency so neighbouring clumps do not march back in unison.
        T.Speed+=((Goal-T.Bend)*Square(K)-T.Speed*(1.03f*K))*Dt;
        T.Bend+=T.Speed*Dt;
        if(Goal.IsNearlyZero(.0008f)&&T.Bend.SizeSquared()<.000012f&&T.Speed.SizeSquared()<.009f)
        {
            T.Speed=T.Bend=FVector3f::ZeroVector;
            T.bMoving=false;
            LeafData[Id]=Rest;
            Active.RemoveAtSwap(I,1,EAllowShrinking::No);
            continue;
        }
        PeakGrass=FMath::Max(PeakGrass,FMath::Max(FMath::Abs(T.Bend.X),FMath::Abs(T.Bend.Y)));
        LeafData[Id]=FColor(Pack(T.Bend.X),Pack(T.Bend.Y),Unit(T.Bend.Z),0);
    }
}

void FMinagiWash::Scroll(FIntPoint Tile)
{
    const FIntPoint Shift=Tile-Centre;
    if(Shift.X==0&&Shift.Y==0)return;
    Centre=Tile;
    // Recenter by WHOLE cells. Do not transport or bilinearly smear waves
    // which the pilot left behind on the previous frame.
    const int Start=1+FMath::Max(0,-Shift.X), Width=Side-2-FMath::Abs(Shift.X);
    FMemory::Memzero(Next.GetData(),Side*Side*sizeof(FRipple));
    // Keep the two boundary rows and columns strictly at rest after a scroll.
    if(Width>0)for(int Y=1+FMath::Max(0,-Shift.Y);Y<Side-1-FMath::Max(0,Shift.Y);Y++)
        FMemory::Memcpy(&Next[Y*Side+Start],&Waves[(Y+Shift.Y)*Side+Start+Shift.X],Width*sizeof(FRipple));
    Swap(Next,Waves);
}

void FMinagiWash::StirWater(const FRotor& R,float Dt)
{
    using namespace MinagiWash;
    const float H=R.Location.Z;  // metres converted to UE cm on import; water is z=0
    const float Height=Sat((H-30)/154);
    const float Force=R.Power*R.Open*(1-Ease(Height));
    if(Force>.002f||R.Splash>.001f) Life=3.55f;
    else Life=FMath::Max(0.f,Life-Dt);
    if(Life<=0)return;
    const FIntPoint Tile(FMath::RoundToInt(R.Location.X/Dx),FMath::RoundToInt(R.Location.Y/Dx));
    if(FMath::Abs(Tile.X-Centre.X)>4||FMath::Abs(Tile.Y-Centre.Y)>4)Scroll(Tile);
    const FVector2f Origin=FVector2f(R.Location.X-Centre.X*Dx,R.Location.Y-Centre.Y*Dx)-R.Slip*(H*.158f);
    const float Split=1-Ease((H-28)/65);
    const float Ramp=Sat(1-H/200);
    const float Width=18.f+.113f*H;
    const float W2=1.f/Square(Width);
    const float Core=34.f+.193f*H;
    const float K=1.f/Square(Core);
    constexpr float C2=(88.f*88.f)/(Dx*Dx);
    const float Loss=1.f-1.97f*Dt;
    // Isotropic nine-point wave equation. SI-like dimensions in cm; substeps
    // cap the Courant number below 0.26. Perimeter loses energy to open water.
    for(int Y=1;Y<Side-1;Y++)
    {
        const float Ay=(Y-Side/2)*Dx-Origin.Y;
        for(int X=1;X<Side-1;X++)
        {
            const int I=Y*Side+X;
            const FRipple& V=Waves[I];
            const float Ax=(X-Side/2)*Dx-Origin.X;
            const float R2=Ax*Ax+Ay*Ay;
            const float Edge=Sat((17-FMath::Min(FMath::Min(X,Side-1-X),FMath::Min(Y,Side-1-Y)))/16.f);
            const float Sponge=1.f-18.f*Dt*Edge*Edge;
            const float Near4=Waves[I-1].H+Waves[I+1].H+Waves[I-Side].H+Waves[I+Side].H;
            const float Far4=Waves[I-Side-1].H+Waves[I-Side+1].H+Waves[I+Side-1].H+Waves[I+Side+1].H;
            const float Lap=(Near4*4+Far4-20*V.H)*(1.f/6);
            float Pressure=0,Mist=0;
            if(Force>.001f && R2<Square(Core*1.53f))
            {
                // Every impact is a hollow plus a rim with zero net integral.
                // Nearby four jets merge with height, then dissipate entirely.
                const float Broad=R2*K;
                const float Beat=FMath::Sin(14.3f*Time+Ax*.073f+1.1f*FMath::Sin(Time*4.46f));
                const float Flutter=FMath::Sin(25.1f*Time+Ay*.179f-Ax*.118f);
                const float Spread=Square(Sat(1-Broad))*(4*Broad-1);
                Pressure+=(1-.67f*Split)*(1+.37f*Beat+.18f*Flutter)*Spread*245.f;
                if(Split>.001f)for(int J=0;J<4;J++)
                {
                    const float F=(Square(Ax-R.Hub[J].X)+Square(Ay-R.Hub[J].Y))*W2;
                    if(F>=1)continue;
                    const float Puff=FMath::Sin((19+2.73f*J)*Time+2.04f*J);
                    Pressure+=Split*R.Weight[J]*(1+.43f*Puff+.28f*Flutter)*Square(1-F)*(4*F-1)*493.f;
                }
                const float Shear=FMath::Sin(.287f*FMath::Sqrt(R2+3)-23.5f*Time+.39f*Beat+.28f*Flutter);
                Mist=Square(Sat(1-.456f*Broad))*(.79f+.18f*Beat+.17f*Flutter)*Force;
                Pressure=Pressure*Force*(.21f+.2f*Ramp)+Mist*(Shear*78.f+38.f*Flutter);
            }
            // A short, annular impact. No recirculating rotor force while
            // the quad floats. The same finite-difference field carries it away.
            if(R.Splash>.001f&&R2<961.f)
            {
                const float F=R2/961.f;
                Pressure+=R.Splash*980.f*Square(1-F)*(4*F-1);
                Mist+=R.Splash*.71f*Square(1-F);
            }
            auto& U=Next[I];
            U.V=(V.V+(C2*Lap-2.1f*V.H+Pressure)*Dt)*Loss*Sponge;
            U.H=(V.H+U.V*Dt)*Sponge;
            U.Chop=FMath::Lerp(V.Chop,Mist,Dt*(Mist>V.Chop?33.f:4.47f));
        }
    }
    Swap(Next,Waves);
}

void FMinagiWash::DrawWater()
{
    using namespace MinagiWash;
    // Slopes and short-lived capillary turbulence feed the station's existing
    // reflection camera. No extra capture or moving decal is needed.
    for(int Y=1;Y<Side-1;Y++)for(int X=1;X<Side-1;X++)
    {
        const int I=Y*Side+X;
        const float A=(Waves[I+1].H-Waves[I-1].H)*(.5f/Dx);
        const float B=(Waves[I+Side].H-Waves[I-Side].H)*(.5f/Dx);
        const auto& V=Waves[I];
        PeakLake=FMath::Max(PeakLake,FMath::Max(FMath::Abs(A),FMath::Abs(B)));
        LakeData[I]=FColor(Pack(A*5.1f),Pack(B*5.1f),Unit(V.Chop*.85f),Unit(FMath::Abs(V.V)*.052f));
    }
}

void FMinagiWash::Advance(const FRotor& R,float Dt,UTexture2D* Grass,UTexture2D* Water,UMaterialInstanceDynamic* Lake)
{
    if(!bValid)
    {
        Last=R.Location;
        Lake->SetVectorParameterValue(TEXT("WakeFrame"),FLinearColor::Transparent);
    }
    bValid=true;
    PeakGrass=0;PeakLake=0;
    const int32 Steps=FMath::Clamp(FMath::CeilToInt(Dt*90.f),1,8);
    const float Step=Dt/Steps;
    const bool bHadWater=Life>0;
    FRotor Sample=R;
    for(int I=0;I<Steps;I++)
    {
        Time+=Step;
        Sample.Location=FMath::Lerp(Last,R.Location,float(I+1)/Steps);
        StirGrass(Sample,Step);
        if(Life>0||Sample.Location.Z<184.f)StirWater(Sample,Step);
    }
    Last=R.Location;
    if(!bAtRest)
    {
        MinagiWash::Upload(Grass,LeafData,Grains);
        bAtRest=Active.IsEmpty();
    }
    if(Life>0)
    {
        DrawWater();
        MinagiWash::Upload(Water,LakeData,Side);
        const FVector2f Axis=FVector2f(R.Location.X,R.Location.Y)-R.Slip*(R.Location.Z*.158f);
        Lake->SetVectorParameterValue(TEXT("RotorAxis"),FLinearColor(Axis.X*.01f,Axis.Y*.01f,R.Location.Z/184.f,0.f));
        Lake->SetVectorParameterValue(TEXT("WakeFrame"),FLinearColor(Centre.X*Dx,Centre.Y*Dx,1.f/(Dx*Side),1));
    }
    else if(bHadWater)
    {
        Waves.Init(FRipple{},Side*Side);
        LakeData.Init(MinagiWash::Rest,Side*Side);
        MinagiWash::Upload(Water,LakeData,Side);
        Lake->SetVectorParameterValue(TEXT("WakeFrame"),FLinearColor::Black);
    }
}

void AMinagiPilot::StepAir(float Dt)
{
    FMinagiWash::FRotor R;
    R.Location=FVector3f(GetActorLocation());
    if(Wash->bValid && (R.Location-Wash->Last).SizeSquared()>240.f*240.f)
        Wash->Reset(StemField,WakeField);
    R.Power=bWash&&!bOnRoad&&!Fall.Active()?FMath::Clamp(FMath::Sqrt(Current/6.6f),.55f,1.78f):0.f;
    if(bWash&&Fall.Phase==EMinagiPhase::Water&&Fall.Stationary<.112f)
        R.Splash=FMath::Clamp(Fall.Speed/44.f,.55f,1.2f)*(1.f-Fall.Stationary/.112f);
    if(Rx.Active())R.Power*=Rx.Flying()?float(FMath::Max(0.,GetActorUpVector().Z)):0.f;
    else if(bSports)R.Power*=FMath::Abs(float(GetActorUpVector().Z));
    const float Yaw=FMath::DegreesToRadians(Heading);
    const FVector2f Forward(FMath::Cos(Yaw),FMath::Sin(Yaw));
    const FVector2f Right(-Forward.Y,Forward.X);
    const float AirSpeed=float(Velocity.Size2D());
    R.Slip=FVector2f(float(Velocity.X),float(Velocity.Y))/(625.f+.55f*AirSpeed);
    if(Rx.Active())
    {
        const auto Up=GetActorUpVector();
        R.Slip+=FVector2f(float(Up.X),float(Up.Y))*.71f;
        R.Slip-=FVector2f(float(Rx.Plant.AirWind.X),float(Rx.Plant.AirWind.Y))*.12f;
    }
    else R.Slip+=Right*((bSports?Acro.Lean:Bank)*.013f)+Forward*(Tip*.034f);
    for(int J=0;J<4;J++)
    {
        R.Hub[J]=Forward*(J<2?9.3f:-9.3f)+Right*(J%2?9.6f:-9.6f);
        R.Weight[J]=4.f*MotorAmps(J)/FMath::Max(1.f,Current);
    }
    // A bank, platform, or deck stops the pressure source. Waves already
    // made in open water continue to disperse when crossing the shoreline.
    if(R.Power>.001f&&R.Location.Z<184.f)
    {
        const FVector2f Centre=FVector2f(R.Location.X,R.Location.Y)-R.Slip*(R.Location.Z*.158f);
        for(int J=0;J<4;J++)
        {
            const auto Hub=Centre+R.Hub[J];
            if(Hull->BlocksWash(FVector3f(Hub.X,Hub.Y,R.Location.Z)))R.Open-=.25f;
        }
    }
    Wash->Advance(R,Dt,StemField,WakeField,LakeShader);
}
