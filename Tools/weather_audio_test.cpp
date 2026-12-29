// Standalone cross-platform checks against the very same DSP used by the UE audio renderer.
#include "../Source/MinagiFPV/MinagiFieldDSP.h"
#include <fstream>
#include <cassert>
#include <cstdio>
#include <vector>
static std::vector<uint8_t> take(const char* file) {
    std::ifstream in(file,std::ios::binary);assert(in);
    return {std::istreambuf_iterator<char>(in),{}};
}
int main(int argc,char** argv){
    using DSP=FMinagiFieldDSP;
    FMinagiFieldBank bank;
    const auto a=take("Content/Flight/Field.bin"),b=take("Content/Flight/Rain.bin");
    assert(bank.Decode(a.data(),a.size()));
    assert(!bank.DecodeRain(b.data(),b.size()-1));
    assert(bank.DecodeRain(b.data(),b.size()));
    if(argc==2){
        // Optional isolated preview. Same listener coefficients as the game at
        // 2.7m above the lake. Move in through the open door and come back out.
        constexpr int Rate=48000, Block=Rate/60;
        DSP mixer;
        FMinagiListener s;s.Nature=.65f;s.Music=0;s.Wildlife=0;s.Rain=.74f*.834f;
        s.Z=2.7f;
        std::array<float,2*Block> out;
        std::ofstream audio(argv[1],std::ios::binary);
        if(!audio)return 2;
        for(int i=0;i<13*60;i++){
            float t=i/60.f;
            // At x=0 the eave meets the forecourt at y=-281cm. Traverse the
            // 56cm wide shelter transition around 4 and 9 seconds.
            float dist=std::clamp(std::max(4.f-t,t-9.f)*84.f-8.f,-122.f,104.f);
            s.Y=-2.81f+dist*.01f;
            float q=std::clamp((dist+36.f)/56.f,0.f,1.f);
            s.Exposure=q*q*(3.f-2.f*q)*(.69f+.31f/(1.f+s.Z*s.Z/361.f));
            out.fill(0.f);
            mixer.Render(bank,s,Rate,out.data(),Block,DSP::Rainfall);
            audio.write(reinterpret_cast<const char*>(out.data()),sizeof(out));
        }
        audio.close();if(!audio)return 3;
    }
    for(int hz:{44100,48000,96000}){
        FMinagiListener s; s.Nature=.65f;s.Music=0;s.Wildlife=0;s.Rain=.74f*.834f;
        DSP d;
        std::array<float,2048> out;
        float peak=0;
        auto db=[&](int mask,double seconds,int quiet=24){
            double total=0; int n=0;
            for(int k=0;k<int(seconds*hz/1024);k++){
                out.fill(0.f);
                d.Render(bank,s,hz,out.data(),1024,mask);
                for(float f:out){
                    assert(std::isfinite(f));
                    peak=std::max(peak,std::abs(f));
                    if(k>=quiet){total+=f*f;n++;}
                }
            }
            return 10*std::log10(1.e-14+total/std::max(1,n));
        };
        const double open=db(DSP::Rainfall,43);
        assert(d.RainClock<3*24000);
        s.Exposure=0;
        const double roof=db(DSP::Rainfall,2);
        s.Rain=0;
        const double dry=db(DSP::Rainfall,3,int(hz*2.6/1024));
        const double cold=db(DSP::Cicadas|DSP::Birds,9);
        s.Rain=1;s.Nature=0;
        const double off=db(DSP::Full,2,int(hz*1.1/1024));
        s.Nature=1;s.Pause=true;
        const double menu=db(DSP::Full,2,int(hz*1.1/1024));
        std::printf("%d Hz, outdoors %.1f dBFS, under roof %.1f, dry %.1f, winter wildlife %.1f, mute %.1f, pause %.1f, peak %.3f\n",
            hz,open,roof,dry,cold,off,menu,peak);
        assert(roof+8<open&&open>-38.&&open<-26.&&dry<-95.&&cold< -90.&&off<-104.&&menu<-104.&&peak<.9f);
    }
}
