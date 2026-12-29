#include "MinagiRadio.h"
#include "MinagiPilot.h"
#include "MinagiHull.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

namespace MinagiRadioIO
{
using namespace MinagiRX;
FString Name(const FPacket& P)
{
    if(P.EdgeTX&&FString(UTF8_TO_TCHAR(P.Name)).Contains(TEXT("Zorro")))return TEXT("RadioMaster Zorro");
    if(P.Id==FMinagiRadio::Trainer)return TEXT("键盘试杆");
    if(P.Id==FMinagiRadio::Pad)return TEXT("UE 手柄");
    return P.Id?FString(UTF8_TO_TCHAR(P.Name)).Left(37):TEXT("未连接");
}

FPacket Gamepad(APlayerController* PC)
{
    FPacket R;
    R.Id=R.Session=FMinagiRadio::Pad;R.Count=6;R.Good=63;R.Gamepad=true;
    const FKey Axis[]={EKeys::Gamepad_LeftX,EKeys::Gamepad_LeftY,EKeys::Gamepad_RightX,EKeys::Gamepad_RightY,
        EKeys::Gamepad_LeftTriggerAxis,EKeys::Gamepad_RightTriggerAxis};
    const FKey Keys[]={EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Right,
        EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Top,EKeys::Gamepad_LeftShoulder,
        EKeys::Gamepad_RightShoulder,EKeys::Gamepad_LeftThumbstick,EKeys::Gamepad_RightThumbstick};
    R.ButtonCount=8;
    for(int J=0;J<6;J++)
    {
        const float Sample=PC->PlayerInput?PC->PlayerInput->GetRawKeyValue(Axis[J]):PC->GetInputAnalogKeyState(Axis[J]);
        R.Raw[J]=Limit(J<4?Sample:Sample*2.f-1.f,-1,1);
    }
    for(int J=0;J<8;J++)if(PC->IsInputKeyDown(Keys[J]))R.Buttons|=1u<<J;
    return R;
}
FString Slot(bool Test,uint64 Id)
{
    const FString Dir=Test?TEXT("RadioCheck25"):TEXT("MinagiRadio");
    return FPaths::ProjectSavedDir()/Dir/(Id?FString::Printf(TEXT("Device-%016llx.ini"),(unsigned long long)Id):FString(TEXT("Airframe.ini")));
}
bool Save(const FString& Dest,const FString& Data)
{
    auto& Files=IFileManager::Get();
    if(!Files.MakeDirectory(*FPaths::GetPath(Dest),true))return false;
    return FFileHelper::SaveStringToFile(Data,*(Dest+TEXT(".tmp")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
        &&Files.Move(*Dest,*(Dest+TEXT(".tmp")),true);
}
struct FRecord
{
    FString Data=TEXT("[Minagi25]\n");
    bool Loading=false,OK=true;
    bool Load(const FString& File)
    {
        Loading=true;
        return FFileHelper::LoadFileToString(Data,*File)&&Data.StartsWith(TEXT("[Minagi25]"));
    }
    void Number(const FString& K,float& Value)
    {
        if(Loading)
        {
            float V=0;
            if(!FParse::Value(*Data,*(K+TEXT("=")),V)||!FMath::IsFinite(V)||FMath::Abs(V)>10000){OK=false;return;}
            Value=V;
        }
        else Data+=FString::Printf(TEXT("%s=%.6f\n"),*K,Value);
    }
    void Number(const FString& K,int& V)
    {
        float X=float(V);Number(K,X);
        if(X!=FMath::RoundToFloat(X))OK=false;
        V=FMath::RoundToInt(X);
    }
    void Number(const FString& K,bool& V)
    {
        int X=int(V);Number(K,X);if(X<0||X>1)OK=false;
        V=X==1;
    }
    void Profile(FProfile& M,int& Count)
    {
        Number(TEXT("Axes"),Count);
        Number(TEXT("Pad"),M.Spring);Number(TEXT("Calibrated"),M.Learned);
        Number(TEXT("Rearm"),M.Reset);Number(TEXT("Toggle"),M.Mode);
        Number(TEXT("SpeedSwitch"),M.Boost);Number(TEXT("TwoWay"),M.ModeLatch);
        Number(TEXT("HeightHold"),M.HoldHeight);
        // Older pilots with height hold keep the paired self-level mode.
        if(!Loading||Data.Contains(TEXT("SelfLevel=")))Number(TEXT("SelfLevel"),M.SelfLevel);
        else M.SelfLevel=M.HoldHeight;
        if(!Loading||Data.Contains(TEXT("StickEnd=")))Number(TEXT("StickEnd"),M.EdgeGuard);
        Number(TEXT("Deadband"),M.Dead);Number(TEXT("FilterMs"),M.FilterMs);Number(TEXT("PowerExpo"),M.PowerExpo);
        for(int I=0;I<4;I++)
        {
            FLink& A=M.Axes[I];
            const auto P=FString::Printf(TEXT("Stick%d."),I);
            Number(P+TEXT("Channel"),A.Channel);Number(P+TEXT("Invert"),A.Reverse);
            Number(P+TEXT("Low"),A.Low);Number(P+TEXT("Trim"),A.Middle);Number(P+TEXT("High"),A.High);
            if(I>0)
            {
                auto& Rate=M.Rates[I-1];
                Number(P+TEXT("Center"),Rate.Center);Number(P+TEXT("End"),Rate.MaxRate);Number(P+TEXT("Expo"),Rate.Expo);
            }
        }
    }
    void Airframe(FSetup& S,int& Model,int& Sky)
    {
        Number(TEXT("Model"),Model);Number(TEXT("Weather"),Sky);
        Number(TEXT("Mass"),S.Mass);Number(TEXT("Thrust"),S.Thrust);Number(TEXT("Gravity"),S.Gravity);
        Number(TEXT("Drag"),S.Drag);Number(TEXT("MotorMs"),S.RotorMs);
        Number(TEXT("Camera"),S.Camera);Number(TEXT("Angle"),S.Angle);
        Number(TEXT("Wind"),S.Wind);Number(TEXT("WindFrom"),S.From);Number(TEXT("Gust"),S.Gust);
        Number(TEXT("Sag"),S.Sag);Number(TEXT("Ground"),S.Ground);
        Number(TEXT("Display"),S.Overlay);Number(TEXT("KeyForce"),S.KeysWind);
    }
};
}

bool AMinagiPilot::StoreSetup()const
{
    using namespace MinagiRadioIO;
    if(bSportTest)return true;
    const bool Test=bRadioCheck;
    if(Rx.Wizard()||Rx.LearnSwitch>=0||!Rx.Setup.Valid())return false;
    if(Rx.Connected())
    {
        auto Profile=Rx.Map;
        int Count=Rx.Packet.Count;
        if(!Profile.Valid(Count))return false;
        FRecord Device;
        Device.Profile(Profile,Count);
        if(!Save(Slot(Test,Rx.Packet.Id),Device.Data))return false;
    }
    FRecord A;
    auto Setup=Rx.Setup;
    int Model=Rx.Airframe,Sky=Rx.Climate;
    A.Airframe(Setup,Model,Sky);
    return Save(Slot(Test,0),A.Data);
}
void AMinagiPilot::LoadSetup()
{
    using namespace MinagiRadioIO;
    FRecord Row;
    if(!Row.Load(Slot(bRadioCheck,0)))return;
    MinagiRX::FSetup Values;
    int Model=0,Sky=0;
    Row.Airframe(Values,Model,Sky);
    if(Row.OK&&Values.Valid()&&Model>=0&&Model<4&&Sky>=0&&Sky<5)
    {
        Rx.Setup=Values;Rx.Airframe=Model;Rx.Climate=Sky;
    }
}
void AMinagiPilot::EndPlay(const EEndPlayReason::Type Reason)
{
    RadioReader.Reset();
    Super::EndPlay(Reason);
}
void AMinagiPilot::RadioDevice(const MinagiRX::FPacket& Device)
{
    using namespace MinagiRadioIO;
    if(Rx.Active())RadioEnable(false);
    if(Rx.Packet.Id&&Rx.Map.Valid(Rx.Packet.Count))Rx.Memory.Add(Rx.Packet.Id,Rx.Map);
    Rx.Teach={};Rx.DragStick=-1;Rx.Miss=0;
    Rx.Packet=Device;Rx.Live={};Rx.Last={};Rx.LearnSwitch=-1;Rx.LastSwitch=0;Rx.Watch=Device;
    Rx.Map=Device.EdgeTX?MinagiRX::FProfile::RadioMaster():MinagiRX::FProfile::Standard(Device.Gamepad);
    if(Device.Id==FMinagiRadio::Pad)
    {
        Rx.Map.Axes[0].Reverse=Rx.Map.Axes[2].Reverse=false;
        Rx.Map.Reset=17;Rx.Map.Mode=20;
    }
    if(Device.Id)
    {
        if(const auto* Cached=Rx.Memory.Find(Device.Id); Cached&&Cached->Valid(Device.Count))Rx.Map=*Cached;
        else if(!bRadioFilm&&!bRadioTiming)
        {
            FRecord Row;
            if(Row.Load(Slot(bRadioCheck,Device.Id)))
            {
                auto M=Rx.Map;int Count=0;
                Row.Profile(M,Count);
                if(Row.OK&&Count==Device.Count&&M.Valid(Count))Rx.Map=M;
                else Rx.Notify(TEXT("配置与通道不符，请重新校准"));
            }
        }
    }
    Rx.Good=Device.Id&&Rx.Map.Read(Device,Rx.Live);
    Rx.ResetEdge={};Rx.ModeEdge={};Rx.BoostEdge={};Rx.BoostEdge.Step(Rx.Packet,Rx.Map.Boost);
    Rx.ResetEdge.Step(Device,Rx.Map.Reset);Rx.ModeEdge.Step(Device,Rx.Map.Mode);
    UE_LOG(LogTemp,Display,TEXT("MINAGI RC source %s, axes %d, calibrated %d"),*Name(Device),Device.Count,int(Rx.Map.Learned));
}
void AMinagiPilot::RadioSelectPage(int Page)
{
    Desk.Page=Page;Desk.Hover=Desk.Hold=-1;Desk.Row=Page==6?Atmos.Weather:0;Desk.Confirm=0;Desk.PrevDirection=0;
    Rx.DragStick=-1;
    Rx.LearnSwitch=-1;
    if(Rx.Wizard())Rx.Teach={};
}
void AMinagiPilot::RadioBegin(APlayerController* PC)
{
    if(bCheck||bFilm||bProfile||bTour||bPlates||bAirRun||bSportTest)return;
    if(!bClimateTest&&(!bRadioCheck||bRadioLive))
    {
        if(!bRadioCheck)LoadSetup();
        Rx.NoRemote=FParse::Param(FCommandLine::Get(),TEXT("NoRemote"));
        if(!Rx.NoRemote)RadioReader=MakeShared<MinagiRX::FMacHID>();
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("RadioDesk")))
    {
        ResetFlight(14);ShowMenu(PC,true);RadioSelectPage(4);
    }
}
void AMinagiPilot::VirtualSticks(APlayerController* PC,float Dt)
{
    if(bGuide||!Rx.Active()||bRadioCheck)return;
    auto Axis=[PC](FKey A,FKey B){return float(PC->IsInputKeyDown(A))-float(PC->IsInputKeyDown(B));};
    auto& V=Rx.Virtual;
    const float Speed=PC->IsInputKeyDown(EKeys::LeftShift)?.87f:.43f;
    if(Rx.Map.Spring)
    {
        V[0]=FMath::FInterpConstantTo(V[0],.5f+.5f*Axis(EKeys::W,EKeys::S),Dt,1.55f);
    }
    else V[0]=MinagiRX::Unit(V[0]+Axis(EKeys::W,EKeys::S)*Speed*Dt);
    if(PC->IsInputKeyDown(EKeys::SpaceBar))V[0]=.5f+.5f*Rx.Map.Source(0,bWing?.60f:Rx.Hover(Volts(),bSports));
    if(PC->IsInputKeyDown(EKeys::LeftControl))V[0]=0;
    const float Gain=PC->IsInputKeyDown(EKeys::LeftShift)?1.f:bSports?.58f:.62f;
    auto Ease=[Dt,Gain](float& S,float A){S=FMath::FInterpConstantTo(S,A*Gain,Dt,A?3.1f:6.f);};
    Ease(V[1],Axis(EKeys::D,EKeys::A));Ease(V[2],Axis(EKeys::Up,EKeys::Down));Ease(V[3],Axis(EKeys::Right,EKeys::Left));
}
void AMinagiPilot::RadioPoll(APlayerController* PC,float Dt)
{
    using namespace MinagiRX;
    Rx.Notice=FMath::Max(0.f,Rx.Notice-Dt);
    Rx.Loss=FMath::Max(0.f,Rx.Loss-Dt);
    if(!bClimateTest&&(!bRadioCheck||bRadioLive))
    {
        Rx.List=RadioReader?RadioReader->Read():FReceiverList{};
        bool SeenPad=false;
        for(int I=0;I<Rx.List.Count;I++)SeenPad|=Rx.List.Device[I].Gamepad||Rx.List.Device[I].EdgeTX;
        if(!Rx.NoRemote&&!SeenPad&&FSlateApplication::IsInitialized()&&FSlateApplication::Get().IsGamepadAttached()&&Rx.List.Count<8)
            Rx.List.Device[Rx.List.Count++]=MinagiRadioIO::Gamepad(PC);
        const bool Focus=FSlateApplication::IsInitialized()&&FSlateApplication::Get().IsActive();
        if(!bGuide&&Rx.Active()&&Rx.WasFocused&&!Focus)
        {
            ShowMenu(PC,true);RadioSelectPage(4);Rx.Notify(TEXT("窗口失焦，飞行已暂停"),6);
        }
        Rx.WasFocused=Focus;
    }
    if(Rx.VirtualInput()&&!bGuide&&!Rx.Active()&&Rx.List.Count>0)
        RadioDevice(Rx.List.Device[0]);
    if(Rx.VirtualInput())
    {
        VirtualSticks(PC,Dt);
        Rx.Packet=FMinagiRadio::TrainerPacket(Rx.Virtual);
    }
    else
    {
        const int Index=Rx.Selected();
        if(Index>=0)Rx.Packet=Rx.List.Device[Index];
        else
        {
            if(Rx.Connected())
            {
                const bool Engaged=Rx.Active()||Rx.Wizard();
                RadioDevice({});
                if(Engaged)
                {
                    if(!bGuide)ShowMenu(PC,true);
                    Rx.RadioPage=0;RadioSelectPage(4);
                    Rx.Loss=9;Rx.Notify(TEXT("信号中断，已暂停并交还键鼠"),9);
                }
            }
            if(Rx.List.Count>0)RadioDevice(Rx.List.Device[0]);
        }
    }
    if(!Rx.Connected())return;
    Rx.Good=Rx.Map.Read(Rx.Packet,Rx.Live);
    if(!Rx.Good&&!Rx.Wizard())
    {
        Rx.Miss+=Dt;
        if(Rx.Active()&&Rx.Miss>.18f)
        {
            RadioEnable(false);Rx.Teach={};
            if(!bGuide)ShowMenu(PC,true);
            Rx.RadioPage=0;RadioSelectPage(4);
            Rx.Loss=7;Rx.Notify(TEXT("通道数据无效，已暂停"),7);
        }
        return;
    }
    Rx.Miss=0;
    const bool OnSwitches=bGuide&&Desk.Page==4&&Rx.RadioPage==3;
    Rx.Blink=FMath::Max(0.f,Rx.Blink-Dt);
    if(OnSwitches)
    {
        int Moved=0;
        for(int J=0;J<Rx.Packet.Count;J++)
        {
            if(Rx.Map.Assigned(J)||!Rx.Packet.Valid(J)||!Rx.Watch.Valid(J))continue;
            if(std::abs(Rx.Packet.Raw[J]-Rx.Watch.Raw[J])>.47f)
            {
                Moved=J+1;Rx.Watch.Raw[J]=Rx.Packet.Raw[J];break;
            }
        }
        if(const uint32 Change=Rx.Watch.Buttons^Rx.Packet.Buttons)
        {
            Moved=Capacity+1+int(FMath::CountTrailingZeros(Change));
            Rx.Watch.Buttons=Rx.Packet.Buttons;
        }
        if(Moved)
        {
            Rx.LastSwitch=Moved;Rx.Blink=2.6f;
            if(Rx.LearnSwitch>=0)
            {
                if(Rx.Map.BindAux(Rx.LearnSwitch,Moved))
                    Rx.Notify(TEXT("已识别拨杆，拨回后按 K 保存"),4);
                Rx.LearnSwitch=-1;
            }
        }
        if(Rx.LearnSwitch>=0&&(Rx.LearnTime-=Dt)<=0)
        {Rx.LearnSwitch=-1;Rx.Notify(TEXT("未收到拨杆动作，原绑定已保留"));}
    }
    else {Rx.Watch=Rx.Packet;Rx.LearnSwitch=-1;}
    if(Rx.Wizard())
    {
        int ValidAxes=0;
        for(int J=0;J<Rx.Packet.Count;J++)ValidAxes+=int(Rx.Packet.Valid(J));
        if(ValidAxes<4){Rx.Teach={};Rx.Notify(TEXT("有效数据已中断，保留之前的校准"));return;}
        Rx.Teach.Step(Rx.Packet,Dt);
        const auto& Guide=Rx.Teach;
        if(Guide.Stage==EStage::Review)Guide.Candidate.Read(Rx.Packet,Rx.Live);
        else
        {
            // Show the axis currently being learned rather than a possibly
            // unrelated channel from a factory mapping.
            Rx.Live={};if(Rx.Map.Spring)Rx.Live[0]=.5f;
            for(int J=0;J<Guide.Axis;J++)
            {
                const auto& A=Guide.Candidate.Axes[J];
                Rx.Live[J]=A.Eval(Rx.Packet.Raw[A.Channel],J==0,Rx.Map.Dead,Rx.Map.Spring);
            }
            const int IndexNow=Guide.Found>=0?Guide.Found:Guide.Probe;
            if(Rx.Packet.Valid(IndexNow)&&Guide.Stage!=EStage::Neutral)
            {
                const float Delta=Rx.Packet.Raw[IndexNow]-Guide.Base[IndexNow];
                const float U=Guide.Found>=0?Delta*(Guide.Positive>=Guide.Base[IndexNow]?1.f:-1.f):FMath::Abs(Delta);
                Rx.Live[Guide.Axis]=Guide.Axis==0?Unit((U+float(Rx.Map.Spring))*.5f):Limit(U,-1.f,1.f);
            }
        }
    }
    const bool ResetNow=Rx.ResetEdge.Step(Rx.Packet,Rx.Map.Reset);
    const bool OldMode=Rx.ModeEdge.High;
    const bool ModeNow=Rx.ModeEdge.Step(Rx.Packet,Rx.Map.Mode);
    Rx.BoostEdge.Step(Rx.Packet,Rx.Map.Boost);
    if(bGuide||!Rx.Active())return;
    if(ResetNow){ResetFlight(Spot);return;}
    if(!Fall.Active()&&Rx.Map.Mode)
    {
        if(Rx.Map.ModeLatch&&OldMode!=Rx.ModeEdge.High)SetSport(Rx.ModeEdge.High);
        else if(!Rx.Map.ModeLatch&&ModeNow)SetSport(!bSports);
    }
    bBoost=!Fall.Active()&&(Rx.BoostEdge.High||(!bRadioCheck&&(PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift))));
    if(Fall.Active()||Rx.Flying())return;
    const bool Center=std::abs(Rx.Live[1])<.10f&&std::abs(Rx.Live[2])<.10f&&std::abs(Rx.Live[3])<.10f;
    if(Rx.Phase==ERadioPhase::Neutral)
    {
        const bool Bottom=bWing?!Rx.Map.Spring:Rx.Map.BottomThrottle(bSports);
        Rx.Gate.Pass(Bottom&&Rx.Live[0]<=.026f?0.f:Rx.Live[0],Bottom);
        const bool Safe=Rx.Gate.Open&&(Bottom?Rx.Live[0]<.045f:std::abs(Rx.Live[0]-.5f)<.041f);
        Rx.Stable=Center&&Safe?Rx.Stable+Dt:0;
        if(Rx.Stable>=.24f)
        {
            // Air means input is live. Only mid-air starts need a second
            // pickup near hover. On the ground the motors start from rest.
            Rx.Phase=Bottom&&!bOnRoad?ERadioPhase::Advance:ERadioPhase::Air;
            if(Bottom&&bOnRoad&&!bWing)Rx.Plant.Start(Rx.Plant.Q,0.f,Volts(),Rx.Setup);
            else Rx.Plant.Input=Rx.Live;
            Rx.Stable=0;
        }
    }
    else if(Rx.Phase==ERadioPhase::Advance)
    {
        if(Center&&Rx.Live[0]>=Rx.Hover(Volts(),bSports)*.92f)Rx.Phase=ERadioPhase::Air;
    }
    else if(Rx.Phase==ERadioPhase::Resume)
    {
        Rx.Stable=std::abs(Rx.Live[0]-Rx.Takeover)<.065f&&Center?Rx.Stable+Dt:0;
        if(Rx.Stable>.10f)Rx.Phase=ERadioPhase::Air;
    }
    if(Rx.Flying())Rx.Last=Rx.Live;
}


