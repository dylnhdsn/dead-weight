#include "DWGame.h"
#include "DWSound.h"
#include "Engine/World.h"

void ADWPlayer::SetSheetInput(bool Show)
{
    Drag=Hover=Socket=Inspect=-1;
    bShowMouseCursor=Show;
    if(Show) SetInputMode(FInputModeGameAndUI().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false));
    else SetInputMode(FInputModeGameOnly());
}
void ADWPlayer::ServerWear_Implementation(int32 Slot,bool Equip)
{
    if(auto* Mode=GetWorld()->GetAuthGameMode<ADWMode>(); Mode && Mode->Running && Mode->Live.Wear(Seat,Slot,Equip))
        if(IsLocalController()) View=Mode->Live;
}
void ADWPlayer::InventoryTick()
{
    using namespace DWUI;
    auto* Mode=GetWorld()->GetAuthGameMode<ADWMode>();
    auto Tap=[&](FKey K){ return WasInputKeyJustPressed(K); };
    auto Save=[&]() { if(InCamp && !Preview && Mode) Mode->Save(this); };
    auto Wear=[&](int I,bool Equip){
        int Bit=1<<I;
        if(!((StoredGear()|Worn())&Bit)) return;
        if(InCamp) {
            int& Bits=Preview?Trial:Kit;
            if(Equip) Bits|=Bit; else Bits&=~Bit;
        } else ServerWear(I,Equip);
        DWPlaySound(this,4);
    };
    int SX=0,SY=0; GetViewportSize(SX,SY);
    float Scale=FMath::Min(SX/1920.f,SY/1080.f);
    if(Scale<=0) return;
    float MouseX,MouseY;
    if(GetMousePosition(MouseX,MouseY)) {
        MX=(MouseX-SX*.5f)/Scale+960.f;
        MY=(MouseY-SY*.5f)/Scale+540.f;
    }
    const bool Click=Tap(EKeys::LeftMouseButton);
    if(InCamp) {
        if(Tap(EKeys::Z)) Dye=(Dye+1)%4;
        if(Tap(EKeys::X)) Skin=(Skin+1)%4;
        if(Tap(EKeys::V)) Build=(Build+1)%4;
        if(Tap(EKeys::T)) Duo=!Duo;
        if(Tap(EKeys::P)) { Preview=!Preview; Trial=0; TryPack={}; Drag=Inspect=-1; }
        if(Tap(EKeys::Enter) || (Click && MX>=1510 && MX<=1830 && MY>=955 && MY<=1035)) {
            if(Mode && !Preview) { Mode->Deploy(this); DWPlaySound(this,9); }
            else { Preview=false; Drag=Inspect=-1; }
            return;
        }
    }
    DW::Pack& G=Grid(); G.Sync(StoredGear());
    Socket=-1;
    for(int I=0;I<5;++I)
        if(FMath::Abs(MX-SlotX[I])<70 && FMath::Abs(MY-SlotY[I])<72) Socket=I;
    float Col=(MX-GridX)/Cell,Row=(MY-GridY)/Cell;
    Hover=Socket>=0?Socket:G.At(FMath::FloorToInt(Col),FMath::FloorToInt(Row),StoredGear());
    if(Hover>=0) Inspect=Hover;
    if(Drag>=0 && !((StoredGear()|Worn())&(1<<Drag))) Drag=-1;
    if(Drag<0) {
        const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
        for(int I=0;I<5;++I) if(Tap(Keys[I]) || (Hover==I && Tap(EKeys::RightMouseButton))) {
            Wear(I,!(Worn()&(1<<I))); G.Sync(StoredGear()); Inspect=I; Save(); return;
        }
        if(Hover>=0 && Click && ((Socket>=0?Worn():StoredGear())&(1<<Hover))) {
            Drag=Hover; Turned=G.Rotated[Drag];
            OffsetX=Socket>=0?G.W(Drag)*.5f:Col-G.X[Drag];
            OffsetY=Socket>=0?G.H(Drag)*.5f:Row-G.Y[Drag];
        }
    }
    if(Drag<0) return;
    if(Tap(EKeys::RightMouseButton)) { Drag=-1; return; }
    if(Tap(EKeys::R)) {
        float Old=OffsetX;
        if(!Turned) { OffsetX=(G.Rotated[Drag]?G.W(Drag):G.H(Drag))-OffsetY; OffsetY=Old; }
        else { OffsetX=OffsetY; OffsetY=(G.Rotated[Drag]?G.W(Drag):G.H(Drag))-Old; }
        Turned=!Turned;
    }
    GridCol=FMath::RoundToInt(Col-OffsetX); GridRow=FMath::RoundToInt(Row-OffsetY);
    if(WasInputKeyJustReleased(EKeys::LeftMouseButton) || (!IsInputKeyDown(EKeys::LeftMouseButton) && !Click)) {
        if(Socket==Drag) Wear(Drag,true);
        else if(G.Place(Drag,GridCol,GridRow,Turned,StoredGear())) {
            if(Worn()&(1<<Drag)) Wear(Drag,false);
            else DWPlaySound(this,4);
        }
        Inspect=Drag; Drag=-1;
        G.Sync(StoredGear()); Save();
    }
}
