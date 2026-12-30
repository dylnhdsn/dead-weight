// Included inside ADWHUD::DrawHUD. All coordinates below are in 1080p design units.
if (Canvas && GEngine && GEngine->GetLargeFont() && Canvas->ClipX > 0 && Canvas->ClipY > 0 && Me >= 0 && Me < 2)
{
    const DW::Unit& Hero = R.F[Me];
    const float UI = FMath::Min(Canvas->ClipX / 1920.f, Canvas->ClipY / 1080.f);
    const float W = Canvas->ClipX / UI, H = Canvas->ClipY / UI, Mid = W * .5f;
    const FLinearColor Black(.002f,.0018f,.0015f);
    const FLinearColor Bone(.87f,.755f,.566f), Gold(.59f,.388f,.187f), Bronze(.221f,.122f,.058f);
    const FLinearColor Ash(.437f,.386f,.31f), Scarlet(.78f,.142f,.075f);
    const FLinearColor Aqua(.177f,.488f,.409f);
    const float Pulse = .5f + .5f * FMath::Sin(Time * 5.f);
    auto Box = [&](float X, float Y, float DX, float DY, FLinearColor Tint)
    {
        if (DX > 0 && DY > 0)
            DrawRect(Tint, X*UI, Y*UI, FMath::Max(1.f, DX*UI), FMath::Max(1.f, DY*UI));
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
        FSlateFontInfo FontUI = Em>=24.f ? RelicFont : FaceUI;
        FontUI.Size = FMath::Max(6.f,FMath::RoundToFloat(Em*PointScale));
        FRaidText Run(FVector2D::ZeroVector,FText::FromString(Words),FontUI,Tint);
        Run.Font=RaidFont;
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
    const DWUI::FrameArt Furniture{*this,UI};
    auto Banner = [&](float X,float Y,float Width,float Height) {
        Furniture.Plaque({X,Y,Width,Height});
    };
    auto Keycap = [&](const TCHAR* KeyName,float X,float Y,float Width,bool Bright=true) {
        Furniture.Key({X,Y-16,Width,32},Bright?FLinearColor::White:Ash);
        Type(KeyName,X+Width*.5f,Y,21,Bright?Bone:Ash,.5f,Width-9);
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

    if (!P->InCamp && Hero.Status != DW::Playing)
    {
        const bool Saved = Hero.Status == DW::Escaped;
        const FString Haul = RelicNames(Hero.Bag);
        const FLinearColor Accent = Saved ? Gold : Scarlet;
        const float Y = H*.58f;
        Banner(Mid-375,Y,750,252);
        Furniture.Crest(Mid,Y,70);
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
    else if(!P->InCamp)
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

        // Native 1536 x 1024 artwork. The exposed well and the enamel are sampled at
        // the same scale, so no detail slides or repeats while damage is applied.
        UTexture2D* const CombatArt=DWArtwork(TEXT("CombatRelics.png"));
        UTexture2D* const Fittings=DWArtwork(TEXT("CombatFittings.png"));
        const float Margin=FMath::Max(18.f,Mid-942.f);
        auto Sprite=[&](float X,float Y,float DX,float DY,float U,float V,float DU,float DV,
                        bool Reverse=false,FLinearColor Tone=FLinearColor::White)
        {
            if(!CombatArt || DX<=0 || DY<=0) return;
            DrawTexture(CombatArt,X*UI,Y*UI,DX*UI,DY*UI,(Reverse?U+DU:U)/1536.f,V/1024.f,
                        (Reverse?-DU:DU)/1536.f,DV/1024.f,Tone,BLEND_Translucent);
        };
        // Each rail has a fixed metal cap at both ends. HP maps only to the painted channel.
        for(int Side : {1,-1})
        {
            const bool Local=Side>0;
            const int ID=Local ? Me : Focus;
            if(ID<0) continue;
            const DW::Unit& Unit=R.F[ID];
            auto Origin=[&](float X,float DX){return Local ? Margin+X : W-Margin-X-DX;};
            auto Piece=[&](float X,float Y,float DX,float DY,float U,float V,float DU,float DV,
                           FLinearColor Tone=FLinearColor::White)
            {
                Sprite(Origin(X,DX),Y,DX,DY,U,V,DU,DV,!Local,Tone);
            };
            const float ColorY=Local ? 94.f : 212.f;
            auto Vitality=[&](float X,float Y,float Length,float Height,int HP,bool Primary)
            {
                const float Ratio=FMath::Clamp(float(HP)/FMath::Max(1,Unit.MaxHP),0.f,1.f);
                const float Cut=47.f+Ratio*1383.f;
                const float Scale=Length/1504.f;
                const FLinearColor Rim=Primary ? FLinearColor::White :
                    HP>0 ? FLinearColor(.81f,.77f,.7f) : FLinearColor(.20f,.20f,.20f);
                auto Slice=[&](float A,float B,float Row,FLinearColor Color)
                {
                    Piece(X+(A-24)*Scale,Y-Height*.5f,(B-A)*Scale,Height,A,Row-46,B-A,92,Color);
                };
                Slice(24,1528,332,Rim);
                if(HP>0) Slice(24,Cut,ColorY,Rim);
                if(Primary && Unit.Flash>0 &&
                   (Unit.Mark==DW::Hit || Unit.Mark==DW::Punish || Unit.Mark==DW::Counter))
                {
                    const float Glint=FMath::Min(1430.f,Cut+118.f*Unit.Flash/16.f);
                    Piece(X+(Cut-24)*Scale,Y-Height*.185f,(Glint-Cut)*Scale,Height*.37f,
                          Cut,430,Glint-Cut,10,FLinearColor(.86f,.69f,.50f));
                }
            };
            auto Medal=[&](int Face,float X,float Y,float DX,float DY,FLinearColor Tone)
            {
                constexpr float Start[]={5,385,765,1143};
                constexpr float End[]={383,763,1141,1531};
                // Only the hooded portrait looks left in the source painting.
                Sprite(Origin(X,DX),Y,DX,DY,Start[Face],509,End[Face]-Start[Face],470,
                       (Face==1)==Local,Tone);
            };
            auto Jewel=[&](float X,float Y,float Width,FLinearColor Tone)
            {
                DrawTexture(Fittings,Origin(X-Width*.44f,Width*.88f)*UI,(Y-Width*.60f)*UI,
                    Width*.88f*UI,Width*1.2f*UI,958/1536.f,695/1024.f,164/1536.f,244/1024.f,Tone,BLEND_Translucent);
            };
            const int Face=ID<2 ? ID^(Unit.Partner==2 ? 1:0) :
                Unit.Style==3 ? 3 : (ID%4==2 ? 1:2);
            Vitality(104,47,680,55,Unit.HP,true);
            if(Unit.Partner)
            {
                Vitality(143,81,437,31,Unit.Reserve,false);
                const bool Ready=Unit.Reserve>0 && Unit.Cool==0 && Unit.Act!=DW::Swap;
                Jewel(555,81,19,Ready ? FLinearColor::White : FLinearColor(.14f,.14f,.15f));
            }

            // The narrow diamond-tipped bar is the 45/60 resource gauge. On teams
            // it sits beneath the partner's life bar instead of occupying that slot.
            const float RailX=Unit.Partner ? 147.f:107.f;
            const float RailY=Unit.Partner ? 104.f:80.f;
            const float RailW=Unit.Partner ? 287.f:335.f;
            const float Meter=FMath::Clamp(Unit.Meter*.01f,0.f,1.f);
            const float ChannelX=RailX+RailW*21.f/1439.f;
            const float ChannelW=RailW*1348.f/1439.f;
            Piece(RailX,RailY-15,RailW,30,24,407,1439,56,FLinearColor(.90f,.87f,.81f));
            Piece(ChannelX,RailY-3.6f,ChannelW,7.2f,45,316,1348,32);
            Piece(ChannelX,RailY-3.6f,ChannelW*Meter,7.2f,45,ColorY-16,
                  1348*Meter,32,FLinearColor(1.32f,1.25f,1.2f));
            for(float Threshold : {DW::CancelCost*.01f,.6f})
            {
                Jewel(ChannelX+ChannelW*Threshold,RailY,8,
                      Meter>=Threshold ? FLinearColor(.72f,.72f,.62f) : FLinearColor(.13f,.12f,.10f));
            }
            if(Unit.Partner)
            {
                const FLinearColor Tone=Unit.Reserve<=0 ? FLinearColor(.135f,.135f,.135f) :
                    Unit.Cool ? FLinearColor(.52f,.50f,.47f) : FLinearColor::White;
                Medal(Face^1,99,65,60,72,Tone);
            }
            Medal(Face,0,2,132,145,FLinearColor::White);
        }
        if(Target)
        {
            const FVector Above=Project(FVector(Target->X,(Target->Lane-1)*430,
                Target->Z+(Target->Style==3 ? 224.f : 208.f)));
            const float X=float(Above.X)/UI, Y=float(Above.Y)/UI-2*Pulse;
            if(X>14 && X<W-14 && Y>158 && Y<H-62)
                DrawTexture(Fittings,(X-12)*UI,(Y-29)*UI,24*UI,33*UI,653/1536.f,652/1024.f,
                    230/1536.f,322/1024.f,FLinearColor::White,BLEND_Translucent);
        }

        auto Call=[&](const FString& Words,float X,float Y,float Limit,FLinearColor Tint)
        {
            Banner(X-Limit*.5f,Y-18,Limit,36);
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
            const float Anchor=Dir<0?0.f:1.f;
            Banner(Dir<0?X-23:X-166,Y-19,189,38);
            DrawTexture(Fittings,(X-15)*UI,(Y-10)*UI,30*UI,20*UI,(Dir<0?611.f:378.f)/1536.f,
                        736/1024.f,Dir*233/1536.f,163/1024.f,FLinearColor::White,BLEND_Translucent);
            const FString Label=FString::Printf(TEXT("%s   %.1f m"),Far?TEXT("FAR"):TEXT("NEAR"),FMath::Abs(Gap)*.01f);
            Type(Label,X-Dir*22,Y,23,Aligned ? Bone : Gold,Anchor,130);
        }
        if (Gate || HasChest || Pickup || (FMath::Abs(Gap)<240 && !Aligned))
        {
            const float Y=H-67;
            const FString Offer=HasChest ? RelicNames(R.Chests[Chest].Items)
                                        : Pickup ? RelicNames(Hero.LastItem) : FString();
            const float Half=Gate?202.f:FMath::Clamp(92.f+Offer.Len()*6.5f,145.f,330.f);
            Banner(Mid-Half,Y-25,Half*2,50);
            if(Gate || HasChest)
            {
                Keycap(TEXT("E"),Mid-Half+12,Y,35);
                if(Gate)
                {
                    Type(TEXT("HOLD TO EXTRACT"),Mid-139,Y,25,Bone,0,202);
                    Box(Mid+65,Y-5,116,10,Bronze);
                    Box(Mid+66,Y-4,114,8,Black);
                    const float Extracted=114.f*Hero.Progress/DW::ExitTicks;
                    if(Extracted>0) Sprite(Mid+66,Y-4,Extracted,8,47,430,1347*Extracted/114.f,10);
                }
                else Type(FString(TEXT("LOOT  "))+Offer,Mid+23,Y,24,Bone,.5f,2*Half-78);
            }
            else if(Pickup) Type(FString(TEXT("TAKEN  "))+Offer,Mid,Y,24,Gold,.5f,2*Half-30);
            else Type(Far?TEXT("W    FAR GATE"):TEXT("S    NEAR GATE"),Mid,Y,25,Gold,.5f);
        }
        if (ShowHelp)
        {
            Box(0,0,W,H,FLinearColor(.003f,.002f,.001f,.58f));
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
    if(P->Sheet())
    {
        #include "DWPackArt.inl"
        #include "DWOverlay.inl"
    }
}
