// Run from the project root: bash Tools/rc_check.sh
#include "../Source/MinagiFPV/MinagiDynamics.h"
#include <cstdlib>
#include <iostream>
#include <random>
#include <iomanip>
using namespace MinagiRX;
static int Checks=0;
void expect(bool Test,const char* Name)
{
    ++Checks;
    if(!Test){std::cerr<<"FAIL "<<Name<<'\n';std::exit(2);}
}
static void calibrate(int Order,int Flags,bool Centered)
{
    FPacket P;
    P.Count=8;P.Good=255;
    int Slot[4]={0,1,2,3};
    for(int I=0;I<Order;I++)std::next_permutation(Slot,Slot+4);
    auto stick=[&](int I,float X)
    {
        const float V=X*(Flags&(1<<I)?-1:1);
        P.Raw[Slot[I]]=I*.027f+(V>0?.87f:.76f)*V;
    };
    for(int I=0;I<4;I++)stick(I,!I&&!Centered?-1:0);
    P.Raw[4]=-.9f;P.Raw[6]=1;
    FTeach W;W.Begin(FProfile::Standard(Centered),P);
    auto wait=[&](int Steps){for(int J=0;J<Steps;J++)W.Step(P,1.f/60);};
    wait(31);
    for(int I=0;I<4;I++)
    {
        expect(W.Axis==I&&W.Stage==EStage::Positive,"ready");
        stick(I,!I&&!Centered?-.975f:.025f);wait(9);expect(W.Stage==EStage::Positive,"ignore noise");
        if(I==1)
        {
            stick(I,1);stick(2,1);wait(25);
            expect(W.Tie&&W.Stage==EStage::Positive,"ambiguous axis");
            stick(2,0);
        }
        for(int J=0;J<=20;J++){stick(I,float(J)/20);wait(1);}
        wait(10);expect(W.Stage==EStage::Negative,"positive");
        for(int J=20;J>=-20;J--){stick(I,float(J)/20);wait(1);}
        wait(10);if(I||Centered)stick(I,0);
        wait(16);
    }
    expect(W.Stage==EStage::Review&&W.Candidate.Valid(8),"complete");
    FSticks Result{};
    expect(W.Candidate.Read(P,Result),"mapping readable");
    for(int I=0;I<4;I++)
    {
        expect(W.Candidate.Axes[I].Channel==Slot[I]&&W.Candidate.Axes[I].Reverse==bool(Flags&(1<<I)),"permutation + inversion");
        expect(std::abs(Result[I]-(!I&&Centered?.5f:0.f))<.001,"mid & neutral");
        stick(I,1);FSticks Out{};W.Candidate.Read(P,Out);expect(Out[I]>.9999f,"upper");
        stick(I,-1);W.Candidate.Read(P,Out);expect(Out[I]<(I?-.9999f:.00001f),"lower");
    }
    P.Good^=1u<<Slot[0];expect(!W.Candidate.Read(P,Result),"missing axis");
    P.Good=255;P.Raw[Slot[1]]=NAN;expect(!W.Candidate.Read(P,Result),"nonfinite axis");
    W.Back();expect(W.Axis==3&&W.Stage==EStage::Positive,"relearn");
}
struct Rig
{
    FSetup S;
    FProfile M=FProfile::Standard();
    Vec P{0,32,12},V{};
    FPlant F;
    FSticks U{};
    bool Acro=true,Boost=false;
    Rig()
    {
        S.Weather(0);S.Sag=S.Ground=false;
        U[0]=S.Trim();F.Start({},U[0],24.9,S);
    }
    void Run(int Steps,double Dt=1./240.)
    {
        for(int J=0;J<Steps;J++)
        {
            F.Step(S,M,U,Acro,P,V,Dt,P.Z,0,Boost);
            P=P+V*Dt;
        }
    }
    Vec Up()const{return F.Q.Rotate({0,0,1});}
};
int main()
{
    for(int I=0;I<24;I++)for(int J=0;J<16;J++)for(bool S:{false,true})calibrate(I,J,S);
    std::cout<<"Calibration: 768 full sweeps (24 permutations x 16 directions x 2 throttles)\n";
    expect(Fraction(0,-32768,32767)<.0001&&Fraction(255,0,255)==1&&Fraction(500,1000,2000)==-1,"range");
    FProfile Map=FProfile::Standard();
    Map.Assign(0,3);expect(Map.Axes[1].Channel==2&&Map.Valid(4),"swap");
    Map.Dead=NAN;expect(!Map.Valid(4),"loaded profile guard");
    Map=FProfile::Standard();Map.Reset=17;
    FPacket Buttons;Buttons.Count=4;Buttons.Buttons=1;
    FAuxSwitch Edge;
    expect(Edge.Step(Buttons,17)&&!Edge.Step(Buttons,17),"button single edge");
    Buttons.Good=15;Buttons.Raw[2]=.2;expect(!Edge.Step(Buttons,3)&&Edge.High,"hysteresis");
    Buttons.Raw[2]=-.6;Edge.Step(Buttons,3);Buttons.Raw[2]=.9;
    expect(Edge.Step(Buttons,3),"rising aux");
    for(const auto& R:Map.Rates)
    {
        expect(std::abs(R.Evaluate(.0001f)*10000-R.Center)<.07f&&std::abs(R.Evaluate(1)-R.MaxRate)<.001,"rate slope & full stick");
        for(int J=0;J<100;J++)
        {
            const float V=J/100.f;
            expect(R.Evaluate(V)<R.Evaluate(V+.01f)&&R.Evaluate(V)==-R.Evaluate(-V),"rates monotonic symmetric");
        }
    }
    Rig H;H.Run(2400);
    std::cout<<std::fixed<<std::setprecision(4)<<"Trim "<<H.U[0]*100<<"% | 10s altitude error (m) "<<H.P.Z-12<<'\n';
    expect(std::abs(H.P.Z-12)<.003,"trim");
    Rig Cut;Cut.U[0]=0;Cut.F.Input[0]=0;
    for(double& R:Cut.F.Motor)R=.06;
    Cut.Run(24);
    expect(Cut.V.Z<-.92&&Cut.V.Z>-.99,"gravity with idle drag");
    Rig Fall2=Cut;Fall2.S.Gravity=14.5f;Fall2.Run(48);Cut.Run(48);expect(Fall2.V.Z<Cut.V.Z-.6,"gravity slider");
    Rig Push;Push.U[0]=1;Push.Run(2);
    expect(Push.F.Support>1&&Push.F.Support<2.3,"spool lag");
    Push.Run(118);expect(Push.V.Z>10,"punch");
    Rig Heavy;Heavy.S.Mass=.96f;Heavy.U[0]=1;Heavy.Run(120);
    expect(Heavy.V.Z<Push.V.Z-2,"mass and inertia");
    Rig Bat;Bat.S.Sag=true;Bat.U[0]=1;Bat.Run(120);
    expect(Bat.V.Z<Push.V.Z-.35&&Bat.F.Volts<24,"voltage sag");
    std::cout<<"Climb after 0.50s full (m/s) nominal "<<Push.V.Z<<" loaded "<<Heavy.V.Z<<" battery "<<Bat.V.Z<<'\n';
    Rig Drift;Drift.S.Wind=5;Drift.S.From=270;Drift.Run(960);
    const double Exposed=WindAt(Drift.S,{0,31,3},.1).Length(),Inside=WindAt(Drift.S,{0,-6.65,3},.1).Length();
    std::cout<<"West wind 5 m/s | 4s east drift "<<Drift.P.X<<" m | exposed / room (m/s) "<<Exposed<<" / "<<Inside<<'\n';
    expect(Drift.P.X>.75&&Drift.V.X>0&&Inside<Exposed*.12,"wind orientation and shelter");
    Rig Cushion;Cushion.P.Z=.15;Cushion.S.Ground=true;Cushion.Run(24);expect(Cushion.V.Z>.065,"ground effect");
    Rig Slow;Slow.V.X=18;Rig Large=Slow;Large.S.Drag=2;Slow.Run(240);Large.Run(240);
    expect(Slow.V.X>7&&Large.V.X<Slow.V.X-2,"residual momentum and drag");
    Rig RollFree;RollFree.U[Roll]=.52f;RollFree.Run(82);RollFree.U[Roll]=0;RollFree.Run(150);
    const double Tilt=RollFree.Up().Z;
    RollFree.Run(100);expect(RollFree.Up().Y>.3&&std::abs(RollFree.Up().Z-Tilt)<.022,"acro released stick");
    for(bool Fast:{false,true})for(int Axis:{Roll,Pitch})for(float Sign:{-1.f,1.f})
    {
        Rig R;R.M=FProfile::RadioMaster();R.Acro=Fast;
        R.U[Axis]=Sign*.42f;R.Run(52);R.U[Axis]=0;R.Run(153);
        const Vec Before=R.Up();
        const double Held=(Axis==Roll?Before.Y:Before.X)*Sign;
        R.Run(432);
        const double Drift=(R.Up()-Before).Length()*Degrees;
        expect(Held>.17&&Held<.65&&Drift<.08&&R.F.Omega.Length()<.0001,"rate release holds tilt on both axes");
        expect(R.F.Requested.Length()<1.e-7&&R.V.Length()>2,"neutral asks for zero body rate, no position brake");
        if(Sign>0)std::cout<<(Fast?"Fast":"Soft")<<(Axis==Roll?" roll ":" pitch ")<<std::asin(Held)*Degrees<<" deg | drift "<<Drift<<" deg\n";
    }
    Rig Level;Level.Acro=false;Level.M.SetNormalMode(1);Level.U[Roll]=.75f;Level.Run(106);expect(Level.Up().Y>.21&&Level.V.Y>0,"bank right");
    Level.U[Roll]=0;Level.Run(318);
    std::cout<<"Released stick | body up.z acro "<<Tilt<<" angle "<<Level.Up().Z<<'\n';
    expect(Level.Up().Z>.998,"angle recenter");
    Rig Nose;Nose.Acro=false;Nose.M.SetNormalMode(1);Nose.U[Pitch]=.8f;Nose.Run(133);
    expect(Nose.Up().X>.2&&Nose.V.X>0,"positive pitch travels forward");
    Rig Spin;Spin.U[Yaw]=.5f;Spin.Run(91);expect(Spin.F.Omega.Z>1.,"yaw right");
    Rig Inv;Inv.F.Q=Attitude::Arc({3.14159265,0,0});Inv.Run(6);
    expect(Inv.F.Acceleration.Z<-18.,"inverted thrust");
    Inv.Acro=false;Inv.M.SetNormalMode(1);Inv.Run(570);expect(Inv.Up().Z>.99,"inverted recovery");
    {
        const auto Z=FProfile::RadioMaster();
        auto Soft=Z.Rates[2];
        Soft.Center=75;
        expect(Soft.AngleStick(.25f)<Z.Rates[2].AngleStick(.25f)&&std::abs(Soft.AngleStick(-1)+1)<1.e-6,"angle center sensitivity retains full authority");
        expect(Z.Valid(8)&&!Z.Spring&&Z.BottomThrottle(false)&&Z.BottomThrottle(true)&&Z.ModeLatch&&Z.Boost==5&&Z.Mode==7&&Z.Reset==8,"Zorro Mode 2 + measured switches");
        FProfile Switches=Z;
        expect(!Switches.BindAux(1,2)&&Switches.Valid(8),"protect shared axes");
        expect(Switches.BindAux(0,8)&&Switches.Reset==5&&Switches.Boost==8&&Switches.Valid(8),"aux swap");
        Switches.Assign(0,6);
        expect(!Switches.Mode&&Switches.Valid(8),"stick unbinds aux");
        FPacket Live;
        Live.Count=8;Live.Good=255;Live.Raw={0,0,-1,0,-1,-1,-1,-1};
        FSticks Out;
        expect(Z.Read(Live,Out)&&Out==FSticks{},"actual Zorro raw resting pose");
        FTeach T;
        Live.EdgeTX=true;
        Live.Raw[2]=0;T.Begin(Z,Live);
        for(int J=0;J<85;J++)T.Step(Live,1.f/60);
        expect(T.Stage==EStage::Neutral,"Zorro held at middle cannot learn a false low");
        Live.Raw[2]=-1;
        for(int J=0;J<44;J++)T.Step(Live,1.f/60);
        expect(T.Stage==EStage::Positive,"Zorro ready at bottom");
        for(int I=0;I<120;I++)
        {
            Live.Raw[2]=-1.f+I/60.f;T.Step(Live,1.f/60);
            expect(T.Stage==EStage::Positive,"no premature calibration end stop");
        }
        Live.Raw[2]=1;
        for(int I=0;I<12;I++)T.Step(Live,1.f/60);
        expect(T.Stage==EStage::Negative&&T.Found==2&&T.Positive>.995f,"full slow end stop");
        Live.DecodeEdge(0,1008);Live.DecodeEdge(1,5);
        expect(Z.Read(Live,Out)&&Out[Roll]==0&&Out[Pitch]<-.98f,"sampled cross-axis noise");
        Live.DecodeEdge(0,2047);Live.DecodeEdge(1,983);
        expect(Z.Read(Live,Out)&&Out[Pitch]==0&&Out[Roll]==1,"full-right pitch crosstalk");
        FProfile Open=Z;Open.EdgeGuard=0;
        expect(Open.Read(Live,Out)&&Out[Pitch]<-.020f&&Out[Roll]==1,"optional endpoint guard");
        for(float Main: {0.f,.8f,.95f,1.f})
        {
            float Last=-1.f;
            for(int I=-200;I<=200;I++)
            {
                const float X=I/1000.f;
                const float Y=Z.Orthogonal(X,Main);
                expect(Y>=Last&&std::abs(Y)<=std::abs(X)+1.e-6f&&
                    (Main>.82f||Y==X)&&Y==-Z.Orthogonal(-X,-Main),"orthogonal guard shape");
                Last=Y;
            }
        }
        Live.DecodeEdge(0,2048);expect(!Z.Read(Live,Out),"reject out-of-range physical value");
        Live.DecodeEdge(0,2047);Live.DecodeEdge(1,0);
        expect(Z.Read(Live,Out)&&Out[Roll]>.999f&&Out[Pitch]<-.999f,"right + down");
        for(int B=17;B<=48;B++)
        {
            Switches=Z;
            expect(Switches.BindAux(2,B)&&Switches.Valid(8),"aux button");
            FAuxSwitch Aux;
            Live.Buttons=1u<<(B-17);
            expect(Aux.Step(Live,B)&&!Aux.Step(Live,B),"momentary and held aux");
        }
        for(bool Acro : {false,true})
        {
            FSetup Setup;Setup.Weather(0);
            FPlant Motors;Motors.Start({},0,25.16f,Setup);
            double PrevRPM=0;
            for(int Percent : {0,2,5,10,20,40,50,75,100,0})
            {
                Live.DecodeEdge(2,int(2047*Percent/100.));
                Live.DecodeEdge(0,1024);Live.DecodeEdge(1,1024);
                expect(Z.Read(Live,Out)&&std::abs(Out[Throttle]-Percent*.01)<.008,"CH3 full lever range");
                for(int J=0;J<156;J++)
                {
                    Vec V{};
                    Motors.Step(Setup,Z,Out,Acro,{0,0,1.66},V,1./240.,.11,0,false,true);
                }
                expect(!Motors.VerticalHold,"no implicit hold in Normal or Acro");
                expect(Percent?Motors.Motor[0]>PrevRPM:Motors.Motor[0]==0&&Motors.Current==0,"monotone pad RPM and full cut");
                expect((Motors.Support>1)==(Percent>=40),"low stick spools before weight clears pad");
                PrevRPM=Motors.Motor[0];
            }
            Rig Drop;Drop.M=Z;Drop.Acro=Acro;Drop.U={};Drop.Run(155);
            expect(Drop.V.Z<-4.3&&!Drop.F.VerticalHold,"stock Zorro falls on cut");
        }
        Rig Hold;Hold.M=Z;Hold.M.HoldHeight=true;Hold.U[0]=.5f;Hold.F.Input=Hold.U;Hold.S.Sag=true;Hold.Acro=false;
        Hold.S.Weather(2);Hold.Run(2400);
        std::cout<<"Zorro altitude hold 10s in crosswind, dZ "<<Hold.P.Z-12<<" m, dX "<<Hold.P.X<<" m\n";
        expect(std::abs(Hold.P.Z-12)<.09&&Hold.P.X<-.9,"hold preserves wind");
        Hold.U[0]=.86f;
        Rig Fast=Hold;Fast.Boost=true;
        Hold.Run(230);Fast.Run(230);
        expect(Hold.V.Z>1.65&&Fast.V.Z-Hold.V.Z>1.25,"normal CH5 climb");
        Hold.U[0]=.5f;Hold.U[Pitch]=.6f;Hold.Run(120);
        const double Z1=Hold.P.Z;Hold.Run(420);
        std::cout<<"Z before "<<Z1<<" after "<<Hold.P.Z<<" target "<<Hold.F.HeightTarget<<" vz "<<Hold.V.Z<<"\n";
        expect(std::abs(Hold.P.Z-Z1)<.27,"tilt compensation");
        Hold.Acro=true;Hold.U={};Hold.Run(155);
        expect(Hold.V.Z<-4.3&&!Hold.F.VerticalHold,"Zorro Acro falls on cut");
        Rig Air;Air.M=Z;Air.U[0]=.635f;Rig Faster=Air;Faster.Boost=true;
        Air.Run(116);Faster.Run(116);
        expect(Faster.P.Z>Air.P.Z+.31,"boost above hover without cheating rated thrust");
        for(int J=0;J<3;J++)
        {
            Rig A;A.S.Preset(J);A.Acro=false;A.S.Sag=true;A.M=Z;A.M.HoldHeight=true;A.U[0]=.5;A.F.Start({},.5,24.9,A.S);
            for(int K=0;K<2400;K++)
            {
                const double H=K%2?1./301.:1./240.;
                A.F.Step(A.S,A.M,A.U,A.Acro,A.P,A.V,H,A.P.Z,K*.3);
                A.P=A.P+A.V*H;
            }
            expect(std::abs(A.P.Z-12)<.028,"hover under sag, all presets");
        }
    }
    std::mt19937 Random(25);
    for(int I=0;I<240;I++)
    {
        Rig Test;Test.S.Preset(I%3);Test.S.Weather(I%4);Test.S.RotorMs=12+Random()%64;
        Test.S.Drag=.36f+.01f*(Random()%180);Test.S.Gravity=5+Random()%11;
        Test.S.Mass=.32f+.01f*(Random()%88);
        Test.S.Thrust=20+Random()%39;
        Test.Acro=(I%2)==0;Test.M.HoldHeight=I%3==0;Test.Boost=I%5==0;
        for(int J=0;J<50;J++)
        {
            for(float& A:Test.U)A=(int(Random()%201)-100)*.01f;
            Test.U[0]=std::abs(Test.U[0]);
            Test.Run(48);
            expect(std::isfinite(Test.F.Current)&&std::isfinite(Test.P.Length())&&
                    std::abs(Test.Up().Length()-1)<.000001&&Test.F.Omega.Length()<25.01&&Test.V.Length()<82.01,"random stability");
        }
    }
    std::cout<<"PASS "<<Checks<<" checks including 2400 simulated seconds of randomized inputs\n";
}

