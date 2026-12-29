// Same solver, controls, prop lag and rates as the vehicle in UE. This is
// a repeatable software flight bench, not a flight test of real RC hardware.
#include "../Source/MinagiFPV/MinagiWing.h"
#include <cstdio>
#include <cstdlib>
#include <random>
using namespace MinagiRX;
static int checks=0;
static void test(bool ok,const char* detail)
{
    if(!ok){std::fprintf(stderr,"FAILED %s\n",detail);std::exit(2);}
    ++checks;
}

static constexpr double H=1./240.;
struct Airplane
{
    FSetup s;
    FProfile map=FProfile::RadioMaster();
    FWing w;
    Vec p{0,0,65},v{};
    float level;
    explicit Airplane(int type)
    {
        s.Weather(0);s.Sag=false;w.Kind=type;
        level=float(FWing::Cruise(s,type));
        w.Launch(s,Attitude::Arc({0,-w.Model().TrimAngle(),0}),p,v,level);
        v={FWing::TrimSpeed(s,type),0.,0.};
    }
    void run(int n,FSticks sticks,bool fast=false,double dt=H)
    {
        for(int j=0;j<n;j++){w.Step(s,map,sticks,fast,p,v,dt,0);p=p+v*dt;}
    }
};
static void wingBench(int type)
{
    Airplane initial(type);
    const auto& a=initial.w.Model();
    const auto trim=FWing::TrimSpeed(initial.s,type),vs=FWing::StallSpeed(initial.s,type);
    const auto cruise=initial.level;
    initial.run(30*240,{cruise,0,0,0});
    auto glide=initial,fast=initial,slow=initial,stall=initial,climb=initial;
    test(std::isfinite(initial.v.Z)&&vs<trim,"reference stall and trim");
    glide.run(12*240,{});
    const double glideRatio=(glide.p.X-initial.p.X)/(initial.p.Z-glide.p.Z);
    fast.run(90,{cruise,0,0,1},true);
    slow.run(90,{cruise,0,0,1});
    climb.run(480,{.93f,0,0,0});
    int i=0;
    while(!stall.w.Stalled&&i++<1440)stall.run(1,{.11f,0,-1,0},true);
    const double pullup=stall.w.Speed;
    std::printf("wing %d %.0f g %.1f g/dm2   trim %.3f m/s @ %.2f%% (vz %+.4f), Vs %.3f   glide %.2f:1   roll %.2f/%.2f deg/s  climb %.2f m/2s   stall %.2f at %.2f s\n",
          type,a.Kg*1000,a.Kg*10/a.Area,trim,100*cruise,initial.v.Z,vs,glideRatio,-slow.w.Omega.X*Degrees,
          -fast.w.Omega.X*Degrees,climb.p.Z-initial.p.Z,pullup,i*H);
    test(std::abs(initial.v.Z)<.43,"level cruise");
    test(glideRatio>4&&glideRatio<25&&glide.w.RPM()<1,"unpowered glide");
    test(slow.w.Omega.X<-.6&&fast.w.Omega.X<slow.w.Omega.X*1.35,"dual rates");
    test(climb.p.Z>initial.p.Z+1.2,"climbing under power");
    test(stall.w.Stalled,"post-stall separation");
    stall.run(330,{.55f,0,.18f,0},true);
    stall.run(1200,{cruise,0,0,0});
    test(!stall.w.Stalled&&stall.w.Speed>vs,"lower nose and recover");
    const auto& w=fast.w;
    test(w.LeftDeg>0&&w.RightDeg<0,"positive roll produces left down and right up");
    if(type==Sail||type==Bush)
    {
        auto deployed=initial;
        deployed.w.LandingStep=2;
        deployed.run(384,{cruise,0,0,0});
        std::printf("      devices %.0f%%, speed %.2f, lift %.3f g, dz %.3f, Vs %.2f\n",100*deployed.w.Devices,deployed.w.Speed,deployed.w.LoadFactor,
                    deployed.p.Z-initial.p.Z,FWing::StallSpeed(initial.s,type,1));
        test(deployed.w.Devices==1&&deployed.w.Speed<trim,"deployed control devices");
        if(type==Sail)
        {
            test(FWing::StallSpeed(initial.s,type,1)>vs&&deployed.p.Z<initial.p.Z,"spoilerons increase sink");
            test(std::abs(w.LeftDeg/w.RightDeg+.5)<.0001,"glider 2:1 differential");
            test(glide.w.Fold>.99&&glideRatio>12,"folding prop reduces drag");
            glide.run(185,{.82f,0,0,0});test(glide.w.Fold<.02,"prop unfolds");
        }
        else test(FWing::StallSpeed(initial.s,type,1)<vs&&deployed.p.Z>initial.p.Z,"flaps initially balloon");
    }
    auto yaw=initial;
    yaw.run(128,{cruise,1,0,0});
    if(type==Delta)
    {
        test(yaw.w.Omega.Z==0&&yaw.w.RudderDeg==0,"no yaw servo");
        auto mix=initial;
        mix.run(120,{cruise,1,-1,1},true);
        test(mix.w.RightDeg>=-26&&mix.w.LeftDeg<1&&mix.w.LeftDeg>mix.w.RightDeg,"combined elevons saturate");
    }
    else test(yaw.w.Omega.Z>.01&&yaw.w.RudderDeg<0,"rudder authority");
    auto payload=initial.s;
    payload.Mass*=1.21f;
    test(std::abs(FWing::StallSpeed(payload,type)/vs-1.1)<1.e-5,"mass scales reference stall speed");
    auto low=initial,high=initial;
    for(auto* q:{&low,&high})
    {
        const int hz=q==&low?240:480;
        q->run(hz/2,{cruise,.12f,-.09f,.25f},true,1./hz);
        q->run(hz,{cruise,0,-.13f,0},true,1./hz);
    }
    test((low.p-high.p).Length()<.12,"step-size convergence");
}

