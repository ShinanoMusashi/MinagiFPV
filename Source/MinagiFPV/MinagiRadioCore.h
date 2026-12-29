#pragma once
// Domain code shared by the UE pilot, receiver diagnostics and offline tests.
// Input samples use the descriptor's logical range mapped to [-1,1].
// A positive stick means up or right. Throttle after calibration uses [0,1].
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "MinagiRemoteInput.h"

namespace MinagiRX
{
constexpr int Capacity=16;
enum EStick { Throttle=0, Yaw=1, Pitch=2, Roll=3 };
using FRaw=std::array<float,Capacity>;
using FSticks=std::array<float,4>;
inline float Limit(float V,float A,float B){return std::max(A,std::min(B,V));}
inline float Unit(float V){return Limit(V,0.f,1.f);}
inline float Fraction(int Value,int Low,int High)
{
    return High<=Low?0.f:2.f*Unit(float((double(Value)-Low)/(double(High)-Low)))-1.f;
}
struct FPacket
{
    uint64_t Id=0;              // stable device family / descriptor, never a serial number
    uint64_t Session=0;         // changes across disconnects, even for an identical device
    char Name[144]{};
    int Count=0;
    int ButtonCount=0;
    int Usage[Capacity]{};
    uint32_t Good=0,Buttons=0;
    bool Gamepad=false,EdgeTX=false;
    FRaw Raw{};
    void DecodeEdge(int Channel,int Value)
    {
        if(Channel<0||Channel>=8)return;
        const uint32_t Bit=1u<<Channel;
        if(Value<0||Value>2047){Good&=~Bit;return;}
        Raw[Channel]=float(Value-1024)/(Value>=1024?1023.f:1024.f);
        Good|=Bit;
    }
    bool Valid(int I)const
    {
        return I>=0&&I<Count&&I<Capacity&&bool(Good&(1u<<I))&&std::isfinite(Raw[I]);
    }
};
struct FReceiverList
{
    FPacket Device[8];
    int Count=0;
    bool Open=false;
    double Age=0;
};
struct FLink
{
    int Channel=-1;
    bool Reverse=false;
    float Low=-1,Middle=0,High=1;
    bool Valid(int N)const
    {
        return Channel>=0&&Channel<N&&Channel<Capacity&&Low>=-1.001f&&High<=1.001f&&
            Middle-Low>.06f&&High-Middle>.06f;
    }
    float Eval(float Raw,bool Power,float Dead,bool Spring)const
    {
        if(Power&&!Spring)
        {
            const float V=Unit((Raw-Low)/std::max(.001f,High-Low));
            const float End=std::min(Dead*.33f,.022f);
            return Unit(((Reverse?1.f-V:V)-End)/(1.f-2.f*End));
        }
        float V=Limit((Raw-Middle)/std::max(.001f,Raw<Middle?Middle-Low:High-Middle),-1.f,1.f);
        V=std::copysign(Unit((std::abs(V)-Dead)/(1.f-Dead)),Reverse?-V:V);
        return Power?.5f*(1.f+V):V;
    }
};
struct FRate
{
    float Center=130,MaxRate=650,Expo=.35f;
    // Actual rates. Slope at zero and endpoint are independent of curvature.
    float Evaluate(float Stick)const
    {
        const float X=Limit(Stick,-1,1),Q=X*X;
        return X*(Center+(MaxRate-Center)*std::abs(X)*(1.f-Expo+Expo*Q*Q));
    }
    // Shape small inputs in Angle mode as well. Above the centre the
    // rational curve still reaches the selected bank limit at full travel.
    float AngleStick(float Stick)const
    {
        const float X=Limit(Stick,-1.f,1.f),K=Limit(Center/140.f,.19f,2.15f);
        const float U=X*K/(1.f+(K-1.f)*std::abs(X));
        return U*(1.f-Expo+Expo*U*U);
    }
    bool Valid()const{return Center>=20&&Center<=300&&MaxRate>=Center&&MaxRate<=1250&&Expo>=0&&Expo<=1;}
};
struct FProfile
{
    FLink Axes[4];
    FRate Rates[3]={{110,470,.32f},{140,670,.37f},{140,670,.37f}}; // yaw, pitch, roll
    float Dead=.025f,FilterMs=9,PowerExpo=.15f,EdgeGuard=0;
    bool Spring=false,Learned=false,HoldHeight=false,ModeLatch=false;
    bool SelfLevel=false;
    static constexpr double RateScale(bool Sports,int Stick){return Sports?1.:Stick==Yaw?.65:.55;}
    bool BodyRates(bool Sports)const{return Sports||(!SelfLevel&&!HoldHeight);}
    int NormalMode()const{return HoldHeight?2:SelfLevel?1:0;}
    void SetNormalMode(int Option){SelfLevel=Option!=0;HoldHeight=Option==2;}
    int Reset=0,Mode=0,Boost=0; // 0 = unbound, 1..16 = axis, 17..48 = button
    static FProfile Standard(bool Pad=false)
    {
        FProfile M;
        M.Spring=Pad;
        // AETR is only an initial suggestion. The wizard infers direction too.
        M.Axes[0].Channel=Pad?1:2;M.Axes[1].Channel=Pad?0:3;
        M.Axes[2].Channel=Pad?3:1;M.Axes[3].Channel=Pad?2:0;
        M.Axes[0].Reverse=M.Axes[2].Reverse=Pad;
        if(Pad)M.Dead=.065f;
        return M;
    }
    bool Assisted(bool Sports)const{return HoldHeight&&!Sports;}
    bool BottomThrottle(bool Sports)const{return !Spring&&!Assisted(Sports);}
    static FProfile RadioMaster()
    {
        auto M=Standard();
        // Non-spring throttle has full travel in both rate profiles.
        // Height hold is an explicit alternative in the mapping menu.
        M.ModeLatch=true;
        M.Boost=5;M.Mode=7;M.Reset=8;
        M.Dead=.02f;M.EdgeGuard=.025f;
        return M;
    }
    bool Valid(int N)const
    {
        if(N<4||N>Capacity||!(Dead>=0&&Dead<=.20f&&EdgeGuard>=0&&EdgeGuard<=.05001f&&FilterMs>=0&&FilterMs<=80&&PowerExpo>=0&&PowerExpo<=.9f))return false;
        for(int I=0;I<4;I++)
        {
            if(!Axes[I].Valid(N))return false;
            const int C=Axes[I].Channel;
            if(C+1==Reset||C+1==Mode||C+1==Boost)return false;
            for(int J=0;J<I;J++)if(Axes[J].Channel==C)return false;
        }
        auto AuxValid=[N](int V){return V>=0&&(V<=N||(V>Capacity&&V<=Capacity+32));};
        return Rates[0].Valid()&&Rates[1].Valid()&&Rates[2].Valid()&&
            AuxValid(Reset)&&AuxValid(Mode)&&AuxValid(Boost)&&!(Reset&&Mode==Reset)&&
            !(Boost&&(Boost==Reset||Boost==Mode));
    }
    bool BindAux(int Which,int Value)
    {
        if(Which<0||Which>=3||Value<0||Value>Capacity+32||Assigned(Value-1))return false;
        int* Items[]={&Boost,&Mode,&Reset};
        int& Old=*Items[Which];
        if(Value==Old)return true;
        for(int J=0;Value&&J<3;J++)if(*Items[J]==Value)*Items[J]=Old;
        Old=Value;return true;
    }
    // Optional stick-end guard. A sensor or hand might move the orthogonal
    // axis slightly at a mechanical stop. Fade in only on the outer 18%,
    // preserving small corrections elsewhere, and diagonals above 20%.
    float Orthogonal(float Small,float Main)const
    {
        if(EdgeGuard<=0||std::abs(Main)<=.82f||std::abs(Small)>=.20f)return Small;
        const float A=Unit((std::abs(Main)-.82f)/.18f);
        const float Threshold=EdgeGuard*A*A*(3-2*A);
        return std::copysign(.20f*Unit((std::abs(Small)-Threshold)/(.20f-Threshold)),Small);
    }
    bool Read(const FPacket& P,FSticks& Out)const
    {
        if(!Valid(P.Count))return false;
        for(int I=0;I<4;I++)
        {
            const FLink& A=Axes[I];
            if(!P.Valid(A.Channel))return false;
            Out[I]=A.Eval(P.Raw[A.Channel],I==Throttle,Dead,Spring);
        }
        const float R=Out[Roll],Y=Out[Pitch];
        Out[Pitch]=Orthogonal(Y,R);Out[Roll]=Orthogonal(R,Y);
        return true;
    }
    bool Assigned(int Channel)const
    {
        for(const auto& A:Axes)if(A.Channel==Channel)return true;
        return false;
    }
    void Assign(int I,int Channel)
    {
        // A calibration follows its physical channel when axes are exchanged.
        if(I<0||I>=4||Channel<0||Channel>=Capacity||Axes[I].Channel==Channel)return;
        for(int J=0;J<4;J++)if(Axes[J].Channel==Channel)
        {
            std::swap(Axes[I],Axes[J]);
            Learned=false;
            return;
        }
        if(Reset==Channel+1)Reset=0;
        if(Mode==Channel+1)Mode=0;
        if(Boost==Channel+1)Boost=0;
        Axes[I]=FLink{Channel,false,-1,0,1};
        Learned=false;
    }
    // Return the raw stick position that produces a specific normalized
    // command. The on-screen trainer uses it for exact hover and neutral.
    float Source(int I,float V)const
    {
        const FLink& A=Axes[I];
        if(I==Throttle&&!Spring)
        {
            const float End=std::min(Dead*.33f,.022f);
            const float T=V<=0?0:V>=1?1:End+V*(1-2*End);
            return A.Low+(A.High-A.Low)*(A.Reverse?1-T:T);
        }
        const float U=(A.Reverse?-1:1)*(I==Throttle?V*2-1:V);
        if(std::abs(U)<1.e-6f)return A.Middle;
        const float C=std::copysign(Dead+(1-Dead)*std::abs(U),U);
        return A.Middle+C*(C>0?A.High-A.Middle:A.Middle-A.Low);
    }
    float Collective(float X,float Hover)const
    {
        X=Unit(X);
        const float Mid=Spring?.5f:Hover;
        // Restrict expo to the region around trim. The endpoints and hover
        // point still mean the same thing on all curves.
        const bool Lower=X<Mid;
        const float Signed=(X-Mid)/std::max(.01f,Lower?Mid:1-Mid);
        const float Bend=Signed*(1.f-PowerExpo+PowerExpo*Signed*Signed);
        return Unit(Hover+Bend*(Lower?Hover:1-Hover));
    }
};
struct FAuxSwitch
{
    bool High=false;
    bool Step(const FPacket& P,int Code)
    {
        const bool Was=High;
        if(Code>Capacity&&Code<=Capacity+32)High=(P.Buttons&(1u<<(Code-Capacity-1)))!=0;
        else if(Code>0&&P.Valid(Code-1))High=P.Raw[Code-1]>(High?.12f:.56f);
        else High=false;
        return High&&!Was;
    }
};

enum class EStage { Off, Neutral, Positive, Negative, Returning, Review };
struct FTeach
{
    EStage Stage=EStage::Off;
    FProfile Candidate{};
    FRaw Base{};
    int Axis=0,Found=-1,Probe=-1;
    float Positive=0,Negative=0,Stable=0,Extent=0,Anchor=0;
    bool Tie=false;
    bool Active()const{return Stage!=EStage::Off;}
    void Begin(const FProfile& Current,const FPacket& P)
    {
        *this=FTeach{};
        Stage=EStage::Neutral;Candidate=Current;
        Base=P.Raw;
    }
    void Restart(int I)
    {
        Axis=std::max(0,std::min(3,I));
        Found=Probe=-1;
        Positive=Negative=Stable=Extent=0;
        Tie=false;Stage=EStage::Positive;
    }
    void Back()
    {
        if(Stage==EStage::Review)Restart(3);
        else if(Stage==EStage::Negative||Stage==EStage::Returning)Restart(Axis);
        else if(Axis>0)Restart(Axis-1);
        else *this=FTeach{};
    }
    bool Taken(int Index)const
    {
        for(int I=0;I<Axis;I++)if(Candidate.Axes[I].Channel==Index)return true;
        return false;
    }
    void Step(const FPacket& P,float Dt)
    {
        Dt=Limit(Dt,0,.05f);
        if(Stage==EStage::Off||Stage==EStage::Review)return;
        if(Stage==EStage::Neutral)
        {
            float Peak=0;
            int GoodCount=0;
            for(int I=0;I<P.Count&&I<Capacity;I++)if(P.Valid(I))
            {
                Peak=std::max(Peak,std::abs(P.Raw[I]-Base[I]));
                GoodCount++;
            }
            if(Peak>.065f||GoodCount<4){Stable=0;Base=P.Raw;return;}
            // In an unmodified AETR model, putting the lever at the centre
            // is an easy mistake when coming from Normal's altitude hold.
            if(P.EdgeTX&&!Candidate.Spring&&!Candidate.Learned&&Candidate.Axes[0].Channel==2&&P.Valid(0)&&P.Valid(1)&&P.Valid(2)&&P.Valid(3)
                &&std::abs(P.Raw[0])<.14f&&std::abs(P.Raw[1])<.14f&&std::abs(P.Raw[2])<.65f&&std::abs(P.Raw[3])<.14f)
                {Stable=0;return;}
            for(int I=0;I<P.Count&&I<Capacity;I++)Base[I]+=.19f*(P.Raw[I]-Base[I]);
            Stable+=Dt;
            if(Stable>=.48f)Restart(0);
            return;
        }
        if(Stage==EStage::Positive)
        {
            int Winner=-1;
            float First=0,Second=0;
            for(int I=0;I<P.Count&&I<Capacity;I++)if(P.Valid(I)&&!Taken(I))
            {
                const float Delta=std::abs(P.Raw[I]-Base[I]);
                if(Delta>First){Winner=I;Second=First;First=Delta;}
                else Second=std::max(Second,Delta);
            }
            Tie=Second>.24f&&Second>First*.53f;
            Extent=First;
            const bool Travel=First>=(Axis==0&&!Candidate.Spring?.70f:.36f);
            if(!Travel||Tie||Winner!=Probe)Stable=0;
            Probe=Winner;
            if(!Travel||Tie||Winner<0)return;
            // Wait for an end-stop. A slow, steady sweep must not teach a half-range.
            if(Stable==0||std::abs(P.Raw[Winner]-Anchor)>.022f){Stable=0;Anchor=P.Raw[Winner];}
            Stable+=Dt;
            if(Stable<.112f)return;
            Found=Winner;Positive=P.Raw[Found];Negative=Base[Found];Stable=0;
            Stage=EStage::Negative;
            return;
        }
        if(!P.Valid(Found))return;
        const float V=P.Raw[Found],Rest=Base[Found];
        const float Dir=Positive>Rest?1.f:-1.f;
        const bool Single=Axis==Throttle&&!Candidate.Spring;
        if((V-Positive)*Dir>0)Positive=V;
        if((V-Negative)*Dir<0)Negative=V;
        if(Stage==EStage::Negative)
        {
            Extent=std::abs(Positive-Negative);
            if(Single?std::abs(V-Rest)<.12f:(V-Rest)*Dir<-.32f)
            {
                if(Stable==0||std::abs(V-Anchor)>.022f){Stable=0;Anchor=V;}
                Stable+=Dt;
                if(Stable>=.092f){Stage=EStage::Returning;Stable=0;}
            }
            else Stable=0;
            return;
        }
        if(std::abs(V-Rest)>.095f){Stable=0;return;}
        Stable+=Dt;
        if(Stable<.19f)return;
        FLink A;
        A.Channel=Found;A.Reverse=Dir<0;
        A.Low=std::min(Positive,Negative);A.High=std::max(Positive,Negative);
        A.Middle=Single?.5f*(A.High+A.Low):Rest;
        if(!A.Valid(P.Count)){Restart(Axis);return;}
        Candidate.Axes[Axis]=A;
        if(Axis<3)Restart(Axis+1);
        else
        {
            if(Candidate.Assigned(Candidate.Reset-1))Candidate.Reset=0;
            if(Candidate.Assigned(Candidate.Mode-1))Candidate.Mode=0;
            if(Candidate.Assigned(Candidate.Boost-1))Candidate.Boost=0;
            Candidate.Learned=true;
            Stage=EStage::Review;
        }
    }
};
}

