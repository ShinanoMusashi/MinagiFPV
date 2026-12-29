#include "MinagiBasin.h"
#include "ProceduralMeshComponent.h"

void FMinagiBasin::Survey(const FProcMeshSection& Mesh)
{
    const auto& I=Mesh.ProcIndexBuffer;
    auto P=[&](int J){return Mesh.ProcVertexBuffer[I[J]].Position;};
    for(int K=0;K<I.Num();K+=3)
    {
        const FVector A=P(K),B=P(K+1),C=P(K+2),U=B-A,V=C-A;
        const double Den=U.X*V.Y-U.Y*V.X;
        if(FMath::Abs(Den)<1.e-4||FMath::Min3(A.Z,B.Z,C.Z)>0.)continue;
        const int X0=FMath::Max(-Half,FMath::CeilToInt(FMath::Min3(A.X,B.X,C.X)/Pitch));
        const int X1=FMath::Min(Half,FMath::FloorToInt(FMath::Max3(A.X,B.X,C.X)/Pitch));
        const int Y0=FMath::Max(0,FMath::CeilToInt(FMath::Min3(A.Y,B.Y,C.Y)/Pitch));
        const int Y1=FMath::Min(Rows-1,FMath::FloorToInt(FMath::Max3(A.Y,B.Y,C.Y)/Pitch));
        for(int Y=Y0;Y<=Y1;++Y)for(int X=X0;X<=X1;++X)
        {
            const double DX=X*Pitch-A.X,DY=Y*Pitch-A.Y;
            const double S=(DX*V.Y-DY*V.X)/Den,T=(DY*U.X-DX*U.Y)/Den;
            if(S<-.00001||T<-.00001||S+T>1.00001)continue;
            auto& Z=Shelf[Half+X+Y*Width];
            Z=FMath::Max(Z,float(A.Z+S*U.Z+T*V.Z));
        }
    }
}

// The shoal rises again around the old gate, then shelves away into open water.
float FMinagiBasin::Sounding(double X,double Y)
{
    const double Swell=39.*FMath::Sin(.0031*X+.0014*Y)+18.*FMath::Sin(.0062*Y-.004*X)
                       +8.*FMath::Sin(.0085*X+.0151*Y);
    const double U=X/1270.,V=(Y-2190.)/725.;
    return float(-506.+Swell+215.*FMath::Exp(-U*U-V*V));
}
float FMinagiBasin::ShelfDepth(double X,double Y)const
{
    const float Base=Sounding(X,Y);
    if(Y<0||Y>=Pitch*(Rows-1)||FMath::Abs(X)>=Pitch*Half)return Base;
    const double FX=X/Pitch+Half,FY=Y/Pitch;
    const int A=int(FX),B=int(FY);
    auto Probe=[&](int I,int J){return FMath::Max(Base,Shelf[I+J*Width]);};
    return FMath::Min(-13.f,float(FMath::Lerp(
        FMath::Lerp(Probe(A,B),Probe(A+1,B),FX-A),
        FMath::Lerp(Probe(A,B+1),Probe(A+1,B+1),FX-A),FY-B)));
}

// The main survey precedes building the sediment. Include only nearby
// newly added stones in the final floor query. Ignore soft algae.
float FMinagiBasin::Bottom(double X,double Y)const
{
    double Surface=ShelfDepth(X,Y);
    if(const auto* Indices=Bins.Find(Cell(X,Y)))for(int K:*Indices)
    {
        const auto& Stone=Gravel[K];
        const double U=(X-Stone.Centre.X)/Stone.Radius.X;
        const double V=(Y-Stone.Centre.Y)/Stone.Radius.Y;
        const double D=1.-U*U-V*V;
        if(D>0.)Surface=FMath::Max(Surface,Stone.Centre.Z+Stone.Radius.Z*FMath::Sqrt(D));
    }
    return float(Surface);
}