struct Quad
{
    FSetup s;
    FProfile map=FProfile::RadioMaster();
    FPlant w;
    Vec p{0,0,70},v{};
    double used=0;
    float lever;
    Quad()
    {
        s.Weather(0);s.Ground=false;
        lever=s.Trim();w.Start({},lever,24.9f,s);
        for(int j=0;j<480;j++)step({lever,0,0,0});
    }
    void step(FSticks sticks,bool sport=false,double agl=50.)
    {
        w.Step(s,map,sticks,sport,p,v,H,agl,used);
        p=p+v*H;
        used+=w.Current*H/3.6;
    }
};
static void quadBench()
{
    const Quad level;
    const auto& map=level.map;
    const float neutral=level.lever;
    double maxerr=0;
    for(auto r:map.Rates)for(int n=-1000;n<=1000;n++)
    {
        const double x=n/1000.;
        // Independently evaluate the Actual Rates polynomial documented in rc.c.
        const double shaped=std::abs(x)*(x*std::pow(x,4.)*r.Expo+x*(1.-r.Expo));
        const double ref=x*r.Center+shaped*std::max(0.f,r.MaxRate-r.Center);
        maxerr=std::max(maxerr,std::abs(r.Evaluate(float(x))-ref));
        test(maxerr<.00035,"actual rates");
    }
    std::printf("quad trim %.3f%% @ 24.9V, simulated %.2f A %.3f V, rate max error %.8f deg/s\n",
            100*neutral,level.w.Current,level.w.Volts,maxerr);
    test(map.Axes[Throttle].Channel==2&&map.Axes[Roll].Channel==0&&map.Axes[Pitch].Channel==1&&map.Axes[Yaw].Channel==3,"mode 2 AETR");
    test(map.Boost==5&&map.Mode==7&&map.Reset==8&&map.BottomThrottle(false)&&map.BottomThrottle(true),"Zorro CH5/7/8");
    for(int mode=0;mode<2;mode++)for(int axis=1;axis<4;axis++)
    {
        Quad q;
        FSticks s{neutral,0,0,0};s[axis]=1;
        const auto target=map.RateScale(mode,axis)*map.Rates[axis-1].MaxRate;
        int rise10=-1,rise90=-1,brake=-1;
        double peak=0,end=0;
        for(int i=1;i<=168;++i)
        {
            q.step(s,mode);
            const auto omega=q.w.Omega;
            end=(axis==Yaw?omega.Z:axis==Pitch?omega.Y:-omega.X)*Degrees;
            if(end>target*.1&&rise10<0)rise10=i;
            if(end>target*.9&&rise90<0)rise90=i;
            peak=std::max(peak,end);
        }
        s[axis]=0;
        for(int i=1;i<=240;++i)
        {
            q.step(s,mode);
            if(q.w.Omega.Length()*Degrees>.05*target)brake=i;
        }
        const Attitude a=q.w.Q;
        const Vec old=q.p;
        for(int i=0;i<240;++i)q.step(s,mode);
        const auto dq=a.Conjugate()*q.w.Q;
        const auto drift=2*std::acos(Bound(std::abs(dq.W),0.,1.))*Degrees;
        std::printf("quad %s %s target %.1f actual %.2f peak %.2f  10/90 %.1f/%.1fms brake5%% %.1fms drift %.6f deg\n",
           mode?"high":"low",axis==Yaw?"yaw":axis==Pitch?"pitch":"roll",target,end,peak,1000*H*rise10,1000*H*rise90,1000*H*(brake+1),drift);
        test(rise10>=1&&rise90>rise10&&rise90<65&&std::abs(end/target-1.)<.01,"rate rise and tracking");
        test(peak<target*1.24&&brake<74&&drift<.02&&(q.p-old).Length()>.1,"rate settling, no auto-level");
    }
    Quad battery;
    const double atHover=battery.w.Volts;
    for(int i=0;i<240;i++)battery.step({1,0,0,0},true);
    const auto punch=battery.w;
    for(int i=0;i<240;i++)battery.step({0,0,0,0},true);
    std::printf("quad punch %.3f -> %.3f V, %.1f A %.2fg thrust, recover %.3f V, idle support %.3fg\n",
        atHover,punch.Volts,punch.Current,punch.Support,battery.w.Volts,battery.w.Support);
    test(punch.Volts<atHover-1&&punch.Support>3&&battery.w.Volts>punch.Volts+1&&battery.w.Support<.1,"sag and idle drop");
    auto ground=level,clear=level,down=level,slip=level;
    ground.s.Ground=clear.s.Ground=true;
    down.v={0,0,-4.5};slip.v={7,0,-4.5};
    const FSticks stick{neutral,0,0,0};
    ground.step(stick,false,.1);clear.step(stick,false,2.);
    down.step(stick);slip.step(stick);
    std::printf("quad influence 10cm %.1f%%, straight descent %.1f%%, diagonal %.1f%%\n",100*(ground.w.Support/clear.w.Support-1),
                100*(down.w.Support/clear.w.Support-1),100*(slip.w.Support/clear.w.Support-1));
    test(ground.w.Support>1.07*clear.w.Support&&down.w.Support<.93*clear.w.Support&&slip.w.Support>down.w.Support,"wash and ground cushion");
    auto angle=level;
    angle.w.Q=Attitude::Arc({.48,0,0});
    auto rate=angle;
    angle.map.SetNormalMode(1);
    for(int j=0;j<480;++j){angle.step(stick);rate.step(stick);}
    test(std::abs(rate.w.Q.X)>.2&&std::abs(angle.w.Q.X)<.01&&rate.v.Y< -1,"angle option and rate default");
}
static void switches()
{
    auto map=FProfile::RadioMaster();
    FPacket p;p.Count=8;p.Good=255;p.Id=47;
    FSurfaceSwitch sw;
    test(sw.Read(map,p,0)<0,"no mapping on first launch");
    sw.Cycle(map,p,1);
    test(sw.Channel==6,"first unused Zorro slot");
    p.Raw[5]=-.47f;
    test(sw.Read(map,p,0)==0&&sw.Read(map,p,1)==1,"low hysteresis");
    p.Raw[5]=.44f;
    test(sw.Read(map,p,1)==1&&sw.Read(map,p,2)==2,"high hysteresis");
    p.Raw[5]=.86f;
    test(sw.Read(map,p,0)==2,"switch direct full");
    sw.Cycle(map,p,1);
    test(sw.Read(map,p,1)==0,"switch reversed");
    test(map.BindAux(1,6)&&sw.Read(map,p,0)<0,"assigned AUX has priority");
    map.BindAux(1,7);p.Good=0xdf;
    test(sw.Read(map,p,2)<0,"missing channel ignored");
    p.Good=255;p.Id=7;
    test(sw.Read(map,p,0)<0,"other hardware ignored");
}
static void endurance()
{
    std::mt19937 r(44);
    std::uniform_real_distribution<float> unit(-1.f,1.f);
    for(int type=0;type<FleetSize;++type)
    for(int climate=0;climate<4;++climate)
    for(int tune=0;tune<3;++tune)
    {
        Airplane q(type);
        q.s.Sag=true;q.s.Weather(climate);
        if(tune==1){q.s.Mass=.32f;q.s.RotorMs=12;q.s.Thrust=58;q.s.Drag=.35f;}
        if(tune==2){q.s.Mass=1.2f;q.s.RotorMs=75;q.s.Thrust=18;q.s.Drag=2.2f;}
        for(int j=0;j<650;++j)
        {
            q.w.LandingStep=j%3;
            q.run(24,{.5f+.5f*unit(r),unit(r),unit(r),unit(r)},j%2);
            const auto& v=q.w.Q;
            test(std::isfinite(q.p.Length())&&q.v.Length()<=65.00001&&std::abs(v.X*v.X+v.Y*v.Y+v.Z*v.Z+v.W*v.W-1.)<1.e-7&&
                 q.w.Amps>=0&&q.w.Devices>=0&&q.w.Devices<=1&&q.w.Fold>=0&&q.w.Fold<=1&&std::abs(q.w.LeftDeg)<=39&&std::abs(q.w.RightDeg)<=39,
                 "airspeed cap, controls and quaternion under gusts");
        }
    }
}
int main()
{
    quadBench();switches();
    for(int i=0;i<FleetSize;++i)wingBench(i);
    endurance();
    std::printf("Minagi airframe bench %d checks passed\n",checks);
}
