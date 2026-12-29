#pragma once
// One renderer for the audio mixer and for sample-accurate off-line takes.
// Immutable PCM, no engine object access, allocation or locks on the render thread.
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <array>
#include <vector>
#include <cstring>

struct FMinagiRotorBank
{
    std::array<std::vector<float>,5> Voices;
    bool Decode(const uint8_t* Data, size_t Size)
    {
        if (Size<4 || std::memcmp(Data,"RTA1",4)!=0) return false;
        size_t Offset=4;
        for (auto& Clip : Voices)
        {
            if (Size-Offset<4) return false;
            const uint32_t N=Data[Offset]+(uint32_t(Data[Offset+1])<<8)+(uint32_t(Data[Offset+2])<<16)+(uint32_t(Data[Offset+3])<<24);
            Offset+=4;
            if (N<2400 || N>48000*8 || Size-Offset<2*N) return false;
            Clip.resize(N+1);
            for (uint32_t I=0;I<N;I++,Offset+=2)
                Clip[I]=int16_t(Data[Offset]|(uint16_t(Data[Offset+1])<<8))*(1.f/32768);
            Clip[N]=Clip[0];
        }
        return Offset==Size;
    }
};

struct FMinagiDrive
{
    float RPM[4]={9120,9120,9120,9120};
    float AirSpeed=0;  // m/s through the air (all axes)
    float Sink=0;      // positive on a descent
    float Surge=0;     // transient acceleration or braking
    float Gain=0;      // user fader
    float Spin=1;
    uint32_t Impact=0;
    float WetAge=-1,LensDepth=0;
    bool MenuPause=false,SingleProp=false;
};

