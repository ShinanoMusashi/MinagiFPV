#include "MinagiPilot.h"
#include "Engine/Texture2D.h"
#include "Camera/CameraComponent.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace MinagiDeck
{
constexpr float Width=1088,Height=652,Top=164,Gap=59,Left=37,Right=604;
constexpr int TabBase=20,Play=30,RestartAction=31,Lake=32,Save=33,Exit=34;
constexpr float Buttons[]={37,239,432,662,889,1061};
constexpr int Rows[]={6,6,5,6};
constexpr int Practice[]={10,11,12,13,3,2};
constexpr int TabCount=7;
constexpr float TabsAt=261,TabSpan=90;
constexpr float SliderStart=344,SliderEnd=486;
enum class EAdjust {Switch,Scale,Mode};
struct FOption
{
    const TCHAR* Name;
    const TCHAR* Help;
    EAdjust Style=EAdjust::Switch;
    float Low=0, High=1, Step=1;
};
const FOption Options[][6]={
    {
        {TEXT("飞行模式"),TEXT("P  随时切换，飞行位置和速度会保留"),EAdjust::Mode},
        {TEXT("前进方向"),TEXT("M  跟随机头俯冲，或沿水平面前进")},
        {TEXT("撞击处理"),TEXT("练习时可选滑行，保留碰撞并避免炸机")},
        {TEXT("自动复飞"),TEXT("落稳 2.5 秒后返回上次起飞点")},
        {TEXT("滚转速率"),TEXT("Sports 手动滚转和特技的转动速度"),EAdjust::Scale,240,600,30},
        {TEXT("鼠标灵敏度"),TEXT("同时调整转向与俯仰的响应"),EAdjust::Scale,.5f,1.8f,.05f}
    },
    {
        {TEXT("水平视野"),TEXT("广角更有速度感，窄视野更适合看远景"),EAdjust::Scale,90,120,2},
        {TEXT("飞行仪表"),TEXT("H  显示航向、速度、高度和姿态")},
        {TEXT("图传质感"),TEXT("F  轻微噪点、暗角与边缘色散")},
        {TEXT("电机遥测"),TEXT("T  显示每组电机的电流、功率和转速")},
        {TEXT("桨下气流"),TEXT("J  低空时带动草叶和水面")},
        {TEXT("动作提示"),TEXT("在仪表下方显示特技名称和按键")}
    },
    {
        {TEXT("总音量"),TEXT("整体调整游戏内的音量"),EAdjust::Scale,0,1,.05f},
        {TEXT("电机与撞击"),TEXT("V  单独静音     - / +  调节音量"),EAdjust::Scale,0,1,.05f},
        {TEXT("湖岸与树林"),TEXT("N  单独静音     [ / ]  调节音量"),EAdjust::Scale,0,1,.05f},
        {TEXT("背景音乐"),TEXT("B  单独静音     , / .  调节音量"),EAdjust::Scale,0,1,.05f},
        {TEXT("全部静音"),TEXT("0  切换静音，保留各声部的音量")},
        {TEXT(""),TEXT("")}
    },
    {
        {TEXT("湖上空域"),TEXT("前方开阔，适合连续翻滚、倒飞和回正")},
        {TEXT("鸟居前水面"),TEXT("保持低空前进，用 Shift + Space 拔地拉升")},
        {TEXT("正对老樟树"),TEXT("前方约 13 米是树干，按 R 可重复尝试")},
        {TEXT("东站台电杆"),TEXT("前方约 10 米是电杆，可练习高速避障")},
        {TEXT("湖心回望"),TEXT("从 3.8 米高度向车站飞行，可练习下降")},
        {TEXT("候车室正门"),TEXT("恢复最初的机位，穿过半开的门飞向鸟居")}
    }
};
int Hit(float X,float Y)
{
    if(Y>=15&&Y<=92&&X>=TabsAt&&X<TabsAt+TabSpan*TabCount)return TabBase+int((X-TabsAt)/TabSpan);
    if(Y>=Top-Gap*.5f&&Y<Top+5.5f*Gap&&X>=Left&&X<=Right)return int((Y-Top)/Gap+.5f);
    if(Y>=561&&Y<=618)
        for(int I=0;I<5;++I)if(X>=Buttons[I]&&X<Buttons[I+1]-10)return Play+I;
    return -1;
}
FString Path(bool Test,bool Climate=false)
{
    if(Climate)return FPaths::ProjectSavedDir()/TEXT("ProofWeather26.ini");
    return FPaths::ProjectSavedDir()/(Test?TEXT("ProofPilot24.ini"):TEXT("MinagiPilot.ini"));
}
}

