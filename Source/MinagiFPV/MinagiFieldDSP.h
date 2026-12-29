#pragma once

// World-space sound paths and sample clock shared by UE, flight exports and tests.
// No UObject access, locking, file IO or allocation on the render thread.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

struct FMinagiFieldBank
{
    struct FClip
    {
        std::vector<int16_t> Data;
        uint32_t Length=0;
        float At(double Position, int Channels=1, int Channel=0) const
        {
            const auto Index=static_cast<uint32_t>(Position);
            const int16_t* P=Data.data()+Index*Channels+Channel;
            return (P[0]+float(Position-Index)*(P[Channels]-P[0]))*(1.f/32768);
        }
    };
    static constexpr int Count=19, Rate=24000;
    std::array<FClip,Count> Takes;
    FClip Rain,Plunge;
    bool DecodeRain(const uint8_t* Bytes,size_t Size)
    {
        return Stereo(Rain,Bytes,Size,"RNS1",120,true);
    }
    bool DecodePlunge(const uint8_t* Bytes,size_t Size)
    {
        return Stereo(Plunge,Bytes,Size,"PLG1",6,false);
    }
    static bool Stereo(FClip& Clip,const uint8_t* Bytes,size_t Size,const char* Magic,uint32_t Seconds,bool Loop)
    {
        Clip.Length=0;
        if(!Bytes||Size<12||Size>Rate*4*Seconds+12||std::memcmp(Bytes,Magic,4))return false;
        auto Word=[](const uint8_t* P){
            return uint32_t(P[0])|(uint32_t(P[1])<<8)|(uint32_t(P[2])<<16)|(uint32_t(P[3])<<24);
        };
        const uint32_t N=Word(Bytes+8);
        if(Word(Bytes+4)!=Rate||N<Rate||N>Rate*Seconds||Size!=12+4*N)return false;
        Clip.Data.resize(2*N+2);
        for(uint32_t J=0;J<2*N;J++)
        {
            auto A=Bytes+12+2*J;
            Clip.Data[J]=int16_t(uint16_t(A[0])|(uint16_t(A[1])<<8));
        }
        Clip.Data[2*N]=Loop?Clip.Data[0]:0;Clip.Data[2*N+1]=Loop?Clip.Data[1]:0;
        Clip.Length=N;return true;
    }
    bool Valid=false;
    bool Decode(const uint8_t* Bytes,size_t Size)
    {
        Valid=false;
        if(!Bytes||Size<12||Size>36000000||std::memcmp(Bytes,"MSF1",4))return false;
        size_t Offset=4;
        auto Word=[&](){
            const uint8_t* P=Bytes+Offset; Offset+=4;
            return uint32_t(P[0])|(uint32_t(P[1])<<8)|(uint32_t(P[2])<<16)|(uint32_t(P[3])<<24);
        };
        if(Word()!=Rate||Word()!=Count)return false;
        for(int J=0;J<Count;J++)
        {
            if(Size-Offset<8)return false;
            const uint32_t N=Word(),C=Word();
            if(C!=(J==18?2u:1u)||N<2400||N>Rate*180||Size-Offset<2*C*N)return false;
            auto& T=Takes[J];
            T.Length=N;
            T.Data.resize((N+1)*C);
            for(uint32_t I=0;I<C*N;++I,Offset+=2)
                T.Data[I]=int16_t(uint16_t(Bytes[Offset])|(uint16_t(Bytes[Offset+1])<<8));
            for(uint32_t I=0;I<C;I++)T.Data[C*N+I]=J==18?int16_t(0):T.Data[I];
        }
        Valid=Offset==Size;return Valid;
    }
};

struct FMinagiListener
{
    // Metres. UE X is along the railway. Y points at the torii, Z=0 at lake level.
    float X=0,Y=-6.48f,Z=2.85f,Yaw=90;
    float Nature=0,Music=0;
    bool Pause=false;   // Tab pauses the cue and silences every layer
    float RX=0,RY=0,RZ=0; // optional world-space right axis during aerobatics
    float Rain=0,Exposure=1,Wildlife=1,Forest=1;
};

