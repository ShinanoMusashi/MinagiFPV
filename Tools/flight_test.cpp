// Engine-independent tests for the production aerodynamics and the two audio renderers.
// Run from the project root. No device, joystick or user settings are used.
#include "../Source/MinagiFPV/MinagiWing.h"
#include "../Source/MinagiFPV/MinagiFieldDSP.h"
#include "../Source/MinagiFPV/MinagiRotorDSP.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <random>
using namespace MinagiRX;

static int count=0;
static void check(bool ok,const char* test)
{
    if(!ok){std::fprintf(stderr,"FAIL %s\n",test);std::exit(1);}
    ++count;
}

struct Air
{
    FSetup s;
    FProfile m=FProfile::RadioMaster();
    FWing w;
    Vec p{0,0,36},v{};
    Air(){s.Weather(0);s.Sag=false;}
    void toss(double lever)
    {
        w.Launch(s,Attitude::Arc({0,-FWing::TrimAlpha,0}),p,v,float(lever));
    }
    void move(int n,FSticks sticks,bool fast=false,bool boost=false)
    {
        for(int i=0;i<n;++i)
        {
            w.Step(s,m,sticks,fast,p,v,1./240,0,boost);
            p=p+v*(1./240);
        }
    }
    double bank()const{return std::atan2(-w.Q.Rotate({0,1,0}).Z,w.Q.Rotate({0,0,1}).Z)*Degrees;}
};

static void wing()
{
    Air a;
    const double vs=FWing::StallSpeed(a.s),trim=FWing::TrimSpeed(a.s);
    const float cruise=FWing::Cruise(a.s);
    check(vs>5&&vs<7&&trim>9&&trim<11&&cruise>.37&&cruise<.57,"physical trim");
    a.toss(cruise);
    a.move(240*20,{cruise,0,0,0});
    check(std::abs(a.v.Z)<.25&&std::abs(a.w.Speed-trim)<.3&&a.p.X>183,"cruise equilibrium");
    Air coast=a;
    coast.move(240*7,{});
    check(coast.w.RPM()<1&&coast.p.Z<a.p.Z-3&&coast.p.X>a.p.X+50&&coast.w.Speed>vs,"unpowered glide");
    Air climb=a;climb.move(240*4,{.87f,0,0,0});
    check(climb.p.Z>a.p.Z+5&&climb.w.Amps>a.w.Amps,"full-power climb");
    Air wind=a;wind.s.Wind=3;wind.s.From=270;wind.toss(cruise);
    check(std::abs(wind.v.X-wind.w.Speed-3)<.01&&std::abs(wind.v.Z)<.01,"airspeed vs groundspeed");
    Air tilt=a,other=a,sports=a;
    tilt.move(96,{.57f,0,0,.62f});
    other.move(96,{.57f,0,0,-.62f});
    sports.move(96,{.57f,0,0,.62f},true);
    check(tilt.bank()>11&&std::abs(tilt.bank()+other.bank())<.001&&sports.bank()>tilt.bank()*1.75,"aileron sign and throws");
    tilt.move(335,{.58f,0,-.24f,0});
    check(tilt.v.Y>3&&tilt.w.LoadFactor>1.02&&tilt.bank()>15,"bank turn with back pressure");
    Air rudder=a;rudder.move(70,{cruise,.65f,0,0});
    check(rudder.w.Q.Rotate({1,0,0}).Y>.025,"positive rudder yaws right");
    Air stall=a;
    int i=0;
    while(!stall.w.Stalled&&i++<240*4)stall.move(1,{.53f,0,-1,0},true);
    check(stall.w.Stalled&&stall.w.Speed<vs+1,"stall");
    const double stallSpeed=stall.w.Speed;
    stall.move(300,{.57f,0,.14f,0},true);
    stall.move(720,{.57f,0,0,0},true);
    check(!stall.w.Stalled&&stall.w.Speed>vs,"stall recovery");
    Air power=a,normal=a;
    power.move(150,{.53f,0,0,0},false,true);
    normal.move(150,{.53f,0,0,0});
    check(power.w.RPM()>normal.w.RPM()+1000,"CH5 prop boost");
    std::printf("Wing trim %.2f m/s @ %.1f%%, stall reference %.2f, pull-up stall %.2f, glide %.1f m / %.1f m\n",
        trim,100.*cruise,vs,stallSpeed,coast.p.X-a.p.X,a.p.Z-coast.p.Z);
    std::mt19937 rng(27);
    std::uniform_real_distribution<float> stick(-1,1);
    for(int model=0;model<3;++model)for(int sky=0;sky<4;++sky)
    {
        Air x;x.s.Preset(model);x.s.Weather(sky);x.toss(.6);
        for(int k=0;k<2000;++k)
        {
            x.move(24,{.5f+.5f*stick(rng),stick(rng),stick(rng),stick(rng)},k%7<3,k%11==2);
            const auto& q=x.w.Q;
            const double norm=q.X*q.X+q.Y*q.Y+q.Z*q.Z+q.W*q.W;
            check(std::abs(norm-1)<1.e-8&&x.v.Length()<=65.0001&&std::isfinite(x.p.Length())&&x.w.Amps>=0&&
                  x.w.Amps<50&&x.w.Separation>=0&&x.w.Separation<=1,"12 weather and setup combinations");
        }
    }
}

