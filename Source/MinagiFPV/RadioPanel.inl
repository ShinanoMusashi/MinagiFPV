// Shared menu geometry for receiver setup, mapping, rates and flight physics.
namespace MinagiRCMenu
{
using MinagiDeck::Paint;
using MinagiDeck::FBrush;
constexpr float Start=188,RowH=53,Edge=606,Track=321,End=495;
constexpr float LX=742,RX=955,GY=286,Radius=74;
constexpr float SubLeft=38,SubWidth=188;
enum class EKind { Picker,Slider,Action,Bind,ReadOnly };
struct FEntry
{
    const TCHAR* Title;
    const TCHAR* Tip;
    EKind Kind=EKind::Picker;
    float Min=0,Max=1,Step=1;
};
constexpr FEntry Entries[7][6]={
 {
    {TEXT("输入设备"),TEXT("选择接收器、USB 摇杆或键盘试杆")},
    {TEXT("飞行输入"),TEXT("先检查四轴方向，再切到遥控器。U 随时交还键鼠")},
    {TEXT("油门类型"),TEXT("Zorro 选不回中。在「通道映射」可选自稳")},
    {TEXT("摇杆校准"),TEXT("先放低油门，其他轴回中。Enter 开始逐轴识别"),EKind::Action},
    {TEXT("模拟双杆"),TEXT("W / S 调油门。空格给悬停油门，固定翼为 60%"),EKind::Action},
    {TEXT("飞行时显示双杆"),TEXT("显示实时摇杆、油门和相对机头的风向")}
 },{
    {TEXT("油门    左杆上下"),TEXT("上推增大推力。A / D 换轴，空格或点右侧反向"),EKind::Bind},
    {TEXT("偏航    左杆左右"),TEXT("向右转头。选择已有通道会与原通道互换"),EKind::Bind},
    {TEXT("俯仰    右杆上下"),TEXT("向上推杆，机头向下。空格切换反向"),EKind::Bind},
    {TEXT("横滚    右杆左右"),TEXT("向右打杆，机身向右倾斜。空格切换反向"),EKind::Bind},
    {TEXT("穿越机 Normal"),TEXT("柔和角速率松杆保留倾角。自稳回平，定高另需中位油门")},
    {TEXT("满杆防串轴"),TEXT("右杆接近端点时抑制另一轴的微动。设为 0 即关闭"),EKind::Slider,0,.05f,.005f}
 },{
    {TEXT("调节轴"),TEXT("在横滚、俯仰、偏航曲线之间切换")},
    {TEXT("中心灵敏度"),TEXT("减小可细调中心附近的方向，也影响自稳的倾角响应"),EKind::Slider,20,300,5},
    {TEXT("最大角速率"),TEXT("Sports 满杆速率。Normal 角速率为横滚俯仰 55%，偏航 65%"),EKind::Slider,200,1250,10},
    {TEXT("曲线  Expo"),TEXT("数值越高，靠近中心的输入越柔和"),EKind::Slider,0,1,.01f},
    {TEXT("摇杆死区"),TEXT("四轴共用。调到刚好消除中点抖动即可"),EKind::Slider,0,.20f,.005f},
    {TEXT("输入平滑"),TEXT("降低可减少延迟，升高可滤掉遥控器抖动"),EKind::Slider,0,80,1}
 },{
    {TEXT("机型预设"),TEXT("同时调整重量、推力、电机响应、倾角和阻力")},
    {TEXT("起飞重量"),TEXT("增加重量会提高悬停油门，也会增加转动惯量"),EKind::Slider,.32f,1.2f,.01f},
    {TEXT("最大总推力"),TEXT("参考电压 24.9 V 时，四个电机的标称总推力"),EKind::Slider,18,58,.5f},
    {TEXT("电机响应时间"),TEXT("转速一阶响应时间。数值越小，收放油门越快"),EKind::Slider,12,75,1},
    {TEXT("空气阻力"),TEXT("按机身各向相对空气速度计算，含桨盘阻力"),EKind::Slider,.35f,2.2f,.05f},
    {TEXT("重力加速度"),TEXT("默认 9.81 m/s²。也会改变碰撞后的自由落体"),EKind::Slider,5,15,.05f}
 },{
    {TEXT("天气预设"),TEXT("从静风、湖风、横风与阵风中选择")},
    {TEXT("背景风速"),TEXT("开阔高处的风速。林间、室内和低空有衰减"),EKind::Slider,0,15,.1f},
    {TEXT("风的来向"),TEXT("0° 北风从山侧吹向湖面，90° 东风吹向西"),EKind::Slider,0,360,5},
    {TEXT("阵风幅度"),TEXT("沿风、横向和垂直扰动随位置与时间连续变化"),EKind::Slider,0,7,.05f},
    {TEXT("键鼠也受风影响"),TEXT("原键鼠默认保持 02.4 手感。遥控飞行始终使用风场")},
    {TEXT("近地效应"),TEXT("接近地面或湖水时产生轻微升力增益")}
 },{
    {TEXT("操控模式"),TEXT("P 切换快慢。遥控器 → 通道映射可另选自稳")},
    {TEXT("镜头上仰"),TEXT("独立调整 FPV 镜头。高速前飞可增加上仰角"),EKind::Slider,0,55,1},
    {TEXT("自稳最大倾角"),TEXT("仅限制自稳的横滚与俯仰，Acro 可连续翻转"),EKind::Slider,15,68,1},
    {TEXT("电压下垂"),TEXT("大电流与剩余电量会限制最高转速和升力")},
    {TEXT("油门柔化"),TEXT("降低悬停点附近的油门响应，保留上下限"),EKind::Slider,0,.90f,.01f},
    {TEXT("恢复物理默认值"),TEXT("还原机体、风场、飞控参数。保留校准与通道"),EKind::Action}
 },{
    {TEXT("加速"),TEXT("高位加速。点「识别」或按空格后拨动要绑定的开关"),EKind::Bind},
    {TEXT("飞行模式"),TEXT("双向开关高位进 Sports，回到中低位进 Normal"),EKind::Bind},
    {TEXT("原点复飞"),TEXT("拨到高位复飞一次。保持高位不会连续重置"),EKind::Bind},
    {TEXT("模式开关类型"),TEXT("拨杆建议用双向，瞬时按键建议用单次切换")},
    {TEXT("恢复拨杆默认值"),TEXT("Zorro 采用实测 CH5 / 7 / 8。其他设备清空绑定"),EKind::Action},
    {TEXT("四轴重置"),TEXT("还原默认四轴，清除行程校准。保留灵敏度"),EKind::Action}
 }
};
const TCHAR* Lanes[]={TEXT("油门"),TEXT("偏航"),TEXT("俯仰"),TEXT("横滚")};
// Fixed wings retain their own four relative adjustments. Convert them
// to physical units when drawing controls. Wind and gravity are shared.
FEntry DisplayEntry(const AMinagiPilot& D,int Slot)
{
    FEntry Item=Entries[Slot/10][Slot%10];
    if(!D.bWing)return Item;
    if(Slot==14&&D.HasDevices())
    {
        Item.Title=D.WingType==MinagiRX::Bush?TEXT("三档襟翼"):TEXT("三档扰流");
        Item.Tip=TEXT("可选空闲三段通道或反向。未接管或通道冲突时用 G");
        return Item;
    }
    switch(Slot)
    {
        case 14:Item.Tip=TEXT("仅影响穿越机。固定翼用副翼和升降舵，松杆不会回平");break;
        case 21:Item.Tip=TEXT("调节中间杆位的舵量。也影响穿越机的角速率");break;
        case 22:Item.Title=TEXT("穿越机最大角速率");Item.Tip=TEXT("固定翼仅横滚轴参照此上限缩放，俯仰和偏航使用舵量");break;
        case 30:Item.Title=TEXT("固定翼机型");Item.Tip=TEXT("换机回到站台。四架飞机分别保存重量、推力、响应和阻力");break;
        case 31:Item.Tip=TEXT("同样的机翼下，载重越大，维持平飞需要的空速越高");break;
        case 32:Item.Title=TEXT("单桨静推力");Item.Tip=TEXT("标称满油静推力。实际推力随空速和电压变化");break;
        case 33:Item.Title=TEXT("螺旋桨响应时间");Item.Tip=TEXT("该机螺旋桨的响应时间，值越大，转速变化越慢");break;
        case 34:Item.Tip=TEXT("阻力越大，收油后滑翔距离越短");break;
        case 44:Item.Title=TEXT("穿越机键鼠风场");Item.Tip=TEXT("仅影响穿越机键鼠操控。固定翼始终使用当前风场");break;
        case 45:Item.Title=TEXT("穿越机近地效应");Item.Tip=TEXT("仅影响穿越机。固定翼低空没有额外升力增益");break;
        case 50:Item.Tip=TEXT("P 切换固定翼的小舵量和大舵量");break;
        case 51:Item.Title=TEXT("穿越机镜头上仰");Item.Tip=TEXT("固定翼机头镜头与机身对齐。按 C 切换跟随视角");break;
        case 52:Item.Title=TEXT("穿越机自稳倾角");Item.Tip=TEXT("仅影响穿越机自稳档。固定翼可连续滚转");break;
        case 55:Item.Title=TEXT("重置这架固定翼");Item.Tip=TEXT("只还原本机的重量、推力、响应和阻力");break;
        case 54:Item.Title=TEXT("穿越机油门柔化");Item.Tip=TEXT("固定翼使用直接油门。收到底后螺旋桨逐渐停转");break;
    }
    return Item;
}
const TCHAR* Models[]={TEXT("轻巡航"),TEXT("五寸自由飞"),TEXT("竞速"),TEXT("自定义")};
const TCHAR* Sky[]={TEXT("静风"),TEXT("湖风"),TEXT("横风"),TEXT("阵风"),TEXT("自定义")};
const TCHAR* Subnames[]={TEXT("设备与校准"),TEXT("通道映射"),TEXT("灵敏度"),TEXT("机体"),TEXT("风场"),TEXT("飞控与镜头"),TEXT("拨杆")};
int Pane(const AMinagiPilot& P){return P.Desk.Page==4?(P.Rx.RadioPage==3?6:P.Rx.RadioPage):3+P.Rx.PhysicsPage;}
FString DeviceTitle(const FMinagiRadio& R)
{
    if(R.VirtualInput())return TEXT("键盘试杆");
    if(R.Packet.Id==FMinagiRadio::Pad)return TEXT("UE 手柄");
    if(!R.Connected())return TEXT("等待连接");
    const FString Title=UTF8_TO_TCHAR(R.Packet.Name);
    if(R.Packet.EdgeTX&&Title.Contains(TEXT("Zorro")))return TEXT("RadioMaster Zorro");
    return Title.Len()>17?Title.Left(16)+TEXT("…"):Title;
}
FString Channel(int C){return C<=0?TEXT("不绑定"):C<=MinagiRX::Capacity?FString::Printf(TEXT("CH %02d"),C):FString::Printf(TEXT("按键 %02d"),C-MinagiRX::Capacity);}
float Level(const AMinagiPilot& D,int I)
{
    const auto S=D.bWing?D.WingSettings():D.Rx.Setup;
    const auto& M=D.Rx.Map;
    const auto& R=M.Rates[D.Rx.RateAxis];
    switch(I)
    {
        case 15:return M.EdgeGuard;
        case 21:return R.Center;case 22:return R.MaxRate;case 23:return R.Expo;
        case 24:return M.Dead;case 25:return M.FilterMs;
        case 31:return S.Mass;case 32:return S.Thrust;case 33:return S.RotorMs;
        case 34:return S.Drag;case 35:return S.Gravity;
        case 41:return S.Wind;case 42:return S.From;case 43:return S.Gust;
        case 51:return S.Camera;case 52:return S.Angle;case 54:return M.PowerExpo;
        default:return 0;
    }
}
FString Value(const AMinagiPilot& D,int I)
{
    auto Toggle=[](bool On){return On?TEXT("开启"):TEXT("关闭");};
    const auto& R=D.Rx;
    const auto& M=R.Map;const auto S=D.bWing?D.WingSettings():R.Setup;
    const float V=Level(D,I);
    switch(I)
    {
        case 0:return DeviceTitle(R);
        case 1:return R.Active()?R.VirtualInput()?TEXT("模拟双杆"):TEXT("遥控器"):TEXT("原版键鼠");
        case 2:return M.Spring?TEXT("自动回中"):TEXT("不回中");
        case 3:return M.Learned?TEXT("重新校准"):TEXT("开始校准");
        case 4:return R.VirtualInput()?TEXT("切回接收器"):TEXT("开启键盘试杆");
        case 5:return Toggle(S.Overlay);
        case 10:case 11:case 12:case 13:return Channel(M.Axes[I-10].Channel+1);
        case 14:
            if(D.HasDevices())
            {
                const auto& Switch=D.SurfacesInput[D.WingType];
                if(!Switch.Channel||Switch.Receiver!=R.Packet.Id)return TEXT("键盘 G");
                const int Axis=FMath::Abs(Switch.Channel);
                if(!Switch.Free(M,R.Packet,Axis))return TEXT("已占用 / G");
                return FString::Printf(TEXT("CH %02d    %s"),Axis,Switch.Channel<0?TEXT("反向"):TEXT("正向"));
            }
            return M.HoldHeight?TEXT("自稳 + 定高"):M.SelfLevel?TEXT("自稳 + 直推"):TEXT("柔和角速率");
        case 15:return FString::Printf(TEXT("%.1f%%"),100*V);
        case 60:case 61:case 62:
        {
            const int Code=I==60?M.Boost:I==61?M.Mode:M.Reset;
            return R.Packet.EdgeTX&&Code>16?FString::Printf(TEXT("CH %02d"),Code-8):Channel(Code);
        }
        case 63:return M.ModeLatch?TEXT("双向拨杆"):TEXT("单次切换");
        case 64:return R.Packet.EdgeTX?TEXT("CH 05    /    07    /    08"):TEXT("恢复默认");
        case 65:return R.Packet.Gamepad?TEXT("还原手柄"):TEXT("重置为 AETR");
        case 20:return Lanes[R.RateAxis+1];
        case 21:case 22:return FString::Printf(TEXT("%.0f°/s"),V);
        case 23:case 54:return FString::Printf(TEXT("%.2f"),V);
        case 24:return FString::Printf(TEXT("%.1f%%"),V*100);
        case 25:return FString::Printf(TEXT("%.0f ms"),V);
        case 33:return FString::Printf(TEXT("%.0f ms"),D.bWing?D.Airplane().Response(S):V);
        case 30:return D.bWing?D.WingName():Models[R.Airframe];
        case 31:return FString::Printf(TEXT("%.0f g"),(D.bWing?D.Airplane().Mass(S):V)*1000);
        case 32:return D.bWing?FString::Printf(TEXT("%.2f N"),D.Airplane().Thrust(S)):FString::Printf(TEXT("%.1f N"),V);
        case 34:return FString::Printf(TEXT("%.2f ×"),V);
        case 35:return FString::Printf(TEXT("%.2f m/s²"),V);
        case 40:return Sky[R.Climate];
        case 41:case 43:return FString::Printf(TEXT("%.2f m/s"),V);
        case 42:case 51:case 52:return FString::Printf(TEXT("%.0f°"),V);
        case 44:return Toggle(S.KeysWind);case 45:return Toggle(S.Ground);
        case 50:return D.bWing?(D.bSports?TEXT("固定翼  /  大舵量"):TEXT("固定翼  /  小舵量")):D.bSports?TEXT("Sports  /  Acro"):M.BodyRates(false)?TEXT("Normal  /  Rate"):TEXT("Normal  /  自稳");
        case 53:return Toggle(S.Sag);
        case 55:return TEXT("恢复默认");
        default:return {};
    }
}
int Cycle(int V,int Delta,int Count){return (V+Count+Delta)%Count;}
int AuxPick(const FMinagiRadio& R,int Prev,int Dir)
{
    int V=Prev;
    for(int J=0;J<49;J++)
    {
        V=Cycle(V,Dir,49);
        if(!V)return V;
        if(V==R.Map.Mode||V==R.Map.Reset||V==R.Map.Boost)continue;
        if(V<=R.Packet.Count&&!R.Map.Assigned(V-1))return V;
        if(V>MinagiRX::Capacity&&V<=MinagiRX::Capacity+R.Packet.ButtonCount)return V;
    }
    return 0;
}
}


