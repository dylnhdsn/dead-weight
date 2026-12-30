// LowMagic.png, 1672 x 941. Each original drawing has its own registration
// point. Keep the painted edges intact and mirror UVs around the contact point.
if (UTexture2D* SpellArt = DWSpellSheet())
{
    struct FSpellCell { int Left, Top, PivotX, PivotY; };
    constexpr FSpellCell Cells[3][4] = {
        {{4,17,199,274}, {411,17,740,191}, {824,17,993,274}, {1243,17,1438,274}},
        {{4,305,203,562}, {411,305,604,562}, {824,305,1006,562}, {1243,305,1431,562}},
        {{4,598,209,855}, {411,598,606,855}, {824,598,1023,855}, {1243,598,1430,855}}
    };
    const double StepX = (Project(FVector(100.,0.,0.)) - Project(FVector::ZeroVector)).X * .01;
    const int ViewLane = R.F[Me].Lane;
    auto PaintSpell = [&](int Row, int Key, int X, int Z, int Dir, double Size, double Alpha)
    {
        if (Alpha <= 0. || StepX == 0.) return;
        const FSpellCell& Cell = Cells[Row][Key];
        const FVector Pin = Project(FVector(X, (ViewLane-1)*430., Z));
        const double Scale = FMath::Abs(StepX)*Size;
        const bool Flip = StepX*Dir < 0.;
        // The flying coal is the top of drawing two. Leave its painted
        // ground line at the launch site instead of carrying it through air.
        const int H = Row==0 && Key==1 ? 231 : 272;
        const int Width = FMath::RoundToInt32(404.*Scale);
        const int Height = FMath::RoundToInt32(H*Scale);
        const int Pivot = Cell.PivotX - Cell.Left;
        const int Left = FMath::RoundToInt32(Pin.X - (Flip ? 404-Pivot : Pivot)*Scale);
        const int Top = FMath::RoundToInt32(Pin.Y - (Cell.PivotY-Cell.Top)*Scale);
        if (Left >= Canvas->ClipX || Top >= Canvas->ClipY || Left+Width<=0 || Top+Height<=0) return;
        DrawTexture(SpellArt, float(Left), float(Top), float(Width), float(Height),
            (Cell.Left+(Flip ? 404.f : 0.f))/1672.f, Cell.Top/941.f,
            (Flip ? -404.f : 404.f)/1672.f, H/941.f,
            FLinearColor(1.f,1.f,1.f,float(FMath::Min(1.,Alpha))), BLEND_Translucent);
    };

    for (int Index=0; Index<DW::Count; ++Index)
    {
        const DW::Unit& Actor = R.F[Index];
        const DW::Shot& CastShot = R.Shots[Index];
        if (Actor.Act==DW::Bolt && Actor.Lane==ViewLane)
        {
            const int Until = DW::Moves[DW::Bolt].Startup - Actor.Age;
            const int StartX = Actor.X + 46*Actor.Face;
            if (Until>0)
                PaintSpell(0,0,StartX,0,Actor.Face,.63,Actor.Age/5.);
            else if (Until>-8)
                PaintSpell(0,3,StartX,0,Actor.Face,.63,(8.+Until)/9.);
        }
        if (CastShot.Lane!=ViewLane) continue;
        const int Life = CastShot.Life;
        if (CastShot.DX)
        {
            if (Life>0)
                PaintSpell(0,1,CastShot.X,95,CastShot.DX,.65,1.);
            continue;
        }
        const int Dir = CastShot.X < Actor.X ? -1 : 1;
        if (Life>9)
        {
            // The amber warning remains grounded until the first active tick.
            PaintSpell(1,0,CastShot.X,0,Dir,1.10,.65+(40-Life)*.014);
        }
        else if (Life>0)
        {
            PaintSpell(1,Life>=5 ? 1 : 2,CastShot.X,0,Dir,.98,1.);
        }
        else if (Actor.Alive() && Actor.Mana<=96 && Actor.Mana>79)
        {
            // Pillar starts at 135 cooldown and 39 life. Its last coordinates
            // survive expiry in both local raids and client snapshots.
            PaintSpell(1,3,CastShot.X,0,Dir,.98,(Actor.Mana-79)/12.);
        }
    }

    for (const auto& Target : R.F)
    {
        if (Target.Lane!=ViewLane || Target.Flash<=0 || Target.Status==DW::Escaped) continue;
        const int Age = 16-Target.Flash + (Target.Status==DW::Dead ? Target.Age : 0);
        if (Age>=16) continue;
        const bool Rear = Target.Mark==DW::Cover;
        const int Side = Rear ? -Target.Face : Target.Face;
        if (Target.Mark==DW::Block || Rear)
        {
            const int Key = Age<2 ? 0 : Age<3 ? 1 : Age<9 ? 2 : 3;
            const double Size = Target.ImpactMove==DW::Sweep ? .51 :
                Target.Act==DW::LowGuard ? .66 : Rear ? .77 : .89;
            PaintSpell(2,Key,Target.X+Side*6,Target.Z,Side,Size,(16.-Age)/6.);
        }
        else if (Target.ImpactMove==DW::Bolt)
        {
            // A hit removes the projectile on the same tick, including
            // point-blank casts with no visible frame of flight.
            int HitX = Target.X+Side*39;
            int Dir = -Side;
            if (Target.Owner>=0 && Target.Owner<DW::Count)
            {
                const auto& Last = R.Shots[Target.Owner];
                if (Last.DX && Last.Lane==ViewLane && !Last.Life && FMath::Abs(Last.X-Target.X)<150)
                {
                    HitX = Last.X;
                    Dir = Last.DX;
                }
            }
            PaintSpell(0,Age<7 ? 2 : 3,HitX,0,Dir,.76,(16.-Age)/7.);
        }
    }
}
else
{
    #include "DWLowMagic.inl"
}