bool AMinagiPilot::SavePreferences() const
{
    FString Data=TEXT("[Minagi.24]\n");
    auto Store=[&](const TCHAR* Key,float V){Data+=FString::Printf(TEXT("%s=%.4f\n"),Key,V);};
    Store(TEXT("Sports"),bSports);Store(TEXT("NormalDive"),bSports?bOtherCourse:bCourse);
    Store(TEXT("SportsDive"),bSports?bCourse:bOtherCourse);
    Store(TEXT("Crash"),bBreakOnHit);Store(TEXT("Restart"),bAutoReset);
    Store(TEXT("Roll"),RollLimit);Store(TEXT("Mouse"),StickScale);
    Store(TEXT("Fov"),ViewFov);Store(TEXT("Overlay"),bShowOSD);Store(TEXT("Feed"),bFiltered);
    Store(TEXT("Telemetry"),bMotors);Store(TEXT("Air"),bWash);Store(TEXT("Hints"),bHints);
    Store(TEXT("Master"),Master);Store(TEXT("Motor"),Level);Store(TEXT("Ambience"),Ambience);Store(TEXT("Music"),Music);
    Store(TEXT("Silence"),bHush);Store(TEXT("MuteProp"),bMuted);Store(TEXT("MuteBed"),bNoNature);Store(TEXT("MuteSong"),bNoMusic);
    Store(TEXT("WeatherSet"),Atmos.Weather);Store(TEXT("DayPart"),Atmos.Hour);
    Store(TEXT("FallDensity"),Atmos.Amount);Store(TEXT("LensDrops"),Atmos.Glass);
    Store(TEXT("SunGlare"),Atmos.Glare);Store(TEXT("Motes"),Atmos.Fireflies);Store(TEXT("RainVolume"),Atmos.RainGain);
    const FString Dest=MinagiDeck::Path(bSportTest||bRadioCheck,bClimateTest);
    if(!bClimateTest&&!StoreSetup())return false;
    return FFileHelper::SaveStringToFile(Data,*(Dest+TEXT(".new")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
        &&IFileManager::Get().Move(*Dest,*(Dest+TEXT(".new")),true);
}
void AMinagiPilot::ReadPreferences()
{
    FString Data;
    if(!FFileHelper::LoadFileToString(Data,*MinagiDeck::Path(bSportTest||bRadioCheck,bClimateTest))||!Data.StartsWith(TEXT("[Minagi.24]")))return;
    auto Read=[&](const TCHAR* Key,float V,float Lo=0.f,float Hi=1.f)
    {
        float U=V;
        if(FParse::Value(*Data,Key,U)&&FMath::IsFinite(U))return FMath::Clamp(U,Lo,Hi);
        return V;
    };
    Atmos.Weather=FMath::RoundToInt(Read(TEXT("WeatherSet="),0,0,2));
    Atmos.Hour=FMath::RoundToInt(Read(TEXT("DayPart="),0,0,2));
    Atmos.Amount=Read(TEXT("FallDensity="),1,0,1.5f);
    Atmos.Glass=Read(TEXT("LensDrops="),1,0,1.5f);
    Atmos.Glare=Read(TEXT("SunGlare="),1,0,1.5f);
    Atmos.Fireflies=Read(TEXT("Motes="),1,0,1.5f);
    Atmos.RainGain=Read(TEXT("RainVolume="),.74f);
    bSports=Read(TEXT("Sports="),bSports)>.5f;
    const bool LevelDive=Read(TEXT("NormalDive="),0.f)>.5f;
    const bool SportDive=Read(TEXT("SportsDive="),1.f)>.5f;
    bCourse=bSports?SportDive:LevelDive;bOtherCourse=bSports?LevelDive:SportDive;
    bBreakOnHit=Read(TEXT("Crash="),bBreakOnHit)>.5f;
    bAutoReset=Read(TEXT("Restart="),bAutoReset)>.5f;
    RollLimit=Read(TEXT("Roll="),RollLimit,240,600);StickScale=Read(TEXT("Mouse="),StickScale,.5f,1.8f);
    ViewFov=Read(TEXT("Fov="),ViewFov,90,120);
    bShowOSD=Read(TEXT("Overlay="),bShowOSD)>.5f;bFiltered=Read(TEXT("Feed="),bFiltered)>.5f;
    bMotors=Read(TEXT("Telemetry="),bMotors)>.5f;bWash=Read(TEXT("Air="),bWash)>.5f;bHints=Read(TEXT("Hints="),bHints)>.5f;
    Master=Read(TEXT("Master="),Master);Level=Read(TEXT("Motor="),Level);
    Ambience=Read(TEXT("Ambience="),Ambience);Music=Read(TEXT("Music="),Music);
    bHush=Read(TEXT("Silence="),bHush)>.5f;bMuted=Read(TEXT("MuteProp="),bMuted)>.5f;
    bNoNature=Read(TEXT("MuteBed="),bNoNature)>.5f;bNoMusic=Read(TEXT("MuteSong="),bNoMusic)>.5f;
}

void AMinagiPilot::ShowMenu(APlayerController* PC,bool bOpen)
{
    bGuide=bOpen;
    bSkipMouse=true;
    Desk.Hover=Desk.Hold=-1;
    Desk.Repeat=Desk.Confirm=Desk.SaveTime=0;
    Desk.PrevDirection=0;
    Desk.Cursor=FVector2D(-1,-1);
    PC->bShowMouseCursor=bOpen;
    if(bOpen)
    {
        // A held strafe key should not select a mode on entry.
        Desk.PrevDirection=int(PC->IsInputKeyDown(EKeys::D)||PC->IsInputKeyDown(EKeys::Right))-
                           int(PC->IsInputKeyDown(EKeys::A)||PC->IsInputKeyDown(EKeys::Left));
        Desk.Repeat=.42f;
        PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
            .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        Desk.Page=Desk.Row=0;
    }
    else
    {
        Rx.Teach={};Rx.DragStick=-1;Rx.LearnSwitch=-1;
        RadioGuard();
        PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    }
}


void AMinagiPilot::Command(APlayerController* PC,int Id,int Direction,float Mouse)
{
    using namespace MinagiDeck;
    if(Id!=Exit)Desk.Confirm=0;
    Desk.SaveTime=0;
    if(Id>=TabBase&&Id<TabBase+TabCount){RadioSelectPage(Id-TabBase);return;}
    switch(Id)
    {
        case Play: ShowMenu(PC,false);return;
        case RestartAction: ShowMenu(PC,false);ResetFlight(Spot);return;
        case Lake: ShowMenu(PC,false);ResetFlight(10);return;
        case Save: Desk.Saved=SavePreferences();Desk.SaveTime=1.8f;return;
        case Exit:
            if(Desk.Confirm>0)UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
            else Desk.Confirm=2.6f;
            return;
    }
    if(Desk.Page>=4||Id<0||Id>=Rows[Desk.Page])return;
    Desk.Row=Id;
    if(Desk.Page==3)
    {
        ShowMenu(PC,false);
        ResetFlight(Practice[Id]);
        return;
    }
    const auto& Entry=Options[Desk.Page][Id];
    auto Slide=[&](float& V)
    {
        if(Mouse>=0)
        {
            const float T=FMath::Clamp((Mouse-SliderStart)/(SliderEnd-SliderStart),0.f,1.f);
            V=Entry.Low+Entry.Step*FMath::RoundToFloat((Entry.High-Entry.Low)*T/Entry.Step);
        }
        else V+=Direction*Entry.Step;
        V=FMath::Clamp(V,Entry.Low,Entry.High);
    };
    switch(10*Desk.Page+Id)
    {
        case 0:SetSport(Mouse>=315?Mouse>=457:!bSports);break;
        case 1:bCourse=!bCourse;break;
        case 2:bBreakOnHit=!bBreakOnHit;break;
        case 3:bAutoReset=!bAutoReset;break;
        case 4:Slide(RollLimit);break;
        case 5:Slide(StickScale);break;
        case 10:Slide(ViewFov);if(Cam->FieldOfView!=ViewFov){Cam->SetFieldOfView(ViewFov);UpdateMirror(0,true);}break;
        case 11:bShowOSD=!bShowOSD;break;
        case 12:bFiltered=!bFiltered;ApplyLink();break;
        case 13:bMotors=!bMotors;break;
        case 14:bWash=!bWash;break;
        case 15:bHints=!bHints;HintTime=0;break;
        case 20:Slide(Master);break;
        case 21:Slide(Level);bMuted=false;break;
        case 22:Slide(Ambience);bNoNature=false;break;
        case 23:Slide(Music);bNoMusic=false;break;
        case 24:bHush=!bHush;break;
    }
}
void AMinagiPilot::ReadMenu(APlayerController* PC,float Dt)
{
    using namespace MinagiDeck;
    Desk.Confirm=FMath::Max(0.f,Desk.Confirm-Dt);
    Desk.SaveTime=FMath::Max(0.f,Desk.SaveTime-Dt);
    auto Tap=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    auto Down=[PC](FKey Key){return PC->IsInputKeyDown(Key);};
    int32 W=0,H=0;PC->GetViewportSize(W,H);
    float X=0,Y=0;
    const float Scale=FMath::Min(W/1440.f,H/810.f);
    bool InView=Scale>0&&PC->GetMousePosition(X,Y);
    if(bSportTest||bRadioCheck||bClimateTest)
    {
        // Only the deterministic take overrides the pointer. No OS cursor warp.
        InView=Scale>0&&TrialCursor.X>=0;
        X=.5f*W+(TrialCursor.X-.5f*Width)*Scale;
        Y=.5f*H+(TrialCursor.Y-.5f*Height)*Scale;
    }
    if(Desk.Page==6)
    {
        WeatherMenu(PC,Dt,(X-.5f*W)/FMath::Max(.001f,Scale)+.5f*Width,(Y-.5f*H)/FMath::Max(.001f,Scale)+.5f*Height,InView);return;
    }
    if(Desk.Page>=4)
    {
        RadioPage(PC,Dt,(X-.5f*W)/FMath::Max(.001f,Scale)+.5f*Width,(Y-.5f*H)/FMath::Max(.001f,Scale)+.5f*Height,InView);
        return;
    }
    if(InView)
    {
        X=(X-.5f*W)/Scale+.5f*Width;
        Y=(Y-.5f*H)/Scale+.5f*Height;
        int Id=Hit(X,Y);
        if(Id>=Rows[Desk.Page]&&Id<TabBase)Id=-1;
        const FVector2D P(X,Y);
        if(!P.Equals(Desk.Cursor,.4))
        {
            if(Desk.Cursor.X!=-1&&Id>=0&&Id<TabBase)Desk.Row=Id;
            Desk.Cursor=P;
            Desk.Hover=Id;
        }
        if(Tap(EKeys::LeftMouseButton)&&Id>=0)
        {
            if(Id<TabBase&&Options[Desk.Page][Id].Style==EAdjust::Scale)
            {
                Desk.Row=Id;
                if(X>=SliderStart-11&&X<=SliderEnd+11){Desk.Hold=Id;Command(PC,Id,0,X);}
                else if(X>=SliderEnd+11)Command(PC,Id,1);
                return;
            }
            Command(PC,Id,1,X);return;
        }
        if(Desk.Hold>=0&&Down(EKeys::LeftMouseButton))
        {
            Desk.Row=Desk.Hold;Command(PC,Desk.Hold,0,FMath::Max(0.f,X));return;
        }
    }
    else Desk.Hover=-1;
    Desk.Hold=-1;
    if(Tap(EKeys::P)){SetSport(!bSports);if(Desk.Page!=3)Desk.Page=Desk.Row=0;Desk.SaveTime=Desk.Confirm=0;return;}
    if(Tap(EKeys::K)){Command(PC,Save,0);return;}
    if(Tap(EKeys::R)){Command(PC,RestartAction,0);return;}
    if(Tap(EKeys::L)){Command(PC,Lake,0);return;}
    if(Tap(EKeys::BackSpace)){Command(PC,Exit,0);return;}
    if(Tap(EKeys::Q)||Tap(EKeys::E)){Command(PC,TabBase+(Desk.Page+(Tap(EKeys::Q)?TabCount-1:1))%TabCount,0);return;}
    const int Delta=int(Tap(EKeys::S)||Tap(EKeys::Down))-int(Tap(EKeys::W)||Tap(EKeys::Up));
    if(Delta){Desk.Row=(Desk.Row+Rows[Desk.Page]+Delta)%Rows[Desk.Page];Desk.Hover=-1;Desk.Confirm=0;}
    if(Tap(EKeys::Enter)||Tap(EKeys::SpaceBar)){Command(PC,Desk.Row,1);return;}
    if(Desk.Page==3)return;
    const int Nudge=int(Down(EKeys::D)||Down(EKeys::Right)||Tap(EKeys::MouseScrollUp))-
                    int(Down(EKeys::A)||Down(EKeys::Left)||Tap(EKeys::MouseScrollDown));
    if(Nudge!=Desk.PrevDirection)
    {
        Desk.Repeat=.37f;
        if(Nudge)Command(PC,Desk.Row,Nudge);
    }
    else if(Nudge&&Options[Desk.Page][Desk.Row].Style==EAdjust::Scale&&(Desk.Repeat-=Dt)<=0)
    {
        Desk.Repeat=.076f;
        Command(PC,Desk.Row,Nudge);
    }
    Desk.PrevDirection=Nudge;
}


namespace MinagiDeck
{
FLinearColor Paint(uint32 RGB,float Opacity=1)
{
    FLinearColor Color=FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
    Color.A=Opacity;
    return Color;
}
struct FBrush
{
    AHUD& Hud;
    UCanvas& Paper;
    UFont* Body;
    UFont* Mono;
    float Scale,U,V;
    void Box(float X,float Y,float SX,float SY,FLinearColor C) const
    {
        Hud.DrawRect(C,(X+U)*Scale,(Y+V)*Scale,SX*Scale,SY*Scale);
    }
    void Line(float X,float Y,float X1,float Y1,float Thick,FLinearColor C) const
    {
        Hud.DrawLine((X+U)*Scale,(Y+V)*Scale,(X1+U)*Scale,(Y1+V)*Scale,C,Thick*Scale);
    }
    void Type(const FString& What,float X,float Y,float Size,FLinearColor Color,bool Fixed=false,bool Middle=false) const
    {
        FSlateFontInfo Face(Fixed?Mono:Body,FMath::Max(8,FMath::RoundToInt(Size*Scale*.75f)));
        FCanvasTextItem T(FVector2D(FMath::RoundToFloat((X+U)*Scale),FMath::RoundToFloat((Y+V)*Scale)),FText::FromString(What),Face,Color);
        T.bCentreX=Middle;
        T.bCentreY=true;
        Paper.DrawItem(T);
    }
    void Ring(float X,float Y,float R,float Thick,FLinearColor C,int Count=22) const
    {
        for(int I=0;I<Count;++I)
        {
            const float A=2.f*PI*I/Count,B=2.f*PI*(I+1)/Count;
            Line(X+R*FMath::Cos(A),Y+R*FMath::Sin(A),X+R*FMath::Cos(B),Y+R*FMath::Sin(B),Thick,C);
        }
    }
};
const TCHAR* Object(EMinagiSurface Material)
{
    switch(Material)
    {
        case EMinagiSurface::Tree:return TEXT("树木");
        case EMinagiSurface::Pole:return TEXT("电线杆");
        case EMinagiSurface::Line:return TEXT("架空线");
        case EMinagiSurface::Rock:return TEXT("岩石");
        case EMinagiSurface::Gate:return TEXT("鸟居");
        case EMinagiSurface::Lake:return TEXT("湖面");
        default:return TEXT("建筑与地面");
    }
}
}

void AMinagiOSD::DrawAlerts(const AMinagiPilot& D,float Unit,float W,float H)
{
    using namespace MinagiDeck;
    const FBrush B{*this,*Canvas,Sans.Get(),Mono.Get(),Unit,W*.5f,H*.5f};
    const auto& Crash=D.Fall;
    if(D.HitTime>0)
    {
        const float Fade=D.HitTime/.19f*D.HitSize;
        const auto C=Paint(Crash.Material==EMinagiSurface::Lake?0x82dfeb:0xfca77b);
        for(int J=0;J<12;++J)
        {
            const float A=J*.009f;
            FLinearColor Bar=C;Bar.A=Fade*(.36f-J*.029f);
            B.Box(-W*.5f,-H*.5f+A*H,W,.009f*H,Bar);
            B.Box(-W*.5f,H*(.491f-A),W,.009f*H,Bar);
        }
    }
    if(!Crash.Active())
    {
        if(!D.bHints||D.HintTime<=0||D.bMotors||!D.bShowOSD)return;
        const TCHAR* Keys=TEXT("");const TCHAR* Label=TEXT("");
        using Hints=EMinagiHint;
        switch(D.Hint)
        {
            case Hints::Practice:Keys=TEXT("L");Label=TEXT("湖上练习");break;
            case Hints::Roll:Keys=TEXT("Z");Label=TEXT("整圈滚转");break;
            case Hints::RollLeft:Keys=TEXT("A + Z");Label=TEXT("向左滚转");break;
            case Hints::Flip:Keys=TEXT("G");Label=TEXT("后空翻");break;
            case Hints::Invert:Keys=TEXT("X");Label=TEXT("半滚倒飞");break;
            case Hints::Upright:Keys=TEXT("X");Label=TEXT("退出倒飞");break;
            case Hints::Inverted:Keys=TEXT("W");Label=TEXT("倒飞前进");break;
            case Hints::Left:Keys=TEXT("Q");Label=TEXT("手动左滚");break;
            case Hints::Right:Keys=TEXT("E");Label=TEXT("手动右滚");break;
            case Hints::Level:Keys=TEXT("C");Label=TEXT("回正刹停");break;
            case Hints::Punch:Keys=TEXT("SHIFT + SPACE");Label=TEXT("拔地拉升");break;
            case Hints::Rush:Keys=TEXT("SHIFT + W");Label=TEXT("加速前进");break;
            case Hints::Dive:Keys=TEXT("CTRL");Label=TEXT("快速下降");break;
            case Hints::Cruise:Keys=TEXT("W");Label=TEXT("前进");break;
            default:return;
        }
        const float A=FMath::Min(1.f,D.HintTime*8.f);
        const float Mid=H*.5f-163.f;
        const float Span=FMath::Max(54.f,27.f+10.5f*FCString::Strlen(Keys));
        const float LeftEdge=-.5f*(Span+116);
        B.Box(LeftEdge,Mid-21,Span,42,Paint(D.bSports?0xffbb71:0x94e0c6,A*.96f));
        B.Box(LeftEdge+Span,Mid-21,116,42,Paint(0x0b1b20,A*.86f));
        B.Type(Keys,LeftEdge+Span*.5f,Mid,17,Paint(0x0b1b20,A),true,true);
        B.Type(Label,LeftEdge+Span+58,Mid,18,Paint(0xf0f3ee,A),false,true);
        return;
    }
    const bool Wet=Crash.Phase==EMinagiPhase::Water;
    const auto Accent=Paint(Wet?0x7dd9e5:0xffac80);
    const auto White=Paint(0xf0f3ee);
    const float Base=H*.5f-161;
    B.Box(-244,Base-35,488,70,Paint(0x09181d,.88f));
    B.Box(-244,Base-35,4,70,Accent);
    B.Type(Wet?TEXT("落水"):Crash.Stopped()?TEXT("已坠机"):TEXT("失控"),-220,Base,21,Accent);
    B.Type(FString::Printf(TEXT("%s   /   %.1f km/h"),Object(Crash.Material),Crash.Speed),-136,Base-14,17,White);
    B.Type(TEXT("R  复飞      TAB  飞行设置"),-136,Base+13,15,Paint(0xc5d0cb));
    if(D.bAutoReset&&Crash.Stopped())
        B.Type(FString::Printf(TEXT("%.1f s"),FMath::Max(.0f,2.5f-Crash.Stationary)),184,Base,20,Accent,true,true);
    else
    {
        B.Ring(194,Base,16,1.5f,Accent);
        B.Box(192.7f,Base-9,2.6f,11,Accent);
        B.Box(192.7f,Base+6,2.6f,2.6f,Accent);
    }
}


// Small profile drawing in the flight manual. The line is an illustration,
// separate from the moving horizon shown by the in-flight telemetry.
namespace MinagiDeck
{
void Sketch(const FBrush& B,bool Sport,FLinearColor Accent)
{
    const auto Water=Paint(0x41595a),Fog=Paint(0x30484a),Trim=Paint(0x8eaba8);
    for(int I=0;I<2;++I)
    {
        float Last=0;
        for(int J=0;J<=126;++J)
        {
            const float T=J*.056f+I*1.7f;
            const float H=194+13*I+FMath::Sin(T-.55f)*12+6*FMath::Sin(T*2.9f)+
                FMath::Cos(T*7)*1.8f+FMath::Sin(T*17)*1.24f;
            if(J)B.Line(662+(J-1)*3,Last,662+J*3,H,I?1.6f:1.2f,I?Water:Fog);
            Last=H;
        }
    }
    B.Line(662,226,1040,226,1.1f,Water);
    for(int I=0;I<13;++I)B.Box(683+(I*97)%297,231+5*(I%3),10+(I%4)*9,1,Water);
    B.Line(685,198,694,200,3,Trim);
    B.Line(694,200,731,200,3,Trim);
    B.Line(731,200,740,198,3,Trim);
    B.Box(690,207,45,2,Trim);
    B.Line(698,199,696,226,2.6f,Trim);
    B.Line(727,199,729,226,2.6f,Trim);
    B.Box(711,201,3,7,Trim);
    B.Box(694,234,9,1,Trim);B.Box(721,231,7,1,Trim);
    // Smooth trajectory and a four-rotor silhouette at its leading edge.
    float X0=0,Y0=0;
    for(int J=0;J<=112;++J)
    {
        const float T=J/112.f;
        const float A=T*2.f*PI;
        const float X=670+295*T+(Sport?75*FMath::Sin(A):0);
        const float Y=165-19*T+(Sport?35*FMath::Cos(A):-10*FMath::Sin(A));
        if(J>0&&J%4!=0)B.Line(X0,Y0,X,Y,1.7f,Accent);
        X0=X;Y0=Y;
    }
    const float Tilt=Sport?-.45f:-.08f;
    auto Arm=[&](float X,float Y)
    {
        return FVector2D(989+X*FMath::Cos(Tilt)-Y*FMath::Sin(Tilt),Y0+X*FMath::Sin(Tilt)+Y*FMath::Cos(Tilt));
    };
    for(float S:{-1.f,1.f})for(float T:{-1.f,1.f})
    {
        const FVector2D P=Arm(S*13,T*12);
        B.Line(989,Y0,P.X,P.Y,3,Accent);
        B.Ring(P.X,P.Y,9,1.6f,Accent,18);
        B.Box(P.X-1.5f,P.Y-1.5f,3,3,Accent);
    }
    B.Ring(989,Y0,5,3,Accent);
}
}

void AMinagiOSD::DrawPanel(const AMinagiPilot& D,float Unit,float W,float H)
{
    using namespace MinagiDeck;
    const auto& Menu=D.Desk;
    const FBrush B{*this,*Canvas,Sans.Get(),Mono.Get(),Unit,(W-Width)*.5f,(H-Height)*.5f};
    const auto Dim=Paint(0x97b0ad),White=Paint(0xeef3ed),Flat=Paint(0x0b1b20),Line=Paint(0x34494b);
    const auto Accent=Paint(D.bSports?0xffbb71:0x94e0c6),On=Paint(D.bSports?0x3b3026:0x1b3837);
    DrawRect(Paint(0x061016,.48f),0,0,Canvas->SizeX,Canvas->SizeY);
    B.Box(0,6,Width,Height,Paint(0x000000,.27f));
    B.Box(0,0,Width,Height,Paint(0x0b1b20,.956f));
    B.Box(0,0,Width,91,Paint(0x15282c,.93f));
    B.Box(0,90,Width,1,Line);
    B.Box(0,0,5,91,Accent);
    // Station mark: a torii above three ripples.
    B.Line(38,28,47,30,3.3f,Accent);B.Line(47,30,76,30,3.3f,Accent);B.Line(76,30,85,28,3.3f,Accent);
    B.Box(42,36,39,2.4f,Accent);B.Box(60,30,3,7,Accent);
    B.Line(50,29,48,56,3,Accent);B.Line(73,29,75,56,3,Accent);
    B.Box(39,56,45,1.6f,Accent);B.Box(45,60,27,1.4f,Accent);B.Box(54,64,25,1.4f,Accent);
    B.Type(TEXT("水凪站"),104,34,23,White);
    B.Type(TEXT("MINAGI  /  FPV"),105,60,13,Dim,true);
    const TCHAR* Names[]={TEXT("飞行"),TEXT("画面"),TEXT("声音"),TEXT("练习"),TEXT("遥控器"),TEXT("物理"),TEXT("天气")};
    for(int J=0;J<TabCount;++J)
    {
        const float X=TabsAt+TabSpan*J;
        const bool Active=Menu.Page==J;
        if(Menu.Hover==TabBase+J)B.Box(X,1,TabSpan-1,88,Paint(0xffffff,.05f));
        B.Type(Names[J],X+TabSpan*.5f,45,20,Active?Accent:White,false,true);
        if(Active)B.Box(X+18,87,TabSpan-36,4,Accent);
    }
    B.Box(912,38,4,15,Accent);B.Box(921,38,4,15,Accent);
    B.Type(TEXT("已暂停"),938,45,17,White);
    B.Type(FString::Printf(TEXT("%02d"),D.Spot),1023,45,16,Dim,true);
    if(Menu.Page==6)DrawClimate(D,Unit,W,H);
    else if(Menu.Page>=4)DrawRadioMenu(D,Unit,W,H);
    else
    {
    B.Type(TEXT("Q / E   切换页面"),Left+4,114,14,Dim);
    B.Type(Menu.Page==3?TEXT("W / S   选择    ENTER   起飞"):TEXT("W / S   选择       A / D   调整"),380,114,14,Dim);
    for(int J=0;J<Rows[Menu.Page];++J)
    {
        const float Y=Top+Gap*J;
        const bool Active=Menu.Row==J;
        const auto& Entry=Options[Menu.Page][J];
        const int Index=10*Menu.Page+J;
        if(Active)
        {
            B.Box(Left,Y-27,Right-Left,54,On);
            B.Box(Left,Y-27,3,54,Accent);
        }
        else B.Box(Left,Y+29,Right-Left,1,Line);
        if(Menu.Page==3)
        {
            B.Type(FString::Printf(TEXT("%02d"),Practice[J]),Left+19,Y,16,Accent,true);
            B.Type(Entry.Name,Left+67,Y,19,White);
            if(Practice[J]==D.Spot)B.Type(TEXT("当前起点"),Right-168,Y,14,Dim);
            B.Type(TEXT("起飞"),Right-84,Y,16,Active?Accent:Dim);
            B.Line(Right-39,Y,Right-22,Y,1.5f,Dim);B.Line(Right-27,Y-5,Right-22,Y,1.5f,Dim);B.Line(Right-27,Y+5,Right-22,Y,1.5f,Dim);
            continue;
        }
        const bool KBOnly=D.Rx.Active()&&(Index==1||Index==4||Index==5);
        const FString Setting=KBOnly?FString(TEXT("键鼠   ·   "))+Entry.Name:FString(Entry.Name);
        B.Type(Setting,Left+19,Y,KBOnly?17:19,White);
        if(Index==0)
        {
            B.Box(315,Y-19,280,38,Flat);
            B.Box(D.bSports?457:317,Y-17,136,34,Accent);
            B.Type(TEXT("NORMAL"),384,Y,17,!D.bSports?Flat:Dim,true,true);
            B.Type(TEXT("SPORTS"),525,Y,17,D.bSports?Flat:Dim,true,true);
            continue;
        }
        if(Entry.Style==EAdjust::Scale)
        {
            float V=0;bool Muted=false;
            switch(Index)
            {
                case 4:V=D.RollLimit;break;
                case 5:V=D.StickScale;break;
                case 10:V=D.ViewFov;break;
                case 20:V=D.Master;break;
                case 21:V=D.Level;Muted=D.bMuted;break;
                case 22:V=D.Ambience;Muted=D.bNoNature;break;
                case 23:V=D.Music;Muted=D.bNoMusic;break;
            }
            const float End=FMath::Lerp(SliderStart,SliderEnd,(V-Entry.Low)/(Entry.High-Entry.Low));
            const auto Tint=Muted||(!Active&&Index>=20&&D.bHush)?Dim:Accent;
            B.Box(SliderStart,Y-1.5f,SliderEnd-SliderStart,3,Line);
            B.Box(SliderStart,Y-1.5f,End-SliderStart,3,Tint);
            B.Box(End-2.5f,Y-7,5,14,Tint);
            const auto Value=Muted?FString(TEXT("静音")):
                Index==4?FString::Printf(TEXT("%.0f°/s"),V):Index==5?FString::Printf(TEXT("%.2fx"),V):
                Index==10?FString::Printf(TEXT("%.0f°"),V):FString::Printf(TEXT("%.0f%%"),V*100);
            B.Type(Value,551,Y,17,Active?Accent:White,false,true);
        }
        else
        {
            const TCHAR* Value=TEXT("");
            auto Toggle=[](bool bOn){return bOn?TEXT("开启"):TEXT("关闭");};
            switch(Index)
            {
                case 1:Value=D.bCourse?TEXT("跟随机头"):TEXT("保持水平");break;
                case 2:Value=D.bBreakOnHit?TEXT("炸机"):TEXT("练习滑行");break;
                case 3:Value=Toggle(D.bAutoReset);break;
                case 11:Value=Toggle(D.bShowOSD);break;
                case 12:Value=Toggle(D.bFiltered);break;
                case 13:Value=Toggle(D.bMotors);break;
                case 14:Value=Toggle(D.bWash);break;
                case 15:Value=Toggle(D.bHints);break;
                case 24:Value=Toggle(D.bHush);break;
            }
            B.Type(Value,481,Y,17,Active?Accent:White,false,true);
            for(float Sign:{-1.f,1.f})
            {
                B.Line(481+Sign*94,Y,481+Sign*89,Y-5,1.6f,Dim);
                B.Line(481+Sign*94,Y,481+Sign*89,Y+5,1.6f,Dim);
            }
        }
    }
    const bool RCHelp=D.Rx.Active()&&Menu.Page==0&&(Menu.Row==1||Menu.Row==4||Menu.Row==5);
    B.Type(RCHelp?TEXT("本项仅影响键鼠。调杆量请去「遥控器」的「灵敏度」"):Options[Menu.Page][Menu.Row].Help,Left+5,512,16,Accent);
    B.Box(631,115,1,399,Line);
    Sketch(B,D.bSports,Accent);
    B.Type(D.Rx.Active()?D.bSports?TEXT("角速率飞行"):D.Rx.Map.HoldHeight?TEXT("自稳与定高"):TEXT("自稳飞行"):D.bSports?TEXT("特技操控"):TEXT("平稳飞行"),665,274,21,Accent);
    B.Type(D.bSports?TEXT("SPORTS"):TEXT("NORMAL"),999,274,16,Accent,true,true);
    const TCHAR* SportKeys[]={TEXT("Q / E"),TEXT("Z / X"),TEXT("G"),TEXT("SHIFT + SPACE"),TEXT("C"),TEXT("P")};
    const TCHAR* SportLabels[]={TEXT("持续左滚 / 右滚"),TEXT("整圈滚转 / 半滚倒飞"),TEXT("后空翻"),TEXT("拔地拉升"),TEXT("回正并刹停"),TEXT("切换飞行模式")};
    const TCHAR* FlyKeys[]={TEXT("W A S D"),TEXT("MOUSE"),TEXT("SPACE / CTRL"),TEXT("SHIFT"),TEXT("1 - 9"),TEXT("P")};
    const TCHAR* FlyLabels[]={TEXT("前进、后退与横移"),TEXT("转向与俯仰"),TEXT("上升 / 下降"),TEXT("加速"),TEXT("切换起飞点"),TEXT("切换飞行模式")};
    for(int I=0;I<6;++I)
    {
        if(D.Rx.Active())
        {
            const TCHAR* Stick[]={TEXT("左杆上下"),TEXT("左杆左右"),TEXT("右杆上下"),TEXT("右杆左右"),TEXT("I    /    U"),TEXT("P    /    R")};
            const TCHAR* Meaning[]={D.Rx.Map.Assisted(D.bSports)?TEXT("升降 · 中位定高"):TEXT("油门 · 松油下坠"),TEXT("机头转向"),TEXT("前推低头 / 后拉抬头"),TEXT("横滚"),TEXT("调杆 / 交还键鼠"),TEXT("切换模式 / 复飞")};
            B.Type(Stick[I],666,317+I*37,16,Dim);
            B.Type(Meaning[I],841,317+I*37,17,White);
            continue;
        }
        B.Type(D.bSports?SportKeys[I]:FlyKeys[I],666,317+I*37,16,Dim,true);
        B.Type(D.bSports?SportLabels[I]:FlyLabels[I],841,317+I*37,17,White);
    }
    }
    B.Box(Left,541,Width-2*Left,1,Line);
    const TCHAR* Actions[]={TEXT("TAB   继续飞行"),TEXT("R   原点复飞"),TEXT("L   湖上练习"),
        Menu.SaveTime>0?(Menu.Saved?TEXT("已保存设置"):TEXT("保存失败")):TEXT("K   保存设置"),
        Menu.Confirm>0?TEXT("确认退出"):TEXT("退出游戏")};
    if(D.Rx.Wizard())
    {
        B.Box(37,562,202,54,Paint(0x24383d));B.Type(TEXT("Esc   取消校准"),138,589,17,White,false,true);
        B.Box(254,562,198,54,Paint(0x24383d));B.Type(TEXT("退格   重测上一步"),353,589,17,White,false,true);
        if(D.Rx.Teach.Stage==MinagiRX::EStage::Review)
        {
            B.Box(701,562,350,54,Accent);B.Type(TEXT("Enter   应用并接管"),876,589,18,Flat,false,true);
        }
        else B.Type(TEXT("每次只动一条轴，停稳后自动继续"),1049-162,589,16,Dim,false,true);
        return;
    }
    for(int I=0;I<5;++I)
    {
        const float BX=Buttons[I],BW=Buttons[I+1]-BX-10;
        const bool Active=Menu.Hover==Play+I;
        const bool Confirm=I==4&&Menu.Confirm>0;
        B.Box(BX,562,BW,54,Confirm?Paint(0xb74632):I==0?(Active?White:Accent):Active?Line:Paint(0x1b3034));
        B.Type(Actions[I],BX+BW*.5f,589,17,I==0?Flat:White,false,true);
    }
}

#include "RadioPanel.inl"
#include "WeatherPanel.inl"