struct FMinagiFieldDSP
{
    // A per-output cursor, shared by the live mixer and deterministic capture
    // through the same render path. Time halts on pause, never on user mute.
    struct FImmersion
    {
        float L=0,R=0,Mix=0,WetGain=0,LastL=0,LastR=0;
        double Cursor=0;
        uint32_t Event=0;
        void Process(const FMinagiFieldBank& Bank,float Age,uint32_t Strike,float Gain,bool Paused,
                     float Hz,float* Out,int Frames,float LensDepth=1.f)
        {
            const bool Wet=Age>=0;
            if(!Wet&&Mix<.00001f&&WetGain<.00001f){Mix=WetGain=0;return;}
            if(Wet&&Event!=Strike)
            {
                Event=Strike;Cursor=0;LastL=LastR=0;
            }
            const auto& Clip=Bank.Plunge;
            const float Depth=std::clamp(Age/3.85f,0.f,1.f);
            // Splash starts on first contact. Muffle the environment only
            // when the listener actually passes the waterline, not a wingtip.
            const float Cover=std::clamp((LensDepth+.035f)/.115f,0.f,1.f);
            const float Attenuation=std::clamp(LensDepth*.4f,0.f,1.f);
            const float Cut=12000.f*(1.f-Cover)+Cover*(650.f-412.f*Attenuation-120.f*Depth);
            const float Low=1.f-std::exp(-6.283185f*Cut/Hz);
            const float Ease=1.f-std::exp(-93.f/Hz);
            const float Room=Wet?(1.f-Cover*(.52f+.18f*Attenuation))*(1.f-Depth)*(1.f-Depth):0.f;
            const float Level=Wet&&!Paused?Gain*(float(Strike&255u)/255.f)*1.45f:0.f;
            const double Step=double(Bank.Rate)/Hz;
            for(int I=0;I<Frames;I++)
            {
                Mix+=Ease*(float(Wet)-Mix);
                if(Wet&&Mix>.9999f)Mix=1;
                WetGain+=Ease*(Level-WetGain);
                L+=Low*(Out[2*I]-L);R+=Low*(Out[2*I+1]-R);
                if(Wet&&!Paused)
                {
                    LastL=Cursor<Clip.Length?Clip.At(Cursor,2,0):0.f;
                    LastR=Cursor<Clip.Length?Clip.At(Cursor,2,1):0.f;
                    Cursor+=Step;
                }
                Out[2*I]+=(L*Room-Out[2*I])*Mix+LastL*WetGain;
                Out[2*I+1]+=(R*Room-Out[2*I+1])*Mix+LastR*WetGain;
            }
        }
    } Immersion;
    struct FPlace { float X,Y,Z; };
    // Shore samples match the exposed edges of Reef~TP09. Sound emitters
    // on the canopy sit in the lower and upper Spray~Sprig clusters.
    inline static constexpr FPlace Shore[]={
        {-51,2.16f,.06f},{-43,2.29f,.1f},{-35,2.29f,.06f},{-28,2.24f,.04f},
        {-21,2.34f,.09f},{-14,2.41f,.04f},{-7,2.57f,.05f},{0,2.17f,.07f},
        {6.5f,2.56f,.06f},{13,2.42f,.09f},{19.5f,2.29f,.1f},{26,2.35f,.04f},
        {33,2.4f,.06f},{41,2.05f,.08f},{49,2.07f,.06f}};
    inline static constexpr FPlace Trees[]={
        {7.3f,-4.8f,6.2f},{-12.4f,-7.4f,5.8f},{-4.7f,-11,5.7f},
        {12.8f,-9.3f,7.7f},{-11.6f,-15.4f,8.4f},{1.6f,-14.2f,8.2f},
        {-17.1f,-21.4f,10.4f},{-2,-22.6f,10.1f},{10,-19.7f,12.3f},
        {-15,-28,14},{3,-31,12.4f},{-28,-28,7},{19,-26,8.9f},
        {-31,-39,8.3f},{-9,-40,16.1f},{9.4f,-41,15.3f},{24,-39,9},
        {-43,-27,6.2f},{-8,-17,15.2f},{2,-11,4.7f}};
    static constexpr int NS=sizeof(Shore)/sizeof(FPlace), NT=sizeof(Trees)/sizeof(FPlace);
    enum { Water=1,Leaves=2,Birds=4,Cicadas=8,Score=16,Rainfall=32,Full=63 };
    struct FCamera
    {
        FMinagiListener P;
        float Ca,Sa,Inside;
    };
    struct FPath
    {
        float L,R,Alpha;
    };
    static float Unit(float X){return std::clamp(X,0.f,1.f);}
    static float Smooth(float X){X=Unit(X);return X*X*(3-2*X);}
    static float Square(float X){return X*X;}
    static FCamera Ear(FMinagiListener P)
    {
        // Feather both the threshold and open windows. Do not muffle a pass over the roof.
        const float Hut=Smooth((3.47f-std::abs(P.X))/.93f)*Smooth((1.99f-std::abs(P.Y+5.49f))/.88f)
            *Smooth((P.Z-1.34f)/.41f)*Smooth((4.81f-P.Z)/1.06f);
        const float A=P.Yaw*.01745329252f;
        return {P,std::cos(A),std::sin(A),Hut};
    }
    static FPath Ray(const FCamera& E,FPlace A,float Radius,float Gain,float Width=1.f)
    {
        const float X=A.X-E.P.X,Y=A.Y-E.P.Y,Z=A.Z-E.P.Z;
        const float D2=X*X+Y*Y+Z*Z;
        const float D=std::sqrt(D2+1.e-5f);
        const float Scale=1.f/std::sqrt(D2+Width*Width);
        const bool Acro=E.P.RX!=0||E.P.RY!=0||E.P.RZ!=0;
        const float Side=Acro?std::clamp((X*E.P.RX+Y*E.P.RY+Z*E.P.RZ)*Scale,-1.f,1.f):(Y*E.Ca-X*E.Sa)*Scale;
        const float Front=(X*E.Ca+Y*E.Sa)*Scale;
        // The partly open door admits a diffuse component facing the lake.
        const float Pan=.84f*(Side*(1-.36f*E.Inside)+.36f*E.Inside*(Acro?E.P.RY:E.Ca));
        const float Far=1.f-Smooth((D/Radius-2.85f)*.4f);
        const float Back=Unit(-Front);
        const float Volume=Gain*(1-.42f*E.Inside)*(1-.13f*Back)*Far/(1+D2/Square(Radius));
        // One pole coefficient at 48 kHz. Soften distant, rear and sheltered sources.
        const float Coef=std::clamp((.79f-.17f*Back)/(1+.041f*D)*(1-.67f*E.Inside),.044f,.84f);
        return {Volume*std::sqrt(1-Pan),Volume*std::sqrt(1+Pan),Coef};
    }
    struct FStream
    {
        double Phase=0;
        float Rate=1,Left=0,Right=0,Alpha=.67f,Low=0;
        int Clip=0;
        void Set(int K,float Speed,float Fraction,const FMinagiFieldBank& Bank)
        {
            Clip=K;Rate=Speed;Phase=Bank.Takes[K].Length*double(Fraction);
        }
        void Render(const FMinagiFieldBank& Bank,FPath Aim,float Cv,float Speed,float* Out,int Frames,bool Repeat)
        {
            const auto& Wave=Bank.Takes[Clip];
            const double Inc=Cv*Rate;
            Aim.Alpha=1.f-std::pow(1.f-Aim.Alpha,2.f*Cv);
            if(Aim.L+Aim.R+Left+Right<.000003f)
            {
                Low=0;Left=Right=0;Alpha=Aim.Alpha;
                Phase+=Inc*Frames;
                if(Repeat&&Phase>=Wave.Length)Phase=std::fmod(Phase,Wave.Length);
                return;
            }
            for(int J=0;J<Frames;J++)
            {
                if(Phase>=Wave.Length)
                {
                    if(!Repeat)break;
                    Phase-=Wave.Length;
                }
                Left+=(Aim.L-Left)*Speed;Right+=(Aim.R-Right)*Speed;
                Alpha+=(Aim.Alpha-Alpha)*Speed;
                Low+=Alpha*(Wave.At(Phase)-Low);
                Out[J*2]+=Low*Left;
                Out[J*2+1]+=Low*Right;
                Phase+=Inc;
            }
        }
    };
    struct FVisitor
    {
        FStream Voice;
        FPlace Site{};
        double Wait=0;
        int Previous=-1,Perch=-1;
        bool Singing=false;
    };
    std::array<FStream,NS> Breaks;
    std::array<FStream,NT> Crowns;
    std::array<FStream,NT> Twigs;
    FStream NearWater,WideWater;
    FVisitor Song,Reply,Insect;
    uint32_t RandomState=0x6d79616du;
    float NatureNow=0,MusicNow=0;
    double Cue=-2.35;
    double RainClock=0;
    float Shower=0,OpenAir=1,LowL=0,LowR=0;
    int Starts=0,BirdCalls=0,CicadaCalls=0;
    bool Warm=false,WasMusic=false;
    float Rnd()
    {
        RandomState=1664525u*RandomState+1013904223u;
        return float(RandomState>>8)*(1.f/16777216.f);
    }
    void Wake(const FMinagiFieldBank& Bank)
    {
        for(int I=0;I<NS;I++)
            Breaks[I].Set(I%4==0?3:(I%3),.955f+.083f*Rnd(),Rnd(),Bank);
        for(int I=0;I<NT;I++)
        {
            Crowns[I].Set(4+(I&1),.912f+.15f*Rnd(),Rnd(),Bank);
            Twigs[I].Set(16+(I&1),.782f+.23f*Rnd(),Rnd(),Bank);
        }
        NearWater.Set(2,.84f,.218f,Bank);WideWater.Set(0,.68f,.67f,Bank);
        Song.Wait=4.08;Reply.Wait=1.15;Insect.Wait=1.95;Warm=true;
    }


