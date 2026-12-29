// Standalone reference curves for the shipped UE dynamics. No radio needed.
// Compare throttle as displayed after calibration, not absolute PWM or thrust.
// Examples in RADIO.md. No game settings are read or written.
#include "../Source/MinagiFPV/MinagiDynamics.h"
#include <cstdio>
#include <stdexcept>
#include <algorithm>
#include <cmath>

namespace
{
using namespace MinagiRX;
struct Flight
{
    FSetup Setup{};
    FProfile Profile=FProfile::RadioMaster();
    FPlant Body{};
    FSticks Input{};
    Vec Position{-6.2,49.4,12},Velocity{};
    double Energy=0;
    bool Acro=true;
    Flight(int model,double consumed):Energy(consumed)
    {
        Setup.Preset(model);
        Setup.Weather(0);
        if(!Setup.Valid())throw std::logic_error("bad preset");
        const float V=float(25.16-6.6*.032-4.2*Energy/1550.);
        Input[Throttle]=Setup.Trim(V);
        Body.Start({},Input[Throttle],V,Setup);
    }
    void Tick(double dt,bool drain=false)
    {
        Body.Step(Setup,Profile,Input,Acro,Position,Velocity,dt,Position.Z,Energy);
        Position=Position+Velocity*dt;
        if(drain)Energy+=Body.Current*dt/3.6;
    }
    void Run(int n){for(int j=0;j<n;++j)Tick(1./240.);}
};
double Hover(int model,double used)
{
    double lo=.01,hi=.93;
    for(int j=0;j<26;++j)
    {
        const double mid=(lo+hi)*.5;
        Flight f(model,used);
        f.Input[Throttle]=float(mid);
        // Use the last step's vertical acceleration at level, stationary trim.
        // Hold airspeed at zero so drag cannot mask a small trim error.
        for(int i=0;i<720;++i)
        {
            f.Tick(1./240.);
            f.Velocity={}; f.Position.Z=12;
        }
        if(f.Body.Acceleration.Z>0) hi=mid;
        else lo=mid;
    }
    const double result=.5*(lo+hi);
    Flight verify(model,used);
    verify.Input[Throttle]=float(result);
    verify.Run(2400);
    if(std::abs(verify.Velocity.Z)>.002||std::abs(verify.Position.Z-12.)>.03)
        throw std::logic_error("trim outside tolerance");
    return result;
}
Flight Path(int model,int fps)
{
    Flight f(model,0);
    f.Acro=false;
    // Keep the archived 8 s timestep comparison on its centre-hold input trace.
    // Hover, drop and climb measurements below use direct thrust.
    f.Profile.HoldHeight=true;
    f.Setup.Weather(2);
    f.Input[Throttle]=.5f;
    // All changes at whole seconds. This deliberately isolates the integrator
    // from latency due to sampling real control commands at different times.
    const float frame=1.f/fps;
    const int sub=std::clamp(int(std::ceil(frame*240.f-.0001f)),1,20);
    for(int n=0;n<fps*8;++n)
    {
        const int j=n/fps;
        f.Input[Throttle]=j==1?.69f:j==5?.33f:.50f;
        f.Input[Pitch]=j==2?.42f:j==4?-.42f:0.f;
        f.Input[Yaw]=j==3?.2f:0.f;
        f.Input[Roll]=j==5?-.3f:j==6?.3f:0.f;
        for(int k=0;k<sub;++k)f.Tick(double(frame)/sub,true);
    }
    return f;
}
}

int main()
{
    static constexpr const char* names[]={"Cruise","Freestyle","Race"};
    std::puts("preset,menu_percent,full_percent,half_percent,amps_at_hover,roll360_s,drop_1s_m,climb_500ms_mps,cap_error_m");
    double prev=1.;
    for(int model=0;model<3;++model)
    {
        const auto fresh=Hover(model,0),mid=Hover(model,775);
        Flight base(model,0);
        base.Input[Throttle]=float(fresh);
        base.Run(720);
        double rot=0,t=0;
        Flight roll=base;
        roll.Input[Roll]=1;
        while(rot<360&&t<2)
        {
            const double before=roll.Body.Omega.X;
            roll.Tick(1./240.);
            const double delta=-(before+roll.Body.Omega.X)*.5*Degrees/240.;
            if(rot+delta>=360)t+=(360-rot)/delta/240.;
            else t+=1./240.;
            rot+=delta;
        }
        Flight cut=base,burst=base;
        cut.Input[Throttle]=0;
        cut.Run(240);
        burst.Input[Throttle]=1;
        burst.Run(120);
        const auto target=Path(model,60);
        double error=0;
        for(int fps:{30,50,60,75,90,120,144,165,240})
        {
            auto actual=Path(model,fps);
            const double diff=(actual.Position-target.Position).Length();
            if(!std::isfinite(diff))return 3;
            error=std::max(diff,error);
        }
        double drop=base.Position.Z-cut.Position.Z;
        std::printf("%s,%.2f,%.2f,%.2f,%.2f,%.3f,%.3f,%.2f,%.4f\n",names[model],
            base.Setup.Trim()*100.,fresh*100,mid*100,base.Body.Current,t,drop,burst.Velocity.Z,error);
        if(!(mid>fresh&&fresh<prev&&t>.35&&t<1.05&&drop>2.5&&drop<5&&burst.Velocity.Z>3&&error<.08))return 2;
        prev=fresh;
    }
}
