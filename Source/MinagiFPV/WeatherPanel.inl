// Included after the other pages. Rows 0 .. 2 are the three weather strips,
// each with three independently selectable times. Rows 3 .. 7 are sliders.
namespace MinagiSeasonsUI
{
constexpr float X0=90, Y0=173, SX=168, SY=96, Track0=791, Track1=989, SlopeY=58;
constexpr int ReturnPad=8;
float Limit(int Index){return Index==7?1.f:1.5f;}
int Picture(float X,float Y)
{
    if(X<X0||X>=X0+SX*3||Y<Y0||Y>=Y0+SY*3)return -1;
    return int((Y-Y0)/SY)*3+int((X-X0)/SX);
}
}

void AMinagiPilot::WeatherAction(int Id,int Direction,float Slider)
{
    using namespace MinagiSeasonsUI;
    Desk.SaveTime=Desk.Confirm=0;
    if(Id<0||Id>7)return;
    if(Id<3)
    {
        Atmos.Weather=Id;
        if(Slider>=0)Atmos.Hour=FMath::Clamp(FMath::RoundToInt(Slider),0,2);
        else Atmos.Hour=(Atmos.Hour+3+Direction)%3;
    }
    else
    {
        float* Value[]={&Atmos.Amount,&Atmos.Glass,&Atmos.Glare,&Atmos.Fireflies,&Atmos.RainGain};
        float& V=*Value[Id-3];
        const float Hi=Limit(Id);
        const float Next=Slider>=0?FMath::RoundToFloat(Slider*Hi*20)*.05f:V+.05f*Direction;
        const float Old=V;
        V=FMath::Clamp(Next,0.f,Hi);
        if(FMath::IsNearlyEqual(Old,V))return;
    }
    ApplyWeather();
}

void AMinagiPilot::WeatherMenu(APlayerController* PC,float Dt,float X,float Y,bool Inside)
{
    using namespace MinagiSeasonsUI;
    using namespace MinagiDeck;
    auto Key=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    auto Down=[PC](FKey K){return PC->IsInputKeyDown(K);};
    const bool Click=Inside&&Key(EKeys::LeftMouseButton);
    const int Nav=Inside?Hit(X,Y):-1;
    if(!Down(EKeys::LeftMouseButton))Desk.Hold=-1;
    if(Desk.Hold>=3&&Desk.Hold<=7)
    {
        if(Inside)WeatherAction(Desk.Hold,0,FMath::Clamp((X-Track0)/(Track1-Track0),0.f,1.f));
        return;
    }
    Desk.Hover=Nav>=TabBase?Nav:-1;
    if(Click&&Nav>=TabBase){Command(PC,Nav,1);return;}
    if(Key(EKeys::K)){Command(PC,Save,0);return;}
    if(Key(EKeys::R)){Command(PC,RestartAction,0);return;}
    if(Key(EKeys::L)){Command(PC,Lake,0);return;}
    if(Key(EKeys::BackSpace)){Command(PC,Exit,0);return;}
    if(Key(EKeys::Q)||Key(EKeys::E)){RadioSelectPage(Key(EKeys::Q)?5:0);return;}
    if(Key(EKeys::Y)){Desk.Row=(Atmos.Weather+1)%3;WeatherAction(Desk.Row,0);return;}
    if(Key(EKeys::O)){Desk.Row=Atmos.Weather;WeatherAction(Desk.Row,1);return;}
    const int Cell=Inside?Picture(X,Y):-1;
    const bool Road=Inside&&X>=662&&X<1050&&Y>=470&&Y<=514;
    if(Road)Desk.Hover=ReturnPad;
    if(Cell>=0)Desk.Hover=50+Cell;
    if(Click&&Cell>=0)
    {
        Desk.Row=Cell/3;WeatherAction(Desk.Row,0,float(Cell%3));return;
    }
    if(Click&&X>645&&X<1057&&Y>=164&&Y<164+5*SlopeY)
    {
        Desk.Row=3+int((Y-164)/SlopeY);
        if(X>=Track0-13&&X<=Track1+12)
        {
            Desk.Hold=Desk.Row;
            WeatherAction(Desk.Row,0,FMath::Clamp((X-Track0)/(Track1-Track0),0.f,1.f));
        }
        else WeatherAction(Desk.Row,X<Track0?-1:1);
        return;
    }
    const int Delta=int(Key(EKeys::Down)||Key(EKeys::S))-int(Key(EKeys::Up)||Key(EKeys::W));
    if(Delta)
    {
        Desk.Row=(Desk.Row+9+Delta)%9;Desk.Confirm=0;
        if(Desk.Row<3)WeatherAction(Desk.Row,0);
    }
    const bool Enter=Key(EKeys::Enter)||Key(EKeys::SpaceBar);
    if((Click&&Road)||(Desk.Row==ReturnPad&&Enter)||Key(EKeys::Home))
    {
        ShowMenu(PC,false);ResetFlight(14);return;
    }
    if(Enter){WeatherAction(Desk.Row,1);return;}
    const int Sign=int(Down(EKeys::Right)||Down(EKeys::D)||Key(EKeys::MouseScrollUp))
                  -int(Down(EKeys::Left)||Down(EKeys::A)||Key(EKeys::MouseScrollDown));
    Desk.Repeat-=Dt;
    if(Sign&&(Sign!=Desk.PrevDirection||(Desk.Row>=3&&Desk.Repeat<=0)))
    {
        Desk.Repeat=Sign!=Desk.PrevDirection?.327f:.078f;
        WeatherAction(Desk.Row,Sign);
    }
    Desk.PrevDirection=Sign;
}

