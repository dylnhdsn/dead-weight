// Included by DWCombatHUD.inl in the inventory pass. Bounds are atlas pixels,
// including a few transparent texels around the feather, edge and horn tips.
UTexture2D* const LootArt = DWArtwork(TEXT("Loot.png"));
auto DrawLoot = [&](int Slot, float CX, float CY, float AreaW, float AreaH, bool Rotated, float Opacity)
{
    if (!LootArt || Slot < 0 || Slot >= DW::Pack::Slots || AreaW < 2.f || AreaH < 2.f || Opacity <= 0.f)
        return;
    struct FLootCut { float X, Y, Width, Height; };
    constexpr FLootCut Pieces[DW::Pack::Slots] = {
        { 61, 12, 185, 1232},  // Bone quarrel
        {482,102, 331,  322},  // Ash seal
        {262, 11, 212, 1230},  // Falchion
        {478,468, 734,  751},  // Bell shield
        {866, 11, 365,  455}   // Horned crown
    };
    const FLootCut& Piece = Pieces[Slot];
    const bool LongItem = Slot == 0 || Slot == 2;
    const bool Socket = LongItem && FMath::Max(AreaW,AreaH) < 1.5f*FMath::Min(AreaW,AreaH);
    // A diagonal keeps the two long tools legible in square equipment sockets.
    // A quarter-turn in the pack carries the entire drawing, including the grip.
    const float Angle = (Rotated ? 90.f : 0.f) + (Socket ? 45.f : 0.f);
    const float Diagonal = (Piece.Width + Piece.Height)*.70710678f;
    const float BoundW = Socket ? Diagonal : Rotated ? Piece.Height : Piece.Width;
    const float BoundH = Socket ? Diagonal : Rotated ? Piece.Width : Piece.Height;
    const float Pad = FMath::Min(3.f, .032f*FMath::Min(AreaW,AreaH));
    const float Fit = FMath::Min((AreaW-2.f*Pad)/BoundW, (AreaH-2.f*Pad)/BoundH);
    const float DrawW = Piece.Width*Fit, DrawH = Piece.Height*Fit;
    const float Alpha = FMath::Min(1.f,Opacity);
    auto Stamp = [&](float OffsetX, float OffsetY, FLinearColor Color)
    {
        constexpr float UV = 1.f / 1254.f;
        DrawTexture(LootArt, CX-.5f*DrawW+OffsetX, CY-.5f*DrawH+OffsetY, DrawW, DrawH,
            Piece.X*UV, Piece.Y*UV, Piece.Width*UV, Piece.Height*UV,
            Color, BLEND_Translucent, 1.f, false, Angle, FVector2D(.5,.5));
    };
    // Keep the shadow inside the item rectangle and at the same screen angle
    // when the user rotates a dragged item. Ghost slots should remain faint.
    const float Shade = Alpha*Alpha;
    Stamp(-Pad*.55f, Pad*.45f, FLinearColor(0,0,0,Shade*.19f));
    Stamp( Pad*.70f, Pad,      FLinearColor(0,0,0,Shade*.24f));
    Stamp( 0.f,      Pad*.65f, FLinearColor(0,0,0,Shade*.48f));
    Stamp( 0.f,      0.f,      FLinearColor(1.f,1.f,1.f,Alpha));
};
