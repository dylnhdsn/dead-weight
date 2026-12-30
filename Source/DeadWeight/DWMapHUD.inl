// Included by ADWHUD::DrawHUD while M is held. Map coordinates follow the camera.
if (Canvas && GEngine && GEngine->GetLargeFont() && Canvas->ClipX>0 && Canvas->ClipY>0 && Me>=0 && Me<2)
{
    const DW::Unit& LocalFighter = R.F[Me];
    const float MapScale = FMath::Min(Canvas->ClipX/1920.f,Canvas->ClipY/1080.f);
    const float PadX = (Canvas->ClipX-1920.f*MapScale)*.5f;
    const float PadY = (Canvas->ClipY-1080.f*MapScale)*.5f;
    const FLinearColor Charcoal(.009f,.011f,.015f), Ink(.003f,.004f,.006f);
    const FLinearColor Ivory(1.f,.94f,.79f), Gold(.92f,.59f,.22f), Brass(.37f,.225f,.093f);
    const FLinearColor Ash(.56f,.52f,.44f), Rule(.112f,.092f,.069f), Teal(.16f,.91f,.78f);
    auto Fill = [&](float X,float Y,float W,float H,FLinearColor Tint)
    {
        DrawRect(Tint,PadX+X*MapScale,PadY+Y*MapScale,FMath::Max(1.f,W*MapScale),FMath::Max(1.f,H*MapScale));
    };
    auto Line = [&](float X,float Y,float U,float V,FLinearColor Tint,float Pen=1.5f)
    {
        DrawLine(PadX+X*MapScale,PadY+Y*MapScale,PadX+U*MapScale,PadY+V*MapScale,
                 Tint,FMath::Max(1.f,Pen*MapScale));
    };
    auto Jewel = [&](float X,float Y,float RX,float RY,FLinearColor Tint,float Pen=1.5f)
    {
        for (float D : {-1.f,1.f})
        {
            Line(X,Y-RY,X+D*RX,Y,Tint,Pen);
            Line(X,Y+RY,X+D*RX,Y,Tint,Pen);
        }
    };
    struct FMapLabel final : FCanvasTextStringViewItem
    {
        using FCanvasTextStringViewItem::FCanvasTextStringViewItem;
        using FCanvasTextStringViewItem::GetTextSize;
    };
    const UFont* const MapFont = GEngine->GetLargeFont();
    const FSlateFontInfo MapFace = MapFont->GetLegacySlateFontInfo();
    const float MapDPI = FMath::Max(.01f,Canvas->GetDPIScale());
    const float Points = MapFace.Size*MapScale/FMath::Max(1.f,MapFont->GetMaxCharHeight());
    auto Label = [&](const FString& Words,float X,float Y,float Em,FLinearColor Tint,float Limit,float Anchor=.5f)
    {
        FMapLabel TextRun(FVector2D::ZeroVector,FStringView(Words),MapFace,Tint);
        FSlateFontInfo& Face = TextRun.SlateFontInfo.GetValue();
        Face.Size = FMath::Max(6.f,FMath::RoundToFloat(Em*Points));
        if (Em>=27) Face.TypefaceFontName = FName(TEXT("Bold"));
        FVector2D Size = TextRun.GetTextSize(MapDPI);
        const float MaxPixels = Limit*MapScale*MapDPI;
        if (Size.X>MaxPixels)
        {
            Face.Size = FMath::Max(5.f,FMath::FloorToFloat(Face.Size*MaxPixels/float(Size.X)));
            Size = TextRun.GetTextSize(MapDPI);
        }
        TextRun.Position = FVector2D(
            FMath::RoundToFloat((PadX+X*MapScale)*MapDPI-Anchor*float(Size.X)),
            FMath::RoundToFloat((PadY+Y*MapScale)*MapDPI-.5f*float(Size.Y)))/MapDPI;
        Canvas->DrawItem(TextRun);
    };

    const TCHAR* const Regions[] = {TEXT("DROWNED LOCK"),TEXT("WIDOW'S TEETH"),TEXT("TITHE DEEP"),
        TEXT("CAUSEWAY"),TEXT("RAIN FORGE"),TEXT("HIDE CHAPEL"),TEXT("CINDER TITHE")};
    const TCHAR* const Numerals[] = {TEXT("I"),TEXT("II"),TEXT("III"),TEXT("IV"),TEXT("V"),TEXT("VI"),TEXT("VII")};
    const TCHAR* const Lanes[] = {TEXT("NEAR"),TEXT("MID"),TEXT("FAR")};
    constexpr float StartX=218.f, Column=220.f, Span=7.f*Column;
    auto MapX = [&](int WorldX) { return StartX+Span*(DW::Edge-FMath::Clamp(WorldX,-DW::Edge,DW::Edge))/(2.f*DW::Edge); };
    auto LaneY = [](int Lane) { return 584.f+(1-Lane)*133.f; };
    const int Here = FMath::Clamp((DW::Edge-LocalFighter.X)*7/(2*DW::Edge),0,6);
    const int Track = FMath::Clamp(LocalFighter.Lane,0,2);

    // A double rule, engraved corners and a compass mark frame the chart.
    DrawRect(FLinearColor(0,0,0,.67f),0,0,Canvas->ClipX,Canvas->ClipY);
    Fill(66,128,1788,824,Charcoal);
    for (float D : {-1.f,1.f})
    {
        const float X = 960-D*880;
        Line(X,142,X,938,Brass);
        Line(80,540-D*398,1840,540-D*398,Brass);
        for (float V : {-1.f,1.f})
        {
            const float Y = 540-V*398;
            Line(X,Y,X+76*D,Y,Gold,2);
            Line(X,Y,X,Y+76*V,Gold,2);
            Line(X+35*D,Y,X,Y+35*V,Gold,2);
            Jewel(X+13*D,Y+13*V,5,5,Gold);
        }
        Line(155,219,155+40*D,219,Brass);
        Line(155,219,155,219+42*D,Brass);
    }
    Jewel(155,219,28,28,Brass,2);
    Jewel(155,219,10,39,Gold,2);
    Jewel(155,219,35,9,Gold,2);
    Jewel(155,219,5,5,Ivory,3);
    Label(TEXT("RAID MAP"),215,218,52,Ivory,282,0);
    Line(513,186,513,250,Rule);
    Label(TEXT("YOUR POSITION"),548,196,21,Gold,300,0);
    Label(FString::Printf(TEXT("%s   /   %s LANE"),Regions[Here],Lanes[Track]),548,232,32,Ivory,630,0);
    Label(TEXT("RELEASE  M  TO CLOSE"),1787,218,23,Ash,315,1);
    Line(118,283,1802,283,Brass);

    for (int N=0;N<7;++N)
    {
        const float X = StartX+N*Column;
        const float CX = X+Column*.5f;
        const bool Current = N==Here;
        if (Current)
        {
            Fill(X+1,285,Column-2,508,FLinearColor(.047f,.033f,.019f));
            Fill(X+1,283,Column-2,3,Gold);
        }
        else if (N%2) Fill(X+1,285,Column-2,508,FLinearColor(.014f,.016f,.021f));
        Line(X,297,X,793,Rule);
        for (float D : {-1.f,1.f}) Line(CX+23*D,318,CX+49*D,318,Current ? Gold : Brass);
        Label(Numerals[N],CX,318,22,Current ? Gold : Ash,42);
        Label(Regions[N],CX,355,26,Current ? Gold : Ivory,Column-22);
    }
    Line(StartX+Span,297,StartX+Span,793,Rule);
    Line(StartX,386,StartX+Span,386,Rule);
    for (int Lane=0;Lane<3;++Lane)
    {
        const float Y = LaneY(Lane);
        const bool ActiveLane = Lane==Track;
        Label(Lanes[Lane],147,Y,24,ActiveLane ? Ivory : Ash,88);
        Fill(StartX,Y-7,Span,14,Ink);
        for (float D : {-1.f,1.f})
            Line(StartX,Y+7*D,StartX+Span,Y+7*D,ActiveLane ? Gold : Brass,2);
        Line(StartX,Y,StartX+Span,Y,ActiveLane ? Brass : Rule);
        for (int N=0;N<=28;++N)
        {
            const float X = StartX+Column*.25f*N;
            if (N%4==0) Line(X,Y-10,X,Y+10,Brass,2);
            else Line(X,Y+7,X,Y+11,Brass);
        }
    }

    auto WallMark = [&](float X,float Y)
    {
        Fill(X-18,Y-22,36,44,Ink);
        for (float D : {-1.f,1.f})
        {
            Line(X+D*14,Y-20,X+D*14,Y+20,Ash,4);
            Line(X+D*9,Y-12,X-D*9,Y+12,Ivory,3);
        }
    };
    auto GateMark = [&](float X,float Y)
    {
        Fill(X-21,Y-26,42,49,FLinearColor(.005f,.052f,.049f));
        for (float D : {-1.f,1.f})
        {
            Line(X+D*16,Y+18,X+D*16,Y-10,Teal,3);
            Line(X+D*16,Y-10,X,Y-25,Teal,3);
            Line(X+D*22,Y+18,X+D*9,Y+18,Teal,3);
        }
        Jewel(X,Y,5,9,Teal,3);
    };
    auto ChestMark = [&](float X,float Y)
    {
        Fill(X-13,Y-10,26,20,Ink);
        Fill(X-12,Y-5,24,14,Gold);
        Fill(X-9,Y-3,18,9,Charcoal);
        Line(X-11,Y-6,X-7,Y-10,Gold,2);
        Line(X+11,Y-6,X+7,Y-10,Gold,2);
        Line(X-7,Y-10,X+7,Y-10,Gold,2);
        Line(X-12,Y-2,X+12,Y-2,Gold,2);
        Fill(X-2,Y-3,4,6,Ivory);
    };
    for (int N=0;N<6;++N) WallMark(MapX(DW::WallX[N]),LaneY(DW::WallLane[N]));
    GateMark(MapX(DW::ExitX),LaneY(2));
    GateMark(MapX(-DW::ExitX),LaneY(0));

    // Keep the chest above its track and the player below it, even at the same X.
    int Available=0;
    for (const DW::Cache& Cache : R.Chests)
    {
        if (!Cache.Items || Cache.Lane<0 || Cache.Lane>2) continue;
        ++Available;
        const float X = MapX(Cache.X), Y = LaneY(Cache.Lane);
        Line(X,Y-11,X,Y-25,Gold,2);
        ChestMark(X,Y-35);
    }
    const float PX = MapX(LocalFighter.X), PY = LaneY(Track);
    Line(PX,PY+7,PX,PY+28,Ink,6);
    Line(PX,PY+7,PX,PY+28,Ivory,2);
    Jewel(PX,PY+37,15,15,Ink,7);
    Jewel(PX,PY+37,15,15,Ivory,3);
    Jewel(PX,PY+37,7,7,Ivory,6);
    Label(TEXT("YOU"),PX,PY+68,22,Ivory,70);

    Line(118,812,1802,812,Brass);
    ChestMark(149,871);
    Label(FString::Printf(TEXT("LOOT   /   %d"),Available),181,871,24,Gold,174,0);
    WallMark(409,871);
    Label(TEXT("BLOCKED"),445,871,24,Ivory,150,0);
    GateMark(680,871);
    Label(TEXT("EXTRACTION"),719,871,24,Teal,196,0);
    Line(979,844,979,898,Rule);
    Label(TEXT("A / D"),1034,871,24,Gold,80,0);
    Label(TEXT("MOVE"),1114,871,24,Ivory,102,0);
    Label(TEXT("W / S"),1264,871,24,Gold,80,0);
    Label(TEXT("CHANGE LANE"),1345,871,24,Ivory,198,0);
    Label(TEXT("E"),1581,871,24,Gold,30,0);
    Label(TEXT("INTERACT"),1616,871,24,Ivory,162,0);
}
