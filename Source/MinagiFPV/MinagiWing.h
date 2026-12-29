#pragma once
#include "MinagiDynamics.h"

// Original electric RC aircraft. SI, relative wind, body +X nose, +Y right.
// Static geometry and all-up mass are class references (see Preview/Flight28/README.md).
// Polars, moments, power and throws are gameplay estimates, not flight data.
namespace MinagiRX
{
enum EWingClass { Trainer, Bush, Sail, Delta, FleetSize };
struct FWingSpec
{
    double Span,Length,Area,Kg;
    double CL0,Slope,TrimDeg,Peak,CD0,Efficiency;
    double StaticN,Advance,RPM,TauMs,Amps,Cells,CapacityMah,Ohms;
    double LowRate,HighRate,PitchGain,YawGain,ServoLag,RollInertia,Dihedral;
    double TrimAngle()const{return TrimDeg*Radians;}
    double TrimLift()const{return CL0+Slope*TrimAngle();}
    double Induced()const{return Area/(3.14159265*Efficiency*Span*Span);}
    // Four independently stored adjustments. The sliders use the same
    // positions across models. World gravity, wind and Rx remain shared.
    double Mass(const FSetup& S)const{return Kg*S.Mass/.68;}
    double Thrust(const FSetup& S)const{return StaticN*S.Thrust/34.;}
    double Response(const FSetup& S)const{return TauMs*S.RotorMs/31.;}
    double Volts(double Current,double Used)const
    {
        return Bound(25.16*Cells/6.-Ohms*Current-.70*Cells*Used/CapacityMah,3.30*Cells,4.2*Cells);
    }
    double MaxRate(bool High)const{return High?HighRate:LowRate;}
};
inline constexpr FWingSpec Fleet[FleetSize]={
    // Station trainer. Retain its original lift polar and input response.
    {1.08,.765,.24,.680,   .34,4.55,1.55,1.26,.039,.853,
        5.1,37.,16100.,83.7,12.8,3,1300,.032,   125,247,1.,1.,.027,1.,.0},
    // Low loading and large flaps. Short roll transient, strong rudder.
    {.700,.467,.077,.121,   .385,4.64,1.90,1.42,.062,.75,
        1.63,22.,13400.,52.,4.7,2,280,.072,   112,209,1.04,1.22,.022,.82,1.12},
    // Long wings, folding tractor propeller, 2:1 ailerons, spoilerons.
    {1.80,1.08,.400,1.100,   .335,4.83,1.85,1.30,.020,.855,
        6.35,32.,9000.,126.,18.,3,2200,.025,   66,119,.83,.82,.046,1.72,1.62},
    // Swept pusher with pitch/roll mixing and fixed fins. No rudder servo.
    {.783,.750,.145,.600,   .086,3.28,1.95,1.07,.028,.731,
        7.90,54.,25500.,47.,39.,3,2600,.022,   221,408,.91,0.,.018,.69,.36}
};
inline const FWingSpec& Spec(int I){return Fleet[I>=0&&I<FleetSize?I:Trainer];}

// One optional, signed three-position input per airframe. Only use the
// same receiver profile, and never steal an axis or existing auxiliary.
struct FSurfaceSwitch
{
    int Channel=0;
    uint64_t Receiver=0;
    static bool Free(const FProfile& M,const FPacket& P,int C)
    {
        return C>=1&&C<=P.Count&&P.Valid(C-1)&&!M.Assigned(C-1)&&C!=M.Mode&&C!=M.Reset&&C!=M.Boost;
    }
    void Cycle(const FProfile& M,const FPacket& P,int Direction)
    {
        const int Total=Capacity*2+1;
        int Slot=Receiver==P.Id&&Channel?std::abs(Channel)*2-int(Channel>0):0;
        for(int J=0;J<Total;J++)
        {
            Slot=(Slot+Total+(Direction<0?-1:1))%Total;
            if(!Slot){Channel=0;Receiver=0;return;}
            const int C=(Slot+1)/2;
            if(!Free(M,P,C))continue;
            Channel=Slot%2?C:-C;Receiver=P.Id;return;
        }
    }
    int Read(const FProfile& M,const FPacket& P,int Last)const
    {
        const int C=std::abs(Channel);
        if(!Receiver||Receiver!=P.Id||!Free(M,P,C))return -1;
        const float X=P.Raw[C-1]*(Channel<0?-1:1);
        if(!std::isfinite(X))return -1;
        if(X<-.56f||(Last==0&&X<-.38f))return 0;
        if(X>.56f||(Last==2&&X>.38f))return 2;
        return 1;
    }
};
struct FWingTune
{
    float Mass=.68f,Thrust=34.f,Response=31.f,Drag=1.f;
    FSetup Apply(FSetup S)const
    {
        S.Mass=Mass;S.Thrust=Thrust;S.RotorMs=Response;S.Drag=Drag;
        return S;
    }
};

struct FWing
{
    static constexpr double AirDensity=1.225,TrimAlpha=1.55*Radians;
    int Kind=Trainer,LandingStep=0;
    Attitude Q{};
    Vec Omega{},AirWind{},Acceleration{};
    FSticks Input{};
    double Motor=0,Amps=0,Speed=0,Alpha=0,Slip=0,Separation=0,LoadFactor=0;
    double Time=0,Devices=0,Fold=0,LeftDeg=0,RightDeg=0,ElevatorDeg=0,RudderDeg=0;
    float ThrottleLever=0;
    bool Stalled=false;
    const FWingSpec& Model()const{return Spec(Kind);}
    static double TrimSpeed(const FSetup& S,int I=Trainer)
    {
        const auto& W=Spec(I);
        return std::sqrt(2.*W.Mass(S)*S.Gravity/(AirDensity*W.Area*W.TrimLift()));
    }
    static double StallSpeed(const FSetup& S,int I=Trainer,double Deployment=0)
    {
        const auto& W=Spec(I);
        const double Peak=W.Peak+(I==Bush?.47:I==Sail?-.26:0.)*Deployment;
        return std::sqrt(2.*W.Mass(S)*S.Gravity/(AirDensity*W.Area*Peak));
    }
    static double Cruise(const FSetup& S,int I=Trainer)
    {
        const auto& W=Spec(I);
        const double CL=W.TrimLift();
        const double Loss=(W.CD0+W.Induced()*CL*CL)*S.Drag*W.Mass(S)*S.Gravity/CL;
        return Bound(std::sqrt(Loss/(W.Thrust(S)*std::max(.04,1.-TrimSpeed(S,I)/W.Advance))),.15,.98);
    }
    double RPM()const{return Model().RPM*Motor;}
    void Launch(const FSetup& S,Attitude Body,Vec P,Vec& V,float Lever)
    {
        const int Type=Kind,Stage=LandingStep;
        *this=FWing{};Kind=Type;LandingStep=Stage;
        const auto& W=Model();
        Q=Body;Q.Normalize();
        Devices=LandingStep*.5;
        ThrottleLever=Input[Throttle]=Lever;
        Motor=Lever;
        AirWind=WindAt(S,P,0);
        Speed=TrimSpeed(S,Kind)*(Kind==Delta?.85:1.03);
        const double Incidence=W.TrimAngle();
        V=Q.Rotate({Speed*std::cos(Incidence),0,-Speed*std::sin(Incidence)})+AirWind;
    }
    // Degrees at the hinges, positive trailing edge DOWN in UE. Derive
    // the effective moments from the same mixed, travel-limited surfaces
    // the camera sees, including pitch/roll contention at the elevon stops.
    Vec Mix(double Ail,double Ele,double YawStick,bool Fast)
    {
        const double Throw=Fast?1.:.68;
        const double Left=Kind==Sail?.5:Kind==Delta?1.:.94;
        const double Up=Kind==Delta?8./11.:1.;
        const double Raise=Kind==Sail?26.*Devices:0.;
        const double Trim=Kind==Delta?-3.:0.;
        const double PitchMix=Kind==Delta?Ele*Throw*(Ele>=0?16.:20.):0.;
        const double Base=Trim+PitchMix-Raise;
        const double LimitUp=Kind==Sail?39.:Kind==Delta?26.:24.;
        const double L=Bound(Base+22*Throw*Ail*(Ail>=0?Left:Up),-LimitUp,24.);
        const double R=Bound(Base-22*Throw*Ail*(Ail>=0?Up:Left),-LimitUp,24.);
        LeftDeg=L;RightDeg=R;
        ElevatorDeg=Kind==Delta?0.:23*Throw*Ele+(Kind==Bush?4.1:Kind==Sail?3.8:0.)*Devices;
        RudderDeg=Kind==Delta?0.:-(Kind==Bush?31.:24.)*Throw*YawStick;
        const double Elevator=Kind==Delta?Bound(((L+R)*.5-Trim)/(Throw*(Ele>=0?16.:20.)),-1.,1.):Ele;
        return {(L-R)/(22.*Throw*(Left+Up)),Elevator,Kind==Delta?0.:YawStick};
    }

