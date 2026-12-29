#pragma once
#include "MinagiRadioCore.h"

// Integrator shared by interactive RC, scripted control input and unit tests.
// SI units throughout. UE axes X nose, Y right, Z up. Positive stick pitch
// pushes the nose down (+Y rotation), right roll banks right (-X rotation).
namespace MinagiRX
{
constexpr double Radians=.017453292519943295769;
constexpr double Degrees=1./Radians;
inline double Bound(double X,double Lo,double Hi){return std::max(Lo,std::min(Hi,X));}
struct Vec
{
    double X=0,Y=0,Z=0;
    Vec operator+(Vec B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
    Vec operator-(Vec B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    Vec operator*(double C)const{return {X*C,Y*C,Z*C};}
    double Dot(Vec B)const{return X*B.X+Y*B.Y+Z*B.Z;}
    double Length()const{return std::sqrt(Dot(*this));}
    Vec Cross(Vec B)const{return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X};}
    Vec Capped(double M)const{const double N=Length();return N>M?(*this)*(M/N):*this;}
};
struct Attitude
{
    double X=0,Y=0,Z=0,W=1;
    Attitude operator*(Attitude B)const
    {
        return {W*B.X+X*B.W+Y*B.Z-Z*B.Y,W*B.Y+Y*B.W+Z*B.X-X*B.Z,
            W*B.Z+Z*B.W+X*B.Y-Y*B.X,W*B.W-X*B.X-Y*B.Y-Z*B.Z};
    }
    Attitude Conjugate()const{return {-X,-Y,-Z,W};}
    Vec Rotate(Vec B)const
    {
        const Vec Q{X,Y,Z};
        const Vec A=Q.Cross(B)*2.;
        return B+A*W+Q.Cross(A);
    }
    static Attitude Arc(Vec Rotation)
    {
        const double A=Rotation.Length(),S=A>1.e-10?std::sin(A*.5)/A:.5;
        return {Rotation.X*S,Rotation.Y*S,Rotation.Z*S,std::cos(A*.5)};
    }
    void Normalize()
    {
        const double Q=1./std::sqrt(X*X+Y*Y+Z*Z+W*W);
        X*=Q;Y*=Q;Z*=Q;W*=Q;
    }
};
struct FSetup
{
    float Mass=.68f,Thrust=34.f,Gravity=9.81f,Drag=1.f,RotorMs=31.f;
    float Camera=12,Angle=40,Wind=1.6f,From=265,Gust=.55f;
    bool Sag=true, Ground=true, Overlay=true,KeysWind=false;
    // Approximate level-trim at the current battery voltage. Motor thrust
    // is proportional to rotor speed squared and varies with terminal voltage.
    float Trim(float Volts=24.9f)const
    {
        const float Scale=Sag?Limit(Volts/24.9f,.77f,1.025f):1.f;
        const float Ratio=Mass*Gravity/(Thrust*Scale*Scale);
        return Limit((std::sqrt(.44f*.44f+4.f*.56f*Ratio)-.44f)/1.12f,.055f,.94f);
    }
    bool Valid()const
    {
        return Mass>=.32f&&Mass<=1.2f&&Thrust>=18&&Thrust<=58&&Gravity>=5&&Gravity<=15&&
            Mass*Gravity<Thrust*.85f&&Drag>=.35f&&Drag<=2.2f&&RotorMs>=12&&RotorMs<=75&&
            Angle>=15&&Angle<=68&&Camera>=0&&Camera<=55&&Wind>=0&&Wind<=15&&Gust>=0&&Gust<=7&&From>=0&&From<=360;
    }
    void Preset(int I)
    {
        if(I==0){Mass=.74f;Thrust=24;Drag=1.23f;RotorMs=44;Camera=8;Angle=28;}
        if(I==1){Mass=.68f;Thrust=34;Drag=1;RotorMs=31;Camera=12;Angle=40;}
        if(I==2){Mass=.56f;Thrust=43;Drag=.85f;RotorMs=23;Camera=26;Angle=52;}
        Gravity=9.81f;Sag=Ground=true;
    }
    void Weather(int I)
    {
        if(I==0){Wind=Gust=0;}
        if(I==1){Wind=1.6f;From=265;Gust=.55f;}
        if(I==2){Wind=4.2f;From=90;Gust=1.25f;}
        if(I==3){Wind=7.5f;From=180;Gust=3.8f;}
    }
};
inline double Fade(double A){A=Bound(A,0.,1.);return A*A*(3.-2.*A);}
inline Vec WindAt(const FSetup& S,Vec P,double T)
{
    if(S.Wind==0&&S.Gust==0)return {};
    // Bearing of origin. 0 deg is the hill side (-UE Y), 90 is east.
    const double A=S.From*Radians;
    const Vec Down{-std::sin(A),std::cos(A),0};
    const Vec Across{Down.Y,-Down.X,0};
    const double Along=P.Dot(Down),Span=P.Dot(Across);
    const double H=Fade((P.Z-1.)/16.);
    // Sheltering is a smooth local approximation tied to the station footprint.
    const double Roof=Fade((4.95-std::abs(P.X))/1.27)*Fade((2.95-std::abs(P.Y+6.65))/.96)*
        Fade((5.15-P.Z)/1.04)*Fade((P.Z-1.21)/.57);
    const double Canopy=Fade((-P.Y-3.)/8.)*Fade((19.-P.Z)/10.);
    const double Exposure=(.68+.32*H)*(1.-.92*Roof)*(1.-.52*Canopy);
    const double Phi=.164*(Along-T*std::max(2.,double(S.Wind)))+.063*Span;
    const double Main=.49*std::sin(.71*T-Phi)+.31*std::sin(1.6*T+.23*Span)+.2*std::sin(.43*T+2.4*Phi);
    const double Side=.57*std::sin(1.2*T+.17*Along)+.29*std::cos(2.32*T+Span*.43)+.14*std::sin(4.7*T-Phi);
    const double Vertical=.23*std::sin(1.9*T+Phi)+.12*std::sin(4.1*T-.417*Span);
    return (Down*(S.Wind+S.Gust*Main)+Across*(S.Gust*Side)+Vec{0,0,S.Gust*Vertical})*Exposure;
}
inline Vec DragForce(const FSetup& S,Vec Air,const Attitude& Q,double Wash)
{
    const Vec Local=Q.Conjugate().Rotate(Air);
    const double Speed=Air.Length();
    // Projected frame areas folded into Cd*rho/2. Additional induced drag
    // increases with the speed of the rotors, including near hover.
    const double Linear=.038+.19*Wash;
    return Q.Rotate({-Local.X*(Linear+.0165*Speed),-Local.Y*(Linear+.020*Speed),
                    -Local.Z*(.55*Linear+.042*Speed)})*S.Drag;
}

struct FPlant
{
    Attitude Q{};
    Vec Omega{},AirWind{},Acceleration{},Requested{};
    double Motor[4]{},Amps[4]{};
    double Current=0,Volts=25.16,Time=0,Power=0,Support=0;
    FSticks Input{};
    double HeightTarget=0,HeightI=0;
    bool VerticalHold=false,ClimbRequested=false;
    void Start(Attitude Body,float Command,float Voltage,const FSetup& S)
    {
        *this=FPlant{};
        Q=Body;Q.Normalize();
        Input[0]=Command;Volts=Voltage;
        if(Command==0)return; // Cold start on the pad. Air starts are pre-spun.
        const double Hover=S.Trim(Voltage);
        Power=Hover;
        const double HoverSpeed=std::sqrt(S.Mass*S.Gravity/S.Thrust);
        for(double& R:Motor)R=HoverSpeed;
    }
    void Step(const FSetup& S,const FProfile& M,const FSticks& Signal,bool Sports,
              Vec P,Vec& V,double Dt,double Height,double Used,bool Boost=false,bool OnPad=false)
    {
        Time+=Dt;
        const double Smooth=M.FilterMs<.01f?1.:1.-std::exp(-Dt*1000./M.FilterMs);
        for(int I=0;I<4;I++)Input[I]+=float(Smooth*(Signal[I]-Input[I]));
        const double Horizon=std::min(70.,S.Angle*(Boost?1.30:1.))*Radians;
        const double Turn=Radians*M.Rates[0].Evaluate(Input[Yaw]);
        if(M.BodyRates(Sports))
        {
            // Both rate profiles stop rotation on release. The rate loop
            // never asks for level flight or brakes horizontal velocity.
            const double StickRate=Radians*M.RateScale(Sports,Roll);
            Requested={-StickRate*M.Rates[2].Evaluate(Input[Roll]),
                         StickRate*M.Rates[1].Evaluate(Input[Pitch]),Turn*M.RateScale(Sports,Yaw)};
        }
        else
        {
            // Angle mode regulates the direction of local up, leaving thrust
            // under pilot control. World yaw avoids slipping into a bank.
            const Vec LocalZ=Q.Conjugate().Rotate({0,0,1});
            auto Shape=[&](int I){
                return double(M.Rates[I-1].AngleStick(Input[I]));
            };
            const Vec Tilt=Vec{-Shape(Roll),Shape(Pitch),0}.Capped(1.)*Horizon;
            const Vec Goal=Attitude::Arc(Tilt).Conjugate().Rotate({0,0,1});
            Vec Axis=Goal.Cross(LocalZ);
            const double L=Axis.Length(),Error=std::acos(Bound(Goal.Dot(LocalZ),-1.,1.));
            Axis=L>1.e-7?Axis*(Error/L):(Goal.Dot(LocalZ)<0.?Vec{3.14159,0,0}:Vec{});
            Requested=Vec{Axis.X*8.,Axis.Y*8.,0}.Capped(6.2)+LocalZ*Turn;
        }
        // Inertia, arm length, rotor drag moment and rate loop for a 5-inch X.
        const double Rise=S.RotorMs*.001;
        const double Servo=Bound(1./(1.73*Rise),10.,27.);
        const Vec I{.0036*S.Mass,.0041*S.Mass,.0071*S.Mass};
        const Vec Momentum{I.X*Omega.X,I.Y*Omega.Y,I.Z*Omega.Z};
        const Vec Cross=Omega.Cross(Momentum);
        const Vec Demand=(Requested-Omega)*Servo;
        const Vec BodyDamp=Omega*.0033;
        const Vec Cmd=Vec{I.X*Demand.X,I.Y*Demand.Y,I.Z*Demand.Z}+Cross+BodyDamp;
        constexpr double Arm=.082,Reaction=.016;
        const double Volt=S.Sag?Bound(Volts/24.9,.77,1.025):1.;
        const double LimitN=S.Thrust*.25*Volt*Volt;
        const double Den=4.*LimitN;
        double Diff[4]{},Min=0,Max=0;
        // front left / front right / rear left / rear right
        constexpr int MX[4]={-1,1,-1,1}, MY[4]={-1,-1,1,1}, MZ[4]={1,-1,-1,1};
        for(int J=0;J<4;J++)
        {
            Diff[J]=(MX[J]*Cmd.X/Arm+MY[J]*Cmd.Y/Arm+MZ[J]*Cmd.Z/Reaction)/Den;
            Min=std::min(Min,Diff[J]);Max=std::max(Max,Diff[J]);
        }
        const double Idle=OnPad?0.:.0036;
        const double Scale=std::min(1.,(1.-Idle)/std::max(.001,Max-Min));
        // Center-spring gamepads map mid travel to nominal hover. A transmitter
        // retains absolute throttle and therefore needs trim as the pack sags.
        Power=M.Collective(Input[Throttle],S.Trim(M.Spring?float(Volts):24.9f));
        double Target=Power*(.44+.56*Power);
        if(M.Assisted(Sports))
        {
            // The Zorro's physical throttle stays put. In assisted Normal its
            // midpoint requests zero climb. Steer the actual rotors, never
            // write altitude or velocity. Horizontal drift remains physical.
            if(!VerticalHold){HeightTarget=P.Z;HeightI=0;ClimbRequested=false;}
            VerticalHold=true;
            const double Stick=MinagiRemoteMath::Centre(2*Input[Throttle]-1,.08f);
            const double Speed=Stick*(1.-M.PowerExpo+M.PowerExpo*Stick*Stick)*(Boost?7.2:3.35);
            // Pick up a braking point when the pilot releases climb. Chasing
            // the last moving target here would overshoot and dive back.
            if(ClimbRequested&&Stick==0)
            {
                HeightTarget=P.Z+Bound(V.Z*(.19+Rise)+Acceleration.Z*Rise*.14,-1.4,1.4);
                HeightI*=.30;
            }
            ClimbRequested=Stick!=0;
            HeightTarget=P.Z+Bound(HeightTarget+Dt*Speed-P.Z,-1.7,1.7);
            const double Delta=HeightTarget-P.Z;
            const double Rate=Speed+2.25*Delta-V.Z;
            const double SupportZ=Q.Rotate({0,0,1}).Z;
            if(SupportZ>.52&&Height>.21)HeightI=Bound(HeightI+Rate*Dt,-1.75,1.75);
            else HeightI*=std::exp(-6.*Dt);
            const double Accel=Bound(4.4*Rate+1.25*HeightI,-.74*S.Gravity,Boost?17.:11.);
            Target=Bound((S.Gravity+Accel)*S.Mass/(Den*std::max(.38,SupportZ)),Idle,1.);
            Power=(std::sqrt(.44*.44+4.*.56*Target)-.44)/1.12;
        }
        else
        {
            VerticalHold=false;
            // Boost steepens just the part above hover. Cutting the throttle
            // in Acro still cuts lift and maximum thrust is never exceeded.
            if(Boost)
            {
                const double Mid=S.Trim(float(Volts));
                const double U=Bound((Power-Mid)/(1.-Mid),0.,1.);
                Power+=.67*(1.-Mid)*U*(1.-U);
                Target=Power*(.44+.56*Power);
            }
        }
        const double Collective=Bound(Target,Idle-Min*Scale,1.-Max*Scale);
        Vec Torque{};
        double Force=0;
        Current=0;
        for(int J=0;J<4;J++)
        {
            const double Drive=std::sqrt(Bound(Collective+Diff[J]*Scale,Idle,1.))*Volt;
            const double Tau=Rise*(Drive>=Motor[J]?1.:1.22);
            Motor[J]+=(Drive-Motor[J])*(1.-std::exp(-Dt/Tau));
            if(OnPad&&Signal[Throttle]==0&&Motor[J]<.001)Motor[J]=0;
            const double RPM=Motor[J];
            const double Thrust=S.Thrust*.25*RPM*RPM;
            Amps[J]=.29*(OnPad?Bound(RPM/.06,0.,1.):1.)+22.5*RPM*RPM*RPM*(S.Thrust/34.);
            Current+=Amps[J];Force+=Thrust;
            Torque=Torque+Vec{Arm*MX[J],Arm*MY[J],Reaction*MZ[J]}*Thrust;
        }
        Volts=Bound(25.16-Current*.032-4.2*Used/1550.,19.8,25.16);
        const Vec Net=Torque-Cross-BodyDamp;
        const Vec Old=Omega;
        Omega=(Omega+Vec{Net.X/I.X,Net.Y/I.Y,Net.Z/I.Z}*Dt).Capped(25.);
        Q=Q*Attitude::Arc((Old+Omega)*(.5*Dt));
        Q.Normalize();
        const Vec Up=Q.Rotate({0,0,1});
        AirWind=WindAt(S,P,Time);
        const Vec Air=V-AirWind;
        // Diminishing ground cushion, translational lift and a loss of lift
        // while descending into the rotor wake. Never reverse rotor thrust.
        const double Flow=Air.Dot(Up);
        const double Crossflow=(Air-Up*Flow).Length();
        const double Cushion=S.Ground?Fade((.82-Height)/.74)*Fade(Up.Z)*.108:0.;
        const double Relief=.052*Fade(Crossflow/10.);
        const double Recirculation=.125*Fade((-Flow-1.)/3.1)*(1.-Fade(Crossflow/6.))*
            (.88+.12*std::sin(36.*Time));
        Force*=1.+Cushion+Relief-Recirculation;
        Support=Force/(S.Mass*S.Gravity);
        const Vec Drag=DragForce(S,Air,Q,std::sqrt(Force/S.Thrust));
        Acceleration=(Up*Force+Drag)*(1./S.Mass)-Vec{0,0,S.Gravity};
        V=(V+Acceleration*Dt).Capped(82.);
    }
};
}

