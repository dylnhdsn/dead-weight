// Included after DWFX.inl in ADWHUD::DrawHUD. Work in local centimetres,
// mirroring the bolt's X axis so its debris always trails the moving shot.
{
    struct FDWLowMagic
    {
        using V = FVector2D;
        using C = FLinearColor;
        TArray<FCanvasUVTri> Tris;
        V Origin, Scale;
        const C Coal{.024f,.012f,.009f}, Rust{.31f,.072f,.012f}, Ochre{.78f,.33f,.053f};
        const C Soot{.043f,.021f,.065f}, Violet{.24f,.105f,.36f}, Lilac{.49f,.31f,.57f};

        static C Tint(C Hue,double Alpha)
        {
            Hue.A=float(FMath::Clamp(Alpha,0.,1.));
            return Hue;
        }
        void Tri(V A,V B,V D,C CA,C CB,C CD)
        {
            if(Tris.IsEmpty()) Tris.Reserve(64);
            auto& T=Tris.AddDefaulted_GetRef();
            T.V0_Pos=Origin+A*Scale; T.V0_Color=CA;
            T.V1_Pos=Origin+B*Scale; T.V1_Color=CB;
            T.V2_Pos=Origin+D*Scale; T.V2_Color=CD;
        }

        // A chipped, dark underside with just one incandescent facet.
        void Flake(V At,V Axis,double Width,double Alpha,C Face)
        {
            const V N=V(-Axis.Y,Axis.X).GetSafeNormal()*Width;
            const V Heel=At-Axis, Tip=At+Axis*.72, Edge=At+N*.64;
            const C Dark=Tint(Coal,Alpha), Hot=Tint(Face,Alpha);
            Tri(Heel,Tip,At-N,Dark,Dark,Dark);
            Tri(Heel,Edge,Tip,Tint(Rust,.38*Alpha),Hot,Hot);
        }

        void Bolt(const DW::Shot& Shot,int Slot,double Seconds)
        {
            const double Beat=Seconds*5.3+Slot*.37;
            const double Hop=Beat-FMath::FloorToDouble(Beat);
            const double Lift=4.*Hop*(1.-Hop);
            const V Spark(-27.+40.*Hop,5.+10.*Lift);
            const V Axis(4.,3.6*(1.-2.*Hop));
            const C Heat=Tint(Ochre,.52*Lift);
            Tri(Spark-Axis*3.,Spark+V(0.,1.4),Spark-V(0.,1.4),Tint(Rust,0.),Heat,Heat);
            Flake(Spark,Axis,2.4,.91*Lift,Ochre);

            // Reconstruct only the last few frames of flight. Nothing sheds
            // before launch, and a hit or lane change leaves no cached trail.
            const double Age=66.-Shot.Life;
            for(int J=0;J<8;++J)
            {
                const double Frames=FMath::Fmod(Age+J*5.+Slot,8.);
                if(Frames>Age) continue;
                const double U=Frames/8., Seed=Slot*2.17+J*4.13;
                const double Kick=FMath::Sin(Seed)*18.+8.;
                const double X=-13.-Frames*FMath::Abs(Shot.DX)*(.7+.13*FMath::Cos(Seed));
                const double Z=7.*FMath::Cos(Seed*1.6)+U*(Kick-19.*U);
                const V Slant(1.8+.75*(J%3),1.45*FMath::Sin(Seed+Frames*1.29));
                Flake(V(X,Z),Slant,1.1+.39*(J%3),.92*(1.-U*U),J%3?Rust:Ochre);
            }
        }

        void Gather(const DW::Shot& Shot,int Slot)
        {
            FRandomStream Grain(Shot.X+Slot*137);
            for(int J=0;J<16;++J)
            {
                const double Start=Grain.FRand()*.51, End=.74+Grain.FRand()*.26;
                const double Reach=83.+Grain.FRand()*39., Rise=8.+Grain.FRand()*24.;
                const double U=((40.-Shot.Life)/30.-Start)/(End-Start);
                if(U<=0. || U>=1.) continue;
                // Accelerate inwards, skimming the rim before diving into the seal.
                const double Side=J%2?1.:-1., Arc=4.*U*(1.-U);
                const V At(Side*(Reach*(1.-U*U)+4.),3.+Rise*Arc+J%4);
                const V Axis(-Side*(1.5+3.8*U*U),1.9*(1.-2.*U));
                Flake(At,Axis,1.25+.36*(J%3),.87*Arc,J%3?Ochre:Rust);
            }
        }

        void Smoke(int Life,double Seconds)
        {
            const double U=(9.5-Life)/9.;
            const double Strength=FMath::Sin(UE_DOUBLE_PI*U);
            for(int J=0;J<5;++J)
            {
                // Bent, split strokes at the foot of the column. Leave the
                // centre open for the relic mesh and the existing impact lip.
                const double Side=J%2?1.:-1., Lift=U*(10.+J*2.);
                const double Curl=3.*FMath::Sin(Seconds*13.+J*4.);
                const V Root(Side*(24.+J*7.+U*9.),3.+Lift);
                const V Bend=Root+V(Side*(11.+Curl),6.+J%3*3.+U*9.);
                const V Tip=Bend+V(Side*(5.+J*2.-Curl),9.+(J*7)%13+Lift);
                const V Brush(Side*(3.1+Strength*2.4),-1.3);
                const C Low=Tint(Soot,.74*Strength), Mid=Tint(Violet,.61*Strength);
                const C Dry=Tint(Violet,0.), Edge=Tint(Lilac,.45*Strength);
                Tri(Root-Brush,Root+Brush*.4,Bend+Brush,Low,Low,Mid);
                Tri(Root-Brush,Bend+Brush,Bend-Brush*.5,Low,Mid,Mid);
                Tri(Bend-Brush*.5,Bend+Brush,Tip,Mid,Mid,Dry);
                Tri(Bend+Brush*.58,Bend+Brush*1.3,Tip+Brush*1.8,Edge,Mid,Dry);
                Tri(Root-Brush*1.6,Root-Brush*1.1,Bend-Brush,Mid,Edge,Dry);
            }
        }
    };

    FDWLowMagic Cinders;
    for(int Slot=0;Slot<DW::Count;++Slot)
    {
        const DW::Shot& Shot=R.Shots[Slot];
        if(Shot.Life<=0 || Shot.Lane!=R.F[Me].Lane) continue;
        FVector Anchor(Shot.X,(Shot.Lane-1)*430.,0.);
        if(Shot.DX)
        {
            // Match the central face of DWEnamel::Bolt or the whitebox shaft.
            const double Depth=P->ArtMode?-47.:-12.;
            Anchor+=FVector(0.,Depth,95.-(P->ArtMode?Depth*.30573:0.));
        }
        const FVector Screen=Project(Anchor);
        const FVector Basis=(Project(Anchor+FVector(100.,0.,100.))-Screen)*.01;
        const double Margin=FMath::Abs(Basis.X)*140.;
        if(Screen.X < -Margin || Screen.X>Canvas->ClipX+Margin ||
           Screen.Y < -Margin || Screen.Y>Canvas->ClipY+Margin) continue;
        Cinders.Origin=FVector2D(Screen.X,Screen.Y);
        Cinders.Scale=FVector2D(Shot.DX<0?-Basis.X:Basis.X,Basis.Y);
        if(Shot.DX) Cinders.Bolt(Shot,Slot,Time);
        else if(Shot.Life>9) Cinders.Gather(Shot,Slot);
        else Cinders.Smoke(Shot.Life,Time);
    }
    if(!Cinders.Tris.IsEmpty())
    {
        const FCanvasTileItem WhiteTile(FVector2D::ZeroVector,FVector2D(1.,1.),FLinearColor::White);
        FCanvasTriangleItem Batch(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,WhiteTile.Texture);
        Batch.BlendMode=SE_BLEND_Translucent;
        Batch.TriangleList=MoveTemp(Cinders.Tris);
        Canvas->DrawItem(Batch);
    }
}
