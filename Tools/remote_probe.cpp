// Live readout without the game. Names every switch channel as it changes.
// An optional argument stops after that many seconds.
#include "../Source/MinagiFPV/MinagiRemote.h"
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
static volatile std::sig_atomic_t Done=0;
int main(int argc,char** argv)
{
    std::signal(SIGINT,[](int){Done=1;});
    const bool CSV=argc>2&&!std::strcmp(argv[2],"--samples");
    const int Limit=argc>1?std::atoi(argv[1])*(CSV?100:30):0;
    if(CSV)puts("sample,live,ch1,ch2,ch3,ch4,ch5,ch6,ch7,ch8,buttons");
    FMinagiRemote Remote;
    Remote.Start();
    int Min[8],Max[8],Last[8]={};
    uint32_t Buttons=0;
    bool Seen=false;
    for(int Frame=0;!Done&&(!Limit||Frame<Limit);++Frame)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(CSV?10:33));
        const auto A=Remote.Read();
        if(CSV)
        {
            printf("%d,%u",Frame,unsigned(A.Live));
            for(int I=0;I<8;I++)printf(",%d",A.Live?Remote.Raw(I):0);
            printf(",%u\n",A.Live?Remote.Buttons():0);
            Seen|=A.Live;
            continue;
        }
        if(!A.Live){printf("\r未找到遥控器，请在 Zorro 上选 USB Joystick%-30s","");fflush(stdout);continue;}
        const uint32_t Now=Remote.Buttons();
        for(int N=0;N<8;++N)
        {
            const int V=Remote.Raw(N);
            if(Seen&&N>=4&&std::abs(V-Last[N])>200)printf("\r%-90s\rCH%d  %d → %d\n","",N+1,Last[N],V);
            if(!Seen||N<4||std::abs(V-Last[N])>200)Last[N]=V;
            Min[N]=Seen?std::min(Min[N],V):V;
            Max[N]=Seen?std::max(Max[N],V):V;
        }
        for(int N=0;Seen&&N<24;++N)
            if(((Now^Buttons)>>N)&1)printf("\r%-90s\rCH%d  %s\n","",N+9,((Now>>N)&1)?"开":"关");
        Buttons=Now;Seen=true;
        printf("\r油门%4.0f%%  偏航%+.2f  俯仰%+.2f  横滚%+.2f   ",A.Throttle*100,A.LeftX,A.RightY,A.RightX);
        fflush(stdout);
    }
    if(CSV)return Seen?0:1;
    puts("");
    if(Seen)for(int N=0;N<8;++N)printf("CH%d  %d – %d\n",N+1,Min[N],Max[N]);
    return Seen?0:1;
}
