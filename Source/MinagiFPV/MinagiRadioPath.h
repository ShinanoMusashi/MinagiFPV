#pragma once
#include "MinagiDynamics.h"

// Reproducible transmitter input for QA and capture. The actor, camera, wind,
// motor mix and contacts are always integrated by the normal flight path.
namespace MinagiDemo
{
using namespace MinagiRX;
// Existing demo recordings were flown with optional altitude hold in
// their first segment. Keep those inputs independent of new pilot defaults.
inline FProfile FilmProfile()
{
    FProfile M=FProfile::RadioMaster();
    M.SetNormalMode(2);
    return M;
}
constexpr int Total=2520, Apply=646, Launch=1032, Free=1500, Wind=1908, End=2390;
constexpr int Order[]={4,1,6,2}; // shuffled + inverted regression fixture
constexpr int AETR[]={2,3,1,0}; // film uses the actual Zorro layout
inline float Smooth(float T){T=Unit(T);return T*T*(3-2*T);}
inline float Ramp(int N,int A,int B){return Smooth(float(N-A)/float(B-A));}
inline float Pulse(int N,int A,int B,int C,int D){return Ramp(N,A,B)-Ramp(N,C,D);}
inline FPacket Raw(FSticks Stick)
{
    FPacket Packet;
    Packet.Id=0x7400000000000025ull;Packet.Session=0x25;
    Packet.Count=8;Packet.Good=255;Packet.ButtonCount=6;
    constexpr char Title[]="TEST   /   8 CH";
    for(unsigned J=0;J<sizeof(Title);J++)Packet.Name[J]=Title[J];
    Packet.Raw={-.1f,.035f,-.022f,-1.f,0.f,.12f,.04f,1.f};
    for(int I=0;I<4;I++)
    {
        const float V=(I==Throttle?2*Stick[I]-1:Stick[I])*(I==0||I==2?-1:1);
        Packet.Raw[Order[I]]+=V*(V>0?.903f:.827f);
    }
    return Packet;
}
inline FSticks Teach(int N)
{
    FSticks S{};
    if(N>=108&&N<572)
    {
        const int I=(N-108)/116,F=(N-108)%116;
        const float Sweep=Ramp(F,5,28)-Ramp(F,45,78)*(I?2:1)+(I?Ramp(F,89,98):0);
        S[I]=Sweep;
    }
    if(N>=585&&N<630)S[Pitch]=.57f*Pulse(N,585,600,611,627);
    if(N>=670&&N<749)S[Yaw]=.72f*Pulse(N,670,690,701,721)-.34f*Pulse(N,710,722,732,744);
    if(N>=750&&N<878)S[Roll]=.9f*Pulse(N,750,795,799,820)-.65f*Pulse(N,820,841,847,874);
    return S;
}
inline FSticks Pilot(int N)
{
    FSticks S{};
    if(N<Launch)return Teach(N);
    const int Origin=N<Free?Launch:N<Wind?Free:Wind;
    const int F=N-Origin;
    if(N>=End)return S;
    if(N>=2304){S[0]=.34f*Ramp(N,2324,2341);return S;}
    if(Origin==Launch)
    {
        S[0]=.50f*Ramp(F,8,35)+.097f*Pulse(F,60,110,181,221)-.133f*Pulse(F,190,222,286,317)+.094f*Pulse(F,300,334,369,407);
        S[2]=.681f*Pulse(F,59,112,173,241)-.48f*Pulse(F,210,255,326,382);
        S[3]=-.14f*Pulse(F,77,113,189,209)+.24f*Pulse(F,196,245,282,309);
        S[1]=.069f*Pulse(F,100,156,189,227);
    }
    if(Origin==Free)
    {
        S[0]=.322f*Ramp(F,21,45)+.107f*Pulse(F,45,78,122,139)-.19f*Pulse(F,132,144,165,178)+.159f*Pulse(F,167,187,219,251);
        S[Roll]=Pulse(F,126,132,160,166);
        S[Pitch]=.177f*Pulse(F,62,69,91,100)+.089f*Pulse(F,236,260,271,280);
        S[Yaw]=-.2f*Pulse(F,278,313,324,361);
    }
    if(Origin==Wind)
    {
        S[0]=.32f*Ramp(F,21,47)-.32f*Ramp(F,232,270);
        S[Roll]=.215f*Pulse(F,136,156,187,213);
    }
    return S;
}
inline FPacket Sample(int N,const FProfile& M)
{
    const auto S=Pilot(N);
    FPacket Packet=Raw(S);
    Packet.EdgeTX=true;Packet.ButtonCount=24;
    Packet.Raw={S[Roll],S[Pitch],2*S[0]-1,S[Yaw],-1,-1,-1,-1};
    // Show all three channels in the paused monitor, where no switches fire.
    if(N>=824&&N<842)Packet.Raw[4]=1;
    if(N>=842&&N<860)Packet.Raw[6]=1;
    if(N>=860&&N<881)Packet.Raw[7]=1;
    if(N>=Free&&N<Wind)Packet.Raw[6]=1;
    if(N>=2304&&N<2316)Packet.Raw[7]=1;
    if(N>=Launch)
        for(int I=0;I<4;I++)Packet.Raw[AETR[I]]=M.Source(I,S[I]);
    return Packet;
}
}