void AMinagiPilot::RadioEvent(int Action,int Direction,float Slider)
{
    using namespace MinagiRCMenu;
    auto& M=Rx.Map;auto& S=Rx.Setup;
    const int D=Direction<0?-1:1;
    if(Action<0||Action>=66||Action%10>=6)return;
    const auto& Item=Entries[Action/10][Action%10];
    const float V=Slider<0?MinagiRCMenu::Level(*this,Action)+Item.Step*D:Item.Min+
        FMath::RoundToFloat(Slider*(Item.Max-Item.Min)/Item.Step)*Item.Step;
    const float Target=FMath::Clamp(V,Item.Min,Item.Max);
    Desk.SaveTime=Desk.Confirm=Rx.Notice=0;
    Rx.LearnSwitch=-1;
    if((Action==1||Action==2||Action==3||(Action>=10&&Action<26)||Action==54||Action>=60)&&!Rx.Connected())
    {
        Rx.Notify(TEXT("请连接设备，或选择「开启键盘试杆」"));return;
    }
    if(Action==14&&HasDevices())
    {
        SurfacesInput[WingType].Cycle(M,Rx.Packet,D);
        return;
    }
    if(Action==2||Action==3||(Action>=10&&Action<15)||Action==65)RadioEnable(false);
    if(bWing&&((Action>=30&&Action<=34)||Action==55))
    {
        auto& T=WingTune[WingType];
        switch(Action)
        {
            case 30:SelectAircraft(1+Cycle(WingType,D,MinagiRX::FleetSize));break;
            case 31:T.Mass=Target;break;
            case 32:T.Thrust=Target;break;
            case 33:T.Response=Target;break;
            case 34:T.Drag=Target;break;
            case 55:T={};Rx.Notify(TEXT("已恢复当前固定翼参数"));break;
        }
        return;
    }
    if(Action>=31&&Action<=35)Rx.Airframe=3;
    if(Action>=41&&Action<=43)Rx.Climate=4;
    const auto Old=S;
    switch(Action)
    {
        case 0:
        {
            const int Total=Rx.List.Count+1;
            const int CurrentDevice=Rx.VirtualInput()?Rx.List.Count:Rx.Selected();
            const int I=Cycle(CurrentDevice,D,Total);
            if(I==Rx.List.Count){Rx.Virtual={};RadioDevice(FMinagiRadio::TrainerPacket(Rx.Virtual));}
            else RadioDevice(Rx.List.Device[I]);
            break;
        }
        case 1:RadioEnable(!Rx.Active());break;
        case 2:
            M.Spring=!M.Spring;M.Learned=false;
            M.Axes[0].Middle=.5f*(M.Axes[0].Low+M.Axes[0].High);
            if(Rx.VirtualInput())Rx.Virtual[0]=M.Spring?.5f:0;
            Rx.Notify(TEXT("已更改油门类型，请检查中心并重新校准"));break;
        case 3:
        {
            int Good=0;
            for(int J=0;J<Rx.Packet.Count;J++)Good+=int(Rx.Packet.Valid(J));
            if(Good<4){Rx.Notify(TEXT("有效通道不足四个，请检查 USB 或接收器输出"));break;}
            Rx.Teach.Begin(M,Rx.Packet);Rx.Notice=0;Desk.Hold=Rx.DragStick=-1;break;
        }
        case 4:
            if(Rx.VirtualInput())
            {
                if(Rx.List.Count)RadioDevice(Rx.List.Device[0]);else RadioDevice({});
                Rx.Notify(Rx.List.Count?TEXT("已切回接收器"):TEXT("等待连接，原版键鼠可用"));
            }
            else
            {
                Rx.Virtual={};RadioDevice(FMinagiRadio::TrainerPacket(Rx.Virtual));
                RadioEnable(true);Rx.Notify(bWing?TEXT("模拟双杆   ·   油门归零后按空格投掷"):TEXT("模拟双杆   ·   Tab 返回后按空格给悬停油门"),5);
            }
            break;
        case 5:S.Overlay=!S.Overlay;break;
        case 10:case 11:case 12:case 13:
        {
            const int I=Action-10;
            if(!Direction){M.Axes[I].Reverse=!M.Axes[I].Reverse;break;}
            M.Assign(I,Cycle(M.Axes[I].Channel,D,Rx.Packet.Count));break;
        }
        case 14:
            M.SetNormalMode(Cycle(M.NormalMode(),D,3));
            Rx.Notify(TEXT("已更新 Normal，请回「设备与校准」重新接管"));break;
        case 15:M.EdgeGuard=Target;break;
        case 65:
        {
            if(Rx.Packet.Count<4)break;
            auto Defaults=MinagiRX::FProfile::Standard(Rx.Packet.Gamepad);
            if(Rx.Packet.Id==FMinagiRadio::Pad)Defaults.Axes[0].Reverse=Defaults.Axes[2].Reverse=false;
            for(int J=0;J<4;J++)M.Axes[J]=Defaults.Axes[J];
            M.Spring=Defaults.Spring;
            if(M.Mode<=4)M.Mode=0;
            if(M.Boost<=4)M.Boost=0;
            if(M.Reset<=4)M.Reset=0;
            M.Learned=false;Rx.Notify(TEXT("已还原四轴，请检查摇杆方向"));break;
        }
        case 60:case 61:case 62:
        {
            const int Button=Action-60;
            if(!Direction)
            {
                Rx.Watch=Rx.Packet;Rx.LearnTime=9;Rx.LearnSwitch=Button;
                break;
            }
            const int Previous=Button==0?M.Boost:Button==1?M.Mode:M.Reset;
            M.BindAux(Button,AuxPick(Rx,Previous,D));
            break;
        }
        case 63:M.ModeLatch=!M.ModeLatch;break;
        case 64:
        {
            M.Boost=M.Mode=M.Reset=0;
            M.ModeLatch=Rx.Packet.EdgeTX;
            if(Rx.Packet.EdgeTX){M.BindAux(0,5);M.BindAux(1,7);M.BindAux(2,8);}
            if(Rx.Packet.Id==FMinagiRadio::Pad){M.Reset=17;M.Mode=20;}
            Rx.Notify(TEXT("拨杆绑定已更新，按 K 保存"));break;
        }
        case 20:Rx.RateAxis=Cycle(Rx.RateAxis,D,3);break;
        case 21:M.Rates[Rx.RateAxis].Center=FMath::Min(Target,M.Rates[Rx.RateAxis].MaxRate);break;
        case 22:M.Rates[Rx.RateAxis].MaxRate=FMath::Max(Target,M.Rates[Rx.RateAxis].Center);break;
        case 23:M.Rates[Rx.RateAxis].Expo=Target;break;
        case 24:M.Dead=Target;break;
        case 25:M.FilterMs=Target;break;
        case 30:Rx.Airframe=Cycle(Rx.Airframe==3?D<0?0:2:Rx.Airframe,D,3);S.Preset(Rx.Airframe);break;
        case 31:S.Mass=Target;break;
        case 32:S.Thrust=Target;break;
        case 33:S.RotorMs=Target;break;
        case 34:S.Drag=Target;break;
        case 35:S.Gravity=Target;break;
        case 40:Rx.Climate=Cycle(Rx.Climate==4?D<0?0:3:Rx.Climate,D,4);S.Weather(Rx.Climate);break;
        case 41:S.Wind=Target;break;
        case 42:S.From=Target;break;
        case 43:S.Gust=Target;break;
        case 44:S.KeysWind=!S.KeysWind;break;
        case 45:S.Ground=!S.Ground;break;
        case 50:SetSport(!bSports);break;
        case 51:S.Camera=Target;Rx.Airframe=3;break;
        case 52:S.Angle=Target;Rx.Airframe=3;break;
        case 53:S.Sag=!S.Sag;break;
        case 54:M.PowerExpo=Target;break;
        case 55:S=MinagiRX::FSetup{};Rx.Airframe=Rx.Climate=1;M.PowerExpo=.15f;Rx.Notify(TEXT("已恢复默认物理参数"));break;
    }
    if(!S.Valid()){S=Old;Rx.Notify(TEXT("推力余量不足，请先降低重量或增大推力"));}
    if(!bWing&&Rx.Active()&&S.Camera!=Old.Camera)
    {
        Cam->SetRelativeRotation(FRotator(S.Camera,0,0));UpdateMirror(0,true);
    }
    Rx.Good=Rx.Connected()&&M.Read(Rx.Packet,Rx.Live);
}
void AMinagiPilot::RadioPage(APlayerController* PC,float Dt,float X,float Y,bool Inside)
{
    using namespace MinagiRCMenu;
    using namespace MinagiDeck;
    const auto Key=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    const auto HoldKey=[PC](FKey K){return PC->IsInputKeyDown(K);};
    const bool Tap=Inside&&Key(EKeys::LeftMouseButton);
    const bool Held=Inside&&HoldKey(EKeys::LeftMouseButton);
    const bool OK=Key(EKeys::Enter);
    const int Action=Pane(*this);
    const int Count=Desk.Page==4?4:3;
    const float RCSubtabSpan=SubWidth*3/Count;
    auto& Sub=Desk.Page==4?Rx.RadioPage:Rx.PhysicsPage;
    if(Rx.VirtualInput()&&Action<2)
    {
        if(Tap&&FMath::Abs(Y-GY)<Radius+20)
        {
            if(FMath::Abs(X-LX)<Radius+15)Rx.DragStick=0;
            if(FMath::Abs(X-RX)<Radius+15)Rx.DragStick=1;
        }
        if(Rx.DragStick>=0)
        {
            const int I=Rx.DragStick;
            const float U=FMath::Clamp((X-(I?RX:LX))/Radius,-1.f,1.f);
            const float V=FMath::Clamp((GY-Y)/Radius,-1.f,1.f);
            Rx.Virtual[2*I+1]=Held?U:0;
            if(I||Rx.Map.Spring)Rx.Virtual[2*I]=Held?(I?V:V*.5f+.5f):(I?0.f:.5f);
            else if(Held)Rx.Virtual[0]=V*.5f+.5f;
            if(!Held)Rx.DragStick=-1;
            return;
        }
    }
    if(Rx.Wizard())
    {
        using MinagiRX::EStage;
        if(Tap&&Y>559&&Y<620&&X>35&&X<240){Rx.Teach={};return;}
        if(Key(EKeys::BackSpace)||(Tap&&Y>559&&Y<620&&X>252&&X<455)){Rx.Teach.Back();return;}
        if(Rx.Teach.Stage==EStage::Review&&(OK||(Tap&&Y>559&&Y<620&&X>700&&X<1051)))
        {
            const auto& Next=Rx.Teach.Candidate;
            if(Next.Read(Rx.Packet,Rx.Live))
            {
                Rx.Map=Next;Rx.Teach={};Rx.Good=true;RadioEnable(true);Desk.Row=1;
                Rx.Notify(TEXT("校准已应用   ·   按 K 保存本机设置"),5);
            }
        }
        return;
    }
    if(!Held)Desk.Hold=-1;
    if(Desk.Hold>=0&&Held)
    {
        RadioEvent(Action*10+Desk.Hold,1,FMath::Clamp((X-Track)/(End-Track),0.f,1.f));return;
    }
    Desk.Hover=-1;
    const int HitId=Inside?Hit(X,Y):-1;
    if(HitId>=TabBase)
    {
        Desk.Hover=HitId;
        if(Tap){Command(PC,HitId,0);return;}
    }
    if(Key(EKeys::P)){SetSport(!bSports);return;}
    if(Key(EKeys::K)){Command(PC,Save,0);return;}
    if(Key(EKeys::R)){Command(PC,RestartAction,0);return;}
    if(Key(EKeys::L)){Command(PC,Lake,0);return;}
    if(Key(EKeys::BackSpace)){Command(PC,Exit,0);return;}
    if(Key(EKeys::Q)||Key(EKeys::E)){RadioSelectPage(Cycle(Desk.Page,Key(EKeys::Q)?-1:1,TabCount));return;}
    if(Key(EKeys::Z)||Key(EKeys::X)||(Tap&&Y>=105&&Y<156&&X>=SubLeft&&X<SubLeft+3*SubWidth))
    {
        Sub=Key(EKeys::Z)?Cycle(Sub,-1,Count):Key(EKeys::X)?Cycle(Sub,1,Count):int((X-SubLeft)/RCSubtabSpan);
        Rx.LearnSwitch=-1;Rx.Watch=Rx.Packet;
        Desk.Row=0;Desk.Confirm=Desk.SaveTime=Rx.Notice=0;return;
    }
    if(Inside&&X>=SubLeft&&X<Edge&&Y>=Start-RowH*.5f&&Y<Start+5.5f*RowH)
    {
        const int I=int((Y-Start+RowH*.5f)/RowH);
        const FVector2D Coord(X,Y);
        if(Tap||!Desk.Cursor.Equals(Coord,.35f)){Desk.Row=I;Desk.Cursor=Coord;}
        if(Tap)
        {
            const auto Kind=Entries[Action][I].Kind;
            if(Kind==EKind::Slider&&X>=Track-9&&X<=End+9)
            {
                Desk.Hold=I;RadioEvent(Action*10+I,1,FMath::Clamp((X-Track)/(End-Track),0.f,1.f));return;
            }
            const bool Swap=Kind==EKind::Bind&&X>=484;
            RadioEvent(Action*10+I,Swap?0:X<(Kind==EKind::Bind?364.f:427.f)?-1:1);
            return;
        }
    }
    const int RowDelta=int(Key(EKeys::S)||Key(EKeys::Down))-int(Key(EKeys::W)||Key(EKeys::Up));
    if(RowDelta){Rx.LearnSwitch=-1;Desk.Row=Cycle(Desk.Row,RowDelta,6);Desk.Confirm=0;Rx.Notice=0;}
    const auto Kind=Entries[Action][Desk.Row].Kind;
    if(OK||Key(EKeys::SpaceBar))
    {
        RadioEvent(10*Action+Desk.Row,Kind==EKind::Bind&&Key(EKeys::SpaceBar)?0:1);
        return;
    }
    const int Dir=int(HoldKey(EKeys::D)||HoldKey(EKeys::Right)||Key(EKeys::MouseScrollUp))-
        int(HoldKey(EKeys::A)||HoldKey(EKeys::Left)||Key(EKeys::MouseScrollDown));
    if(Dir!=Desk.PrevDirection)
    {
        Desk.Repeat=.34f;if(Dir)RadioEvent(Action*10+Desk.Row,Dir);
    }
    else if(Dir&&Kind==EKind::Slider&&(Desk.Repeat-=Dt)<0)
    {
        Desk.Repeat=.063f;RadioEvent(Action*10+Desk.Row,Dir);
    }
    Desk.PrevDirection=Dir;
}


