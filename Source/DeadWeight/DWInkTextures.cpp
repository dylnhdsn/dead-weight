#include "DWInkTextures.h"

#include "Engine/Texture2D.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "TextureResource.h"

namespace
{
void ExtractSpellAlpha(FImage& Sheet)
{
    const int W = Sheet.SizeX;
    const int H = Sheet.SizeY;
    auto Pixels = Sheet.AsBGRA8();
    for (int Y = 0; Y < H; ++Y)
    {
        FColor* Row = Pixels.GetData() + Y * W;
        // The first and last 16 pixels of every scanline are unpainted. Sample
        // both gutters so the faint paper gradient does not become a rectangle.
        constexpr int Margin = 16;
        FLinearColor Paper(0, 0, 0, 0);
        int R = 0, G = 0, B = 0;
        for (int X = 0; X < Margin; ++X)
        {
            const FColor L = Row[X], D = Row[W - 1 - X];
            R += L.R + D.R;
            G += L.G + D.G;
            B += L.B + D.B;
            Paper += FLinearColor::FromSRGBColor(L) + FLinearColor::FromSRGBColor(D);
        }
        constexpr float Weight = 1.f / (2 * Margin);
        Paper *= Weight;
        for (int X = 0; X < W; ++X)
        {
            FColor& Pixel = Row[X];
            // Distance on either side of the ground retains black ink and soot
            // as well as the bright orange sparks. Paper noise spans ~3 levels.
            const float Delta = FMath::Max3(
                FMath::Abs(Pixel.R - R * Weight),
                FMath::Abs(Pixel.G - G * Weight),
                FMath::Abs(Pixel.B - B * Weight));
            if (Delta <= 4.f)
            {
                Pixel.A = 0;
                continue;
            }
            if (Delta >= 26.f) continue; // Keep solid pigment byte-for-byte.

            const float T = (Delta - 4.f) / 22.f;
            const float Alpha = T * (2.f - T);
            // Undo the original composite in linear light before storing straight
            // alpha. This keeps a soft brush edge from picking up a brown halo.
            const FLinearColor Sample = FLinearColor::FromSRGBColor(Pixel);
            FLinearColor Ink = Paper + (Sample - Paper) / Alpha;
            Ink.A = Alpha;
            Pixel = Ink.ToFColorSRGB();
        }
    }

    // Extend just RGB beneath the transparent edge for bilinear sampling.
    for (int Y = 1; Y < H - 1; ++Y)
    for (int X = 1; X < W - 1; ++X)
    {
        FColor* P = Pixels.GetData() + Y * W + X;
        if (P->A) continue;
        const FColor& Horizontal = P[-1].A > P[1].A ? P[-1] : P[1];
        const FColor& Vertical = P[-W].A > P[W].A ? P[-W] : P[W];
        const FColor& Edge = Horizontal.A > Vertical.A ? Horizontal : Vertical;
        if (Edge.A) *P = FColor(Edge.R, Edge.G, Edge.B, 0);
    }
}

UTexture2D* LoadInkSheet(const TCHAR* Filename, bool Spells)
{
    const FString Path = FPaths::ProjectContentDir() / TEXT("UI") / Filename;
    FImage Sheet;
    if (!FImageUtils::LoadImage(*Path, Sheet) || Sheet.NumSlices != 1 ||
        (Spells && (Sheet.SizeX != 1672 || Sheet.SizeY != 941)))
    {
        UE_LOG(LogTemp, Warning, TEXT("DW could not load atlas %s at its expected dimensions"), *Path);
        return nullptr;
    }
    Sheet.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB);
    if (Spells) ExtractSpellAlpha(Sheet);

    // Use uncompressed pixels for the authored artworks. Use UFS paths
    // so packaged builds and editor games read exactly the same PNG bytes.
    UTexture2D* Texture = UTexture2D::CreateTransient(Sheet.SizeX, Sheet.SizeY, PF_B8G8R8A8);
    if (!Texture) return nullptr;
    Texture->SRGB = true;
    Texture->Filter = TF_Bilinear;
    Texture->AddressX = TA_Clamp;
    Texture->AddressY = TA_Clamp;
    Texture->NeverStream = true;
    auto& Bulk = Texture->GetPlatformData()->Mips[0].BulkData;
    void* Dest = Bulk.Lock(LOCK_READ_WRITE);
    FMemory::Memcpy(Dest, Sheet.RawData.GetData(), Sheet.RawData.Num());
    Bulk.Unlock();
    // Prefilter the fine brushwork for small HUD elements. Stop at 1:8 to
    // protect the transparent gutters between neighbouring objects.
    if(!Spells) {
        Texture->Filter=TF_Trilinear;
        for(int I=1;I<=3;++I) {
            const int W=Sheet.SizeX>>I,H=Sheet.SizeY>>I;
            FImage Down;
            FImageCore::ResizeImageAllocDest(Sheet,Down,W,H);
            auto* Mip=new FTexture2DMipMap(W,H,1);
            Texture->GetPlatformData()->Mips.Add(Mip);
            Mip->BulkData.Lock(LOCK_READ_WRITE);
            void* Pixels=Mip->BulkData.Realloc(Down.RawData.Num());
            FMemory::Memcpy(Pixels,Down.RawData.GetData(),Down.RawData.Num());
            Mip->BulkData.Unlock();
        }
    }
    Texture->AddToRoot();
    Texture->UpdateResource();
    UE_LOG(LogTemp, Display, TEXT("DW loaded %s %dx%d"), Filename, Sheet.SizeX, Sheet.SizeY);
    return Texture;
}
}

UTexture2D* DWArtwork(const TCHAR* File)
{
    check(IsInGameThread());
    static TMap<FName,UTexture2D*> Sheets;
    const FName ID(File);
    if (auto** Found=Sheets.Find(ID)) return *Found;
    return Sheets.Add(ID,LoadInkSheet(File,false));
}

UTexture2D* DWSpellSheet()
{
    check(IsInGameThread());
    static UTexture2D* const Atlas = LoadInkSheet(TEXT("LowMagic.png"), true);
    return Atlas;
}
