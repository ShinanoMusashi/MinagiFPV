// Three original airframes for the follow camera. cm, +X forward. The
// chord stations, hinge axes, washout and servo pivots are in body space.
// Included in the MinagiAirframe namespace after FShell.
struct FWorkshop
{
    FShell Parts[8];
    FVector Pivot[8]{},Axis[8]{};
    const FColor Cream{247,237,212},Ink{7,16,29},Ochre{247,119,12},Coral{247,38,12},
        Cobalt{12,56,153},Ice{133,211,240},Aqua{13,169,157},Lime{205,231,19};
    int Type;
    explicit FWorkshop(int Model):Type(Model)
    {
        for(auto& A:Axis)A=FVector::RightVector;
    }
    void Tube(FVector A,FVector B,double R0,double R1,FColor Tint,int Steps=10)
    {
        const FVector T=(B-A).GetSafeNormal();
        const FVector U=(T^(FMath::Abs(T.Z)>.9?FVector::ForwardVector:FVector::UpVector)).GetSafeNormal();
        const FVector V=T^U;
        auto Dir=[&](int I){return U*FMath::Cos(2.*PI*I/Steps)+V*FMath::Sin(2.*PI*I/Steps);};
        for(int J=0;J<Steps;++J)
        {
            const auto N=Dir(J),M=Dir(J+1);
            Parts[0].Face(A+N*R0,A+M*R0,B+M*R1,B+N*R1,N+M,Tint);
        }
    }
    void Wheel(FVector Axle,double Radius)
    {
        const FVector Y=FVector::RightVector*Radius;
        Tube(Axle-Y*.23,Axle+Y*.23,Radius,Radius,Ink,26);
        for(double S:{-1.,1.})
        {
            Tube(Axle+Y*(.23*S),Axle+Y*(.31*S),Radius,Radius*.85,Ink,26);
            Tube(Axle+Y*(.31*S),Axle+Y*(.32*S),Radius*.85,Radius*.46,Charcoal,26);
            Tube(Axle+Y*(.32*S),Axle+Y*(.34*S),Radius*.46,Radius*.25,Steel,20);
            Tube(Axle+Y*(.34*S),Axle+Y*(.39*S),Radius*.25,.01,Brass,16);
        }
    }
    // Separate the actual control pieces, including the two inboard flaps.
    // The straight hinge line is the common chordwise breakpoint U=.73.
    FVector Station(double S,int Side,double U,double Sign)const
    {
        const double Tip=FMath::Max(0.,(S-.94)/.06);
        const double Half=50.*MinagiRX::Spec(Type).Span;
        const bool Bush=Type==MinagiRX::Bush,Jet=Type==MinagiRX::Delta;
        const double Lead=Bush?6.45-1.6*S-1.8*Tip:Jet?17.-32.*S-1.2*Tip:12.5-6.8*S-2.75*Tip;
        const double TE=Bush?-6.1+.95*S+1.1*Tip:Jet?-14.-11.1*S+1.1*Tip:-13.4+2.4*S+4.5*Tip;
        const double Chord=Lead-TE;
        const double Z=Bush?3.8+1.16*S:Jet?.8+.52*S:2.3+5.6*S+4.5*Tip;
        const double Section=U==1.?0.:.2969*FMath::Sqrt(U)-.126*U-.3516*U*U+.2843*U*U*U-.1036*U*U*U*U;
        const double Foil=5.*(Jet?.082:Bush?.142:.105)*Section;
        const double Mean=U*(1.-U)*(Jet?.026:.087)+.016*S*U;
        return {Lead-U*Chord,Half*S*Side,Z+Chord*(Mean+Sign*Foil)};
    }
    void Plane(int Side)
    {
        const bool Bush=Type==MinagiRX::Bush,Jet=Type==MinagiRX::Delta;
        const double Start=Bush?.50:Jet?.15:.34;
        const int Aileron=Side<0?1:2;
        auto WingPivot=[&](int I,double P,double Q)
        {
            FVector A=Station(P,Side,.73,0),B=Station(Q,Side,.73,0);
            Axis[I]=(Side*(B-A)).GetSafeNormal();
            Pivot[I]=(A+B)*.5;
        };
        WingPivot(Aileron,Start,.94);
        if(Bush)WingPivot(Side<0?6:7,.10,.48);
        constexpr double U[]={0.,.008,.025,.057,.12,.205,.34,.47,.58,.665,.73,.78,.85,.94,1.};
        constexpr double Cuts[]={0.,.10,.15,.21,.26,.30,.34,.42,.48,.50,.59,.64,.67,.70,.74,.76,.79,.86,.88,.91,.94,.96,.98,1.};
        for(int K=1;K<int(UE_ARRAY_COUNT(Cuts));++K)
        {
            const double A=Cuts[K-1],B=Cuts[K],S=(A+B)*.5;
            const int Hinge=(S>Start&&S<.94)?Aileron:(Bush&&S>.10&&S<.48?(Side<0?6:7):0);
            for(int I=1;I<int(UE_ARRAY_COUNT(U));++I)
            {
                const double L=U[I-1],R=U[I];
                const int Part=L>=.73?Hinge:0;
                for(double Face:{-1.,1.})
                {
                    FColor C=Cream;
                    if(Bush)
                    {
                        C=S>.94||L<.057?Ink:S>.86?Cream:Ochre;
                        if((S>.67&&S<.70)||(S>.74&&S<.79))C=Ink;
                        if(L>=.73&&Part>=6)C=Cream;
                        if(L>=.94)C=Ink;
                    }
                    else if(Jet)
                    {
                        C=Face>0?Ink:Charcoal;
                        if(L<.12||S>.91||L>=.85)C=Aqua;
                        if((S>.76&&S<.79)||(S>.86&&S<.88)||L<.025)C=Lime;
                        if(L>=.47&&L<.73&&S>.21&&S<.74)C=Cobalt;
                        if(Face<0&&S>.34&&S<.59)C=Cream;
                    }
                    else
                    {
                        if(S>.74||L<.057)C=Coral;
                        if((S>.79&&S<.86)||S>.96)C=Cobalt;
                        if(S<.21&&L>=.47)C=Ice;
                        if(L>=.85&&S<.74)C=Cobalt;
                        if(Face<0&&S>.42&&S<.67)C=Cobalt;
                    }
                    if(S>.98&&L>.025&&L<.205)C=Side<0?Red:Aqua;
                    auto P=[&](double Span,double Chord)
                    {
                        const double Gap=Part&&Chord==.73?.002:0.;
                        return Station(Span,Side,Chord+Gap,Face);
                    };
                    Parts[Part].Face(P(A,L),P(B,L),P(B,R),P(A,R),FVector(0,0,Face),C);
                }
                if(L==.73&&Part)
                {
                    Parts[0].Face(Station(A,Side,L,1),Station(A,Side,L,-1),Station(B,Side,L,-1),
                        Station(B,Side,L,1),-FVector::ForwardVector,Charcoal);
                    Parts[Part].Face(Station(A,Side,.732,1),Station(A,Side,.732,-1),Station(B,Side,.732,-1),
                        Station(B,Side,.732,1),FVector::ForwardVector,Steel);
                }
                for(double D:{A,B})
                {
                    if(D!=1.&&(!Part||(D!=Start&&D!=.94&&D!=.10&&D!=.48)))continue;
                    Parts[Part].Face(Station(D,Side,L,1),Station(D,Side,L,-1),Station(D,Side,R,-1),
                        Station(D,Side,R,1),FVector(0,Side*(D==A?-1.:1.),0),Charcoal);
                }
            }
        }
    }
    void Propeller(double X,double Radius)
    {
        Pivot[5]=Pivot[7]={X,0,0};
        Axis[5]=Axis[7]=FVector::ForwardVector;
        for(double S:{-1.,1.})
        {
            auto& Blade=Parts[Type==MinagiRX::Sail&&S>0?7:5];
            const double R=Radius*S;
            auto P=[&](double L,double W){return FVector(X+.28*W*S,R*L,W*S);};
            Blade.Panel(P(.06,.46),P(.37,1.08),P(.41,-.82),P(.06,-.61),FVector::ForwardVector,Ink,.14);
            Blade.Panel(P(.37,1.08),P(.91,.36),P(.91,-.93),P(.41,-.82),FVector::ForwardVector,Charcoal,.13);
            Blade.Panel(P(.91,.36),P(.99,.02),P(1.,-.71),P(.91,-.93),FVector::ForwardVector,Brass,.11);
        }
    }
    void Tailplane(bool Large)
    {
        const double H=Large?-67.8:-26.9;
        const double W=Large?25.4:10.4;
        const double Ch=Large?10.1:5.6;
        const double Z=Large?4.5:1.86;
        const double V=Large?16.:8.6;
        const double E=Large?4.75:2.94;
        const FColor Main=Large?Cream:Ochre,Band=Large?Coral:Ink;
        Pivot[3]={H,0,Z};
        Pivot[4]={H+.4,0,Z};
        const auto N=FVector::UpVector,Y=FVector::RightVector;
        for(double S:{-1.,1.})
        {
            const double Tip=S*W;
            Parts[0].Panel({H+Ch,0,Z},{H+Ch*.6,Tip*.88,Z},{H,Tip*.88,Z},{H,0,Z},N,Main,.5);
            Parts[0].Panel({H+Ch*.6,Tip*.88,Z},{H+Ch*.38,Tip,Z},{H-.7*E,Tip,Z},{H-.85*E,Tip*.88,Z},N,Band,.49);
            Parts[3].Panel({H-.08,0,Z},{H-.08,Tip*.87,Z},{H-.85*E,Tip*.87,Z},{H-E,0,Z},N,Large?Cobalt:Cream,.43);
        }
        Parts[0].Panel({H+Ch*1.8,0,Z-.52},{H+Ch*.61,0,Z+V*.75},{H+.42,0,Z+V*.75},{H+.42,0,Z-.52},Y,Band,.66);
        Parts[0].Panel({H+Ch*.61,0,Z+V*.75},{H+Ch*.34,0,Z+V},{H+.42,0,Z+V},{H+.42,0,Z+V*.75},Y,Large?Cobalt:Cream,.63);
        Parts[4].Panel({H+.34,0,Z+.32},{H+.34,0,Z+V},{H-E*.77,0,Z+V-.24},{H-E,0,Z+.32},Y,Large?Coral:Ochre,.5);
    }
    void BushPlane()
    {
        auto& P=Parts[0];
        P.Hull({{-30.,1.64,.1,.1,Ink},{-25.,1.6,.55,.68,Ochre},{-13.,1.42,1.21,1.33,Ink},
            {-11.6,1.5,1.29,1.4,Cream},{-6.,1.12,1.97,2.24,Ochre},{2.,.5,2.71,2.72,Ochre},
            {8.,.04,2.41,2.44,Ink},{9.,0.,2.32,2.36,Cream},{12.75,0.,2.11,2.12,Ink},
            {14.52,0.,1.71,1.8,Steel},{14.80,0.,1.,1.,Ochre},{16.7,0.,.03,.03,Ochre}});
        P.Hull({{-8.,2.17,.04,.03,Ink},{-5.,2.47,1.97,1.27,Glass},{-1.2,2.41,2.34,1.72,Ink},
            {-.65,2.41,2.33,1.7,Glass},{4.4,2.25,2.26,1.69,Steel},{4.64,2.2,2.2,1.64,Glass},
            {7.12,1.68,1.73,.78,Ink},{8.,1.6,.31,.05,Ink}},true);
        for(double S:{-1.,1.})
        {
            Tube({-3.,S*1.8,-.65},{-.4,S*21.,4.24},.19,.13,Ink);
            Tube({3.25,S*2.,-.87},{2.9,S*21.,4.24},.16,.13,Ink);
            Tube({1.,S*1.7,-1.3},{4.1,S*7.8,-7.3},.31,.25,Ink);
            Tube({6.,S*1.8,-1.51},{4.1,S*7.8,-7.3},.25,.23,Steel);
            Tube({-.64,S*2.43,1.17},{-.64,S*2.06,4.},.17,.13,Ochre);
            Wheel({4.1,S*7.8,-7.3},3.45);
        }
        Tube({-26.5,0,1.22},{-28.1,0,-.42},.2,.2,Ink);
        Wheel({-28.1,0,-.65},.94);
        Propeller(14.94,8.3);
        Tailplane(false);
    }
    void Sailplane()
    {
        auto& P=Parts[0];
        P.Hull({{-74.5,3.8,.1,.09,Coral},{-67.,3.75,1.,1.08,Cream},{-36.,2.4,1.74,1.91,Cobalt},
             {-32.,2.,1.91,2.24,Cream},{-20.,1.31,2.43,2.8,Cream},{-6.,.4,3.41,3.91,Cream},
             {6.,0.,3.72,4.03,Coral},{10.,0.,3.7,3.98,Cream},{24.,0.,3.1,3.28,Coral},
             {29.8,0.,2.11,2.1,Ink},{31.2,0.,1.97,1.98,Cobalt},{33.5,0.,.05,.04,Ink}});
        P.Hull({{-5.,3.6,.03,.02,Ink},{1.3,3.5,2.5,1.31,Glass},{7.,3.4,3.17,2.89,Steel},
            {8.,3.4,3.19,2.94,Glass},{15.,3.3,3.,2.91,Glass},{22.9,2.8,1.79,1.4,Ink},{26.,2.41,.04,.04,Ink}},true);
        P.Panel({-23.,-1.,2.7},{-23.,1.,2.7},{-11.,1.,3.86},{-11.,-1.,3.86},FVector::UpVector,Cobalt,.34);
        Propeller(30.57,14.2);
        Tailplane(true);
    }
    void Pusher()
    {
        auto& P=Parts[0];
        P.Hull({{-32.,0.,.35,.35,Ink},{-30.92,0.,1.45,1.45,Steel},{-29.,0.,1.54,1.54,Ink},
            {-26.65,0.,2.04,2.04,Aqua},{-23.,.2,2.92,2.65,Ink},{-16.,.72,4.,3.81,Charcoal},
            {-9.,.96,5.04,4.13,Aqua},{2.,.92,5.41,4.31,Ink},{19.,.49,4.72,3.91,Ink},
            {28.,0.,3.95,3.63,Lime},{30.,0.,3.82,3.54,Ink},{40.,0.,1.7,1.64,Aqua},{43.,0.,.1,.09,Ink}});
        P.Hull({{-6.4,4.55,.04,.02,Ink},{2.1,4.4,3.71,1.91,Glass},{11.,4.16,4.33,3.29,Steel},
            {11.72,4.16,4.31,3.3,Glass},{18.,4.14,3.86,2.82,Glass},{26.,3.36,1.89,1.47,Ink},{31.5,2.94,.04,.05,Ink}},true);
        for(double S:{-1.,1.})
        {
            auto Fin=[&](double X,double Z){return FVector(X,S*(13.72+Z*.17),Z);};
            const auto Y=FVector(0,S,-.17).GetSafeNormal();
            P.Panel(Fin(2.94,1.),Fin(-9.3,11.8),Fin(-15.8,11.8),Fin(-11.,1.),Y,Ice,.64);
            P.Panel(Fin(-9.3,11.8),Fin(-10.2,12.72),Fin(-16.35,12.72),Fin(-15.8,11.8),Y,Lime,.61);
            P.Panel(Fin(-10.2,12.72),Fin(-12.3,14.23),Fin(-17.1,14.23),Fin(-16.35,12.72),Y,Ink,.58);
            Tube({-13.5,S*3.4,2.11},{-.7,S*5.4,2.31},.59,.24,Lime);
        }
        for(int I=0;I<5;I++)
            Tube({-21.+I*1.37,-1.6,3.4+I*.25},{-21.+I*1.37,1.6,3.4+I*.25},.39,.39,Steel);
        Propeller(-30.65,8.4);
    }
    void Make()
    {
        switch(Type)
        {
            case MinagiRX::Bush:BushPlane();break;
            case MinagiRX::Sail:Sailplane();break;
            case MinagiRX::Delta:Pusher();break;
        }
        Plane(-1);Plane(1);
        Axis[4]=FVector::UpVector;
    }
};