    void Visit(FVisitor& V,int Kind,const FMinagiFieldBank& Bank,const FCamera& E,
               float Cv,float Smoothing,float Seconds,float* Bus,int Frames,int Mask)
    {
        const bool IsCicada=Kind==2;
        if(!V.Singing)
        {
            V.Wait-=Seconds;
            if(V.Wait>0)return;
            // Pick a nearby, real tree *once* at onset. No repositioning mid-phrase.
            float Best=0;
            int Where=-1,First=IsCicada?1:0;
            for(int I=First;I<NT;I++)
            {
                if(IsCicada&&I==19)continue;
                const FPlace A=Trees[I];
                const float D2=Square(E.P.X-A.X)+Square(E.P.Y-A.Y)+Square(E.P.Z-A.Z);
                if(D2>(IsCicada?430.f:790.f))continue;
                const float Chance=(.16f+.84f*Rnd())*(I==V.Perch?.22f:1.f)/(1+D2*.016f);
                if(Chance>Best){Where=I;Best=Chance;}
            }
            if(Where<0){V.Wait=1.65+2*Rnd();return;}
            V.Perch=Where;V.Site=Trees[Where];
            V.Site.Z+=1.14f*Rnd()-.53f;
            const int Base=IsCicada?13:(Kind==0?6:10),N=Kind==0?4:3;
            int K=Base+int(Rnd()*N);
            if(K==V.Previous)K=Base+(K-Base+1)%N;
            V.Previous=K;
            V.Voice=FStream{};
            V.Voice.Set(K,.975f+.044f*Rnd(),0,Bank);
            V.Singing=true;
            if(IsCicada)++CicadaCalls;else ++BirdCalls;
        }
        const float Strength=IsCicada?.149f:Kind==0?.232f:.097f;
        const auto P=Ray(E,V.Site,IsCicada?10.9f:Kind==0?13.6f:9.1f,
                         (Mask&(IsCicada?Cicadas:Birds))?Strength*E.P.Wildlife:0.f,1.35f);
        V.Voice.Render(Bank,P,Cv,Smoothing,Bus,Frames,false);
        if(V.Voice.Phase>=Bank.Takes[V.Voice.Clip].Length)
        {
            V.Singing=false;
            V.Wait=IsCicada?13+23*Rnd():Kind==0?10+17*Rnd():7+13*Rnd();
        }
    }