void AMinagiOSD::DrawClimate(const AMinagiPilot& D,float Unit,float W,float H)
{
    using namespace MinagiSeasonsUI;
    using namespace MinagiDeck;
    const auto& A=D.Atmos;
    const auto& Menu=D.Desk;
    const FBrush B{*this,*Canvas,Sans.Get(),Mono.Get(),Unit,(W-Width)*.5f,(H-Height)*.5f};
    if(!SkyAtlas)SkyAtlas=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Textures/T_WeatherViews.T_WeatherViews"));
    const auto Text=Paint(0xeff6f3),Fog=Paint(0x9dbab6),Line=Paint(0x30474b),Dark=Paint(0x0a1d21);
    const auto Accent=Paint(D.bSports?0xffbb71:0x99e5cd);
    B.Type(TEXT("天气与时间"),38,122,20,Text);
    B.Type(TEXT("Y  换天气    O  换时间"),393,122,15,Fog);
    B.Box(622,114,1,401,Line);
    for(int C=0;C<3;C++)B.Type(A.HourTitle(C),X0+(C+.5f)*SX-4,153,16,C==A.Hour?Accent:Fog,false,true);
    for(int R=0;R<3;R++)
    {
        B.Type(A.SkyTitle(R),55,Y0+(R+.5f)*SY-4,17,R==A.Weather?Accent:Fog,false,true);
        for(int C=0;C<3;C++)
        {
            const float X=X0+C*SX,Y=Y0+R*SY;
            const bool Chosen=R==A.Weather&&C==A.Hour;
            const bool Hot=Menu.Hover==50+R*3+C;
            B.Box(X-1,Y-1,SX-6,SY-6,Chosen?Accent:Hot?Text:Line);
            if(SkyAtlas)DrawTexture(SkyAtlas,(X+2+B.U)*Unit,(Y+2+B.V)*Unit,(SX-12)*Unit,(SY-12)*Unit,
                C*.25f+.001f,R*.25f+.001f,.248f,.248f,Chosen||Hot?FLinearColor::White:FLinearColor(.643f,.703f,.763f,1),BLEND_Opaque);
            if(Chosen)
            {
                B.Box(X+SX-35,Y+5,21,20,Accent);
                B.Line(X+SX-31,Y+14,X+SX-26,Y+19,2,Dark);
                B.Line(X+SX-26,Y+19,X+SX-18,Y+10,2,Dark);
            }
        }
    }
    B.Type(FString::Printf(TEXT("%s  /  %s"),A.SkyTitle(A.Weather),A.HourTitle(A.Hour)),38,493,19,Accent);
    B.Type(TEXT("W / S   选择      A / D   调整"),345,494,15,Fog);
    const TCHAR* Names[]={TEXT("雨雪密度"),TEXT("镜头雨滴"),TEXT("阳光眩光"),TEXT("萤火虫"),TEXT("雨声音量")};
    const float Values[]={A.Amount,A.Glass,A.Glare,A.Fireflies,A.RainGain};
    B.Type(TEXT("环境细节"),656,122,20,Text);
    B.Type(TEXT("Q / E   切换页面"),916,122,15,Fog);
    for(int K=0;K<5;++K)
    {
        const float Y=193+K*SlopeY;
        const float Dot=FMath::Lerp(Track0,Track1,Values[K]/Limit(K+3));
        const bool Selected=Menu.Row==K+3;
        if(Selected)B.Box(645,Y-25,417,50,Paint(0x1d373a));
        B.Type(Names[K],658,Y,18,Selected?Accent:Text);
        B.Box(Track0,Y-2,Track1-Track0,4,Line);B.Box(Track0,Y-2,Dot-Track0,4,Accent);
        B.Box(Dot-3,Y-7,6,14,Selected?Text:Accent);
        B.Type(FString::Printf(TEXT("%d%%"),FMath::RoundToInt(Values[K]*100)),1028,Y,15,Selected?Accent:Text,true,true);
    }
    B.Box(656,469,395,46,(Menu.Hover==ReturnPad||Menu.Row==ReturnPad)?Line:Paint(0x173036));
    B.Type(TEXT("回到站台地面"),672,492,17,Text);B.Type(TEXT("HOME"),985,492,15,Accent,true);
}
