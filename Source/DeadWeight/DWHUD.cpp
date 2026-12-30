#include "DWGame.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "DWInkTextures.h"
#include "DWFrameArt.h"
#include "Fonts/CompositeFont.h"
#include "Misc/Paths.h"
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
    static UFont* Serif=[](){
        auto* Font=NewObject<UFont>(GetTransientPackage());
        Font->FontCacheType=EFontCacheType::Runtime;
        Font->LegacyFontSize=24;
        Font->GetMutableInternalCompositeFont()=FCompositeFont(FName(TEXT("Regular")),
            FPaths::ProjectContentDir()/TEXT("UI/IMFellEnglish-Regular.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        Font->AddToRoot();
        return Font;
    }();
    const FSlateFontInfo RelicFont(Serif,24.f);
    if(P->ShowMap)
    {
        #include "DWMapHUD.inl"
        return;
    }
    const bool ShowHelp=P->IsInputKeyDown(EKeys::F1);
    if(!P->InCamp) {
        #include "DWFX.inl"
        #include "DWSpellFrames.inl"
    }
    #include "DWCombatHUD.inl"

    if(P->InLab) {
        #include "DWLabHUD.inl"
    }
}
