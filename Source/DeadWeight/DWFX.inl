// Included in ADWHUD::DrawHUD. Draw in facing-relative centimetres, with
// positive Y up the character. Keep all geometry in one translucent batch.
if (Canvas)
{
    struct FDWCombatInk
    {
        using V = FVector2D;
        using C = FLinearColor;
        TArray<FCanvasUVTri> Tris;
        V Base, Scale;
        const C Ivory{1.f,.96f,.77f}, Ice{.80f,.98f,1.f}, Gold{1.f,.56f,.085f};
        const C Ember{1.f,.115f,.017f}, Wine{.23f,.009f,.022f}, Ink{.025f,.009f,.04f};
        const C Azure{.055f,.56f,1.f}, Violet{.56f,.26f,1.f}, Jade{.07f,1.f,.74f};

        static C Fade(C Hue, double Opacity)
        {
            Hue.A *= float(FMath::Clamp(Opacity,0.,1.));
            return Hue;
        }
        static V Dir(double A) { return V(FMath::Cos(A),FMath::Sin(A)); }
        static V Normal(V Axis) { return V(-Axis.Y,Axis.X); }
        static double Unit(double T) { return FMath::Clamp(T,0.,1.); }
        static double Cycle(double T) { return T-FMath::FloorToDouble(T); }

        void Tri(V A,V B,V D,C CA,C CB,C CD)
        {
            if(Tris.IsEmpty()) Tris.Reserve(192);
            auto& T = Tris.AddDefaulted_GetRef();
            T.V0_Pos=Base+A*Scale; T.V0_Color=CA;
            T.V1_Pos=Base+B*Scale; T.V1_Color=CB;
            T.V2_Pos=Base+D*Scale; T.V2_Color=CD;
        }
        void Stroke(V A,V B,double Width,C Hue)
        {
            const V N=Normal((B-A).GetSafeNormal())*(Width*.5);
            Tri(A+N,B+N,B-N,Hue,Hue,Hue);
            Tri(A+N,B-N,A-N,Hue,Hue,Hue);
        }
        // A bright leading edge and a long, translucent tail.
        void Fleck(V A,V B,double Width,C Tail,C Tip,double Waist=.76)
        {
            const V M=A+(B-A)*Waist, N=Normal((B-A).GetSafeNormal())*(Width*.5);
            Tri(A,M+N,M-N,Tail,Tip,Tip);
            Tri(B,M-N,M+N,Tip,Tip,Tip);
        }
        void Halo(V O,V Radius,C Hue)
        {
            V P=O+V(Radius.X,0.);
            const C Rim=Fade(Hue,0.);
            for(int J=1;J<=12;++J)
            {
                const V Q=O+Dir(J*UE_DOUBLE_PI/6.)*Radius;
                Tri(O,P,Q,Hue,Rim,Rim);
                P=Q;
            }
        }
        void Glint(V O,double A,double Size,C Hue,double Power)
        {
            if (Power<=0.) return;
            const V D=Dir(A)*Size, N=Normal(D)*.58;
            Halo(O,V(Size,Size*.83),Fade(Hue,.61*Power));
            Fleck(O-D,O+D,Size*.19,Fade(Hue,.12*Power),Fade(Hue,Power),.5);
            Fleck(O-N,O+N,Size*.15,Fade(Ivory,.25*Power),Fade(Ivory,Power),.5);
            Fleck(O-D*.63,O+D*.63,Size*.077,Fade(Ivory,Power),Fade(Ivory,Power),.5);
        }
        // Elliptical ribbon with a sharpened tip at each end.
        void Arc(V O,V Radius,double Start,double Span,double Width,C Hue,int Steps=16)
        {
            V P=O+Dir(Start)*Radius, Q=P;
            for(int J=1;J<=Steps;++J)
            {
                const double T=double(J)/Steps;
                const V D=Dir(Start+Span*T), M=O+D*Radius;
                const V N=V(D.X*Radius.Y,D.Y*Radius.X).GetSafeNormal()*(Width*2.*T*(1.-T));
                Tri(P,M+N,M-N,Hue,Hue,Hue);
                Tri(P,M-N,Q,Hue,Hue,Hue);
                P=M+N; Q=M-N;
            }
        }
        // Each fragment follows its own short ballistic path. Seed once per
        // contact so neither hit stop nor the rendering frame rate adds noise.
        void Spray(V O,int Seed,int Count,double T,double Aim,double Spread,double Range,C Hue,C Core)
        {
            FRandomStream Stream(Seed);
            for(int J=0;J<Count;++J)
            {
                const double A=Aim+(2.*Stream.FRand()-1.)*Spread;
                const double Speed=Range*(.36+.64*Stream.FRand());
                const double End=.55+.45*Stream.FRand();
                const double W=1.65+2.4*Stream.FRand();
                const double U=Unit(T/End), K=1.-U;
                if(K<=0.) continue;
                const V D=Dir(A);
                const V Tip=O+D*(Speed*(.13+U*(1.55-.68*U)))-V(0.,T*T*Range*.36);
                const V Tail=Tip-D*(Speed*(.04+.26*K))+V(0.,T*Range*.042);
                Fleck(Tail,Tip,W*(.48+.52*K),Fade(Hue,K*.16),Fade(J%3?Hue:Core,Unit(3.*K)));
                if(J%3==1)
                    Fleck((Tail+Tip)*.5,Tip,W*.43,Fade(Hue,K),Fade(Core,Unit(2.7*K)));
            }
        }

        void Contact(const DW::Unit& Fighter,int Seed)
        {
            const int Kind=Fighter.Mark;
            const double T=Unit((16.-Fighter.Flash)/16.), K=1.-T;
            const double Hot=Unit(1.-T*2.6);
            const bool Rear=Kind==DW::Cover;
            if(Kind==DW::Block || Rear)
            {
                const double Side=Rear?-1.:1.;
                const double H=Fighter.ImpactMove==DW::Sweep?46.:Fighter.Act==DW::LowGuard?72.:119.;
                const C Hue=Rear?Violet:Azure;
                const V O(0.,H), P(Side*(Rear?(Fighter.ImpactMove==DW::Sweep?39.:56.):68.),H);
                const V Radius(P.X,Fighter.ImpactMove==DW::Sweep?44.:Rear?63.:78.);
                // Curved, braced front guard. A split ward flares on the back.
                Halo(P,V(32.,45.),Fade(Hue,K*.62));
                Arc(O,Radius,-1.04,2.08,13.,Fade(Ink,K*.66));
                Arc(O,Radius,-1.04,2.08,8.,Fade(Hue,K));
                Arc(O,Radius,-.88,1.76,3.,Fade(Ice,K));
                for(int S : {-1,1})
                {
                    const V Root=P+V(-Side*10.,S*6.);
                    const V End=P+V(-Side*29.,S*(Rear?40.:53.));
                    Fleck(Root,End,Rear?6.:3.,Fade(Ice,K),Fade(Hue,.6*K),.21);
                    if(Rear)
                        Fleck(P+V(Side*6.,S*3.),P+V(-Side*9.,S*39.),4.,Fade(Violet,K),Fade(Ice,K),.42);
                }
                Spray(P,Seed,Rear?10:14,T,Rear?UE_DOUBLE_PI:0.,1.47,Rear?78.:96.,Hue,Ice);
                Glint(P,.98*Side,16.+22.*Hot,Ice,Unit(K*1.6));
                return;
            }
            const V P(Kind==DW::Tech?43.:8.,Fighter.ImpactMove==DW::Sweep?46.:111.);
            if(Kind==DW::Tech || Kind==DW::Shove)
            {
                const bool Escape=Kind==DW::Tech;
                const C Hue=Escape?Jade:Gold;
                const V Radius(20.+46.*(1.-K*K),32.+44.*(1.-K*K));
                for(int S : {-1,1})
                {
                    Arc(P,Radius,S*UE_DOUBLE_PI*.5-.96,1.92,6.*K,Fade(Hue,K));
                    Spray(P,Seed+S,7,T,S>0?0.:UE_DOUBLE_PI,.75,85.,Hue,Ice);
                }
                Glint(P,.07,48.,Hue,Hot);
                return;
            }
            const bool Heavy=Kind==DW::Counter || Kind==DW::Punish;
            const bool Light=Kind==DW::Glance;
            if(!Heavy && !Light && Kind!=DW::Hit) return;
            const C Hue=Light?Azure:(Kind==DW::Punish?Violet:Ember);
            const C Edge=Light?Ice:Gold;
            const double Size=Light?.55:(Heavy?1.26:1.);
            Halo(P,V(51.,40.)*Size,Fade(Hue,Hot*.83));
            Spray(P,Seed,Light?6:(Heavy?21:14),T,2.86,1.31,109.*Size,Hue,Edge);
            if(!Light) Spray(P,Seed+43,7,T,.39,1.26,78.*Size,Gold,Ivory);
            if(Heavy || (!Light && Seed%3==0))
            {
                const V Axis=Dir((Seed&1)?.96:-.69), N=Normal(Axis);
                const V A=P-Axis*(65.*Size*K), B=P+Axis*(Size*(57.+38.*T));
                const double Power=Unit(1.-T*1.84);
                Fleck(A,B,12.*Power,Fade(Wine,Power),Fade(Hue,Power),.47);
                Fleck(A,B,4.*Power,Fade(Gold,Power),Fade(Ivory,Power),.53);
                Fleck(A+N*6.,P+N*10.,1.9,Fade(Hue,0.),Fade(Edge,Power));
            }
            Glint(P,-.19,Size*(28.+Hot*24.),Edge,Unit(Hot*1.45));
        }

        void Burst(double T,int Seed)
        {
            const double K=1.-T, Reach=1.-K*K*K;
            const V O(0.,98.);
            Halo(O,V(95.,104.),Fade(Violet,K*K*.48));
            for(int J=0;J<3;++J)
            {
                const double A=J*2.*UE_DOUBLE_PI/3.+Reach*1.85;
                const V Radius(42.+102.*Reach,44.+70.*Reach);
                Arc(O,Radius,A,1.82,16.*K,Fade(Violet,K*.82));
                Arc(O,Radius,A+.21,1.61,6.*K,Fade(Ice,K));
                Arc(O,Radius*1.085,A+.62,1.38,3.,Fade(Jade,K));
                const V P=O+Dir(A+1.74)*Radius;
                Glint(P,A+.14,21.*K,Jade,K);
            }
            Spray(O,Seed,24,T,0.,UE_DOUBLE_PI,163.,Violet,Ice);
            Glint(O,.08,74.,Ice,Unit(1.-T*4.));
        }

        // Brief accents on the leading side of an attack, also visible on
        // unfocused enemies. Leave the blade trail itself to the puppet.
        void Strike(const DW::Unit& Fighter)
        {
            const auto& MoveData=DW::Moves[Fighter.Act];
            const int ToHit=MoveData.Startup-Fighter.Age;
            if(ToHit<=-MoveData.Active) return;
            if(Fighter.Act==DW::Jab)
            {
                if(ToHit>1) return;
                const double Power=Unit((MoveData.Active+ToHit)/3.);
                const V Tip(MoveData.Reach-6.*FMath::Max(ToHit,0),116.);
                Fleck(Tip-V(46.,3.),Tip,3.,Fade(Gold,0.),Fade(Ivory,Power));
                Glint(Tip,.06,13.,Ivory,Power);
                return;
            }
            const bool Low=Fighter.Act==DW::Sweep;
            const double Lead=Low?6.:11.;
            if(ToHit>=Lead) return;
            const double T=Unit(1.-ToHit/Lead);
            const double Power=Unit(T*3.)*Unit(1.+double(ToHit)/MoveData.Active);
            const double Travel=T*T;
            const V O=Low?V(35.,59.):V(37.,94.);
            const V Radius=Low?V(116.,27.):V(129.,112.);
            const double A=Low?(-1.57+1.23*Travel):(1.44-1.06*Travel);
            const double Span=Low?.68:-.61;
            const C Hue=Low?Ember:Gold;
            Arc(O,Radius,A-Span,Span,5.,Fade(Hue,.66*Power),10);
            Arc(O,Radius,A-Span*.78,Span*.78,2.,Fade(Ivory,.91*Power),8);
            Glint(O+Dir(A)*Radius,Low?.17:-.99,10.+9.*T,Hue,Power);
        }

        // The spell winds up in the hand. Only a live shot gets a floor seal,
        // so an interrupted startup leaves no lingering hazard indication.
        void Windup(const DW::Unit& Fighter,double Seconds)
        {
            const bool Spell=Fighter.Act==DW::Pillar;
            const int Startup=DW::Moves[Fighter.Act].Startup;
            if(Fighter.Age>Startup+3) return;
            const double T=Unit(double(Fighter.Age)/Startup);
            const double Power=Unit(2.8*T)*Unit((Startup+4.-Fighter.Age)/4.);
            const double Drive=Unit((T-.51)*3.);
            const V O=Spell?V(42.+75.*Drive,193.-25.*Drive):V(51.+79.*Drive,103.+23.*Drive);
            const double A=Seconds*5.;
            if(Spell)
            {
                const double Radius=39.-19.*T;
                Halo(O,V(35.,35.),Fade(Ember,Power*.47));
                for(int J=0;J<3;++J)
                {
                    const double Start=A+J*2.*UE_DOUBLE_PI/3.;
                    Arc(O,V(Radius,Radius),Start,1.63,3.2,Fade(Gold,Power),9);
                    const V Axis=Dir(Start+1.62);
                    Fleck(O+Axis*(Radius+6.),O+Axis*(Radius-6.),4.,Fade(Ember,Power),Fade(Ivory,Power),.5);
                }
            }
            const double Fire=Unit((T-(Spell?.68:.36))/(Spell?.32:.64));
            Glint(O,Spell?A*.23:.06,Spell?26.:31.,Gold,Power*Fire);
        }

        void Seal(const DW::Shot& Shot,int Seed)
        {
            const V O(0.,2.);
            if(Shot.Life<=9)
            {
                const double T=(9.-Shot.Life)/9., K=1.-T;
                // Relic mesh owns the column. Only add the lip and ejecta.
                Arc(O,V(68.+18.*T,18.+7.*T),0.,-UE_DOUBLE_PI,7.*K,Fade(Ivory,K));
                Spray(O,Seed,19,T,UE_DOUBLE_PI*.5,.71,178.,Gold,Ivory);
                return;
            }
            const double T=Unit((40.-Shot.Life)/30.);
            const double Heat=T*T;
            const V Rim(86.,25.);
            const C Fire=FLinearColor::LerpUsingHSV(Ember,Gold,float(Heat));
            Halo(O,Rim,Fade(Wine,.89));
            Halo(O,Rim*.91,Fade(Ember,.39+Heat*.46));
            for(int S : {-1,1})
            {
                // Keep both ends fixed at the actual damage bounds. The inner
                // ring fills from the outer tips towards the central sigil.
                Arc(O,Rim,S*UE_DOUBLE_PI*.5-UE_DOUBLE_PI*.5,UE_DOUBLE_PI,7.,Fade(Ink,.8),24);
                Arc(O,Rim,S*UE_DOUBLE_PI*.5-UE_DOUBLE_PI*.5,UE_DOUBLE_PI,3.6,Fire,24);
                for(int D : {-1,1})
                    Arc(O,Rim*.83,S>0?0.:UE_DOUBLE_PI,D*UE_DOUBLE_PI*.5*T,3.2,Fade(Ivory,.91),12);
                const V P=O+V(86.*S,0.);
                const double H=21.+56.*Heat;
                Fleck(P-V(0.,6.),P+V(0.,H),8.,Wine,Fire,.22);
                Fleck(P,P+V(0.,H*.91),3.,Gold,Ivory,.18);
                Fleck(P+V(-S*17.,8.),P+V(0.,20.),3.,Ember,Ivory,.72);
                Glint(P,0.,10.+Heat*9.,Gold,.85);
                const V Mid=O+V(0.,16.*S);
                Stroke(Mid,O+V(-36.,0.),2.,Fire);
                Stroke(Mid,O+V(36.,0.),2.,Fire);
            }
            for(int J=0;J<13;++J)
            {
                const double U=Cycle(T*1.45+J*.618);
                const V P=O+V((J-6.)*12.,U*(28.+69.*Heat));
                Fleck(P,P+V(0.,6.+14.*Heat),2.4,Fade(Ember,0.),Fade(Gold,(1.-U)*T));
            }
            Glint(O,UE_DOUBLE_PI*.5,16.+Heat*33.,Ivory,.39+.61*Heat);
        }
    };

    FDWCombatInk CombatInk;
    const bool UseSpellArt=DWSpellSheet()!=nullptr;
    // The camera looks along +Y, so positive world X can be screen left.
    const FVector FxBasis=(Project(FVector(100.,0.,100.))-Project(FVector::ZeroVector))*.01;
    auto FxAnchor=[&](int WorldX,int Lane,int Height,int Facing)
    {
        const FVector Screen=Project(FVector(WorldX,(Lane-1)*430.,Height));
        CombatInk.Base=FVector2D(Screen.X,Screen.Y);
        CombatInk.Scale=FVector2D(FxBasis.X*Facing,FxBasis.Y);
        const double Border=FMath::Abs(FxBasis.X)*262.;
        return Screen.X>=-Border && Screen.X<=Canvas->ClipX+Border
            && Screen.Y>=-Border && Screen.Y<=Canvas->ClipY+Border;
    };
    if(!UseSpellArt) for(int FxIndex=0;FxIndex<DW::Count;++FxIndex)
    {
        const auto& FxShot=R.Shots[FxIndex];
        if(FxShot.Life>0 && FxShot.DX==0 && FxAnchor(FxShot.X,FxShot.Lane,0,1))
            CombatInk.Seal(FxShot,FxIndex*137+FxShot.X);
    }
    for(int FxIndex=0;FxIndex<DW::Count;++FxIndex)
    {
        const auto& FxUnit=R.F[FxIndex];
        const bool FxCasting=FxUnit.Act==DW::Pillar || FxUnit.Act==DW::Bolt;
        const bool FxStrike=FxUnit.Act>=DW::Jab && FxUnit.Act<=DW::Sweep;
        if(!FxCasting && !FxStrike && FxUnit.Act!=DW::Burst && FxUnit.Flash<=0) continue;
        if(!FxAnchor(FxUnit.X,FxUnit.Lane,FxUnit.Z,FxUnit.Face)) continue;
        if(FxCasting && !UseSpellArt) CombatInk.Windup(FxUnit,Time);
        if(FxStrike) CombatInk.Strike(FxUnit);
        if(FxUnit.Act==DW::Burst)
            CombatInk.Burst(FDWCombatInk::Unit(FxUnit.Age/21.),FxIndex*503+23);
        const bool SpellContact=FxUnit.Mark==DW::Block || FxUnit.Mark==DW::Cover ||
            FxUnit.ImpactMove==DW::Bolt || FxUnit.ImpactMove==DW::Pillar;
        if(FxUnit.Flash>0 && !(UseSpellArt && SpellContact))
            CombatInk.Contact(FxUnit,FxIndex*503+R.Frame+FxUnit.Flash);
    }
    if(CombatInk.Tris.Num())
    {
        // Get Canvas's solid white texture without requiring a RenderCore dependency.
        const FCanvasTileItem FxWhite(FVector2D::ZeroVector,FVector2D(1.,1.),FLinearColor::White);
        FCanvasTriangleItem FxBatch(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,FxWhite.Texture);
        FxBatch.BlendMode=SE_BLEND_Translucent;
        FxBatch.TriangleList=MoveTemp(CombatInk.Tris);
        Canvas->DrawItem(FxBatch);
    }
}