static std::vector<uint8_t> readclip(const char* path)
{
    std::ifstream f(path,std::ios::binary);
    check(bool(f),path);
    return {std::istreambuf_iterator<char>(f),{}};
}
static void sounds()
{
    const auto wave=readclip("Content/Flight/Plunge.bin"),voices=readclip("Content/Flight/Rotors.bin");
    FMinagiFieldBank field;
    FMinagiRotorBank bank;
    check(!field.DecodePlunge(wave.data(),wave.size()-2),"reject truncated plunge");
    check(!field.DecodePlunge(voices.data(),voices.size()),"reject unrelated clips");
    check(field.DecodePlunge(wave.data(),wave.size())&&field.Plunge.Length==93360,"3.89 s stereo plunge");
    check(bank.Decode(voices.data(),voices.size()),"motor samples");
    for(int hz:{44100,48000,96000})
    {
        std::array<float,1024> out{};
        FMinagiFieldDSP::FImmersion wet;
        auto play=[&](double sec,float age,unsigned impact,bool pause=false,float volume=.53f,float bg=0.f){
            double energy=0;
            const int n=std::max(1,int(sec*hz/512.));
            for(int k=0;k<n;++k)
            {
                out.fill(bg);
                wet.Process(field,age,impact,volume,pause,hz,out.data(),512);
                for(float v:out)energy+=v*v;
            }
            return std::sqrt(energy/(1024*n));
        };
        constexpr unsigned slow=0x10678,fast=0x206ff;
        // Identical event and strike age, only the actual listening
        // position changes. Isolate ambient sound from the splash sample.
        auto room=[&](float lens){
            FMinagiFieldDSP::FImmersion probe;
            double energy=0;
            for(int j=0;j<60;++j)
            {
                for(int i=0;i<512;++i)
                    out[2*i]=out[2*i+1]=.1f*std::sin(6.2831853f*1800*(i+j*512)/hz);
                probe.Process(field,.28f,slow,0.f,false,hz,out.data(),512,lens);
                if(j>=40)for(float v:out)energy+=v*v;
            }
            return std::sqrt(energy/(20*1024));
        };
        const double above=room(-.29f),edge=room(0.f),below=room(.3f),deep=room(2.6f);
        check(above>.054&&above>edge&&edge>below*3&&below>deep*2,"muffle follows lens depth at fixed splash age");
        check(std::abs(room(-.04f)-above)<.000001,"no muffling of the airborne chase camera");
        check(play(.4,-1,slow)==0,"dry impulse excluded");
        const auto splash=play(.37f,0,slow);
        const double pos=wet.Cursor;
        play(.33,.37,slow,true);
        check(wet.Cursor==pos&&play(.16,.37,slow,true)<1.e-6,"pause freezes cursor, fades to silence");
        const auto bubbles=play(1.,.37,slow);
        check(splash>.015&&bubbles>.003&&wet.Cursor>pos,"wet one-shot and bubbles");
        play(3.,3.2f,slow);
        check(play(.7,5.f,slow,false,.53f,.21f)<1.e-7&&wet.Cursor>field.Plunge.Length,"black is silent without repeats");
        play(.25,-1,slow);
        check(std::abs(play(.1,-1,slow,false,.53f,.21f)-.21)<1.e-5,"dry after reflight");
        const auto hard=play(.37f,0,fast);
        check(hard>splash*1.95&&hard<.55,"louder splash on hard impact");
        play(.35,.37,fast,false,0);
        check(play(.35,.7,fast,false,0)<1.e-6&&wet.Cursor>24000,"muted timeline keeps advancing");
        FMinagiDrive s;FMinagiRotorDSP motor;
        s.SingleProp=true;s.AirSpeed=10;s.Gain=.72f;
        s.RPM[1]=s.RPM[2]=s.RPM[3]=0;
        auto prop=[&](float rpm){
            s.RPM[0]=rpm;
            double energy=0;
            for(int k=0;k<100;++k)
            {
                motor.Render(bank,s,hz,out.data(),512);
                for(float x:out)if(k>=75)energy+=x*x;
            }
            return std::sqrt(energy/(25*1024));
        };
        const auto idle=prop(0),cruise=prop(8200),max=prop(16000);
        check(idle>.0001&&cruise>idle*1.1&&max>cruise*1.6&&max<.42,"single prop load, glide wind and headroom");
        s.Spin=0;check(prop(0)<.0001,"prop off after splash");
        s.SingleProp=false;s.Spin=1;
        check(prop(12000)>.004&&motor.PropMix<.0001f,"dry quad after fixed wing");
        std::printf("%d Hz  splash %.4f / %.4f, bubbles %.4f, wind / cruise / max %.4f / %.4f / %.4f\n",hz,splash,hard,bubbles,idle,cruise,max);
    }
}
int main()
{
    wing();sounds();
    std::printf("Minagi flight / immersion %d checks passed\n",count);
}