namespace MinagiRCMenu
{
const auto Mist=Paint(0x99b5b4),Paper=Paint(0xf1f5ef),Grid=Paint(0x314c4e),Lake=Paint(0x0a191d);
const auto Orange=Paint(0xffbd7d),Teal=Paint(0x98e4cd);
void Dot(const FBrush& B,float X,float Y,float Size,FLinearColor Col)
{
    B.Ring(X,Y,Size*.6f,Size*.92f,Col,16);
    B.Box(X-Size*.41f,Y-Size*.41f,Size*.82f,Size*.82f,Col);
}
void Stick(const FBrush& B,float X,float Y,float R,float U,float V,FLinearColor Ink,bool Small=false)
{
    const auto Cross=Small?Paint(0xe1f7ef,.45f):Grid;
    if(!Small)
    {
        B.Box(X-R-12,Y-R-10,2*R+24,2*R+20,Paint(0x0a181d,.79f));
        for(int J=-4;J<=4;J++)for(int I=-4;I<=4;I++)
        {
            const float PX=X+R*I*.25f,PY=Y+R*J*.25f;
            B.Box(PX-1,PY-1,2,2,Grid);
        }
        B.Ring(X,Y,R,1.5f,Grid,56);
        B.Ring(X,Y,R*.5f,1,Grid,36);
    }
    else B.Ring(X,Y,R,1.3f,Cross,32);
    B.Line(X-R,Y,X+R,Y,1,Cross);B.Line(X,Y-R,X,Y+R,1,Cross);
    const float PX=X+R*U,PY=Y-R*V;
    if(U*U+V*V>.0001f)B.Line(X,Y,PX,PY,Small?1.5f:2.8f,Ink);
    Dot(B,PX,PY,Small?3.8f:6.4f,Ink);
    if(!Small)B.Ring(PX,PY,9.8f,1.5f,Ink,22);
}
void Pair(const FBrush& B,const FMinagiRadio& R,FLinearColor Hue)
{
    const auto& V=R.Live;
    const bool Drag=R.VirtualInput();
    const auto& S=Drag&&R.Teach.Stage!=MinagiRX::EStage::Review?R.Virtual:V;
    const auto Ink=R.Connected()?Hue:Grid;
    Stick(B,LX,GY,Radius,S[1],S[0]*2-1,Ink);
    Stick(B,RX,GY,Radius,S[3],S[2],Ink);
    B.Type(TEXT("左杆    油门 / 偏航"),LX,GY-105,15,Paper,false,true);
    B.Type(TEXT("右杆    俯仰 / 横滚"),RX,GY-105,15,Paper,false,true);
    if(!R.Connected())
    {
        B.Type(TEXT("等待接收器或 USB 摇杆"),850,410,19,Orange,false,true);
        B.Type(TEXT("插线后选 Joystick，设备会自动出现"),850,445,16,Mist,false,true);
        B.Type(TEXT("也可以在左侧开启键盘试杆"),850,480,16,Mist,false,true);
        return;
    }
    for(int I=0;I<4;I++)
    {
        const float X=655+I*99;
        B.Type(Lanes[I],X+42,401,15,Mist,false,true);
        B.Type(FMath::Abs(V[I])<.005f?FString(TEXT("0%")):I?FString::Printf(TEXT("%+.0f%%"),V[I]*100):FString::Printf(TEXT("%.0f%%"),V[I]*100),X+42,426,18,Paper,true,true);
        B.Box(X+4,444,76,3,Grid);
        const float D=I?38.f:76.f;
        B.Box(X+(I?42:4)+FMath::Min(0.f,V[I])*D,444,FMath::Abs(V[I])*D,3,Ink);
    }
    B.Type(Drag?TEXT("模拟输入  /  可用鼠标拖动双杆"):R.Wizard()?TEXT("按左侧提示逐轴操作"):R.Active()?TEXT("已选遥控器    ·    U 交还键鼠"):R.Map.Learned?TEXT("已校准  /  上推右杆，机头向下"):R.Packet.EdgeTX?TEXT("已识别 AETR    ·    选「飞行输入」接管"):TEXT("请先确认四个方向，再接管"),850,480,16,Mist,false,true);
    if(!Drag)
        B.Type(FString::Printf(TEXT("%d AXES    /    %d BUTTONS"),R.Packet.Count,R.Packet.ButtonCount),850,507,13,Mist,true,true);
    else B.Type(TEXT("W S  油门     A D  偏航     方向键  右杆"),850,508,14,Mist,false,true);
}
void Bars(const FBrush& B,const FMinagiRadio& R,float X,float Y,float Width,float GapY,FLinearColor Ink)
{
    const int N=FMath::Clamp(R.Packet.Count,4,MinagiRX::Capacity);
    for(int J=0;J<N;J++)
    {
        const float PX=X+(J%2)*(Width+18),PY=Y+(J/2)*GapY;
        const auto& P=R.Packet;
        const bool Selected=R.Teach.Found==J||R.Teach.Probe==J;
        B.Type(FString::Printf(TEXT("%02d"),J+1),PX,PY,13,Selected?Ink:Mist,true);
        const float W=(Width-32)*.5f,O=PX+24+W;
        const float V=P.Valid(J)?P.Raw[J]:0.f;
        B.Box(O-W,PY-2,W*2,4,Grid);
        B.Box(O+FMath::Min(0.f,V)*W,PY-2,FMath::Abs(V)*W,4,Selected?Ink:R.Map.Assigned(J)?Teal:Mist);
        B.Box(O-.6f,PY-4,1.2f,8,Paper);
    }
}
void SwitchScope(const FBrush& B,const FMinagiRadio& R,FLinearColor Ink)
{
    if(!R.Connected())
    {
        B.Type(TEXT("等待设备"),850,285,21,Mist,false,true);
        B.Type(TEXT("连接后可直接拨动开关检查通道"),850,329,16,Mist,false,true);return;
    }
    B.Type(TEXT("通道监视"),654,181,17,Paper);
    const auto& P=R.Packet;
    const int Code=R.LastSwitch;
    if(Code&&R.Blink>0)
    {
        const auto Seen=P.EdgeTX&&Code>16?FString::Printf(TEXT("CH %02d"),Code-8):Channel(Code);
        B.Type(Seen,991,181,19,Orange,true,true);
    }
    else B.Type(TEXT("RAW"),987,181,15,Mist,true,true);
    Bars(B,R,658,215,181,20,Orange);
    const float Top=P.Count<=8?310:385;
    if(P.ButtonCount>0)
    {
        B.Type(P.EdgeTX?TEXT("开关    /    CH 09–32"):TEXT("数字按键"),655,Top,16,Mist);
        for(int I=0;I<P.ButtonCount&&I<32;I++)
        {
            const float X=655+(I%8)*49,Y=Top+19+(I/8)*25;
            const bool High=(P.Buttons&(1u<<I))!=0;
            B.Box(X,Y,44,21,High?Ink:Grid);
            B.Type(FString::Printf(TEXT("%02d"),P.EdgeTX?I+9:I+1),X+22,Y+10,14,High?Lake:Paper,true,true);
        }
    }
    else B.Type(TEXT("未提供数字按键"),655,Top,16,Mist);
    if(P.Count<=8)
    {
        const bool Live[]={R.BoostEdge.High,R.ModeEdge.High,R.ResetEdge.High};
        const TCHAR* Labels[]={TEXT("加速"),TEXT("模式"),TEXT("复飞")};
        for(int J=0;J<3;J++)
        {
            const float X=655+J*132;
            B.Box(X,443,123,30,Live[J]?Ink:Lake);
            Dot(B,X+24,458,4.2f,Live[J]?Lake:Grid);
            B.Type(Labels[J],X+69,458,16,Live[J]?Lake:Mist,false,true);
        }
    }
    B.Type(TEXT("菜单中只看读数，开关不会触发飞行动作"),850,504,15,Mist,false,true);
}
void RateGraph(const FBrush& B,const AMinagiPilot& D,FLinearColor Hue)
{
    const auto& R=D.Rx;
    const auto& Rate=R.Map.Rates[R.RateAxis];
    const int Axis=R.RateAxis+1;
    const float Input=R.Live[Axis];
    const bool BodyRate=R.Map.BodyRates(D.bSports);
    const bool Surface=D.bWing||(!BodyRate&&Axis!=MinagiRX::Yaw);
    const double Scale=BodyRate?R.Map.RateScale(D.bSports,Axis):1.;
    const TCHAR* Curve=D.bWing?TEXT("固定翼舵量"):Surface?TEXT("自稳杆量"):D.bSports?TEXT("Sports 角速率"):TEXT("Normal 角速率");
    B.Type(FString::Printf(TEXT("%s  /  %s"),Lanes[Axis],Curve),657,182,18,Paper);
    B.Type(Surface?FString::Printf(TEXT("%+.0f%%"),Rate.AngleStick(Input)*100.f):
           FString::Printf(TEXT("%+.0f°/s"),Rate.Evaluate(Input)*Scale),985,182,20,Hue,false,true);
    B.Box(654,208,390,238,Lake);
    constexpr float X=849,Y=327,DX=180,DY=105;
    for(int J=-4;J<=4;J++)
    {
        const float V=.25f*J;
        B.Line(X-DX,Y+V*DY,X+DX,Y+V*DY,1,J==0?Mist:Grid);
        B.Line(X+V*DX,Y-DY,X+V*DX,Y+DY,1,J==0?Mist:Grid);
    }
    B.Line(X-DX,Y+DY,X+DX,Y-DY,1,Grid);
    auto F=[&](float T){return Y-(Surface?Rate.AngleStick(T):Rate.Evaluate(T)/Rate.MaxRate)*DY;};
    for(int J=0;J<96;J++)
    {
        const float A=J/48.f-1.f,C=(J+1)/48.f-1.f;
        B.Line(X+DX*A,F(A),X+DX*C,F(C),2.4f,Hue);
    }
    const float PX=X+DX*Input,PY=F(Input);
    B.Line(PX,Y,PX,PY,1.7f,Paper);Dot(B,PX,PY,5,Paper);
    B.Type(TEXT("−100%"),665,464,13,Mist);B.Type(TEXT("0"),X,464,13,Mist,true,true);B.Type(TEXT("100%"),996,464,13,Mist,true);
    B.Type(Surface?FString::Printf(TEXT("半杆 %.0f%%    ·    满杆 100%%"),Rate.AngleStick(.5f)*100.f):
           FString::Printf(TEXT("半杆 %.0f°/s    ·    满杆 %.0f°/s"),Rate.Evaluate(.5f)*Scale,Rate.MaxRate*Scale),850,508,16,Paper,false,true);
}
void Weather(const FBrush& B,const AMinagiPilot& D,FLinearColor Hue)
{
    const auto& S=D.Rx.Setup;
    const auto Pos=D.GetActorLocation()*.01;
    const auto Wind=MinagiRX::WindAt(S,{Pos.X,Pos.Y,Pos.Z},D.Rx.Active()&&!D.bWing?D.Rx.Plant.Time:D.TimeAir);
    const float X=845,Y=309;
    for(int J=0;J<3;J++)B.Ring(X,Y,35.f*(J+1),1.35f,Grid,56);
    for(int I=0;I<32;I++)
    {
        const float A=I*PI/16.f,U=FMath::Sin(A),V=-FMath::Cos(A),L=I%4==0?97:102;
        B.Line(X+U*105,Y+V*105,X+U*L,Y+V*L,I%4==0?2:1,Mist);
    }
    B.Type(TEXT("北   /   山"),X,Y-130,15,Mist,false,true);
    B.Type(TEXT("南   /   湖"),X,Y+130,15,Mist,false,true);
    B.Type(TEXT("西"),X-131,Y,16,Mist,false,true);B.Type(TEXT("东"),X+131,Y,16,Mist,false,true);
    if(Wind.Length()>.005)
    {
        const float A=FMath::Atan2(float(Wind.Y),float(Wind.X)),U=FMath::Cos(A),V=FMath::Sin(A);
        const float M=63+FMath::Min(28.f,float(Wind.Length())*3);
        for(int Sgn:{-1,0,1})
        {
            const float L=Sgn?M*.6f:M,T=Sgn*16;
            const float EX=X+L*U-T*V,EY=Y+L*V+T*U;
            B.Line(X-L*U-T*V,Y-L*V+T*U,EX,EY,Sgn?1.6:3.4,Sgn?Mist:Hue);
            if(!Sgn)for(int I:{-1,1})B.Line(EX,EY,EX-13*U-8*V*I,EY-13*V+8*U*I,3,Hue);
        }
    }
    else Dot(B,X,Y,6,Hue);
    B.Type(FString::Printf(TEXT("当前位置    %.2f m/s"),Wind.Length()),850,478,18,Hue,false,true);
    B.Type(TEXT("箭头表示吹向，左侧角度表示来向"),850,508,15,Mist,false,true);
}
void MotorScope(const FBrush& B,const AMinagiPilot& D,FLinearColor Ink,bool Lens)
{
    const auto& R=D.Rx;const auto S=D.bWing?D.WingSettings():R.Setup;
    const float X=842,Y=293;
    if(D.bWing)
    {
        MinagiDeck::Sketch(B,D.bSports,Ink,true,true);
        B.Type(FString::Printf(TEXT("%s   /   %.0f mm"),D.WingName(),D.Airplane().Span*1000.),850,276,19,Ink,false,true);
        using Aircraft=MinagiRX::FWing;
        const TCHAR* Names[]={TEXT("估计平飞空速"),TEXT("平飞失速参考"),TEXT("标称巡航油门"),TEXT("静推重比")};
        const FString Values[]={
            FString::Printf(TEXT("%.1f km/h"),Aircraft::TrimSpeed(S,D.WingType)*3.6),
            FString::Printf(TEXT("%.1f km/h"),Aircraft::StallSpeed(S,D.WingType)*3.6),
            FString::Printf(TEXT("%.0f%%"),Aircraft::Cruise(S,D.WingType)*100.),
            FString::Printf(TEXT("%.2f"),D.Airplane().Thrust(S)/(D.Airplane().Mass(S)*S.Gravity))};
        for(int I=0;I<4;I++)
        {
            B.Type(Names[I],672,325+I*36,16,Mist);B.Type(Values[I],954,325+I*36,17,Paper,true,true);
        }
        B.Type(FString::Printf(TEXT("%dS    %.0f mAh     %.1f g/dm²"),D.CellCount(),D.Airplane().CapacityMah,10.*D.Airplane().Mass(S)/D.Airplane().Area),850,482,16,Paper,false,true);
        B.Type(TEXT("各机独立调参  ·  共用风场与重力"),850,509,15,Mist,false,true);
        return;
    }
    if(!Lens)
    {
        for(int I=0;I<4;I++)
        {
            const float PX=X+(I%2?72:-72),PY=Y+(I<2?-58:58);
            B.Line(X,Y,PX,PY,9,Grid);B.Line(X,Y,PX,PY,2,Mist);
            B.Ring(PX,PY,45,1.5f,Grid,36);B.Ring(PX,PY,38,1.4f,Ink,36);
            const float A=I*1.82f+.56f;
            const float U=FMath::Cos(A),V=FMath::Sin(A);
            for(float Sign:{-1.f,1.f})B.Line(PX+Sign*U*7,PY+Sign*V*7,PX+Sign*U*31,PY+Sign*V*31,5,Mist);
            Dot(B,PX,PY,5.3f,Ink);
            B.Type(FString::Printf(TEXT("M%d"),I+1),PX+(I%2?72:-72),PY,14,Mist,true,true);
        }
        B.Box(X-21,Y-34,42,68,Grid);B.Box(X-15,Y-26,30,50,Lake);
        B.Line(X-10,Y-10,X,Y-22,2.3f,Ink);B.Line(X,Y-22,X+10,Y-10,2.3f,Ink);
        B.Type(FString::Printf(TEXT("%.2f   :   1"),S.Thrust/(S.Gravity*S.Mass)),748,454,26,Ink,true,true);
        B.Type(FString::Printf(TEXT("%.1f%%"),S.Trim()*100),944,454,26,Ink,true,true);
        B.Type(TEXT("标称推重比"),748,491,16,Mist,false,true);
        B.Type(TEXT("水平悬停油门"),944,491,16,Mist,false,true);
    }
    else
    {
        B.Type(TEXT("机身水平时的镜头轴线"),850,185,17,Paper,false,true);
        const float A=-S.Camera*PI/180,U=FMath::Cos(A),V=FMath::Sin(A);
        B.Line(675,353,1021,353,1.6f,Grid);
        B.Line(703,345,824,345,7,Mist);
        for(float PX:{711.f,816.f}){B.Box(PX-3,319,6,23,Grid);B.Line(PX-36,318,PX+36,318,3.2f,Mist);}
        B.Box(745,320,32,42,Grid);Dot(B,767,340,7,Ink);
        B.Line(767,340,767+248*U,340+248*V,2.4f,Ink);
        for(int I=0;I<36;I++)
            B.Line(767+112*FMath::Cos(A*I/36),340+112*FMath::Sin(A*I/36),
                767+112*FMath::Cos(A*(I+1)/36),340+112*FMath::Sin(A*(I+1)/36),1.6f,Ink);
        B.Type(FString::Printf(TEXT("%.0f°"),S.Camera),974,378,22,Ink,false,true);
        B.Type(D.bWing?TEXT("固定翼  ·  直控油门，收油滑翔"):R.Map.Assisted(D.bSports)?TEXT("Normal 定高    ·    油门中位保持高度"):R.Map.Spring?TEXT("回中杆    ·    中位对应估计悬停推力"):TEXT("底部零油    ·    推杆加油，收油掉高"),850,447,16,Paper,false,true);
        B.Type(TEXT("倒飞时推力随桨盘翻转"),850,487,16,Mist,false,true);
    }
}
}