void FMinagiBasin::SlidePastPiles(FVector& P,FVector& Speed,double Radius)
{
    if(FMath::Abs(P.Y-2200.)>110.||FMath::Abs(P.X)>300.)return;
    const double Side=P.X<0.?-1.:1.;
    const FVector Axis((182.4-.031*P.Z)*Side,2200.,P.Z);
    const FVector Diff=P-Axis;
    const double R=Radius+22.8+5.*FMath::SmoothStep(210.,231.,-P.Z);
    const double L=Diff.Size();
    if(L>=R)return;
    const FVector N=L>.0001?Diff/L:FVector(0,-1,0);
    P=Axis+N*R;
    Speed-=N*FMath::Min(0.,Speed|N);
}

void FMinagiBasin::Build(FProcMeshSection& Out)
{
    auto& Vert=Out.ProcVertexBuffer;
    auto& Id=Out.ProcIndexBuffer;
    auto Add=[&](FVector P,FVector N,FVector Hue)
    {
        FProcMeshVertex V;
        V.Position=P;V.Normal=N.GetSafeNormal();V.UV0=FVector2D(P.X*.004,P.Y*.004);
        V.Tangent=FProcMeshTangent((FMath::Abs(V.Normal.Z)>.98?FVector::RightVector^V.Normal:
            FVector::UpVector^V.Normal).GetSafeNormal(),false);
        V.Color=FLinearColor(Hue.X,Hue.Y,Hue.Z).ToFColor(false);
        Out.SectionLocalBox+=P;
        Vert.Add(V);
    };
    auto Quad=[&](uint32 A,uint32 B,uint32 C,uint32 D){Id.Append({A,B,C,A,C,D});};
    FRandomStream Rand(138781);
    auto R=[&](){return double(Rand.GetFraction());};
    // Existing rock and gravel geometry sits on top of this continuous mesh.
    constexpr uint32 W=451,H=363;
    for(uint32 J=0;J<H;++J)for(uint32 I=0;I<W;++I)
    {
        double X=(double(I)-225)*60.,Y=double(J)*60.-7000.;
        FVector N(Sounding(X-8,Y)-Sounding(X+8,Y),Sounding(X,Y-8)-Sounding(X,Y+8),16);
        const double Var=.70+.31*R()+.18*FMath::Sin(.019*X+.012*Y);
        Add({X,Y,Sounding(X,Y)},N,FVector(.218,.204,.137)*Var);
        if(I&&J){const uint32 K=I+J*W;Quad(K-W-1,K-1,K,K-W);}
    }
    // Continue the two 45 cm-diameter piles at their measured waterline.
    // Marine staining, sediment bands and irregular stone footings.
    auto Rock=[&](FVector P,double RX,double RY,double RZ)
    {
        const uint32 Base=Vert.Num();
        Gravel.Add(FStone{P,FVector(RX*1.08,RY*1.08,RZ)});
        const double Phase=6.28*R(),Tint=.14+.24*R();
        constexpr uint32 Count=7;
        for(uint32 J=0;J<3;++J)for(uint32 K=0;K<Count;++K)
        {
            const double A=Phase+2.*PI*K/Count+J*.16;
            double C=FMath::Cos(A),S=FMath::Sin(A);
            const double Radius=(.78+.37*R())*(J==2?.43:J==1?1.:.83);
            const double Z=(J==2?.84:J==1?.24:-.72)+.27*(R()-.5);
            Add(P+FVector(RX*C*Radius,RY*S*Radius,RZ*Z),FVector(C*Radius,S*Radius,Z*1.6),
                FVector(.91,.96,.83)*(Tint*(.19+.43*J)));
            if(J){const uint32 L=Base+(J-1)*Count+K,M=Base+(J-1)*Count+(K+1)%Count;Quad(L,L+Count,M+Count,M);}
        }
        for(uint32 I=1;I<Count-1;++I)Id.Append({Base+2*Count,Base+2*Count+I+1,Base+2*Count+I});
    };
    for(int Sign:{-1,1})
    {
        const uint32 Base=Vert.Num();
        const double Centre=Sign*182.4;
        constexpr uint32 Count=26;
        for(uint32 J=0;J<21;++J)for(uint32 I=0;I<Count;++I)
        {
            const double A=2.*PI*I/Count;
            const double Z=-.3-21*J;
            const double Radius=22.35+.44*R()+(J>=11?5.:0.);
            const FVector N(FMath::Cos(A),FMath::Sin(A),0);
            const FVector Paint=J==0?FVector(.31,.116,.044):J<=1?FVector(.14,.202,.042):
                J>=11?FVector(.13,.132,.116):FVector(.187,.108,.064);
            Add(FVector(Centre-.031*Z*Sign,2200.,Z)+N*Radius,N,Paint*(.53+.57*R()));
            if(J){const uint32 L=Base+(J-1)*Count+I,M=Base+(J-1)*Count+(I+1)%Count;Quad(L,M,M+Count,L+Count);}
        }
        for(int I=0;I<46;++I)
        {
            const double A=R()*2.*PI,B=29+R()*101.;
            double X=Centre+B*FMath::Cos(A),Y=2200.+B*FMath::Sin(A);
            Rock({X,Y,Sounding(X,Y)},10+R()*42.,15+R()*34.,9+R()*32.);
        }
    }
    // Shoals, not a tiled decal. Thin grass blades follow small bent stems.
    for(int L=0;L<920;++L)
    {
        const double X=(R()-.5)*(L<470?2180.:11100.);
        const double Y=380.+R()*(L<640?2560.:7250.);
        const bool Plant=R()>.49;
        const int Patch=3+int(R()*9);
        for(int I=0;I<Patch;++I)
        {
            const double U=X+(R()-.5)*245,V=Y+(R()-.5)*211;
            const double Z=ShelfDepth(U,V);
            if(Z>-45.)continue;
            if(!Plant)
            {
                const double Scale=(5.+R()*26.)*FMath::Min(1.,-Z*.006);
                Rock({U,V,Z},Scale,Scale*(.56+R()*.61),Scale*(.38+R()*.43));
                continue;
            }
            const int Leaves=3+int(R()*5.);
            const double Height=(17.+R()*80.)*FMath::Min(1.,-Z*.0052);
            for(int K=0;K<Leaves;++K)
            {
                double A=6.28*R(),H0=Height*(.52+R()*.54),Bend=.2+R()*.48;
                FVector D(FMath::Cos(A),FMath::Sin(A),0),Side(-D.Y,D.X,0);
                const double Width0=.55+R()*1.25;
                for(int J=0;J<=4;++J)
                {
                    const double V0=J*.25;
                    const FVector P=FVector(U,V,Z-4)+D*(H0*Bend*V0*V0)+
                        FVector(7*V0*V0+3.*FMath::Sin(5*V0),0,H0*V0);
                    const FVector Colour=FVector(.108,.205,.045)*(.31+.79*V0)*(.7+.51*R());
                    const FVector Wide=Side*(Width0*(1.-.96*V0*V0));
                    const uint32 I0=Vert.Num();
                    Add(P-Wide,D+FVector(0,0,V0),Colour);
                    Add(P+Wide,D+FVector(0,0,V0),Colour);
                    if(J)Quad(I0-2,I0-1,I0+1,I0);
                }
            }
        }
    }
    for(int I=0;I<Gravel.Num();++I)
    {
        const auto& Stone=Gravel[I];
        const auto A=Stone.Centre-Stone.Radius,B=Stone.Centre+Stone.Radius;
        const auto First=Cell(A.X,A.Y),Last=Cell(B.X,B.Y);
        for(int X=First.X;X<=Last.X;X++)for(int Y=First.Y;Y<=Last.Y;Y++)
            Bins.FindOrAdd(FIntPoint(X,Y)).Add(I);
    }
}
