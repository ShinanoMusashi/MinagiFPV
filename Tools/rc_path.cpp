#include "../Source/MinagiFPV/MinagiRadioPath.h"
#include <iostream>
#include <iomanip>
using namespace MinagiDemo;
int main()
{
    FTeach W;FProfile M=FProfile::RadioMaster();
    FSetup Config;
    FSticks S{};FPlant F;
    Vec P{},V{};
    const double dt=1./240;
    int Tick=0;
    for(int I=60;I<End;I++)
    {
        if(I==60)W.Begin(M,Sample(I,M));
        const auto Packet=Sample(I,M);
        if(I<Apply){W.Step(Packet,1.f/60);continue;}
        if(I==Apply)
        {
            if(W.Stage!=EStage::Review){std::cerr<<"Calibration error stage "<<int(W.Stage)<<" axis "<<W.Axis<<"\n";return 1;}
            M=W.Candidate;
            for(int J=0;J<4;J++)std::cout<<" axis "<<J<<" channel "<<M.Axes[J].Channel+1<<" rev "<<M.Axes[J].Reverse<<"\n";
        }
        if(I<Launch)continue;
        if(I==Launch||I==Free||I==Wind)
        {
            if(I==Wind){Config.Weather(2);M.HoldHeight=false;}
            F.Start(Attitude::Arc({0,0,-80*Radians}),I==Launch?.5f:Config.Trim(),25.16,Config);
            P={-6.2,49.4,10.6};V={};Tick=0;
        }
        if(!M.Read(Packet,S))return 2;
        if(!Tick&&(I<Free?I<Launch+45:S[0]<.92*Config.Trim()))continue;
        Tick++;
        for(int K=0;K<4;K++){F.Step(Config,M,S,I>=Free&&I<Wind,P,V,dt,P.Z,Tick*.05);P=P+V*dt;}
        if(I%30==0||I==Free-1||I==Wind-1||P.Z<.23)
        {
            const auto Up=F.Q.Rotate({0,0,1}),Front=F.Q.Rotate({1,0,0});
            std::cout<<std::fixed<<std::setprecision(2)<<I<<"  "<<P.X<<" "<<P.Y<<" "<<P.Z<<"   "<<V.X<<" "<<V.Y<<" "<<V.Z<<"    u "<<Up.Z<<"   b "<<std::atan2(-F.Q.Rotate({0,1,0}).Z,Up.Z)*Degrees<<"  p "<<std::asin(Front.Z)*Degrees<<"\n";
        }
        if(P.Z<.23)I=I<Free?Free-1:I<Wind?Wind-1:End;
    }
}
