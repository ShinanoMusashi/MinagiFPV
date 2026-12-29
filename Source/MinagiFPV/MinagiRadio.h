#pragma once
#include "CoreMinimal.h"
#include "MinagiDynamics.h"
#include "MinagiMacHID.h"

enum class ERadioPhase : uint8 { Keyboard, Neutral, Advance, Resume, Air };
struct FMinagiRadio
{
    static constexpr uint64 Trainer=0x7300000000000025ull;
    static constexpr uint64 Pad=0x7200000000000025ull;
    MinagiRX::FReceiverList List;
    MinagiRX::FPacket Packet;
    MinagiRX::FProfile Map=MinagiRX::FProfile::Standard();
    TMap<uint64,MinagiRX::FProfile> Memory;
    MinagiRX::FTeach Teach;
    MinagiRX::FSticks Live{},Virtual{},Last{};
    MinagiRX::FAuxSwitch ResetEdge,ModeEdge,BoostEdge;
    FMinagiThrottleGate Gate;
    MinagiRX::FSetup Setup;
    MinagiRX::FPlant Plant;
    ERadioPhase Phase=ERadioPhase::Keyboard;
    float Stable=0,Miss=0,Takeover=0,Notice=0,Loss=0;
    bool Good=false,WasFocused=false,NoRemote=false;
    int LearnSwitch=-1,LastSwitch=0;
    float LearnTime=0,Blink=0;
    MinagiRX::FPacket Watch;
    int RadioPage=0,PhysicsPage=0,RateAxis=2,DragStick=-1;
    int Airframe=1,Climate=1;
    FString Message;
    bool Active()const{return Phase!=ERadioPhase::Keyboard;}
    bool Flying()const{return Phase==ERadioPhase::Air;}
    bool VirtualInput()const{return Packet.Id==Trainer;}
    bool Connected()const{return Packet.Id!=0;}
    bool Wizard()const{return Teach.Active();}
    void Notify(FString Text,float Seconds=3){Message=MoveTemp(Text);Notice=Seconds;}
    int Selected()const
    {
        if(VirtualInput())return -1;
        for(int I=0;I<List.Count;I++)if(List.Device[I].Session==Packet.Session&&List.Device[I].Id==Packet.Id)return I;
        return INDEX_NONE;
    }
    static MinagiRX::FPacket TrainerPacket(const MinagiRX::FSticks& S)
    {
        MinagiRX::FPacket D{};
        D.Id=D.Session=Trainer;D.Count=4;D.Good=15;
        D.Raw[0]=S[3];D.Raw[1]=S[2];D.Raw[2]=2*S[0]-1;D.Raw[3]=S[1];
        return D;
    }
    bool TestSignal()const{return Packet.Id==0x7400000000000025ull||Packet.Id==0x7500000000000027ull;}
    float Hover(float V=24.9f,bool Sports=false)const{return Map.Spring||Map.Assisted(Sports)?.5f:Setup.Trim(V);}
    void Rearm()
    {
        Phase=ERadioPhase::Neutral;Gate.Close();Stable=0;
        Plant.VerticalHold=false;
    }
};

