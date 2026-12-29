// Diagnostic. Enumerates joystick-class descriptors only and never writes to a controller.
#include "../Source/MinagiFPV/MinagiMacHID.h"
#include <iostream>
#include <thread>
#include <chrono>
int main()
{
    MinagiRX::FMacHID Radio;
    bool Ready=false;
    for(int J=0;J<32;J++)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        auto L=Radio.Read();
        if(J==5||J==31)
        {
            std::cout<<"Minagi HID. open="<<L.Open<<" devices="<<L.Count<<" snapshot age="<<L.Age<<" s\n";
            for(int I=0;I<L.Count;I++)
            {
                const auto& D=L.Device[I];
                std::cout<<D.Name<<" axes="<<D.Count<<" buttons="<<D.ButtonCount<<" ready mask="<<D.Good<<" EdgeTX="<<D.EdgeTX<<" spring="<<D.Gamepad<<'\n';
                const auto Profile=D.EdgeTX?MinagiRX::FProfile::RadioMaster():MinagiRX::FProfile::Standard(D.Gamepad);
                MinagiRX::FSticks V;
                for(int J=0;J<D.Count;++J)std::cout<<"CH"<<(J+1)<<"["<<(D.Usage[J]&0xff)<<"] "<<D.Raw[J]<<"  ";
                if(Profile.Read(D,V))std::cout<<"\nMode 2 [throttle yaw pitch roll] "<<V[0]<<" "<<V[1]<<" "<<V[2]<<" "<<V[3];
                std::cout<<'\n';
            }
        }
        Ready|=L.Open&&L.Age<.35;
    }
    return Ready?0:2;
}
