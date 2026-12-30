// Included after DWCombatHUD.inl in ADWHUD::DrawHUD. The local controller
// always drives seat zero outside of dummy recording.
if (P->Lab.Initialized && R.Humans==3 && Me==0 && Canvas && GEngine &&
    GEngine->GetLargeFont() && Canvas->ClipX>0 && Canvas->ClipY>0 && !P->IsInputKeyDown(EKeys::F1))
{
    using FLab=DW::Lab;
    using FInkColor=FLinearColor;
    const auto& Drill=P->Lab;
    const auto& LocalFighter=R.F[0];
    const auto& RivalFighter=R.F[1];
    const auto& ContactData=Drill.Last;
    const float LabScale=FMath::Min(Canvas->ClipX/1920.f,Canvas->ClipY/1080.f);
    const float LabWidth=Canvas->ClipX/LabScale, LabHeight=Canvas->ClipY/LabScale;
    const float StartX=(LabWidth-1920.f)*.5f, RailY=LabHeight-184.f;
    const FInkColor Paper(.010f,.013f,.021f,.94f), Dark(.014f,.018f,.029f);
    const FInkColor LineInk(.18f,.137f,.092f), Brass(.97f,.64f,.23f), Pearl(.98f,.93f,.81f);
    const FInkColor Muted(.55f,.57f,.62f), Teal(.14f,.93f,.77f), RedInk(1.f,.21f,.104f);
    const FInkColor PhaseInk[FLab::PhaseCount]={
        FInkColor(.071f,.084f,.107f),Brass,RedInk,FInkColor(.50f,.28f,.84f),
        Pearl,FInkColor(.15f,.60f,1.f),FInkColor(.94f,.10f,.38f),Teal,FInkColor(.29f,.36f,.44f)};
    const TCHAR* PhaseName[]={TEXT("Ready"),TEXT("Startup"),TEXT("Active"),TEXT("Recovery"),
        TEXT("Freeze"),TEXT("Blockstun"),TEXT("Hitstun"),TEXT("Guard"),TEXT("Move")};
    const TCHAR* MoveName[]={TEXT("None"),TEXT("Jab"),TEXT("Cleave"),TEXT("Sweep"),
        TEXT("Bolt"),TEXT("Pillar"),TEXT("Throw")};
    const TCHAR* DummyName[]={TEXT("Idle"),TEXT("Stand guard"),TEXT("Low guard"),
        TEXT("Guard + reversal jab"),TEXT("Guard after hit"),TEXT("Walk + jab"),TEXT("Sparring AI")};
    auto FillLab=[&](float X,float Y,float W,float H,FInkColor Tint)
    {
        if(W>0 && H>0) DrawRect(Tint,X*LabScale,Y*LabScale,FMath::Max(1.f,W*LabScale),FMath::Max(1.f,H*LabScale));
    };
    // Draw at the viewport's font size so narrow frame counts stay crisp.
    struct FLabText final : FCanvasTextItem
    {
        using FCanvasTextItem::FCanvasTextItem;
        using FCanvasTextItem::GetTextSize;
    };
    const UFont* const LabFont=GEngine->GetLargeFont();
    const FSlateFontInfo LabFace=LabFont->GetLegacySlateFontInfo();
    const float LabDPI=FMath::Max(.01f,Canvas->GetDPIScale());
    const float LabPoint=LabScale*LabFace.Size/FMath::Max(1.f,LabFont->GetMaxCharHeight());
    auto LabType=[&](const FString& Words,float X,float Y,float Height,FInkColor Tint,float Limit,float Anchor=0.f)
    {
        FSlateFontInfo Face=LabFace;
        Face.Size=FMath::Max(6.f,FMath::RoundToFloat(Height*LabPoint));
        if(Height>=27) Face.TypefaceFontName=FName(TEXT("Bold"));
        FLabText Label(FVector2D::ZeroVector,FText::FromString(Words),Face,Tint);
        FVector2D Extent=Label.GetTextSize(LabDPI);
        const float Room=Limit*LabScale*LabDPI;
        if(Extent.X>Room)
        {
            Label.SlateFontInfo.GetValue().Size=FMath::Max(5.f,FMath::FloorToFloat(Face.Size*Room/float(Extent.X)));
            Extent=Label.GetTextSize(LabDPI);
        }
        Label.Position=FVector2D(FMath::RoundToFloat(X*LabScale*LabDPI-Anchor*float(Extent.X))/LabDPI,
            FMath::RoundToFloat(Y*LabScale*LabDPI-.5f*float(Extent.Y))/LabDPI);
        Canvas->DrawItem(Label);
    };
    auto LabPanel=[&](float X,float Y,float W,float H)
    {
        FillLab(X,Y,W,H,Paper);
        FillLab(X,Y,W,1,LineInk);
        FillLab(X,Y,45,2,Brass);
        FillLab(X,Y+H-1,W,1,LineInk);
    };
    // Raid resolves a strike against the defender's foot position. The rectangle
    // denotes the accepted X and jump-height interval, including the last cm.
    if(Drill.Boxes)
    {
        auto Pt=[&](int X,int Lane,int Z)
        {
            const FVector Screen=Project(FVector(X,(Lane-1)*430,Z));
            return FVector2D(Screen.X/LabScale,Screen.Y/LabScale);
        };
        auto Area=[&](int X1,int X2,int Lane,int Height,FInkColor Color,bool Live)
        {
            const auto A=Pt(X1,Lane,0), B=Pt(X2,Lane,Height);
            const float X=float(FMath::Min(A.X,B.X)), W=float(FMath::Abs(A.X-B.X));
            const float Bottom=float(A.Y), H=FMath::Max(5.f,float(FMath::Abs(A.Y-B.Y)));
            if(X+W<0 || X>LabWidth) return;
            const float Pen=Live?3.f:1.5f;
            FInkColor Wash=Color; Wash.A=Live?.16f:.042f;
            FillLab(X,Bottom-H,W,H,Wash);
            FillLab(X,Bottom-H,W,Pen,Color); FillLab(X,Bottom,W,Pen,Color);
            FillLab(X,Bottom-H,Pen,H,Color); FillLab(X+W-Pen,Bottom-H,Pen,H,Color);
        };
        for(int I=0;I<(Drill.Rear?3:2);++I)
        {
            const auto& U=R.F[I];
            const auto& Missile=R.Shots[I];
            if(Missile.Life>0)
            {
                const int Radius=Missile.DX?43:86;
                const bool Live=Missile.DX!=0 || Missile.Life<=9;
                Area(Missile.X-Radius,Missile.X+Radius,Missile.Lane,Missile.DX?93:200,Live?RedInk:Brass,Live);
            }
            if(U.Lane!=LocalFighter.Lane) continue;
            const auto Foot=Pt(U.X,U.Lane,U.Z);
            const FInkColor Hue=I==0?Pearl:Teal;
            FillLab(float(Foot.X)-9,float(Foot.Y)-2,18,4,Hue);
            FillLab(float(Foot.X)-1.5f,float(Foot.Y)-11,3,18,Hue);
            if(U.Attacking() && DW::Moves[U.Act].Reach)
            {
                const int Phase=FLab::Classify(U);
                const bool Live=Phase==FLab::Active && !U.Freeze;
                const int Height=U.Act==DW::Cleave?184:U.Act==DW::Sweep?32:U.Act==DW::Throw?0:114;
                const int Tip=FMath::Clamp(U.X+U.Face*DW::Moves[U.Act].Reach,-DW::Edge,DW::Edge);
                Area(U.X,Tip,U.Lane,Height,U.Freeze?Pearl:PhaseInk[Phase],Live);
            }
            else if(!I && !FLab::Wait(U) && U.Z==0)
            {
                const int GuideMoves[]={DW::Throw,DW::Jab,DW::Sweep,DW::Cleave};
                const TCHAR* GuideKeys[]={TEXT("L"),TEXT("J"),TEXT("C+J"),TEXT("K")};
                const float Floor=float(Foot.Y)+9.f;
                const float End=float(Pt(U.X+U.Face*DW::Moves[DW::Cleave].Reach,U.Lane,0).X);
                FillLab(FMath::Min(float(Foot.X),End),Floor,FMath::Abs(float(Foot.X)-End),2,Brass);
                for(int N=0;N<4;++N)
                {
                    const int Limit=U.X+U.Face*DW::Moves[GuideMoves[N]].Reach;
                    if(!DW::Open(Limit,U.Lane) || DW::Separated(U.X,Limit,U.Lane)) continue;
                    const float X=float(Pt(Limit,U.Lane,0).X);
                    FillLab(X-1,Floor-4,2,11,Brass);
                    FillLab(X-18,Floor+7,36,21,Paper);
                    LabType(GuideKeys[N],X,Floor+17,18,Pearl,34,.5f);
                }
            }
        }
    }

    // Each change of held inputs starts a row. The camera maps world +X to A.
    const float SideY=LabHeight*.5f-179, LogX=StartX+38, InfoX=StartX+1608;
    LabPanel(LogX,SideY,225,273);
    LabType(Drill.Recording?TEXT("P2 RECORDING"):TEXT("P1 INPUTS"),LogX+14,SideY+24,21,Drill.Recording?RedInk:Brass,152);
    LabType(TEXT("F"),LogX+209,SideY+24,20,Muted,32,1.f);
    struct FLabKey { int Mask; const TCHAR* Cap; };
    const FLabKey KeysUI[]={{DW::Right,TEXT("A")},{DW::Left,TEXT("D")},{DW::Far,TEXT("W")},
        {DW::Near,TEXT("S")},{DW::Down,TEXT("C")},{DW::Guard,TEXT("Shift")},{DW::Jump,TEXT("Space")},
        {DW::Light,TEXT("J")},{DW::Heavy,TEXT("K")},{DW::Grab,TEXT("L")},{DW::Shoot,TEXT("U")},
        {DW::Cast,TEXT("I")},{DW::Feint,TEXT("R")},{DW::Break,TEXT("F")},{DW::Switch,TEXT("Q")}};
    for(int Row=0;Row<FLab::InputRows;++Row)
    {
        const auto& Hold=Drill.Inputs[Row];
        if(!Hold.Frames) break;
        const float Y=SideY+58+Row*27.f;
        FString Chord;
        for(const auto& K:KeysUI) if(Hold.Buttons&K.Mask)
        {
            if(!Chord.IsEmpty()) Chord+=TEXT(" + ");
            Chord+=K.Cap;
        }
        if(!Row) FillLab(LogX+1,Y-13,223,26,FInkColor(.09f,.069f,.045f));
        LabType(Chord.IsEmpty()?FString(TEXT("Neutral")):Chord,LogX+14,Y,21,Hold.Buttons?Pearl:Muted,152);
        LabType(FString::FromInt(Hold.Frames),LogX+209,Y,20,Row?Muted:Brass,43,1.f);
    }
    LabPanel(InfoX,SideY,274,225);
    const int GapCM=FMath::Abs(LocalFighter.X-RivalFighter.X);
    const bool SameLane=LocalFighter.Lane==RivalFighter.Lane;
    const int LastAction=Drill.LastMove[Drill.Recording?1:0];
    const int Inspect=LastAction?LastAction:DW::Jab;
    const auto& Stats=DW::Moves[Inspect];
    LabType(LastAction?TEXT("LAST MOVE"):TEXT("REFERENCE"),InfoX+17,SideY+24,20,Brass,124);
    LabType(MoveName[Inspect],InfoX+257,SideY+24,25,Pearl,115,1.f);
    const TCHAR* Labels[]={TEXT("Startup"),TEXT("Active"),TEXT("Recovery"),TEXT("Reach"),TEXT("P1 to P2")};
    const int Values[]={Stats.Startup,Stats.Active,Stats.Recovery,Stats.Reach,GapCM};
    for(int Row=0;Row<5;++Row)
    {
        const float Y=SideY+64+Row*34.f;
        const FInkColor Tone=Row<3?PhaseInk[Row+1]:Pearl;
        FillLab(InfoX+16,Y-8,3,16,Tone);
        LabType(Labels[Row],InfoX+29,Y,21,Muted,112);
        FString Value=FString::Printf(TEXT("%d %s"),Values[Row],Row<3?TEXT("f"):TEXT("cm"));
        if(Row==3 && !Stats.Reach) Value=TEXT("Ranged");
        if(Row==4 && !SameLane) Value=TEXT("Off lane");
        LabType(Value,InfoX+257,Y,23,Tone,111,1.f);
    }

    FillLab(0,RailY,LabWidth,184,Dark);
    FillLab(0,RailY,LabWidth,2,LineInk);
    LabType(TEXT("COMBAT LAB"),StartX+39,RailY+27,26,Brass,203);
    const float TrackX=StartX+258;
    for(int I=1;I<FLab::PhaseCount;++I)
    {
        const float X=TrackX+(I-1)*135.f;
        FillLab(X,RailY+21,10,11,PhaseInk[I]);
        LabType(PhaseName[I],X+18,RailY+26,20,Pearl,111);
    }
    for(int Side=0;Side<2;++Side)
    {
        const float Y=RailY+62+Side*34.f;
        const int Phase=Drill.Recent(Side).PhaseID;
        const int LockFrames=FLab::Wait(R.F[Side]);
        LabType(Side?TEXT("P2"):TEXT("P1"),StartX+39,Y,22,Side?Teal:Pearl,36);
        LabType(PhaseName[Phase],StartX+84,Y,21,Phase?PhaseInk[Phase]:Muted,103);
        LabType(FString::Printf(TEXT("%df"),LockFrames),TrackX-16,Y,21,Pearl,54,1.f);
        for(int I=0;I<FLab::Window;++I)
        {
            const int Ago=FLab::Window-1-I;
            const bool Empty=Ago>=Drill.Filled;
            const auto& Cell=Drill.Recent(Side,Ago);
            const float X=TrackX+I*12.f;
            FillLab(X,Y-10,I%5==4?10:11,20,Empty?FInkColor(.032f,.038f,.05f):PhaseInk[Cell.PhaseID]);
            if(I%15==14) FillLab(X+10,Y-13,1,26,Muted);
        }
    }
    const float ResultX=StartX+1364;
    FillLab(ResultX-12,RailY+13,1,99,LineInk);
    const bool HasResult=ContactData.Attacker>=0;
    LabType(TEXT("P1 ADVANTAGE"),ResultX+8,RailY+25,20,Muted,166);
    LabType(HasResult?FString::Printf(TEXT("%+d f"),ContactData.Advantage):FString(TEXT("--")),
            ResultX+8,RailY+74,45,HasResult?(ContactData.Advantage<0?RedInk:Teal):Muted,155);
    if(HasResult)
    {
        const TCHAR* Outcome=ContactData.ResultID==DW::Block?TEXT("Block"):ContactData.ResultID==DW::Counter?
            TEXT("Counter"):ContactData.ResultID==DW::Punish?TEXT("Punish"):TEXT("Hit");
        LabType(FString::Printf(TEXT("P%d  %s   /   %s"),ContactData.Attacker+1,MoveName[ContactData.MoveID],Outcome),
            ResultX+191,RailY+27,23,Brass,317);
        LabType(FString::Printf(TEXT("%d hits    %d damage    Last %d"),ContactData.Hits,ContactData.Total,ContactData.Damage),
            ResultX+191,RailY+61,21,Pearl,317);
        LabType(FString::Printf(TEXT("DI  %s     Freeze   %d / %d"),ContactData.DI>0?TEXT("A"):ContactData.DI<0?TEXT("D"):TEXT("--"),
            LocalFighter.Freeze,RivalFighter.Freeze),ResultX+191,RailY+94,20,Muted,317);
    }
    else
    {
        LabType(TEXT("90 frames   /   60 Hz"),ResultX+191,RailY+40,24,Pearl,310);
        LabType(TEXT("Rows show frames until free"),ResultX+191,RailY+79,20,Muted,310);
    }
    FillLab(0,RailY+121,LabWidth,1,LineInk);
    auto HotKey=[&](int Key,float X,float Width,const FString& Caption,FInkColor Tint)
    {
        const float Y=RailY+152;
        FillLab(StartX+X,Y-15,48,30,FInkColor(.077f,.056f,.035f));
        LabType(FString::Printf(TEXT("F%d"),Key),StartX+X+24,Y,21,Brass,42,.5f);
        LabType(Caption,StartX+X+57,Y,22,Tint,Width-63);
    };
    HotKey(3,38,155,TEXT("Exit lab"),Pearl);
    HotKey(4,193,152,TEXT("Reset"),Pearl);
    HotKey(5,345,300,Drill.Recording?TEXT("Control P2"):Drill.Playback?TEXT("Recorded dummy"):DummyName[Drill.Dummy],Teal);
    HotKey(6,645,229,FString::Printf(TEXT("Set  %d cm"),FLab::Ranges[Drill.Range]),Pearl);
    HotKey(7,874,207,Drill.Boxes?TEXT("Boxes on"):TEXT("Boxes off"),Pearl);
    HotKey(8,1081,279,Drill.Recording?FString::Printf(TEXT("Stop   %d / %df"),Drill.Length,FLab::MaxTape):
        FString(TEXT("Record P2")),Drill.Recording?RedInk:Pearl);
    HotKey(9,1360,272,Drill.Playback?FString::Printf(TEXT("Loop   %d / %df"),Drill.Cursor+1,Drill.Length):
        FString::Printf(TEXT("Play   %df"),Drill.Length),Drill.Playback?Teal:Drill.Length?Pearl:Muted);
    HotKey(10,1632,257,Drill.Rear?TEXT("Rear AI on"):TEXT("Rear AI off"),Drill.Rear?Teal:Pearl);
}