void AMinagiOSD::DrawRadioMenu(const AMinagiPilot& D,float Unit,float W,float H)
{
    using namespace MinagiRCMenu;
    using MinagiRX::EStage;
    const auto& R=D.Rx;
    const int Action=Pane(D);
    const auto& Menu=D.Desk;
    const MinagiDeck::FBrush B{*this,*Canvas,Sans.Get(),Mono.Get(),Unit,(W-1088)*.5f,(H-652)*.5f};
    const auto Accent=D.bSports?Orange:Teal;
    const auto On=Paint(D.bSports?0x3d3229:0x183b37);
    const auto Show=R.Connected()?(R.VirtualInput()?Orange:R.Good?Teal:Orange):Mist;
    if(R.Wizard())
    {
        const auto& T=R.Teach;
        const bool Neutral=T.Stage==EStage::Neutral,Done=T.Stage==EStage::Review;
        B.Type(TEXT("美国手    /    MODE 2"),39,129,18,Accent);
        B.Type(Done?TEXT("核对方向"):FString::Printf(TEXT("第 %d / 4  轴"),T.Axis+1),525,129,16,Paper,false,true);
        for(int I=0;I<4;I++)
        {
            B.Box(39+I*140,156,134,4,Done||T.Axis>I?Teal:T.Axis==I?Orange:Grid);
            B.Type(Lanes[I],100+I*140,184,16,Done||T.Axis==I?Paper:Mist,false,true);
        }
        const TCHAR* First[]={TEXT("左杆推到最上方"),TEXT("左杆推到最右侧"),TEXT("右杆推到最上方"),TEXT("右杆推到最右侧")};
        const TCHAR* Other[]={TEXT("左杆拉到最下方"),TEXT("左杆推到最左侧"),TEXT("右杆拉到最下方"),TEXT("右杆推到最左侧")};
        const TCHAR* Message=Done?TEXT("依次推杆，核对右侧读数"):
            Neutral?(R.Map.Spring?TEXT("双杆回中，保持不动"):TEXT("油门放到底，其他三轴回中")):
            T.Stage==EStage::Positive?First[T.Axis]:T.Stage==EStage::Negative?Other[T.Axis]:
            T.Axis==0&&!R.Map.Spring?TEXT("油门保持最低位"):TEXT("松杆回中，保持片刻");
        B.Type(Message,41,239,26,Paper);
        const auto Hint=Done?TEXT("方向相反可在「通道映射」修改。确认后按 K 保存"):
            T.Tie?TEXT("有两条通道在动。请回到起始位置，一次只推一条轴"):
            TEXT("每次推到端点并停留片刻，再按下一步提示操作");
        B.Type(Hint,41,282,16,T.Tie?Orange:Mist);
        if(Done)
        {
            for(int I=0;I<4;I++)
            {
                const auto& A=T.Candidate.Axes[I];
                const int Y=331+I*48;
                B.Type(Lanes[I],42,Y,17,Paper);
                B.Type(Channel(A.Channel+1),122,Y,17,Teal,true);
                B.Type(A.Reverse?TEXT("反向"):TEXT("正向"),225,Y,17,Paper);
                B.Type(FString::Printf(TEXT("%+.2f    %+.2f    %+.2f"),A.Low,A.Middle,A.High),335,Y,15,Mist,true);
            }
        }
        else
        {
            B.Type(TEXT("原始输入"),40,330,16,Mist);
            const int Found=T.Found>=0?T.Found:T.Probe;
            if(Found>=0)B.Type(FString::Printf(TEXT("CH %02d"),Found+1),524,330,17,Orange,true,true);
            Bars(B,R,42,365,265,20,Orange);
        }
    }
    else
    {
        const int Count=Menu.Page==4?4:3;
        const float RCSubtabSpan=SubWidth*3/Count;
        for(int I=0;I<Count;I++)
        {
            const bool Active=I==(Menu.Page==4?R.RadioPage:R.PhysicsPage);
            const float X=SubLeft+I*RCSubtabSpan;
            B.Box(X,107,RCSubtabSpan-5,43,Active?On:Lake);
            B.Type(Subnames[Menu.Page==4?(I==3?6:I):I+3],X+RCSubtabSpan*.5f-2,128,17,Active?Accent:Mist,false,true);
            if(Active)B.Box(X+35,148,RCSubtabSpan-75,2,Accent);
        }
        for(int J=0;J<6;J++)
        {
            const auto Field=DisplayEntry(D,10*Action+J);
            const int Slot=10*Action+J;
            const auto Y=Start+J*RowH;
            const bool Select=Menu.Row==J;
            if(Select)
            {
                B.Box(SubLeft,Y-24,Edge-SubLeft,48,On);B.Box(SubLeft,Y-24,3,48,Accent);
            }
            else B.Box(SubLeft,Y+26,Edge-SubLeft,1,Grid);
            const auto Ink=Select?Accent:Paper;
            B.Type(Field.Title,SubLeft+16,Y,18,Paper);
            const auto Str=Value(D,Slot);
            if(Field.Kind==EKind::Slider)
            {
                const float F=FMath::Clamp((Level(D,Slot)-Field.Min)/(Field.Max-Field.Min),0.f,1.f);
                B.Box(Track,Y-1.5f,End-Track,3,Grid);B.Box(Track,Y-1.5f,(End-Track)*F,3,Accent);
                B.Box(Track+(End-Track)*F-2.5f,Y-7,5,14,Accent);
                B.Type(Str,551,Y,16,Ink,false,true);
            }
            else if(Field.Kind==EKind::Action)
            {
                B.Box(340,Y-17,250,34,Select?Accent:Grid);
                B.Type(Str,465,Y,16,Select?Lake:Paper,false,true);
            }
            else
            {
                const bool Mapping=Field.Kind==EKind::Bind;
                const float X=Mapping?364:430,Distance=Mapping?76:145;
                B.Type(Str,X,Y,Str.Len()>12?15:17,Ink,false,true);
                for(float Dir:{-1.f,1.f})
                {
                    const float DX=X+Dir*Distance;
                    B.Line(DX,Y,DX-Dir*5,Y-5,1.6f,Mist);B.Line(DX,Y,DX-Dir*5,Y+5,1.6f,Mist);
                }
                if(Mapping)
                {
                    if(Action==6)
                    {
                        const bool Listening=R.LearnSwitch==J;
                        B.Box(486,Y-16,104,32,Listening?Orange:Lake);
                        B.Type(Listening?TEXT("等待拨动"):TEXT("识别"),538,Y,16,Listening?Lake:Teal,false,true);
                        continue;
                    }
                    const bool Rev=R.Map.Axes[J].Reverse;
                    B.Box(486,Y-16,104,32,Rev?Paint(0x533626):Lake);
                    B.Type(Rev?TEXT("反向"):TEXT("正向"),538,Y,16,Rev?Orange:Teal,false,true);
                }
            }
        }
        if(R.LearnSwitch>=0)
            B.Type(FString::Printf(TEXT("请拨动开关    ·    %.0f 秒后取消"),R.LearnTime),43,509,16,Orange);
        else B.Type(R.Notice>0?R.Message:FString(DisplayEntry(D,10*Action+Menu.Row).Tip),43,509,16,R.Notice>0?Orange:Accent);
    }
    B.Box(629,111,1,414,Grid);
    if(Action<3||Action==6)
    {
        Dot(B,665,127,4.5,Show);
        B.Type(DeviceTitle(R),681,127,DeviceTitle(R).Len()>14?14:17,Paper);
        B.Type(R.VirtualInput()?TEXT("SIM"):!R.Connected()?TEXT("OFFLINE"):R.Active()?TEXT("RC   ON"):TEXT("MONITOR"),988,127,15,Show,true,true);
        if(Action==6)SwitchScope(B,R,Accent);
        else if(Action==2)RateGraph(B,D,Accent);
        else Pair(B,R,Accent);
    }
    else
    {
        B.Type(TEXT("Z / X    子页     ·     Q / E    主菜单"),654,127,15,Mist);
        if(Action==4)Weather(B,D,Accent);else MotorScope(B,D,Accent,Action==5);
    }
}