void AMinagiPilot::RadioReset()
{
    if(!Rx.Active())return;
    Rx.Rearm();
    Rx.Virtual={};Rx.Last={};
    if(Rx.Map.Spring)Rx.Virtual[0]=.5f;
    if(Rx.VirtualInput())
    {
        Rx.Packet=FMinagiRadio::TrainerPacket(Rx.Virtual);
        Rx.Map.Read(Rx.Packet,Rx.Live);
    }
    Velocity=FVector::ZeroVector;
    Bank=Nose=Tip=Pitch=Turn=Current=Load=0;
    Acro=FMinagiAcro{};
    bBoost=false;HintTime=0;ModeNotice=0;
    PitchAim=0;YawAim=Heading;
    if(bWing){WingStart();Nose=PitchAim=Pitch;SetActorLocationAndRotation(Home,FRotator(Pitch,Heading,0));}
    const FQuat Body=FRotator(bWing?Pitch:0,Heading,0).Quaternion();
    SetActorRotation(Body);
    if(bWing)WingCamera(0,true);
    else Cam->SetRelativeRotation(FRotator(Rx.Setup.Camera,0,0));
    Rx.Plant.Start({Body.X,Body.Y,Body.Z,Body.W},Rx.Hover(Volts(),bSports),Volts(),Rx.Setup);
    Rx.ResetEdge={};Rx.ModeEdge={};Rx.BoostEdge={};Rx.BoostEdge.Step(Rx.Packet,Rx.Map.Boost);
    Rx.ResetEdge.Step(Rx.Packet,Rx.Map.Reset);
    Rx.ModeEdge.Step(Rx.Packet,Rx.Map.Mode);
    UpdateMirror(0,true);
}
void AMinagiPilot::RadioEnable(bool Enable)
{
    if(Enable==Rx.Active())return;
    if(Enable)
    {
        if(!Rx.Connected()||!Rx.Good){Rx.Notify(TEXT("请先连接并检查四个通道"));return;}
        Rx.Phase=ERadioPhase::Neutral;
        if(Fall.Active()||bWing)ResetFlight(Spot);else RadioReset();
        Rx.Loss=0;
        Rx.Notify(TEXT("已接管   ·   按 Tab 继续后检查油门"));
        return;
    }
    Rx.Phase=ERadioPhase::Keyboard;
    bBoost=false;Rx.Gate.Close();
    Rx.Stable=0;Rx.DragStick=-1;Rx.Last={};
    if(!bWing)Cam->SetRelativeRotation(FRotator::ZeroRotator);
    bSkipMouse=true;HintTime=0;ModeNotice=1.45f;
    if(Fall.Active()||bWing)return;
    const FQuat Attitude=GetActorQuat();
    ReadAttitude(Attitude);
    Acro=FMinagiAcro{};Acro.Aim=Attitude;
    if(!bSports){Acro.TransitionFrom=Attitude;Acro.Release=.46f;Bank=0;}
    YawAim=Heading;PitchAim=Nose=FMath::Clamp(Pitch,-83.f,75.f);
    Tip=Turn=0;
    Velocity=FVector::ZeroVector;
    Current=bOnRoad?0.f:6.6f;
    Rx.Notify(TEXT("已交还键鼠"));
}
void AMinagiPilot::RadioGuard()
{
    if(!Rx.Active()||Fall.Active())return;
    if(Rx.Flying()&&std::abs(Rx.Live[0]-Rx.Last[0])>.065f)
    {
        Rx.Takeover=Rx.Last[0];Rx.Stable=0;Rx.Phase=ERadioPhase::Resume;
    }
    if(bWing)WingCamera(0,true);
    else Cam->SetRelativeRotation(FRotator(Rx.Setup.Camera,0,0));
}