    void Step(const FSetup& S,const FProfile& M,const FSticks& Signal,bool Fast,
              Vec P,Vec& V,double Dt,double Used,bool Boost=false,double RollScale=1.)
    {
        const auto& W=Model();
        const double Mass=W.Mass(S);
        Time+=Dt;
        const double Smooth=1.-std::exp(-Dt/(W.ServoLag+M.FilterMs*.001));
        for(int J=0;J<4;J++)Input[J]+=float(Smooth*(Signal[J]-Input[J]));
        ThrottleLever=Signal[Throttle];
        AirWind=WindAt(S,P,Time);
        const Vec Flow=Q.Conjugate().Rotate(V-AirWind);
        Speed=Flow.Length();
        const double Plane=std::hypot(Flow.X,Flow.Z);
        Alpha=std::atan2(-Flow.Z,std::max(Flow.X,.05));
        Slip=std::atan2(Flow.Y,std::max(.05,Plane));
        const double ThrottleNow=Bound(Input[Throttle],0.,1.);
        const double Set=ThrottleNow+(Boost?.45*ThrottleNow*(1.-ThrottleNow):0.);
        const double Voltage=S.Sag?Bound(W.Volts(Amps,Used)/(4.15*W.Cells),.77,1.025):1.;
        Motor+=(Set*Voltage-Motor)*(1.-std::exp(-Dt*1000./W.Response(S)));
        Amps=(Kind==Bush?.098:.24)+W.Amps*Motor*Motor*Motor*(S.Thrust/34.);
        const double Advance=Bound(1.-Flow.X/W.Advance,.04,1.2);
        const double Thrust=W.Thrust(S)*Motor*Motor*Advance;
        const double TargetDevice=(Kind==Bush||Kind==Sail)?LandingStep*.5:0.;
        Devices+=Bound(TargetDevice-Devices,-Dt*.94,Dt*.94);
        Fold+=((Kind==Sail&&Motor<.036)?1.-Fold:-Fold)*(1.-std::exp(-Dt*9.));
        const double Flap=Kind==Bush?Devices:0.,Brake=Kind==Sail?Devices:0.;
        const auto Stick=[&](int I){return double(M.Rates[I-1].AngleStick(Input[I]));};
        const auto Controls=Mix(Stick(Roll),Stick(Pitch),Stick(Yaw),Fast);

        // A flap increases camber and maximum lift but costs form drag.
        // Spoilerons reduce both lift and roll authority. Model post-stall
        // separation hysteresis independently of the commanded throttle.
        const double BreakAt=(W.Peak-W.CL0)/W.Slope-.019*Flap-.029*Brake;
        const double Broken=std::max(Fade((std::abs(Alpha+.034)-BreakAt-.037)/.182),Fade((.3-Flow.X)/1.5));
        Separation+=(Broken-Separation)*(1.-std::exp(-Dt*(Broken>Separation?24.:8.)));
        if(Separation>.38)Stalled=true;
        if(Separation<.13)Stalled=false;
        const double CL=Bound(W.CL0+W.Slope*Alpha+.388*Flap-.247*Brake,
                              -1.02,W.Peak+.47*Flap-.26*Brake)*(1.-.81*Separation);
        const double PropDrag=Kind==Sail?.015*(1.-Fold)*(1.-Fade(Motor/.21)):0.;
        const double CD=S.Drag*(W.CD0+W.Induced()*CL*CL+.10*Slip*Slip+PropDrag+
                        Flap*(.031+.088*Flap)+Brake*(.038+.099*Brake)+
                        Separation*(.21+.97*std::pow(std::sin(Alpha),2.)));
        const double Pressure=.5*AirDensity*W.Area;
        const double Lift=Pressure*Plane*Plane*CL;
        LoadFactor=Lift/(Mass*S.Gravity);
        const Vec LiftAxis=Vec{-Flow.Z,0,Flow.X}*(1./std::max(.05,Plane));
        const Vec Drag=Flow*(-Pressure*Speed*CD);
        const Vec Force=LiftAxis*Lift+Drag+Vec{Thrust,-Pressure*Speed*Flow.Y*(Kind==Delta?.49:.78),0};
        Acceleration=Q.Rotate(Force)*(1./Mass)-Vec{0,0,S.Gravity};

        // Moments depend on airspeed. Positive slip produces a restoring
        // roll moment on a dihedral wing. Neither loop knows the horizon.
        const double Air=Bound(Plane/TrimSpeed(S,Kind),0.,1.22);
        const double Wash=Kind==Delta?.025:Kind==Bush?.32:.21;
        const double Authority=Bound(Air*Air+Wash*Motor*Motor,.02,1.33);
        const double RollRate=W.MaxRate(Fast)*RollScale*Radians*Bound(M.Rates[2].MaxRate/670.,.35,1.6);
        const double SetAlpha=W.TrimAngle()-Controls.Y*W.PitchGain*(Fast?.343:.226)-.017*Flap+.016*Brake;
        const double PilotYaw=Controls.Z*W.YawGain*(Fast?1.80:1.14);
        const double Adverse=Kind==Bush?.223:Kind==Sail?.112:Kind==Delta?.071:0.;
        const Vec Target{
            (W.Dihedral*Slip-Controls.X*RollRate*(1.-.32*Brake))*std::min(1.,Authority)*(1.-.71*Separation),
            Bound((Alpha-SetAlpha)*6.3*Authority+Separation*.88,-3.5,3.5),
            Bound((Slip*5.4+PilotYaw-Adverse*Controls.X)*Authority,-3.5,3.5)};
        const Vec Old=Omega;
        const double Lambda=Dt*(5.2+7.8*Air);
        Omega.X+=(Target.X-Omega.X)*(1.-std::exp(-Lambda/W.RollInertia));
        Omega.Y+=(Target.Y-Omega.Y)*(1.-std::exp(-Lambda));
        Omega.Z+=(Target.Z-Omega.Z)*(1.-std::exp(-Lambda));
        Q=Q*Attitude::Arc((Old+Omega)*(.5*Dt));
        Q.Normalize();
        V=(V+Acceleration*Dt).Capped(65.);
    }
};
}
