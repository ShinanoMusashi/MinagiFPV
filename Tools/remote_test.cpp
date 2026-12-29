// Mapping, throttle gate and thread checks. No hardware needed.
#undef NDEBUG
#include "../Source/MinagiFPV/MinagiRemote.h"
#include <cassert>
#include <cstdio>
int main()
{
    using namespace MinagiRemoteMath;
    assert(Stick(1024)==0&&Stick(1040)==0&&Stick(0)==-1&&Stick(2047)==1);
    assert(Lever(0)==0&&Lever(30)==0&&Lever(2047)==1&&std::abs(Lever(1024)-.5f)<.001f);
    FMinagiRemote R;
    R.Accept(1,0x30,2047);R.Accept(1,0x31,0);R.Accept(1,0x32,2047);R.Accept(1,0x33,1024);
    R.Accept(1,0x34,2047);R.Accept(1,0x35,1024);R.Accept(9,6,1);R.Accept(9,24,1);R.Accept(9,6,0);
    R.Accept(1,0x38,5);R.Accept(9,25,1);R.Accept(7,0x30,5);
    auto A=R.Read();
    assert(!A.Live&&A.RightX==0&&A.Throttle==0&&!A.Switch[0]);
    R.SetLive(true);A=R.Read();
    assert(A.Live&&A.RightX==1&&A.RightY==-1&&A.Throttle==1&&A.LeftX==0);
    assert(A.Switch[0]&&!A.Switch[1]&&!A.Switch[2]&&!A.Switch[3]&&R.Buttons()==1u<<23);
    FMinagiThrottleGate G;
    assert(G.Pass(0,false)==0&&G.Pass(.3f,false)==0);         // optional centre hold: no plunge
    assert(G.Pass(.5f,false)==0&&G.Pass(1,false)==1&&G.Pass(0,false)==-1);
    G.Close();
    assert(G.Pass(.7f,true)==0&&G.Pass(0,true)==0&&G.Pass(.7f,true)==.7f);
    for(int N=0;N<20;++N){FMinagiRemote T;T.Start();if(N%2)T.Stop();}
    puts("remote ok: axes, switches, throttle gate, start and stop");
}
