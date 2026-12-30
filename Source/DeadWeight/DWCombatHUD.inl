// Included inside ADWHUD::DrawHUD. All coordinates below are in 1080p design units.
if (Canvas && GEngine && GEngine->GetLargeFont() && Canvas->ClipX > 0 && Canvas->ClipY > 0 && Me >= 0 && Me < 2)
{
    const DW::Unit& Hero = R.F[Me];
    const float UI = FMath::Min(Canvas->ClipX / 1920.f, Canvas->ClipY / 1080.f);
    const float W = Canvas->ClipX / UI, H = Canvas->ClipY / UI, Mid = W * .5f;
    const FLinearColor Ink(.005f,.006f,.011f,.92f), Black(.002f,.002f,.004f);
    const FLinearColor Bone(1.f,.91f,.73f), Gold(.91f,.59f,.22f), Bronze(.37f,.215f,.08f);
    const FLinearColor Ash(.54f,.50f,.43f), Scarlet(1.f,.18f,.13f);
    const FLinearColor Aqua(.19f,.91f,.88f);
    const float Pulse = .5f + .5f * FMath::Sin(Time * 5.f);
    auto Box = [&](float X, float Y, float DX, float DY, FLinearColor Tint)
    {
        if (DX > 0 && DY > 0)
            DrawRect(Tint, X*UI, Y*UI, FMath::Max(1.f, DX*UI), FMath::Max(1.f, DY*UI));
    };
    auto Stroke = [&](float X, float Y, float X2, float Y2, FLinearColor Tint, float Pen=1.5f)
    {
        DrawLine(X*UI, Y*UI, X2*UI, Y2*UI, Tint, FMath::Max(1.f, Pen*UI));
    };
    auto Gem = [&](float X, float Y, float Radius, FLinearColor Tint, float Pen=1.5f)
    {
        Stroke(X-Radius,Y, X,Y-Radius, Tint,Pen);
        Stroke(X,Y-Radius, X+Radius,Y, Tint,Pen);
        Stroke(X+Radius,Y, X,Y+Radius, Tint,Pen);
        Stroke(X,Y+Radius, X-Radius,Y, Tint,Pen);
    };
    // Request glyphs at their final point size for crisp text at each resolution.
    struct FRaidText final : FCanvasTextItem
    {
        using FCanvasTextItem::FCanvasTextItem;
        using FCanvasTextItem::GetTextSize;
    };
    const UFont* const RaidFont = GEngine->GetLargeFont();
    const FSlateFontInfo FaceUI = RaidFont->GetLegacySlateFontInfo();
    const float PointScale = UI*FaceUI.Size/FMath::Max(1.f,RaidFont->GetMaxCharHeight());
    const float DPI = FMath::Max(.01f,Canvas->GetDPIScale());
    auto Type = [&](const FString& Words, float X, float Y, float Em, FLinearColor Tint,
                    float Anchor=0.f, float Available=1000.f)
    {
        FSlateFontInfo FontUI = FaceUI;
        FontUI.Size = FMath::Max(6.f,FMath::RoundToFloat(Em*PointScale));
        if (Em>=30.f) FontUI.TypefaceFontName = FName(TEXT("Bold"));
        FRaidText Run(FVector2D::ZeroVector,FText::FromString(Words),FontUI,Tint);
        FVector2D Extent = Run.GetTextSize(DPI);
        const float Limit = Available*UI*DPI;
        if (Extent.X>Limit)
        {
            Run.SlateFontInfo.GetValue().Size = FMath::Max(5.f,FMath::FloorToFloat(FontUI.Size*Limit/float(Extent.X)));
            Extent = Run.GetTextSize(DPI);
        }
        Run.Position = FVector2D(FMath::RoundToFloat(X*UI*DPI-float(Extent.X)*Anchor)/DPI,
                                 FMath::RoundToFloat(Y*UI*DPI-float(Extent.Y)*.5f)/DPI);
        Canvas->DrawItem(Run);
    };
    auto Banner = [&](float X, float Y, float DX, float DY)
    {
        Box(X,Y+3,DX,DY,FLinearColor(0,0,0,.36f));
        Box(X,Y,DX,DY,Ink);
        Box(X,Y,DX,1,Bronze);
        Box(X+5,Y+DY-1,DX-10,1,Bronze);
        for (int D : {-1,1})
        {
            const float End = X + (D<0 ? DX : 0.f);
            Stroke(End,Y,End+D*36,Y,Gold,2);
            Stroke(End,Y,End,Y+10,Gold,2);
            Stroke(End,Y+11,End+D*11,Y,Bronze);
        }
    };
    auto Keycap = [&](const TCHAR* KeyName, float X, float Y, float DX, bool Bright=true)
    {
        Box(X,Y-14,DX,28,Bright ? Gold : Bronze);
        Box(X+1,Y-13,DX-2,25,Bright ? FLinearColor(.075f,.047f,.025f) : Black);
        Type(KeyName,X+DX*.5f,Y,22,Bright ? Bone : Ash,.5f,DX-6);
    };
    struct FRelicHUD { int Bit; const TCHAR* Title; const TCHAR* Effect; };
    const FRelicHUD RelicsUI[] = {
        {DW::Quarrel,TEXT("QUARREL"),TEXT("U   BOLT")},
        {DW::Seal,   TEXT("SEAL"),   TEXT("I   PILLAR")},
        {DW::Pommel, TEXT("POMMEL"), TEXT("JAB +2 ON BLOCK")},
        {DW::Bell,   TEXT("BELL"),   TEXT("EXTRA PUSHBACK")},
        {DW::Crown,  TEXT("CROWN"),  TEXT("-15% DAMAGE TAKEN")}
    };
    auto RelicNames = [&](int Bits)
    {
        FString Names;
        for (const auto& Entry : RelicsUI)
        {
            if (!(Bits & Entry.Bit)) continue;
            if (!Names.IsEmpty()) Names += TEXT("  /  ");
            Names += Entry.Title;
        }
        return Names;
    };

    if (Hero.Status != DW::Playing)
    {
        const bool Saved = Hero.Status == DW::Escaped;
        const FString Haul = RelicNames(Hero.Bag);
        const FLinearColor Accent = Saved ? Gold : Scarlet;
        const float Y = H*.58f;
        Banner(Mid-375,Y,750,252);
        Gem(Mid,Y,13,Accent,2);
        Gem(Mid,Y,6,Bone,2);
        Type(Saved ? TEXT("ESCAPED") : TEXT("SLAIN"),
             Mid,Y+60,68,Saved ? Bone : Accent,.5f);
        Type(FString::Printf(TEXT("%d  %s"),Hero.Kills,Hero.Kills==1 ? TEXT("KILL") : TEXT("KILLS")),Mid,Y+116,25,Gold,.5f);
        Type(Saved ? (Haul.IsEmpty() ? FString(TEXT("NO RELICS")) : FString(TEXT("BANKED   /   ")) + Haul)
                   : FString(TEXT("NO RELICS BANKED")),Mid,Y+152,24,Bone,.5f,690);
        Box(Mid-255,Y+180,510,1,Bronze);
        Keycap(TEXT("ENTER"),Mid-140,Y+214,78);
        Type(TEXT("/"),Mid-45,Y+214,22,Ash,.5f);
        Keycap(TEXT("H"),Mid-29,Y+214,32);
        Type(TEXT("HIDEOUT"),Mid+24,Y+214,24,Bone);
    }
    else
    {
        const bool Gate = R.AtGate(Me);
        const int Chest = R.CacheAt(Me);
        const bool HasChest = Chest>=0 && Chest<DW::Caches && R.Chests[Chest].Items;
        const int Axis = Project(FVector(100,0,0)).X < Project(FVector::ZeroVector).X ? -1 : 1;
        auto IsTarget = [&](int ID)
        {
            return ID>=0 && ID<DW::Count && ID!=Me && R.F[ID].Alive() && R.F[ID].Lane==Hero.Lane
                && FMath::Abs(R.F[ID].X-Hero.X)<=560 && !DW::Separated(Hero.X,R.F[ID].X,Hero.Lane);
        };
        int Focus = IsTarget(Hero.Focus) ? Hero.Focus : R.Enemy(Me);
        if (!IsTarget(Focus)) Focus=-1;
        const DW::Unit* Target = Focus>=0 ? &R.F[Focus] : nullptr;
        int Flank = -1;
        for (int I=0; I<DW::Count; ++I)
        {
            if (!IsTarget(I) || I==Focus || FMath::Abs(R.F[I].X-Hero.X)>270) continue;
            if (Flank<0 || (R.F[I].Attacking() && !R.F[Flank].Attacking()) ||
                (R.F[I].Attacking()==R.F[Flank].Attacking() &&
                 FMath::Abs(R.F[I].X-Hero.X)<FMath::Abs(R.F[Flank].X-Hero.X))) Flank=I;
        }

        // The two sides share the same geometry, reflected about the duel diamond.
        // Read HP and Reserve directly so the values change on the exact swap frame.
        TArray<FCanvasUVTri> Mesh;
        Mesh.Reserve(192);
        using Point2 = FVector2D;
        auto Triangle = [&](Point2 A, Point2 B, Point2 C, FLinearColor CA, FLinearColor CB, FLinearColor CC)
        {
            auto& Tri=Mesh.AddDefaulted_GetRef();
            Tri.V0_Pos=A*UI; Tri.V1_Pos=B*UI; Tri.V2_Pos=C*UI;
            Tri.V0_Color=CA; Tri.V1_Color=CB; Tri.V2_Color=CC;
        };
        auto Quad = [&](Point2 A, Point2 B, Point2 C, Point2 D, FLinearColor Top, FLinearColor Bottom)
        {
            Triangle(A,B,C,Top,Top,Bottom);
            Triangle(A,C,D,Top,Bottom,Bottom);
        };
        auto Diamond = [&](float X,float Y,float Radius,FLinearColor High,FLinearColor Low)
        {
            Quad(Point2(X-Radius,Y),Point2(X,Y-Radius),Point2(X+Radius,Y),Point2(X,Y+Radius),High,Low);
        };
        const FLinearColor Graphite(.013f,.015f,.020f), Shade(0,0,0,.33f);
        const float Margin=FMath::Max(54.f,Mid-916.f);
        const float Span=Mid-50.f-Margin;
        for (int Side : {1,-1})
        {
            const bool Local=Side==1;
            const DW::Unit* Unit=Local ? &Hero : Target;
            if (!Unit) continue;
            const float Edge=Local ? Margin : W-Margin;
            auto Pt=[&](float X,float Y){return Point2(Edge+Side*X,Y);};
            auto Strip=[&](float A,float B,float Y,float Tall,float Tilt,FLinearColor High,FLinearColor Low)
            {
                if (B>A)
                    Quad(Pt(A,Y),Pt(B,Y),Pt(B+Tilt,Y+Tall),Pt(A+Tilt,Y+Tall),High,Low);
            };
            const float Ratio=FMath::Clamp(float(Unit->HP)/FMath::Max(1,Unit->MaxHP),0.f,1.f);
            const float End=Ratio*Span;
            const FLinearColor Hot=Local ? FLinearColor(1.f,.119f,.054f) : FLinearColor(.054f,.77f,.79f);
            const FLinearColor Cold=Local ? FLinearColor(.35f,.009f,.018f) : FLinearColor(.007f,.235f,.26f);
            const FLinearColor Pale=Local ? FLinearColor(1.f,.47f,.23f) : FLinearColor(.55f,1.f,.93f);
            Strip(-7,Span+8,48,45,17,Shade,Shade);
            Strip(-7,Span+8,44,45,17,Black,Black);
            Strip(-5,Span+6,46,41,16,Gold,Bronze);
            Strip(-3,Span+4,48,37,14,Graphite,Black);
            Strip(0,Span,51,31,12,FLinearColor(.057f,.044f,.049f),Graphite);
            Strip(0,End,51,31,12,Hot,Cold);
            Strip(0,End,51,3,1,Pale,Hot);
            Strip(7,End+7,69,13,5,Cold,Cold*.64f);
            Strip(11,End+11,80,2,1,Cold,Hot);
            if (Unit->Flash>0 && (Unit->Mark==DW::Hit || Unit->Mark==DW::Punish || Unit->Mark==DW::Counter))
            {
                const float Sliver=FMath::Min(Span,End+Span*.085f*Unit->Flash/16.f);
                Strip(End,Sliver,51,31,12,Bone,Gold);
            }
            if (End>3) Strip(End-3,End,51,31,12,Bone,Pale);
            for(int Mark=1; Mark<4; ++Mark)
                Strip(Span*Mark/4.f,Span*Mark/4.f+2,51,9,3,Black,Shade);
            if(Unit->Partner)
            {
                const bool KO=Unit->Reserve<=0;
                const bool Ready=!KO && Unit->Cool==0 && Unit->Act!=DW::Swap;
                const float Reserve=FMath::Clamp(float(Unit->Reserve)/FMath::Max(1,Unit->MaxHP),0.f,1.f);
                const float Length=Span*.68f;
                const FLinearColor Pewter(.18f,.18f,.18f);
                const FLinearColor Upper=Local ? FLinearColor(.77f,.30f,.24f) : FLinearColor(.22f,.59f,.60f);
                const FLinearColor Lower=Local ? FLinearColor(.26f,.046f,.037f) : FLinearColor(.024f,.14f,.16f);
                Strip(10,Length+14,88,23,10,Black,Black);
                Strip(12,Length+11,89,19,8,KO?Pewter:Bronze,Graphite);
                Strip(14,Length+9,90,17,7,Graphite,Black);
                Strip(40,Length+6,92,13,5,KO?Pewter:Graphite,Graphite);
                Strip(40,40+Reserve*(Length-34),92,13,5,Upper,Lower);
                Strip(40,40+Reserve*(Length-34),92,2,1,Pale,Upper);
                Diamond(Edge+Side*30,99,9,Ready?Bone:Pewter,Ready?Gold:Graphite);
                Diamond(Edge+Side*30,99,6,Black,Black);
                if(Ready) Diamond(Edge+Side*30,99,4,Gold,Bone);
                if(KO)
                {
                    Strip(22,26,92,14,12,Ash,Pewter);
                    Strip(34,38,92,14,-12,Ash,Pewter);
                }
            }
            const float Row=Unit->Partner ? 110.f : 88.f;
            const float Inset=Unit->Partner ? 10.f : 0.f;
            Strip(10+Inset,201+Inset,Row,34,17,Graphite,Black);
            Strip(26+Inset,217+Inset,Row+32,2,1,Bronze,Gold);
            Strip(21+Inset,28+Inset,Row+4,23,11,Hot,Cold);
            if(Unit->Partner!=1) Strip(32+Inset,35+Inset,Row+4,23,11,Pale,Hot);
            const float Meter=FMath::Clamp(Unit->Meter*.01f,0.f,1.f);
            const float Gauge=FMath::Min(283.f,Span*.48f);
            Strip(213+Inset,219+Inset+Gauge,Row+5,13,6,Black,Graphite);
            Strip(218+Inset,218+Inset+Gauge*Meter,Row+8,7,3,Gold,Bronze);
            for(const float Threshold : {DW::CancelCost*.01f,.60f})
            {
                const float X=217+Inset+Threshold*Gauge;
                Strip(X-1,X+3,Row+5,13,6,Black,Black);
                Strip(X,X+1.5f,Row+5,13,6,Meter>=Threshold?Bone:Ash,Bronze);
            }
        }
        Diamond(Mid,68,27,Shade,Shade);
        Diamond(Mid,66,26,Black,Black);
        Diamond(Mid,66,23,Gold,Bronze);
        Diamond(Mid,66,20,Graphite,Black);
        if(Target)
        {
            Triangle(Point2(Mid-13,66),Point2(Mid,52),Point2(Mid,80),Scarlet,Bone,Scarlet);
            Triangle(Point2(Mid+13,66),Point2(Mid,52),Point2(Mid,80),Aqua,Bone,Aqua);
        }
        Diamond(Mid,66,6,Bone,Gold);
        const FCanvasTileItem WhiteTile(Point2::ZeroVector,Point2(1.,1.),FLinearColor::White);
        FCanvasTriangleItem Batch(Point2::ZeroVector,Point2::ZeroVector,Point2::ZeroVector,WhiteTile.Texture);
        Batch.BlendMode=SE_BLEND_Translucent;
        Batch.TriangleList=MoveTemp(Mesh);
        Canvas->DrawItem(Batch);
        auto NameOf=[&](int ID) -> const TCHAR*
        {
            if(ID<2 && R.F[ID].Partner)
            {
                if(ID==0) return R.F[ID].Partner==1 ? TEXT("P1    /    I") : TEXT("P1    /    II");
                return R.F[ID].Partner==1 ? TEXT("P2    /    I") : TEXT("P2    /    II");
            }
            if(ID<2) return ID==0 ? TEXT("PLAYER 1") : TEXT("PLAYER 2");
            return R.F[ID].Style==3 ? TEXT("WARDEN") : TEXT("RAIDER");
        };
        Type(NameOf(Me),Margin+(Hero.Partner?68:58),Hero.Partner?126:104,27,Bone,0,139);
        if(Target)
        {
            Type(NameOf(Focus),W-Margin-(Target->Partner?68:58),Target->Partner?126:104,27,Bone,1,139);
            const FVector Above=Project(FVector(Target->X,(Target->Lane-1)*430,
                Target->Z+(Target->Style==3 ? 224.f : 208.f)));
            const float X=float(Above.X)/UI, Y=float(Above.Y)/UI-2*Pulse;
            if(X>14 && X<W-14 && Y>158 && Y<H-62)
            {
                for(int D : {-1,1})
                {
                    Stroke(X+D*11,Y-9,X,Y,Black,7);
                    Stroke(X+D*11,Y-9,X,Y,Aqua,3.5f);
                }
            }
        }

        auto Call=[&](const FString& Words,float X,float Y,float Limit,FLinearColor Tint)
        {
            Box(X-Limit*.5f,Y-18,Limit,36,Ink);
            Box(X-Limit*.5f,Y-18,3,36,Tint);
            Type(Words,X,Y,25,Tint,.5f,Limit-19);
        };
        if (Flank>=0)
        {
            const bool LeftSide=Axis*(R.F[Flank].X-Hero.X)<0;
            const bool Rear=(R.F[Flank].X-Hero.X)*Hero.Face<0;
            const TCHAR* Info=Rear ? TEXT("FLANK") : TEXT("ASSIST");
            const FString Direction=LeftSide ? FString(TEXT("<   "))+Info : FString(Info)+TEXT("   >");
            Call(Direction,LeftSide?Margin+88:W-Margin-88,171,141,R.F[Flank].Attacking()?Scarlet:Gold);
        }
        if (Hero.Combo>1 && Hero.Victim>=0 && Hero.Victim<DW::Count &&
            R.F[Hero.Victim].Act==DW::Stagger && R.F[Hero.Victim].Owner==Me)
        {
            Type(FString::Printf(TEXT("%d HITS"),Hero.Combo),Margin+32,217,52,Black);
            Type(FString::Printf(TEXT("%d HITS"),Hero.Combo),Margin+30,214,52,Bone);
        }
        if (Hero.Flash>0)
        {
            const TCHAR* Word=nullptr;
            switch(Hero.Mark)
            {
                case DW::Cover: Word=TEXT("REAR COVER"); break;
                case DW::Shove: Word=TEXT("PUSHBACK"); break;
                case DW::Tech: Word=TEXT("THROW BREAK"); break;
                case DW::Counter: Word=TEXT("COUNTER"); break;
                case DW::Punish: Word=TEXT("PUNISH"); break;
                case DW::Change: Word=TEXT("TAG"); break;
                case DW::Cancelled: Word=TEXT("CANCEL"); break;
                default: break;
            }
            if(Word) Call(Word,Mid,162,201,Gold);
        }

        // Route to the nearer extraction point. Use the projected axis to
        // direct the player back if they walk past a gate.
        const bool Far=Hero.X>0;
        const int Gap=(Far?DW::ExitX:-DW::ExitX)-Hero.X;
        const bool Aligned=Hero.Lane==(Far?2:0);
        const bool Pickup=Hero.Flash>0 && Hero.Mark==DW::Loot && Hero.LastItem;
        if (!Gate && (FMath::Abs(Gap)>115 || !Aligned))
        {
            const int Dir=Axis*Gap<0?-1:1;
            const float X=Dir<0 ? 46.f : W-46.f;
            const float Y=H-61.f;
            const FLinearColor Route(0.012f,.013f,.018f,.87f);
            const float Anchor=Dir<0?0.f:1.f;
            Box(Dir<0?X-23:X-166,Y-19,189,38,Route);
            Stroke(X-Dir*6,Y-8,X+Dir*3,Y,Gold,3);
            Stroke(X-Dir*6,Y+8,X+Dir*3,Y,Gold,3);
            const FString Label=FString::Printf(TEXT("%s   %.1f m"),Far?TEXT("FAR"):TEXT("NEAR"),FMath::Abs(Gap)*.01f);
            Type(Label,X-Dir*22,Y,23,Aligned ? Bone : Gold,Anchor,130);
        }
        if (Gate || HasChest || Pickup || (FMath::Abs(Gap)<240 && !Aligned))
        {
            const float Y=H-67;
            const FString Offer=HasChest ? RelicNames(R.Chests[Chest].Items)
                                        : Pickup ? RelicNames(Hero.LastItem) : FString();
            const float Half=Gate?202.f:FMath::Clamp(92.f+Offer.Len()*6.5f,145.f,330.f);
            Box(Mid-Half,Y-25,Half*2,50,Ink);
            if(Gate || HasChest)
            {
                Keycap(TEXT("E"),Mid-Half+12,Y,35);
                if(Gate)
                {
                    Type(TEXT("HOLD TO EXTRACT"),Mid-139,Y,25,Bone,0,202);
                    Box(Mid+65,Y-4,116,8,Bronze);
                    Box(Mid+65,Y-4,116.f*Hero.Progress/DW::ExitTicks,8,Gold);
                }
                else Type(FString(TEXT("LOOT  "))+Offer,Mid+23,Y,24,Bone,.5f,2*Half-78);
            }
            else if(Pickup) Type(FString(TEXT("TAKEN  "))+Offer,Mid,Y,24,Gold,.5f,2*Half-30);
            else Type(Far?TEXT("W    FAR GATE"):TEXT("S    NEAR GATE"),Mid,Y,25,Gold,.5f);
        }
        if (ShowHelp)
        {
            Box(0,0,W,H,FLinearColor(.003f,.004f,.006f,.44f));
            const float Top=H*.5f-243;
            Banner(Mid-501,Top,1002,486);
            Type(TEXT("CONTROLS"),Mid,Top+44,37,Bone,.5f);
            Box(Mid-463,Top+79,926,1,Bronze);
            auto Hint=[&](int Col,int Row,const TCHAR* Key,const TCHAR* Caption)
            {
                const float X=Mid-462+Col*465.f;
                const float Y=Top+117+Row*41.f;
                Keycap(Key,X,Y,104);
                Type(Caption,X+122,Y,23,Bone,0,317);
            };
            Hint(0,0,TEXT("A / D"),TEXT("Walk"));
            Hint(0,1,TEXT("W / S"),TEXT("Far / near lane"));
            Hint(0,2,TEXT("SPACE"),TEXT("Jump"));
            Hint(0,3,TEXT("C"),TEXT("Crouch"));
            Hint(0,4,TEXT("SHIFT"),TEXT("Guard   /   C + Shift for low"));
            Hint(0,5,TEXT("Q"),TEXT("Switch focus"));
            Hint(0,6,TEXT("E"),TEXT("Loot or hold to extract"));
            Hint(0,7,TEXT("TAB"),TEXT("Pack and character sheet"));
            Hint(0,8,TEXT("HOLD M"),TEXT("World map"));
            Hint(1,0,TEXT("J / K"),TEXT("Light / overhead"));
            Hint(1,1,TEXT("C + J"),TEXT("Low sweep"));
            Hint(1,2,TEXT("L"),TEXT("Throw"));
            Hint(1,3,TEXT("U / I"),TEXT("Bolt / pillar with relic"));
            Hint(1,4,TEXT("F"),TEXT("Burst   /   60 meter"));
            Hint(1,5,TEXT("R"),TEXT("Cancel on contact   /   45"));
            Hint(1,6,TEXT("R + J / K"),TEXT("Whiff cancel   /   45"));
            Hint(1,7,TEXT("T"),TEXT("Tag partner"));
            Hint(1,8,TEXT("F2"),TEXT("Toggle HUD"));
        }
    }
}
