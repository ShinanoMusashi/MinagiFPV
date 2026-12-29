// Pure C++ listening and regression test for the field bank. Use from project root.
// Run with Field.bin [export-folder [flight.csv]] for stem QA. No UE headers needed.
#include "../Source/MinagiFPV/MinagiFieldDSP.h"
#include <cstdio>
#include <cstdlib>
#include <cassert>
#include <fstream>
#include <string>
#include <sstream>
#include <vector>
#include <iostream>
#include <chrono>

using DSP=FMinagiFieldDSP;
using Bank=FMinagiFieldBank;
using Ear=FMinagiListener;
static constexpr float Gain=.65f, Score=.40f;
struct Peak {
    double xx=0,yy=0;
    float Top=0,Delta=0,Last=0;
    int Count=0;
    void Read(const float* P,int N) {
        for(int i=0;i<N;i++){
            const auto L=P[i*2],R=P[i*2+1];
            assert(std::isfinite(L)&&std::isfinite(R));
            Delta=std::max(Delta,std::abs(Last-L)); Last=L;
            Top=std::max(Top,std::max(std::abs(L),std::abs(R)));
            xx+=L*L;yy+=R*R;Count++;
        }
    }
    double Energy()const{return (xx+yy)/std::max(1,2*Count);}
    double Level()const{return 10*std::log10(Energy()+1.e-15);}
    double Pan()const{return 10*std::log10((yy+1e-10)/(xx+1e-10));}
};
Peak At(const Bank& B,Ear P,int Mask,int Frames=300,int Hz=48000)
{
    Peak Meter;
    DSP D;
    std::array<float,3200> Out{};
    for(int f=0;f<Frames;++f){
        Out.fill(0);
        D.Render(B,P,Hz,Out.data(),Hz/60,Mask);
        if(f>=24)Meter.Read(Out.data(),Hz/60);
    }
    return Meter;
}
int main(int argc,char** argv){
    assert(argc>=2);
    Bank B;
    std::ifstream input(argv[1],std::ios::binary);
    assert(input.good());
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(input),{}};
    assert(!B.Decode(Bytes.data(),0));
    assert(!B.Decode(Bytes.data(),Bytes.size()-17));
    assert(B.Decode(Bytes.data(),Bytes.size()));
    const Ear Beach={0,2.67f,.72f,0,Gain,Score,false};
    const Ear Tree={8.47f,-2.8f,3.3f,-123,Gain,Score,false};
    const Ear Cabin={0,-6.48f,2.85f,90,Gain,Score,false};
    const Ear Grove={-8.42f,-14.8f,6.60f,-89,Gain,Score,false};
    const Ear Lake={0,22,.72f,0,Gain,Score,false};
    const Ear Above={0,2.67f,40,0,Gain,Score,false};
    if(argc<3){
        auto Low=At(B,Beach,DSP::Water),Far=At(B,Lake,DSP::Water);
        auto Woods=At(B,Grove,DSP::Leaves),Air=At(B,Above,DSP::Water|DSP::Leaves);
        auto Bark=At(B,Tree,DSP::Leaves),Distant=At(B,Lake,DSP::Leaves);
        auto Interior=At(B,Cabin,DSP::Water|DSP::Leaves);
        auto Reverse=Beach;
        Reverse.Y=3.96f;
        auto Left=At(B,Reverse,DSP::Water);
        Reverse.Yaw=180;
        auto Right=At(B,Reverse,DSP::Water);
        printf("Water dBFS shore %.2f offshore %.2f, leaf dBFS tree %.2f grove %.2f lake %.2f, high %.2f, room %.2f\n",
            Low.Level(),Far.Level(),Bark.Level(),Woods.Level(),Distant.Level(),Air.Level(),Interior.Level());
        printf("Turning 180 degrees at waterline: R/L %.2f dB -> %.2f dB\n",Left.Pan(),Right.Pan());
        assert(Low.Level()-Far.Level()>5&&Bark.Level()-Distant.Level()>15&&Woods.Level()>-55);
        assert(Air.Level()<-61&&Left.Pan()<-1.5&&Right.Pan()>1.5);
        assert(Interior.Level()<Bark.Level()-2);
        assert(At(B,Tree,DSP::Birds,720).Level()>-70);
        assert(At(B,Grove,DSP::Cicadas,1200).Level()>-75);
        assert(At(B,Above,DSP::Birds|DSP::Cicadas,1200).Level()<-115);
        assert(At(B,Tree,DSP::Score).Energy()==At(B,Above,DSP::Score).Energy());
        for(int Fs:{44100,48000,96000}){
            DSP D;
            Peak M;
            std::array<float,3210> Out;
            Ear P=Tree;
            const int Count=Fs/60;
            for(int i=0;i<60*18;i++){
                P.Yaw=i*.8f; P.Pause=i>=430&&i<510;
                if(i==180)P=Beach;
                if(i==570)P=Grove;
                if(i==960){P.Nature=0;P.Music=0;}
                Out.fill(0);Out[2*Count]=987;
                D.Render(B,P,Fs,Out.data(),Count);
                assert(Out[2*Count]==987);
                M.Read(Out.data(),Count);
                if(i==508||i==1079){Peak Quiet;Quiet.Read(Out.data(),Count);assert(Quiet.Top<.00002f);}
            }
            printf("%d Hz max %.5f step %.4f birds %d insects %d starts %d\n",Fs,M.Top,M.Delta,D.BirdCalls,D.CicadaCalls,D.Starts);
            assert(M.Top<.65&&M.Delta<.31&&D.BirdCalls>0&&D.CicadaCalls>0&&D.Starts==1);
        }
        DSP Long;
        Peak Gap,Second;
        const auto Start=std::chrono::steady_clock::now();
        for(int i=0;i<60*271;i++){
            float Y[1600]={};
            Long.Render(B,Tree,48000,Y,800,DSP::Score);
            if(i>=60*136&&i<60*193)Gap.Read(Y,800);
            if(i>60*249)Second.Read(Y,800);
        }
        assert(Gap.Top<.000001&&Second.Top>.01&&Long.Starts==2);
        printf("271 s score test, starts %i, gap peak %.7f, second peak %.4f. %.2f s wall.\n",Long.Starts,Gap.Top,Second.Top,std::chrono::duration<double>(std::chrono::steady_clock::now()-Start).count());
        return 0;
    }
    std::vector<Ear> Route;
    if(argc>=4)
    {
        std::ifstream Flight(argv[3]);std::string Line;std::getline(Flight,Line);
        assert(Line.find("frame,x,y,z,yaw")==0);
        while(std::getline(Flight,Line)){
            for(auto& C:Line)if(C==',')C=' ';
            std::istringstream Row(Line);
            int Index;Ear P;
            Row>>Index>>P.X>>P.Y>>P.Z>>P.Yaw;
            assert(unsigned(Index)==Route.size());
            P.X*=.01f;P.Y*=.01f;P.Z*=.01f;P.Nature=Gain;P.Music=Score;
            Route.push_back(P);
        }
    }else{
        for(auto P:{Cabin,Tree,Grove,Beach,Lake,Above})
            for(int j=0;j<60*12;j++)Route.push_back(P);
    }
    const char* Names[]={"water","leaves","bird","cicada","score","nature","mix"};
    const int Masks[]={1,2,4,8,16,15,31};int J=0;
    for(int M:Masks){
        DSP D;
        const std::string Name=std::string(argv[2])+"/"+Names[J++]+".f32";
        auto* File=std::fopen(Name.c_str(),"wb");assert(File);
        Peak Meter;
        for(const auto& P:Route){
            float Y[1600]={};
            D.Render(B,P,48000,Y,800,M);
            Meter.Read(Y,800);
            assert(std::fwrite(Y,sizeof(float),1600,File)==1600);
        }
        std::fclose(File);
        printf("%d %s %.2f dBFS peak %.4f\n",int(Route.size()),Names[J-1],Meter.Level(),Meter.Top);
    }
}

