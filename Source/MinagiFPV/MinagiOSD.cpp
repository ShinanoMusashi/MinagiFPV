#include "MinagiPilot.h"
#include "CanvasItem.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"

void AMinagiOSD::DrawHUD()
{
    Super::DrawHUD();
    AMinagiPilot* Drone=PlayerOwner?Cast<AMinagiPilot>(PlayerOwner->GetPawn()):nullptr;
    if(!Canvas||!Drone)return;
    auto& D=*Drone;
    const bool Waiting=D.Rx.Active()&&!D.Rx.Flying();
    if(!D.bShowOSD&&!D.bGuide&&!D.Fall.Active()&&D.bReady&&!Waiting)return;
    if(!Mono)Mono=LoadObject<UFont>(nullptr,TEXT("/Engine/EngineFonts/DroidSansMono.DroidSansMono"));
    if(!Mono)Mono=GEngine->GetMediumFont();
    const float Scale=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
    if(Scale<.01f)return;
    const float W=Canvas->SizeX/Scale,H=Canvas->SizeY/Scale,X=W/2,Y=H/2;
    const FLinearColor Ink(.022f,.027f,.03f,.74f);
    // Nominal units follow the width of the eyepiece. Overlay stays native resolution.
    auto Word=[&](const FString& S,float x,float y,float h=18,float a=.97f)
    {
        FSlateFontInfo Face(Mono.Get(),FMath::Max(8,FMath::RoundToInt(h*Scale*.80f)));
        FCanvasTextItem T(FVector2D(FMath::RoundToFloat(x*Scale),FMath::RoundToFloat(y*Scale)),FText::FromString(S),Face,FLinearColor(1,1,1,a));
        T.bCentreX=T.bCentreY=true;
        T.bOutlined=true;T.OutlineColor=FLinearColor(.009f,.012f,.015f,.48f*a);
        T.EnableShadow(Ink,FVector2D(.5f,1.4f)*Scale);
        Canvas->DrawItem(T);
    };
    auto L=[&](float x,float y,float x1,float y1,float n=2.1f,float a=.94f)
    {
        DrawLine(x*Scale,(y+.7f)*Scale,x1*Scale,(y1+.7f)*Scale,FLinearColor(.016f,.024f,.03f,a*.62f),(n+1.65f)*Scale);
        DrawLine(x*Scale,y*Scale,x1*Scale,y1*Scale,FLinearColor(1,1,1,a),n*Scale);
    };
    auto Arc=[&](float x,float y,float r,float ini=0,float fin=360,float thick=2.f)
    {
        for(int pass=0;pass<2;pass++)for(int i=0;i<24;i++)
        {
            const float t=FMath::DegreesToRadians(ini+(fin-ini)*i/24);
            const float u=FMath::DegreesToRadians(ini+(fin-ini)*(i+1)/24);
            DrawLine((x+r*FMath::Cos(t))*Scale,(y+r*FMath::Sin(t))*Scale,(x+r*FMath::Cos(u))*Scale,(y+r*FMath::Sin(u))*Scale,
                pass?FLinearColor::White:Ink,(thick+(pass?0:1.5f))*Scale);
        }
    };
    if(!D.bReady){Word(TEXT("MINAGI   /   CHECK  FLIGHT  DATA"),X,Y,26);return;}
    const auto SoundInfo=[&D]() {
        if(!D.bAudible)return FString(TEXT("SOUND OFFLINE"));
        if(D.bHush)return FString(TEXT("ALL MUTED    /    0 TO RESTORE"));
        auto Meter=[](bool Off,float V)->FString
        {return Off||V<.001f?FString(TEXT("OFF")):FString::Printf(TEXT("%d%%"),FMath::RoundToInt(V*100));};
        return FString::Printf(TEXT("MOTOR %s    NATURE %s    MUSIC %s    WASH %s"),
            *Meter(D.bMuted,D.Level),*Meter(D.bNoNature||!D.bFieldAvailable,D.Ambience),
            *Meter(D.bNoMusic||!D.bFieldAvailable,D.Music),D.bWash?TEXT("ON"):TEXT("OFF"));
    };
    const bool Teach=D.bHints&&D.HintTime>0&&!D.bMotors&&D.bShowOSD;
    if(D.bGuide||D.Fall.Active()||Teach||D.Rx.Active())
    {
        if(!Sans)Sans=LoadObject<UFont>(nullptr,TEXT("/Engine/EngineFonts/Roboto.Roboto"));
        if(!Sans)Sans=GEngine->GetMediumFont();
    }
    if(D.Fall.Wet()&&(D.Fall.Stationary>=2.7f||PlayerOwner->PlayerCameraManager->GetCameraLocation().Z<=2.))
    {
        // Keep the dive clean even with telemetry enabled. If a project
        // copy lacks the extra material, still cover the back of the lake.
        const float T=D.Fall.Stationary;
        if(!D.Submerge)
        {
            const float A=FMath::SmoothStep(0.f,.09f,T),Light=1.f-FMath::SmoothStep(.14f,3.9f,T);
            DrawRect(FLinearColor(.012f*Light,.067f*Light,.081f*Light,A),0,0,Canvas->SizeX,Canvas->SizeY);
        }
        if(T>=3.90f)DrawRect(FLinearColor::Black,0,0,Canvas->SizeX,Canvas->SizeY);
        if(D.bGuide)DrawPanel(D,Scale,W,H);
        else if(T>2.7f)DrawAlerts(D,Scale,W,H);
        return;
    }
    if(D.bGuide){DrawPanel(D,Scale,W,H);return;}
    if(!D.Fall.Wet()&&(D.Fall.Active()||D.HitTime>0||Teach))DrawAlerts(D,Scale,W,H);
    if(D.Rx.Active()&&!D.Fall.Active())DrawTransmitter(D,Scale,W,H);
    if(!D.bShowOSD)return;
    const TCHAR* Types[]={TEXT("TRAINER"),TEXT("STOL"),TEXT("SAIL"),TEXT("DELTA")};
    if(D.bWing&&!D.Fall.Active()&&!Waiting)
    {
        if(D.bOnRoad)
        {
            Word(D.Rx.Active()?TEXT("WING    /    THR 56%   LAUNCH"):TEXT("WING    /    SPACE   LAUNCH"),X,Y+214,19);
            Word(TEXT("C   CAMERA     F2   QUAD     TAB   CONTROLS"),X,Y+242,15,.86f);
        }
        else
        {
            if(D.Wing.Stalled)Word(TEXT("STALL    /    LOWER NOSE"),X,Y-94,23);
            else if(D.Wing.Speed<1.14*MinagiRX::FWing::StallSpeed(D.WingSettings(),D.WingType,D.Wing.Devices))Word(TEXT("LOW AIRSPEED"),X,Y-94,18);
            if(D.NearBoundary())Word(TEXT("TURN BACK    /    FIELD LIMIT"),X,Y-62,18);
            Word(FString::Printf(TEXT("AIR %04.1f km/h      THR %03d%%"),D.Wing.Speed*3.6,FMath::RoundToInt(D.Wing.ThrottleLever*100)),X,Y+(D.ViewWing()?181:155),17);
        }
        if(D.HasDevices()&&!D.bMotors)
        {
            const int Axis=D.DeviceStage()>=0?FMath::Abs(D.SurfacesInput[D.WingType].Channel):0;
            const FString Switch=Axis?FString::Printf(TEXT("CH%d"),Axis):FString(TEXT("G"));
            Word(FString::Printf(TEXT("%s   %s   %d%%"),*Switch,D.WingType==MinagiRX::Bush?TEXT("FLAP"):TEXT("BRAKE"),50*D.Wing.LandingStep),
                 X,Y+(D.bOnRoad?180:D.ViewWing()?213:187),15,.87f);
        }
        if(D.FieldNotice>0)Word(TEXT("FIELD LIMIT    /    RESET"),X,Y-114,17);
    }
    if(!D.bWing&&!D.Fall.Active()&&!Waiting&&!D.bMotors&&!Teach&&(D.Atmos.Notice>0||D.bOnRoad))
    {
        const auto& A=D.Atmos;
        const TCHAR* State=A.Weather==1?TEXT("RAIN"):A.Weather==2?TEXT("SNOW"):TEXT("CLEAR");
        const TCHAR* ClockName=A.Hour==1?TEXT("DUSK"):A.Hour==2?TEXT("NIGHT"):TEXT("MORNING");
        const FString Key=D.Rx.Active()?FString::Printf(TEXT("THR %d%%"),FMath::CeilToInt(D.LiftAt()*100)):
            TEXT("SPACE");
        const FString Title=D.PadPowered()?FString::Printf(TEXT("GROUND   /   THR %d%%   /   HOVER ~%d%%"),
            FMath::RoundToInt(D.Rx.Live[0]*100),FMath::RoundToInt(D.Rx.Hover(D.Volts(),D.bSports)*100)):
            D.bOnRoad?FString::Printf(TEXT("ON GROUND   /   %s  LIFT"),*Key):
            FString::Printf(TEXT("%s   /   %s"),State,ClockName);
        Word(Title,X,Y+218,17,.944f);
        if(D.bOnRoad)Word(FString::Printf(TEXT("Y  %s     O  %s"),State,ClockName),X,Y+243,14,.832f);
    }
    if(!Waiting&&!D.Fall.Active()&&D.ModeNotice>0)
        Word(D.bWing?(D.bSports?TEXT("WING   /   HIGH RATES"):TEXT("WING   /   LOW RATES")):D.Rx.Active()?(D.bSports?TEXT("ACRO   /   BODY RATES"):D.Rx.Map.BodyRates(false)?TEXT("RATE   /   LOW RATES"):D.Rx.Map.HoldHeight?TEXT("ANGLE   /   ALT HOLD"):TEXT("ANGLE   /   STABILIZED")):D.bSports?TEXT("SPORTS   /   Z ROLL   X INVERT   G FLIP   C LEVEL"):TEXT("NORMAL   /   STABILIZED"),X,Y-150,17,FMath::Min(1.f,D.ModeNotice*3.f));
    if(!Waiting&&D.LabelTime>0&&!D.Fall.Active())Word(SoundInfo(),X,Y-126,17,FMath::Min(1.f,D.LabelTime*4));
    const auto P=D.GetActorLocation(), Delta=D.Home-P;
    const float Yaw=FMath::Fmod(D.Heading+450.f,360.f);
    const int Elapsed=int(D.TimeAir);
    const float Speed=D.Velocity.Size2D()*.036f, Alt=FMath::RoundToFloat(P.Z*.1f)*.1f;
    const float Climb=D.Velocity.Z*.01f, Dist=Delta.Size2D()*.01f;
    const auto F=[](float V){return FString::Printf(TEXT("%+.1f"),FMath::Abs(V)<.05f?0.f:V);};
    const float A=53.f,B=W-53.f,T=44.f;
    // Flight ID & link indicator.
    for(int j=0;j<4;j++)L(A+6*j,T+8,A+6*j,T+4-j*4.5f,3.6f);
    Word(FString::Printf(TEXT("MINAGI  %02d"),D.Spot),A+107,T,21);
    Word(D.ViewWing()?TEXT("CAM"):D.bFiltered?TEXT("FPV"):TEXT("RAW"),A+29,T+37,16,.88f);
    Word(D.bWing?Types[D.WingType]:D.Rx.Active()?(D.bSports?TEXT("ACRO"):D.Rx.Map.BodyRates(false)?TEXT("RATE"):D.Rx.Map.HoldHeight?TEXT("ALT H"):TEXT("ANGLE")):D.bBoost?TEXT("BOOST"):D.bCourse?TEXT("DIVE"):TEXT("LEVEL"),A+111,T+37,16,.88f);
    Word(D.bSports?TEXT("SPORTS"):TEXT("NORMAL"),A+240,T,18);
    if(!D.Fall.Active())
    {
        const TCHAR* Mark=TEXT("TAB MENU");
        if(D.bSports&&!D.bWing)
        {
            if(D.Acro.Move==EMinagiMove::Invert)Mark=TEXT("INVERT");
            else if(D.Acro.Move==EMinagiMove::Flip)Mark=TEXT("FLIP");
            else if(D.Acro.Move==EMinagiMove::Level||D.Acro.Brake>0)Mark=TEXT("RECOVER");
            else if(D.Acro.Move==EMinagiMove::Roll||FMath::Abs(D.Acro.RollRate)>48)Mark=TEXT("ROLL");
            else if(D.Acro.Punch)Mark=TEXT("PUNCH");
            else if(D.GetActorUpVector().Z<-.62)Mark=TEXT("INVERT");
        }
        if(D.Rx.Active())Mark=D.Rx.VirtualInput()?TEXT("SIM STICKS"):D.Rx.TestSignal()?TEXT("TEST RC2"):D.Rx.Flying()?D.bBoost?TEXT("RC BOOST"):TEXT("RX   /   2"):TEXT("RC HOLD");
        Word(Mark,A+240,T+37,15,.84f);
    }
    else Word(TEXT("DISARM"),A+240,T+37,15,.84f);
    // Stopwatch + voltage of the selected pack.
    Arc(B-135,T,10);L(B-135,T-13,B-135,T-16);L(B-135,T,B-135,T-6);L(B-135,T,B-131,T+2);
    Word(FString::Printf(TEXT("%02d:%02d"),Elapsed/60,Elapsed%60),B-51,T,25);
    L(B-144,T+29,B-144,T+43);L(B-144,T+43,B-121,T+43);L(B-121,T+43,B-121,T+29);
    L(B-121,T+29,B-144,T+29);L(B-118,T+33,B-118,T+39,2.5);
    for(int j=0;j<4&&D.Volts()>(20.2+j)*D.CellCount()/6.;j++)L(B-140+5*j,T+32,B-140+5*j,T+40,2.7f);
    Word(FString::Printf(TEXT("%04.1f V"),D.Volts()),B-51,T+36,19);
    // Compass in world bearings. North is the hill behind the station.
    const TCHAR* Points[]={TEXT("N"),TEXT("NE"),TEXT("E"),TEXT("SE"),TEXT("S"),TEXT("SW"),TEXT("W"),TEXT("NW")};
    for(int i=-9;i<=9;i++)
    {
        const int K=(FMath::RoundToInt(Yaw/5.f)+i+72)%72;
        const float Offset=FMath::FindDeltaAngleDegrees(Yaw,K*5.f)*5.2f;
        if(FMath::Abs(Offset)>224||FMath::Abs(Offset)<46)continue;
        const float Opacity=FMath::Min(1.f,(235.f-FMath::Abs(Offset))*.02f);
        if(K%9==0)Word(Points[K/9],X+Offset,T,17,Opacity);
        else L(X+Offset,T+3,X+Offset,T+(K%3?8:13),1.6f,Opacity*.82f);
    }
    Word(FString::Printf(TEXT("%03d"),FMath::RoundToInt(Yaw)%360),X,T,25);
    L(X-5,T+25,X,T+20);L(X,T+20,X+5,T+25);
    // Projected home vector + distance.
    const float Angle=Dist>.3?FMath::DegreesToRadians(float(Delta.Rotation().Yaw-D.Heading-90)):-PI/2;
    const float Co=FMath::Cos(Angle),Si=FMath::Sin(Angle),HX=X-62,HY=T+54;
    L(HX+11*Co,HY+11*Si,HX-7*Co+7*Si,HY-7*Si-7*Co,2.9);
    L(HX+11*Co,HY+11*Si,HX-7*Co-7*Si,HY-7*Si+7*Co,2.9);
    L(HX-9*Co,HY-9*Si,HX+6*Co,HY+6*Si,2.1);
    Word(FString::Printf(TEXT("H %05.1f M"),Dist),X+17,HY,17);
    // Sparse floating sight and attitude marks.
    for(float Side:{-1.f,1.f})
    {
        L(X+Side*8,Y,X+Side*20,Y,1.9f,.84f);L(X,Y+Side*8,X,Y+Side*17,1.9f,.84f);
        const float Rot=FMath::DegreesToRadians(-D.Bank);
        const float RH=FMath::Clamp(float((D.Rx.Active()||D.bWing)?PlayerOwner->PlayerCameraManager->GetCameraRotation().Pitch:D.Pitch)*4.f,-115.f,115.f);
        auto Bar=[&](float x,float y){return FVector2D(X+x*FMath::Cos(Rot)-y*FMath::Sin(Rot),Y+y*FMath::Cos(Rot)+x*FMath::Sin(Rot));};
        const auto M=Bar(58*Side,RH),N=Bar(101*Side,RH),E=Bar(101*Side,RH-7);
        L(M.X,M.Y,N.X,N.Y,1.65,.6);L(N.X,N.Y,E.X,E.Y,1.65,.6);
    }
    L(X-1.8f,Y,X+1.8f,Y,3,.9);
    const float Mid=Y+101;
    const float Left=X-237,Right=X+236;
    Arc(Left-76,Mid+4,11,182,362,2.2);L(Left-76,Mid+4,Left-70,Mid-3,2.8);
    Word(FString::Printf(TEXT("%04.1f"),Speed),Left-7,Mid,28);
    Word(TEXT("km"),Left+54,Mid-8,13);L(Left+44,Mid+2,Left+65,Mid+2,1.2);Word(TEXT("h"),Left+54,Mid+11,12);
    if(FMath::Abs(Climb)<.05f)L(Right-70,Mid,Right-52,Mid,3);
    else
    {
        const float C=Climb>0?-1.f:1.f;
        L(Right-71,Mid-4*C,Right-62,Mid+4*C,3.5);L(Right-62,Mid+4*C,Right-53,Mid-4*C,3.5);
    }
    Word(FString::Printf(TEXT("%04.1f"),FMath::Abs(Climb)),Right,Mid,28);
    Word(TEXT("m"),Right+58,Mid-8,13);L(Right+49,Mid+2,Right+67,Mid+2,1.2);Word(TEXT("s"),Right+58,Mid+11,13);
    // Low-edge instrument row. Meters above the water datum and relative height.
    float Foot=H-53;
    const float AJ=A+62;
    L(A,Foot-9,A+10,Foot-22,2.65);L(A+10,Foot-22,A+20,Foot-9,2.65);
    L(A+20,Foot-9,A,Foot-9,2.65);
    Word(TEXT("ALT"),AJ,Foot-16,17);
    Word(FString::Printf(TEXT("%04.1f M"),Alt),AJ+90,Foot-16,26);
    Word(FString(TEXT("REL  "))+F(-Delta.Z*.01f)+TEXT(" M"),AJ+52,Foot+18,16,.89f);
    Word(TEXT("PIT"),X-130,Foot-15,16,.93f);Word(F(D.Pitch),X-63,Foot-15,22);Arc(X-25,Foot-22,3.f,0,360,1.2f);
    Word(TEXT("ROL"),X+39,Foot-15,16,.93f);Word(F(D.Bank),X+115,Foot-15,22);Arc(X+166,Foot-22,3.f,0,360,1.2f);
    Word(FString::Printf(TEXT("TRIP  %05.1f M"),D.Path),X,Foot+18,16,.85f);
    Word(FString::Printf(TEXT("%4.1f A  %3.0f W"),D.Current,D.Current*D.Volts()),B-102,Foot-16,21);
    Word(FString::Printf(TEXT("%04.0f mAh  %dS"),D.Used,D.CellCount()),B-88,Foot+18,16,.88f);
    if(D.bMotors&&!D.Fall.Active()&&(!D.bWing||!D.bOnRoad))
    {
        Word(TEXT("ESC       CUR       POW        RPM"),X,H-(D.bWing?171:276),16);
        for(int j=0;j<(D.bWing?1:4);++j)
        {
            const float Amps=D.MotorAmps(j);
            Word(FString::Printf(TEXT(" %d      %4.1f A     %3.0f W     %5.0f"),j+1,Amps,Amps*D.Volts(),D.RotorSpeed(j)),X,H-(D.bWing?142:247)+29*j,17);
        }
    }
}
