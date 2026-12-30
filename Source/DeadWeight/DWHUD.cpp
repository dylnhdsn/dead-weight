#include "DWGame.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"

void ADWHUD::DrawHUD()
{
    auto* P=Cast<ADWPlayer>(PlayerOwner);
    if(!P || P->Clean || !Canvas) return;
    const DW::Raid& R=P->View;
    const int Me=P->Seat;
    const float Time=P->Clock;
    if(P->Sheet())
    {
        #include "DWPackArt.inl"
        #include "DWHideout.inl"
        return;
    }
    if(P->ShowMap)
    {
        #include "DWMapHUD.inl"
        return;
    }
    const bool ShowHelp=P->IsInputKeyDown(EKeys::F1);
    #include "DWFX.inl"
    #include "DWLowMagic.inl"
    #include "DWCombatHUD.inl"
    if(P->InLab) {
        #include "DWLabHUD.inl"
    }
}
