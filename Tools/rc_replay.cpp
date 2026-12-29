// Replay raw snapshots from remote.sh N --samples without starting a HID worker.
// The trace is a sequence of polls, not a measurement of device latency.
#include "../Source/MinagiFPV/MinagiRemote.h"
#include "../Source/MinagiFPV/MinagiRadioCore.h"
#include <array>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
using namespace MinagiRX;
int main(int argc,char** argv)
{
    if(argc!=2){std::cerr<<"Usage: rc_replay input.csv\n";return 2;}
    std::ifstream Input(argv[1]);std::string Line;
    if(!std::getline(Input,Line)||Line!="sample,live,ch1,ch2,ch3,ch4,ch5,ch6,ch7,ch8,buttons")return 3;
    FMinagiRemote Rx;
    const auto M=FProfile::RadioMaster();
    FPacket P;
    P.Count=8;P.EdgeTX=true;P.ButtonCount=24;
    bool Online=false;
    std::cout<<"sample,throttle,yaw,pitch,roll,boost,mode,reset\n";
    int Count=0;
    FAuxSwitch Boost,Mode,Reset;
    while(std::getline(Input,Line))
    {
        std::replace(Line.begin(),Line.end(),',',' ');
        std::istringstream Row(Line);
        int Frame=0,Live=0;
        if(!(Row>>Frame>>Live)||Frame!=Count++||Live<0||Live>1)return 4;
        if(!Live){Online=false;Rx.ResetInputs();Boost=Mode=Reset={};continue;}
        if(!Online){Online=true;Rx.SetLive(true);}
        for(int J=0;J<8;J++)
        {
            int V=-1;
            if(!(Row>>V)||V<0||V>2047)return 5;
            Rx.Accept(1,0x30+J,V);
            P.DecodeEdge(J,Rx.Raw(J));
        }
        uint32_t Buttons=0;
        if(!(Row>>Buttons)||Buttons>=1u<<24)return 6;
        for(int J=0;J<24;J++)Rx.Accept(9,J+1,(Buttons>>J)&1);
        P.Buttons=Rx.Buttons();
        FSticks S{};
        if(!M.Read(P,S)||P.Buttons!=Buttons)return 7;
        Boost.Step(P,M.Boost);Mode.Step(P,M.Mode);Reset.Step(P,M.Reset);
        std::cout<<Frame<<','<<S[0]<<','<<S[1]<<','<<S[2]<<','<<S[3]<<','<<Boost.High<<','<<Mode.High<<','<<Reset.High<<'\n';
    }
    return Count?0:8;
}
