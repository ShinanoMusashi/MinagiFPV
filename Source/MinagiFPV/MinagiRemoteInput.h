#pragma once
#include <algorithm>
#include <cmath>

namespace MinagiRemoteMath
{
constexpr int Full=2047, Mid=1024;
inline float Centre(float V,float DeadZone)
{
    V=std::clamp(V,-1.f,1.f);
    const float A=std::max(0.f,(std::abs(V)-DeadZone)/(1.f-DeadZone));
    return V<0?-A:A;
}
inline float Stick(int Raw){return Centre(float(Raw-Mid)/float(Full-Mid),.02f);}
inline float Lever(int Raw){return std::clamp((float(Raw)/float(Full)-.02f)/.96f,0.f,1.f);}
}

// The throttle does not spring back. After a restart or a mode change it stays
// disconnected until it passes the neutral point of that mode once.
struct FMinagiThrottleGate
{
    bool Open=false;
    void Close(){Open=false;}
    // Normal: middle is hover, -1..1. Sports: bottom is no drive, 0..1.
    float Pass(float Throttle,bool Sports)
    {
        const float V=Sports?Throttle:MinagiRemoteMath::Centre(2*Throttle-1,.08f);
        if(V==0)Open=true;
        return Open?V:0.f;
    }
};

