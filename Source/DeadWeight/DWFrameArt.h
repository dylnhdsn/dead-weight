#pragma once
#include "DWSlices.h"
#include "DWInkTextures.h"
#include "Engine/Texture2D.h"
#include "GameFramework/HUD.h"

namespace DWUI
{
// Crop in source pixels. Positions on screen use the layout's 1080p units.
struct Sprite
{
    UTexture2D* Sheet;
    float U,V,S,T;
};
struct Rect { float X,Y,W,H; };

struct FrameArt
{
    AHUD& Owner;
    float Scale;
    UTexture2D* Frame=DWArtwork(TEXT("Reliquary.png"));
    UTexture2D* Trim=DWArtwork(TEXT("Fittings.png"));

    void Blit(Sprite Src,Rect Dest,FLinearColor Shade=FLinearColor::White) const
    {
        if(!Src.Sheet) return;
        const auto Snap=[&](float V){return FMath::RoundToFloat(V*Scale);};
        const float X=Snap(Dest.X),Y=Snap(Dest.Y);
        const float W=Snap(Dest.X+Dest.W)-X,H=Snap(Dest.Y+Dest.H)-Y;
        if(W<=0 || H<=0) return;
        const float SW=Src.Sheet->GetSizeX(), SH=Src.Sheet->GetSizeY();
        Owner.DrawTexture(Src.Sheet,X,Y,W,H,Src.U/SW,Src.V/SH,Src.S/SW,Src.T/SH,Shade,BLEND_Translucent);
    }

    template<int Cols,int Rows>
    void Compose(UTexture2D* Sheet,float U,float V,const DW::Band (&Across)[Cols],const DW::Band (&Down)[Rows],
                 Rect Bounds,float Units,FLinearColor Shade) const
    {
        float X[Cols+1],Y[Rows+1];
        DW::Slice(Across,Bounds.W,Units,X);
        DW::Slice(Down,Bounds.H,Units,Y);
        for(int J=0;J<Rows;++J) {
            float SrcX=U;
            for(int I=0;I<Cols;++I) {
                Blit({Sheet,SrcX,V,Across[I].Length,Down[J].Length},
                     {Bounds.X+X[I],Bounds.Y+Y[J],X[I+1]-X[I],Y[J+1]-Y[J]},Shade);
                SrcX+=Across[I].Length;
            }
            V+=Down[J].Length;
        }
    }

    // Five columns protect both pointed arches and the central boss. Four
    // independent stretches along the stiles leave the bone knots and studs intact.
    void Panel(Rect Bounds,FLinearColor Shade=FLinearColor::White) const
    {
        constexpr DW::Band X[]={{224,false},{77,true},{165,false},{77,true},{223,false}};
        constexpr DW::Band Y[]={{307,false},{31,true},{149,false},{306,true},{165,false},
                                {295,true},{151,false},{253,true},{108,false}};
        Compose(Frame,60,0,X,Y,Bounds,.525f,Shade);
    }
    void Socket(Rect Bounds,FLinearColor Shade=FLinearColor::White,bool Border=false) const
    {
        constexpr DW::Band X[]={{81,false},{330,true},{81,false}};
        constexpr DW::Band Y[]={{83,false},{334,true},{83,false}};
        Compose(Trim,90,98,X,Y,Bounds,Border?.108f:.161f,Shade);
    }
    void Divider(float X,float Y,float Width,float Height=21.f) const
    {
        constexpr DW::Band A[]={{95,false},{436,true},{143,false},{436,true},{95,false}};
        constexpr DW::Band B[]={{68,true}};
        Compose(Trim,23,718,A,B,{X,Y-Height*.5f,Width,Height},Height/68.f,FLinearColor::White);
    }
    void Button(Rect Bounds,FLinearColor Shade=FLinearColor::White) const
    {
        constexpr DW::Band A[]={{145,false},{914,true},{145,false}};
        constexpr DW::Band B[]={{63,false},{116,true},{63,false}};
        Compose(Trim,24,893,A,B,Bounds,.29f,Shade);
    }
    // Message plates, prompts, help windows and keycaps share this trim kit.
    void Plaque(Rect Bounds) const
    {
        auto* Parts=DWArtwork(TEXT("CombatFittings.png"));
        if(Bounds.H<=56 && Bounds.W>264) {
            constexpr DW::Band X[]={{125,false},{1266,true},{125,false}};
            constexpr DW::Band Y[]={{114,true}};
            const float U=Bounds.H/95.f, Extra=U*94;
            Compose(Parts,10,110,X,Y,{Bounds.X-Extra,Bounds.Y-Bounds.H*.1f,Bounds.W+2*Extra,Bounds.H*1.2f},U,FLinearColor::White);
        } else {
            constexpr DW::Band X[]={{116,false},{1174,true},{116,false}};
            constexpr DW::Band Y[]={{116,false},{68,true},{116,false}};
            const float Extra=Bounds.H<60?4:12;
            Compose(Parts,66,321,X,Y,{Bounds.X-Extra,Bounds.Y-Extra,Bounds.W+2*Extra,Bounds.H+2*Extra},
                    FMath::Min(.38f,(Bounds.H+2*Extra)/300),FLinearColor::White);
        }
    }
    void Key(Rect Bounds,FLinearColor Shade=FLinearColor::White) const
    {
        constexpr DW::Band X[]={{37,false},{152,true},{37,false}};
        constexpr DW::Band Y[]={{34,false},{156,true},{34,false}};
        Compose(DWArtwork(TEXT("CombatFittings.png")),76,711,X,Y,Bounds,Bounds.H/224,Shade);
    }
    void Crest(float CX,float CY,float Height) const
    {
        const float W=Height*414/472;
        Blit({Trim,710,116,414,472},{CX-W*.5f,CY-Height*.5f,W,Height});
    }
    // The two rails use different real stretches of the socket's bevel.
    void Grid(Rect Bounds,int NX,int NY) const
    {
        Socket({Bounds.X-7,Bounds.Y-7,Bounds.W+14,Bounds.H+14},FLinearColor::White,true);
        const float W=Bounds.W/NX,H=Bounds.H/NY;
        Owner.DrawRect(FLinearColor(.002f,.002f,.002f,.58f),Scale*Bounds.X,Scale*Bounds.Y,Scale*Bounds.W,Scale*Bounds.H);
        const FLinearColor Steel(.65f,.61f,.58f,.96f);
        for(int I=1;I<NX;++I)
            Blit({Trim,101,190,26,302},{Bounds.X+I*W-1.5f,Bounds.Y,3,Bounds.H},Steel);
        for(int J=1;J<NY;++J)
            Blit({Trim,183,113,309,26},{Bounds.X,Bounds.Y+J*H-1.5f,Bounds.W,3},Steel);
    }
};
}
