// Shared by the hideout, fitting room and field pack. Match DWUI for all drop targets.
if (Canvas && Canvas->Canvas && GEngine && GEngine->GetLargeFont())
{
    const float DeskScale = FMath::Min(Canvas->ClipX / 1920.f, Canvas->ClipY / 1080.f);
    if (DeskScale > 0.f)
    {
        const float DeskW = Canvas->ClipX / DeskScale;
        const float DeskH = Canvas->ClipY / DeskScale;
        const float MarginY = (DeskH - 1080.f) * .5f;
        const float MarginX = (DeskW - 1920.f) * .5f;

        const auto Pigment = [](uint32 RGB, float Alpha = 1.f)
        {
            FLinearColor Tint = FLinearColor::FromSRGBColor(FColor(
                uint8(RGB >> 16), uint8(RGB >> 8), uint8(RGB)));
            Tint.A = Alpha;
            return Tint;
        };
        const FLinearColor Ink = Pigment(0x101116), Paper = Pigment(0xffefd1);
        const FLinearColor Gilt = Pigment(0xe9be78), Brass = Pigment(0x997745);
        const FLinearColor Ash = Pigment(0xb9b1a3), Rule = Pigment(0x504433);
        const FLinearColor Flame = Pigment(0xff916a), Red = Pigment(0xab3324);

        auto Box = [&](float X, float Y, float BW, float BH, FLinearColor Tint)
        {
            DrawRect(Tint, (X + MarginX) * DeskScale, (Y + MarginY) * DeskScale,
                BW * DeskScale, BH * DeskScale);
        };
        auto Stroke = [&](float X, float Y, float EX, float EY, FLinearColor Tint, float Pen = 1.f)
        {
            DrawLine((X + MarginX) * DeskScale, (Y + MarginY) * DeskScale,
                (EX + MarginX) * DeskScale, (EY + MarginY) * DeskScale,
                Tint, FMath::Max(1.f, Pen * DeskScale));
        };
        auto Frame = [&](float X, float Y, float BW, float BH, FLinearColor Tint, float Pen = 1.f)
        {
            Stroke(X,Y,X+BW,Y,Tint,Pen);
            Stroke(X+BW,Y,X+BW,Y+BH,Tint,Pen);
            Stroke(X+BW,Y+BH,X,Y+BH,Tint,Pen);
            Stroke(X,Y+BH,X,Y,Tint,Pen);
        };
        auto Jewel = [&](float X, float Y, float RW, float RH, FLinearColor Tint, float Pen = 1.5f)
        {
            for (float Side : {-1.f, 1.f})
            {
                Stroke(X,Y-RH,X+Side*RW,Y,Tint,Pen);
                Stroke(X,Y+RH,X+Side*RW,Y,Tint,Pen);
            }
        };
        // Give Slate the final point size so Canvas draws the glyph atlas at 1:1.
        // Expose Canvas's own measurement to keep the fitted columns pixel-aligned.
        struct FHideoutText final : FCanvasTextStringViewItem
        {
            using FCanvasTextStringViewItem::FCanvasTextStringViewItem;
            using FCanvasTextStringViewItem::GetTextSize;
        };
        const UFont* DeskFont = GEngine->GetLargeFont();
        const FSlateFontInfo DeskFace = DeskFont->GetLegacySlateFontInfo();
        const float PointsPerUnit = DeskFace.Size * DeskScale / FMath::Max(1.f,DeskFont->GetMaxCharHeight());
        const float DeskDPI = Canvas->GetDPIScale();
        const float PixelsPerUnit = DeskScale * DeskDPI;
        auto Letter = [&](const FString& Words, float X, float CY, float Size, FLinearColor Tint,
                          float Align = 0.f, float MaxWidth = 0.f)
        {
            FHideoutText Label(FVector2D::ZeroVector, FStringView(Words), DeskFace, Tint);
            float& Points = Label.SlateFontInfo.GetValue().Size;
            Points = FMath::Max(1.f, FMath::RoundToFloat(Size * PointsPerUnit));
            FVector2D Extent = Label.GetTextSize(DeskDPI);
            const float Limit = MaxWidth * PixelsPerUnit;
            if (Limit > 0.f && Extent.X > Limit)
            {
                Points = FMath::Max(1.f, FMath::FloorToFloat(Points * Limit / float(Extent.X)));
                Extent = Label.GetTextSize(DeskDPI);
            }
            Label.Position = FVector2D(
                FMath::RoundToFloat((X+MarginX)*PixelsPerUnit - Align*float(Extent.X)),
                FMath::RoundToFloat((CY+MarginY)*PixelsPerUnit - .5f*float(Extent.Y))) / DeskDPI;
            Canvas->DrawItem(Label);
        };
        auto Cap = [&](const TCHAR* Key, float X, float Y, FLinearColor Tint, float Width = 38.f)
        {
            Box(X-Width*.5f,Y-17,Width,34,Pigment(0x19191c));
            Frame(X-Width*.5f,Y-17,Width,34,Tint,1.4f);
            Box(X-Width*.5f,Y+14,Width,3,Pigment(0xffffff,.12f));
            Letter(Key,X,Y-1,24,Tint,.5f,Width-9);
        };

        using namespace DWUI;
        const auto& U=R.F[Me];
        const int Gear=P->Worn(),Stored=P->StoredGear(),Drag=P->Drag;
        const bool Camp=P->InCamp, TrialMode=P->Preview;
        const DW::Pack& G=P->Grid();
        const TCHAR* Names[]={TEXT("Bone quarrel"),TEXT("Ash seal"),TEXT("Falchion pommel"),TEXT("Bell shield"),TEXT("Horned crown")};
        const TCHAR* Slots[]={TEXT("QUIVER"),TEXT("CHARM"),TEXT("WEAPON"),TEXT("GUARD"),TEXT("HEAD")};
        const TCHAR* Effects[]={TEXT("U    Fire a bolt     /     15f startup     /     86 damage"),TEXT("I    Raise a pillar     /     21f cast     /     147 damage"),TEXT("Blocked jab     -1f  to  +2f      /      +35 cm pushback"),TEXT("Block a melee hit to push the attacker back 65 cm."),TEXT("Take 15% less damage from incoming strikes.")};
        const uint32 Pigments[]={0xd2bc90,0x94c7c0,0xc67955,0xa7aab7,0xe5bd70};
        auto Icon=[&](int I,float X,float Y,float W,float H,bool Turn,float Alpha){
            DrawLoot(I,(X+MarginX)*DeskScale,(Y+MarginY)*DeskScale,W*DeskScale,H*DeskScale,Turn,Alpha);
        };
        auto Key=[&](const TCHAR* K,float X,float Y,const TCHAR* What,float Width=34){
            Cap(K,X,Y,Brass,Width); Letter(What,X+Width*.5f+12,Y,23,Paper);
        };
        const auto Bright=Pigment(0x89cbba);
        const auto Back=Pigment(0x101113),Dark=Pigment(0x090a0c);
        Box(-MarginX,-MarginY,DeskW,DeskH,Pigment(0x15161a,.24f));
        for(int I=0;I<80;++I){
            float T=I/80.f;
            auto Scrim=Pigment(0x0a0b0f,.84f*FMath::Square(1-T));
            Box(I*6,120,6,646,Scrim); Box(954-I*6,120,6,646,Scrim);
            Box(0,120+I*2,960,2,Scrim); Box(0,764-I*2,960,2,Scrim);
        }
        Box(-MarginX,-MarginY,DeskW,120+MarginY,Back);
        Box(960,118,960+MarginX,830,Ink);
        Box(-MarginX,766,960+MarginX,182,Back);
        Box(-MarginX,948,DeskW,132+MarginY,Dark);
        Box(0,118,1920,2,Rule); Box(0,947,1920,2,Rule);
        Box(960,20,1,900,Rule); Box(0,766,960,2,Rule);
        for(float X:{70.f,1016.f}) { Jewel(X,65,10,20,Gilt,2); Jewel(X,65,5,10,Brass); }
        Letter(TEXT("C H A R A C T E R"),107,64,38,Paper);
        Letter(Camp?(P->Duo?TEXT("TAG PAIR"):TEXT("SOLO")):TEXT("IN RAID"),884,64,23,Gilt,1);
        Letter(TrialMode?TEXT("F I T T I N G"):Camp?TEXT("S T A S H"):TEXT("P A C K"),1056,64,38,Paper);
        int Used=0;
        for(int I=0;I<5;++I) if(Stored&(1<<I)) Used+=G.W(I)*G.H(I);
        Letter(FString::Printf(TEXT("%d  /  %d   CELLS"),Used,DW::Pack::Cols*DW::Pack::Rows),1776,64,24,Ash,1);
        for(int I=0;I<5;++I) {
            float X=SlotX[I],Y=SlotY[I]; bool Active=(Gear&(1<<I))!=0;
            auto Tint=P->Socket==I?(Drag>=0&&Drag!=I?Flame:Bright):Active?Gilt:Brass;
            Box(X-63,Y-63,126,126,Pigment(0x090a0c,.88f));
            Frame(X-63,Y-63,126,126,Tint,1.5f); Frame(X-58,Y-58,116,116,Rule);
            Icon(I,X,Y,103,103,false,Drag==I?.24f:Active?1.f:.22f);
            Box(X-63,Y-63,27,27,Dark); Letter(FString::FromInt(I+1),X-49,Y-50,20,Gilt,.5f);
            Box(X-63,Y+65,126,29,Pigment(0x101014,.87f));
            Letter(I==2 && !Active?TEXT("KNIFE"):Slots[I],X,Y+79,19,Paper,.5f);
        }
        const int Health=Camp?(P->Duo?700:1200):U.HP;
        const TCHAR* Stat[]={TEXT("Life"),TEXT("Jab on block"),TEXT("Shield recoil"),TEXT("Reduction")};
        FString Value[]={FString::FromInt(Health),Gear&4?TEXT("+2f"):TEXT("-1f"),Gear&8?TEXT("65 cm"):TEXT("0 cm"),Gear&16?TEXT("15%"):TEXT("0%")};
        for(int I=0;I<4;++I) {
            float X=143+I*217;
            if(I) Stroke(X-108,795,X-108,860,Rule);
            Letter(Stat[I],X,805,23,Ash,.5f);
            Letter(Value[I],X,841,35,I && (Gear&(2<<I))?Bright:Paper,.5f);
        }
        if(Camp){
            Key(TEXT("Z"),91,905,TEXT("Dye")); Key(TEXT("X"),260,905,TEXT("Skin"));
            Key(TEXT("V"),438,905,TEXT("Build")); Key(TEXT("T"),621,905,TEXT("Team"));
            Key(TEXT("P"),798,905,TrialMode?TEXT("End try-on"):TEXT("Try on"));
        } else Letter(TEXT("Raid is live    /    Equip while standing clear of attacks"),480,905,25,Flame,.5f);
        const int Pick=Drag>=0?Drag:P->Inspect;
        const bool SwapAxes=Drag>=0 && P->Turned!=G.Rotated[Drag];
        const int ItemW=SwapAxes?G.H(Pick):G.W(Pick), ItemH=SwapAxes?G.W(Pick):G.H(Pick);
        const bool FitsGrid=Drag>=0 && G.Fits(Drag,P->GridCol,P->GridRow,P->Turned,Stored);
        const bool FitsSocket=Drag>=0 && P->Socket==Drag;
        Box(GridX-5,GridY-5,Cell*DW::Pack::Cols+10,Cell*DW::Pack::Rows+10,Dark);
        Frame(GridX-5,GridY-5,Cell*DW::Pack::Cols+10,Cell*DW::Pack::Rows+10,Brass);
        for(int Y=0;Y<DW::Pack::Rows;++Y) for(int X=0;X<DW::Pack::Cols;++X){
            float A=GridX+X*Cell,B=GridY+Y*Cell;
            Box(A+1,B+1,Cell-2,Cell-2,Pigment(((X+Y)%2)?0x1d1d20:0x1a1a1c));
            if(X && Y) { Stroke(A-4,B,A+4,B,Rule); Stroke(A,B-4,A,B+4,Rule); }
        }
        auto Tile=[&](int I,int X,int Y,bool Rot,float Opacity,bool Ghost) {
            const float W=Cell*(Rot==G.Rotated[I]?G.W(I):G.H(I)),H=Cell*(Rot==G.Rotated[I]?G.H(I):G.W(I));
            float A=GridX+X*Cell,B=GridY+Y*Cell;
            if(Ghost) { A=P->MX-P->OffsetX*Cell; B=P->MY-P->OffsetY*Cell; }
            FLinearColor Tone=Ghost?(FitsSocket||FitsGrid?Bright:Flame):Pigment(Pigments[I]);
            FLinearColor Fill=Tone; Fill.A=Opacity*(Ghost?.08f:.13f);
            Box(A+2,B+2,W-4,H-4,Fill);
            if(!Ghost) Frame(A+2,B+2,W-4,H-4,Tone,P->Hover==I?3:1.5f);
            Icon(I,A+W/2,B+H/2,W-14,H-14,Rot,Opacity);
        };
        for(int I=0;I<5;++I) if(Stored&(1<<I)) Tile(I,G.X[I],G.Y[I],G.Rotated[I],Drag==I?.22f:1.f,false);
        // The artwork follows the cursor. The inset cells show the actual snapped drop.
        if(Drag>=0 && P->Socket<0) {
            const FLinearColor Edge=FitsGrid?Bright:Flame;
            FLinearColor Wash=Edge; Wash.A=.24f;
            for(int Y=FMath::Max(P->GridRow,0);Y<FMath::Min(P->GridRow+ItemH,DW::Pack::Rows);++Y)
                for(int X=FMath::Max(P->GridCol,0);X<FMath::Min(P->GridCol+ItemW,DW::Pack::Cols);++X) {
                    float A=GridX+X*Cell+3,B=GridY+Y*Cell+3;
                    Box(A,B,Cell-6,Cell-6,Wash);
                    Frame(A,B,Cell-6,Cell-6,Edge,2);
                }
        }
        if(Pick>=0) {
            Letter(Names[Pick],GridX,789,39,Pigment(Pigments[Pick]),0,430);
            const TCHAR* State=(Gear&(1<<Pick))?TEXT("EQUIPPED"):Stored&(1<<Pick)?(Camp?TEXT("IN STASH"):TEXT("IN PACK")):TEXT("MISSING");
            if(Drag>=0) State=FitsSocket?TEXT("EQUIP"):FitsGrid?TEXT("PLACE"):TEXT("NO FIT");
            Letter(FString::Printf(TEXT("%d x %d    /    %s"),ItemW,ItemH,State),1776,789,21,
                Drag<0?Ash:FitsSocket||FitsGrid?Bright:Flame,1,266);
            Letter(Effects[Pick],GridX,845,27,Paper,0,720);
        } else {
            Letter(Camp?TEXT("Hideout"):TEXT("Field pack"),GridX,789,39,Gilt);
            Letter(Camp?TEXT("Gear left here is safe. Extract to keep what you carry."):TEXT("Stowed gear grants no combat bonus."),GridX,845,26,Paper,0,720);
        }
        Letter(Drag>=0?TEXT("Release to drop     /     R to rotate     /     Right-click to cancel"):
            TEXT("Drag to move     /     R to rotate     /     Right-click to equip or stow"),GridX,902,22,Ash,0,730);
        if(Camp){
            Key(TEXT("F3"),92,994,TEXT("Combat lab"),52);
            Letter(FString::Printf(TEXT("%d extracts"),R.Score[Me]),490,995,23,Ash,.5f);
            Letter(TrialMode?TEXT("Practice gear only"):P->Kit?TEXT("Equipped gear is at risk"):TEXT("Knife only"),1465,994,25,TrialMode?Bright:Ash,1);
            Box(1510,955,320,80,Red); Frame(1515,960,310,70,Brass);
            Letter(TrialMode?TEXT("ENTER    /    RETURN"):TEXT("ENTER    /    DEPLOY"),1670,994,27,Paper,.5f);
        } else Key(TEXT("TAB"),115,994,TEXT("Back to fight"),65);
        if(Drag>=0) Tile(Drag,P->GridCol,P->GridRow,P->Turned,.94f,true);
    }
}