float AMinagiPilot::RotorSpeed(int Index)const
{
    if((bOnRoad&&!PadPowered())||Fall.Active())return 0;
    if(bWing)return Index==0?float(Wing.RPM()):0.f;
    if(Rx.Active())return Rx.Flying()?float(26250.*Rx.Plant.Motor[Index]):0.f;
    return 7100.f*FMath::Sqrt(MotorAmps(Index));
}

void AMinagiPilot::FlyRadio(float Dt)
{
    using namespace MinagiRX;
    Rx.Last=Rx.Live;
    const int Steps=FMath::Clamp(FMath::CeilToInt(Dt*240.f-.0001f),1,20);
    const double H=double(Dt)/Steps;
    FVector Pos=GetActorLocation();
    FQuat Attitude=GetActorQuat();
    auto& Craft=Rx.Plant;
    const FSticks RunUp{Rx.Last[Throttle],0,0,0};
    double Clearance=Pos.Z*.01;
    if(Rx.Setup.Ground&&Pos.Y<870&&Pos.Z<3100)
        Clearance=FMath::Min(Clearance,double(Hull->DistanceDown(FVector3f(Pos),94))*.01);
    for(int K=0;K<Steps;K++)
    {
        Vec V{Velocity.X*.01,Velocity.Y*.01,Velocity.Z*.01};
        // The pad supports the frame, not the rotors. Use the flight mixer
        // and voltage sag below liftoff, without integrating drift or attitude.
        Craft.Step(Rx.Setup,Rx.Map,bOnRoad?RunUp:Rx.Last,bSports,
            {Pos.X*.01,Pos.Y*.01,Pos.Z*.01},V,H,Clearance,Used,bBoost,bOnRoad);
        Current=float(Craft.Current);
        Used+=float(Current*H/3.6);
        if(bOnRoad)
        {
            if(Craft.Support<=1.||V.Z<=0.)continue;
            bOnRoad=false;
            TimeAir+=float((Steps-K)*H);
        }
        Velocity=FVector(V.X,V.Y,V.Z)*100.;
        Attitude=FQuat(Craft.Q.X,Craft.Q.Y,Craft.Q.Z,Craft.Q.W);
        ReadAttitude(Attitude);
        Acro.RollRate=float(-Craft.Omega.X*Degrees);
        Acro.PitchRate=float(-Craft.Omega.Y*Degrees);
        Acro.YawRate=float(Craft.Omega.Z*Degrees);
        Acro.Aim=Attitude;
        Load=float(Bound(Craft.Acceleration.Length()/43.,0.,1.));
        Turn=float(Bound(Craft.Omega.Z/4.,-1.,1.));
        if(Travel(Pos,float(H),Attitude))break;
    }
    if(bOnRoad)DriveRotors();else SyncBody(Pos,Attitude,Dt);
}