    void Render(const FMinagiFieldBank& Bank,const FMinagiListener& S,float Hz,float* Out,int Frames,int Mask=Full)
    {
        if(!Bank.Valid||Frames<=0||Hz<8000)return;
        if(!Warm)Wake(Bank);
        const float Cv=Bank.Rate/Hz;
        const float Ease=1.f-std::exp(-20.f/Hz);
        const FCamera E=Ear(S);
        const bool MusicOn=S.Music>.00001f;
        // Resume a muted piece close to where it faded. If unmuted during the
        // long rest, offer the next play without waiting the entire rest.
        if(MusicOn&&!WasMusic&&Cue<-.05&&Starts>0)Cue=-.20;
        WasMusic=MusicOn;
        const float NatureTarget=S.Pause?0.f:Unit(S.Nature);
        const float MusicTarget=S.Pause?0.f:Unit(S.Music);
        constexpr int Block=1024;
        float Bus[Block*2];
        for(int F=0;F<Frames;F+=Block)
        {
            if(S.Pause&&NatureNow+MusicNow<.000001f)break;
            const int N=std::min(Block,Frames-F);
            std::fill(Bus,Bus+2*N,0.f);
            const float Seconds=N/Hz;
            if(Mask&Water)
            {
                for(int I=0;I<NS;I++)
                {
                    constexpr float Gains[]={.434f,.298f,.323f,.202f};
                    const auto Aim=Ray(E,Shore[I],4.32f,Gains[Breaks[I].Clip],2.45f);
                    Breaks[I].Render(Bank,Aim,Cv,Ease,Bus,N,true);
                }
                // Low-level surface detail offshore. The close slap is heard
                // only at the waterline. Above the water both decay with height.
                const float Surface=Smooth((S.Y-1.7f)/3.f)/(1+Square(S.Z/2.8f));
                const float Windward=Surface*(.082f+.022f*E.Ca);
                const float Leeward=Surface*(.078f-.021f*E.Ca);
                NearWater.Render(Bank,{Windward,Leeward,.52f},Cv,Ease,Bus,N,true);
                WideWater.Render(Bank,{Leeward,Windward,.40f},Cv,Ease,Bus,N,true);
            }
            if(Mask&Leaves)
            {
                for(int I=0;I<NT;I++)
                {
                    const auto Air=Ray(E,Trees[I],6.6f,.126f*S.Forest,3.23f);
                    Crowns[I].Render(Bank,Air,Cv,Ease,Bus,N,true);
                    const auto Close=Ray(E,Trees[I],4.7f,.22f*S.Forest,1.65f);
                    Twigs[I].Render(Bank,Close,Cv,Ease,Bus,N,true);
                }
            }
            Visit(Song,0,Bank,E,Cv,Ease,Seconds,Bus,N,Mask);
            Visit(Reply,1,Bank,E,Cv,Ease,Seconds,Bus,N,Mask);
            Visit(Insect,2,Bank,E,Cv,Ease,Seconds,Bus,N,Mask);
            // One immutable stereo take. Move the low-pass and direct level smoothly
            // as the camera passes under the roof. Muting nature also mutes rainfall.
            const float Goal=(Mask&Rainfall)?Unit(S.Rain):0;
            if(Bank.Rain.Length&&(Goal>.00001f||Shower>.00001f))
            {
                const float Mix=1.f-std::exp(-6.1f/Hz);
                const float Room=.32f+.68f*Unit(S.Exposure);
                const float Tone=1.f-std::exp(-(3450.f+46000.f*Unit(S.Exposure))/Hz);
                for(int J=0;J<N;J++)
                {
                    Shower+=(Goal-Shower)*Mix;
                    OpenAir+=(Room-OpenAir)*Ease;
                    LowL+=Tone*(Bank.Rain.At(RainClock,2)-LowL);
                    LowR+=Tone*(Bank.Rain.At(RainClock,2,1)-LowR);
                    const float Gain=Shower*OpenAir;
                    Bus[J*2]+=Gain*LowL;Bus[J*2+1]+=Gain*LowR;
                    RainClock+=Cv;
                    if(RainClock>=Bank.Rain.Length)RainClock-=Bank.Rain.Length;
                }
            }
            const auto& Piano=Bank.Takes[18];
            const float MusicEase=1.f-std::exp(-(S.Pause?18.f:7.f)/Hz);
            for(int I=0;I<N;I++)
            {
                NatureNow+=(NatureTarget-NatureNow)*Ease;
                MusicNow+=(MusicTarget-MusicNow)*MusicEase;
                float L=Bus[I*2]*NatureNow,R=Bus[I*2+1]*NatureNow;
                if(MusicTarget>.00001f||MusicNow>.000001f)
                {
                    if(Cue>=0)
                    {
                        if(Mask&Score)
                        {
                            const float A=Piano.At(Cue,2),B=Piano.At(Cue,2,1);
                            // The stereo peaks have already been shaped together offline.
                            L+=A*MusicNow;R+=B*MusicNow;
                        }
                        Cue+=Cv;
                        if(Cue>=Piano.Length)Cue=-double(62.f+53.f*Rnd());
                    }
                    else
                    {
                        Cue+=1./Hz;
                        if(Cue>=0){Cue=0;++Starts;}
                    }
                }
                const int J=(F+I)*2;
                Out[J]+=L;
                Out[J+1]+=R;
            }
        }
    }
};

