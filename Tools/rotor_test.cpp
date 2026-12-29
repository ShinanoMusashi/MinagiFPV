// Unit stress for the shared audio renderer. Writes a raw float preview at 48k.
#include "../Source/MinagiFPV/MinagiRotorDSP.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <cassert>
int main(int argc, char** argv)
{
    assert(argc==3);
    std::ifstream f(argv[1], std::ios::binary);
    std::vector<uint8_t> x {std::istreambuf_iterator<char>(f), {}};
    FMinagiRotorBank Bank;
    assert(!Bank.Decode(x.data(),x.size()-4));
    assert(Bank.Decode(x.data(),x.size()));
    FILE* File=fopen(argv[2],"wb");
    assert(File);
    for(int Rate:{44100,48000,96000})
    {
        FMinagiRotorDSP Synth;
        FMinagiDrive State;
        float last=0, peak=0, jump=0, rpm=9120;
        for(int n=0;n<60*14;n++)
        {
            const float t=n/60.f;
            const float goal=t<3?9120:t<4.6?16400:t<6.6?6400:t<7?14700:t<8.4?9200:t<9.6?19550:t<11.5?15100:9120;
            rpm+=(goal-rpm)*.1f;
            for(int j=0;j<4;j++)State.RPM[j]=rpm*(1+((j%2==0)?.062f:-.062f)*std::sin(t*2));
            State.Sink=(t>=4.6f&&t<6.6f)?4.f:0.f;
            State.AirSpeed+=(float(t<3?0:t<6.6f?4:t<8.4f?0:t<11.5f?21:0)-State.AirSpeed)*.084f;
            State.Gain=t<13?.72f:0;
            State.Surge=std::min(1.f,std::abs(goal-rpm)/6990.f);
            float samples[3400];
            Synth.Render(Bank,State,float(Rate),samples,Rate/60);
            for(int j=0;j<Rate/60;j++)
            {
                auto v=samples[2*j];
                assert(std::isfinite(v)&&std::abs(v)<1.f);
                peak=std::max(peak,std::abs(v));
                jump=std::max(jump,std::abs(v-last));
                last=v;
            }
            if(Rate==48000)fwrite(samples,sizeof(float),2*Rate/60,File);
        }
        printf("%d peak %.4f  max change %.5f  end %.6f\n",Rate,peak,jump,last);
        assert(peak>.12f&&jump<.28f&&std::abs(last)<.00001f);
    }
    fclose(File);
}