void AMinagiOSD::DrawTransmitter(const AMinagiPilot& D,float Unit,float W,float H)
{
    using namespace MinagiRCMenu;
    const auto& R=D.Rx;
    const MinagiDeck::FBrush B{*this,*Canvas,Sans.Get(),Mono.Get(),Unit,0,0};
    const auto C=D.bSports?Orange:Teal;
    if(!R.Flying())
    {
        const float X=W*.5f,Y=H*.5f-124;
        B.Box(X-310,Y-46,620,99,Paint(0x06151a,.88f));
        B.Box(X-310,Y-46,4,99,C);
        const bool Resume=R.Phase==ERadioPhase::Resume;
        const bool Raise=R.Phase==ERadioPhase::Advance;
        const auto Prompt=Raise?
            (D.bOnRoad?FString::Printf(TEXT("平稳推油门至 %.0f%% 起飞"),FMath::CeilToFloat(D.LiftAt()*100)):
                FString::Printf(TEXT("推油门至 %.0f%% 接管"),R.Hover(D.Volts(),D.bSports)*100)):
            Resume?FString::Printf(TEXT("请将油门对回 %.0f%%，其他轴回中"),R.Takeover*100):
            !D.bWing&&R.Map.Assisted(D.bSports)?FString(TEXT("油门推到 50%，其他轴回中")):
            R.Map.Spring?FString(TEXT("双杆回中，准备接管")):FString(TEXT("油门收至底部 0%，其他轴回中"));
        B.Type(Prompt,X-284,Y-17,20,Paper);
        B.Type(FString::Printf(TEXT("THR  %03d%%"),FMath::RoundToInt(R.Live[0]*100)),X+206,Y-17,18,C,true,true);
        B.Type(R.VirtualInput()?(Raise?(D.bOnRoad?TEXT("按 W 增加油门起飞    ·    U 交还键鼠"):TEXT("按空格给悬停油门    ·    U 返回原版键鼠")):TEXT("Ctrl 降到底    ·    W / S 调节油门    ·    U 交还键鼠")):
            TEXT("I  检查输入      U  交还键鼠      当前保持位置"),X-284,Y+19,16,Mist);
        B.Box(X-290,Y+43,580,2,Grid);B.Box(X-290,Y+43,580*R.Live[0],2,C);
    }
    if(!D.bShowOSD||!R.Setup.Overlay)return;
    const float X=156,Y=H-174;
    B.Box(X-106,Y-61,214,118,Paint(0x06161b,.57f));
    Stick(B,X-50,Y-9,32,R.Live[1],R.Live[0]*2-1,C,true);
    Stick(B,X+52,Y-9,32,R.Live[3],R.Live[2],C,true);
    B.Type(FString::Printf(TEXT("%s   THR  %03d%%"),R.VirtualInput()?TEXT("SIM"):R.TestSignal()?TEXT("TEST"):TEXT("RC2"),FMath::RoundToInt(R.Live[0]*100)),X,Y+39,15,Paper,true,true);
    const auto A=D.bWing?D.Wing.AirWind:R.Plant.AirWind;
    if(R.Flying()&&A.Length()>.015)
    {
        const float DX=W-181,DY=H-163;
        B.Box(DX-68,DY-19,192,38,Paint(0x06161b,.56f));
        const float T=FMath::Atan2(float(A.Y),float(A.X))-D.Heading*PI/180.f-PI*.5f;
        const float U=FMath::Cos(T),V=FMath::Sin(T),CX=DX-44;
        B.Line(CX-U*11,DY-V*11,CX+U*11,DY+V*11,2.1,C);
        for(int J:{-1,1})B.Line(CX+U*11,DY+V*11,CX+2*U+6*V*J,DY+2*V-6*U*J,2.1,C);
        B.Type(FString::Printf(TEXT("WIND %.1f m/s"),A.Length()),DX+45,DY,16,Paper,true,true);
    }
}