struct FMinagiRotorDSP
{
    // The recordings are of all four motors at once. The main layer follows the
    // collective, while the additional takes follow different motor pairs.
    struct FCursor
    {
        double Phase;
        float Blend=0, Rate=1;
        float Next(const std::vector<float>& Clip,float Ratio,float Level,float Smooth,float Scale)
        {
            const unsigned I=unsigned(Phase);
            const float Y=Clip[I]+(Clip[I+1]-Clip[I])*float(Phase-I);
            Rate+=Smooth*(Ratio-Rate);
            Blend+=Smooth*(Level-Blend);
            Phase+=Scale*Rate;
            if(Phase>=Clip.size()-1)Phase-=Clip.size()-1;
            return Y*Blend;
        }
    };
    FCursor Voices[7]={{272,.0f,.591f},{6,0,.62f},{164,0,.45f},{40,0,.94f},
                        {47,0,.85f},{1955,0,.85f},{1673,0,.60f}};
    float Fader=0, L=0,R=0, DriftA=0,DriftB=1.81f;
    float Motor=1, KnockTime=1, NoiseLow=0, Grain=0;
    float PropRps=0,PropPhase=0,PropMix=0;
    uint32_t Hit=0, Rand=0x96cd33b8u;
    // Excite the frame once per impact. A motor bell rings against hard
    // surfaces. Wood has a shorter, lower resonance and water a filtered tail.
    float Knock(float Hz)
    {
        if(KnockTime>.54f)return 0;
        const float T=KnockTime;
        KnockTime+=1.f/Hz;
        const uint32_t Material=(Hit>>8)&255u;
        const float Force=float(Hit&255u)/255.f;
        const bool Water=Material==6, Timber=Material==1||Material==2||Material==5;
        Rand^=Rand<<13;Rand^=Rand>>17;Rand^=Rand<<5;
        const float Dust=float(Rand>>8)*(2.f/16777216.f)-1;
        NoiseLow+=std::min(1.f,4300.f/Hz)*(Dust-NoiseLow);
        Grain+=std::min(1.f,19500.f/Hz)*(Dust-Grain);
        const float Low=std::sin((Water?425.f:Timber?684.f:924.f)*T+3.8f*(1-std::exp(-57.f*T)));
        if(Water)
            return Force*(.34f*Low*std::exp(-26.f*T)+(.93f*NoiseLow+.32f*Grain)*
                (1-std::exp(-52.f*T))*std::exp(-9.4f*T));
        const float Ring=std::sin((Timber?2125.f:Material==3?6358.f:4924.f)*T);
        const float Edge=.58f*Grain+.24f*(Dust-NoiseLow);
        const float Second=std::exp(-115.f*std::abs(T-.037f));
        return Force*(.44f*Low*std::exp(-28.f*T)+.19f*Ring*std::exp(-(Timber?49.f:20.f)*T)+
                      Edge*(std::exp(-63.f*T)+.32f*Second)+.27f*NoiseLow*std::exp(-16.f*T));
    }
    static float Unit(float K){return std::clamp(K,0.f,1.f);}
    static float Step(float K){K=Unit(K);return K*K*(3.f-2.f*K);}
    void Render(const FMinagiRotorBank& Bank,const FMinagiDrive& S,float Rate,float* Out,int Frames)
    {
        if(S.Impact!=Hit){Hit=S.Impact;KnockTime=0;}
        const float Scale=48000.f/Rate;
        const float Slew=1.f-std::exp(-39.f/Rate);
        const float Fade=1.f-std::exp(-57.f/Rate);
        const float Track=1.f-std::exp(-6.2831853f*7950/Rate);
        const float Front=.5f*(S.RPM[0]+S.RPM[1]), Rear=.5f*(S.RPM[2]+S.RPM[3]);
        const float Mean=.5f*(Front+Rear);
        const float Balance=std::clamp((S.RPM[1]+S.RPM[3]-S.RPM[0]-S.RPM[2])/40500.f,-.32f,.32f);
        const float Rps=std::clamp(Mean/60.f,68.f,378.f);
        const float Drive=Step((Rps-106.f)/212.f);
        const float Push=Step((Rps-192.f)/126.f);
        const float Float=Step((178.f-Rps)/96.f);
        const float Wash=Unit(S.Sink/5.f)*.62f+.38f*Unit(S.Surge);
        const float Wind=Unit(S.AirSpeed/22.f);
        const float Body=.49f+.32f*Drive-.094f*Float;
        const float Sides=Unit(std::abs(Balance)*1.8f+std::abs(Front-Rear)/9300.f);
        const auto& V=Bank.Voices;
        // Two very slow, inaudible governors break up the beat period of the loops.
        for(int Start=0;Start<Frames;Start+=32)
        {
            const int End=std::min(Frames,Start+32), Count=End-Start;
            DriftA+=Count*4.77f/Rate; DriftB+=Count*8.078f/Rate;
            if(DriftA>6.2831853f)DriftA-=6.2831853f;
            if(DriftB>6.2831853f)DriftB-=6.2831853f;
            const float D1=std::sin(DriftA), D2=std::sin(DriftB);
            const float Route=Rps*(1.f+.0068f*D1+.003f*D2);
            const float WindBed=.034f+.205f*Wind*Wind+.123f*Wind+.072f*Wash;
            const float Fr=std::clamp(Front/60.f,63.f,409.f), Re=std::clamp(Rear/60.f,63.f,409.f);
            for(int I=Start;I<End;I++)
            {
                const float A=Voices[0].Next(V[0],Route/256.f, Body*(.86f-.39f*Push),Slew,Scale);
                const float B=Voices[1].Next(V[1],(.78f*Rps+.22f*Fr)/244.f+.005f*D2,
                    Body*(.216f+.19f*Drive+.092f*Sides),Slew,Scale);
                const float C=Voices[2].Next(V[2],(.71f*Route+.29f*Re)/337.f,
                    Body*(.748f*Push+.11f*S.Surge),Slew,Scale);
                const float D=Voices[3].Next(V[3],.51f+.0031f*Rps+.013f*D2,
                    .115f+.079f*Drive+.124f*Wash+.059f*Float,Slew,Scale);
                const float E=Voices[6].Next(V[0],(Rps*.844f+.156f*S.RPM[3]/60.f)/252.f-.006f*D1,
                    .134f+.126f*Sides+.062f*Wash,Slew,Scale);
                const float W1=Voices[4].Next(V[4],.72f+.32f*Wind+.029f*D1,WindBed,Slew,Scale);
                const float W2=Voices[5].Next(V[4],.81f+.285f*Wind-.023f*D2,WindBed,Slew,Scale);
                const float Core=A+.90f*B+C+D+.91f*E;
                const float Width=.156f*(E-B)+.048f*(C-D)+.13f*Balance*Core;
                L+=Track*(Core-Width+.89f*W1+.32f*W2-L);
                R+=Track*(Core+Width+.89f*W2+.32f*W1-R);
                Fader+=Fade*(S.Gain-Fader);
                // Soft headroom for sudden full-stick climbs. Silence runs the
                // cursors too, so unmuting never restarts the take.
                Motor+=Fade*(S.Spin-Motor);
                const float Pulse=Knock(Rate)*(S.WetAge>=0?.26f:1.f);
                float LMotor=L,RMotor=R;
                if(S.SingleProp||PropMix>.00001f)
                {
                    // Two blades pass the microphone per revolution. Unlike
                    // a quad, glide wind remains audible after the prop stops.
                    PropMix+=Fade*(float(S.SingleProp)-PropMix);
                    PropRps+=Slew*((S.SingleProp?S.RPM[0]/60.f:0.f)-PropRps);
                    PropPhase+=6.2831853f*PropRps/Rate;
                    if(PropPhase>6.2831853f)PropPhase-=6.2831853f;
                    const float Throttle=Unit(PropRps/268.f);
                    const float P=PropPhase+.018f*D2;
                    const float F=std::sin(2*P)+.38f*std::sin(4*P+.47f)+.24f*std::sin(6*P+.2f)
                        +.13f*std::sin(P)+.081f*std::sin(14*P+.33f*D1);
                    const float Blade=Throttle*(.106f+.097f*Throttle)*F*(1+.042f*D1);
                    LMotor+=PropMix*(Blade+1.48f*W1+.54f*W2-L);
                    RMotor+=PropMix*(.966f*Blade+1.51f*W2+.55f*W1-R);
                }
                const float Left=(LMotor*Motor+Pulse)*Fader, Right=(RMotor*Motor+.97f*Pulse)*Fader;
                Out[I*2]=Left/(1.f+.42f*Left*Left);
                Out[I*2+1]=Right/(1.f+.42f*Right*Right);
            }
        }
    }
};
