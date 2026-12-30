#include "DWGame.h"
#include "DWSound.h"
#include "Engine/World.h"

void ADWPlayer::SetSheetInput(bool Show)
{
    Drag=Hover=Socket=Inspect=-1;
    if(Show) Clean=false;
    bShowMouseCursor=Show;
    if(Show) SetInputMode(FInputModeGameAndUI().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false));
    else SetInputMode(FInputModeGameOnly());
}
void ADWPlayer::ServerWear_Implementation(int32 Slot,bool Equip)
{
    if(Slot<0 || Slot>=DW::Pack::Slots) return;
    if(auto* Mode=GetWorld()->GetAuthGameMode<ADWMode>(); Mode && Mode->Running && Mode->Live.Wear(Seat,Slot,Equip)) {
        if(IsLocalController()) View=Mode->Live;
    } else if(!Equip && !IsLocalController()) ClientStowRejected(Slot);
}
void ADWPlayer::ClientStowRejected_Implementation(int32 Slot)
{
    if(Slot>=0 && Slot<DW::Pack::Slots) PendingStows&=~(1<<Slot);
}
void ADWPlayer::InventoryTick()
{
    using namespace DWUI;
    auto* Mode=GetWorld()->GetAuthGameMode<ADWMode>();
    auto Tap=[&](FKey K){ return WasInputKeyJustPressed(K); };
    auto Save=[&]() { if(InCamp && !Preview && Mode) Mode->Save(this); };
    // The remote player's next snapshots may still describe the item as worn.
    // Keep the chosen position and rotation until a snapshot confirms the move.
    auto GridMask=[&]() { return StoredGear() | (InCamp ? 0 : PendingStows); };
    auto Wear=[&](int I,bool Equip){
        int Bit=1<<I;
        if(!((StoredGear()|Worn())&Bit) || (PendingStows&Bit)) return;
        if(InCamp) {
            int& Bits=Preview?Trial:Kit;
            if(Equip) Bits|=Bit; else Bits&=~Bit;
        } else {
            if(!Equip && !HasAuthority()) PendingStows|=Bit;
            ServerWear(I,Equip);
        }
        DWPlaySound(this,4);
    };
    int SX=0,SY=0; GetViewportSize(SX,SY);
    float Scale=FMath::Min(SX/1920.f,SY/1080.f);
    if(Scale<=0) return;
    float MouseX,MouseY;
    if(GetMousePosition(MouseX,MouseY)) {
        // The HUD is translated into the camera's centered 16:9 rectangle.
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
        if(Tap(EKeys::Enter) || (Click && MX>=DeployX && MX<=DeployX+DeployW && MY>=DeployY && MY<=DeployY+DeployH)) {
            if(Mode && !Preview) { Mode->Deploy(this); DWPlaySound(this,9); }
            else { Preview=false; Drag=Inspect=-1; }
            return;
        }
    }
    DW::Pack& G=Grid(); G.Sync(GridMask());
    const float SheetY=MY-(InCamp?CampOffset:0.f);
    Socket=-1;
    for(int I=0;I<5;++I)
        if(FMath::Abs(MX-FieldSlotX[I])<FieldRadius
          && FMath::Abs(SheetY-FieldSlotY[I])<FieldRadius) Socket=I;
    float Col=(MX-FieldX)/FieldCell;
    float Row=(SheetY-FieldY)/FieldCell;
    Hover=Socket>=0?Socket:G.At(FMath::FloorToInt(Col),FMath::FloorToInt(Row),StoredGear());
    if(Hover>=0) Inspect=Hover;
    if(Drag>=0 && !((StoredGear()|Worn())&(1<<Drag))) Drag=-1;
    if(Drag<0) {
        const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
        for(int I=0;I<5;++I) if(Tap(Keys[I]) || (Hover==I && Tap(EKeys::RightMouseButton))) {
            Wear(I,!(Worn()&(1<<I))); G.Sync(GridMask()); Inspect=I; Save(); return;
        }
        if(Hover>=0 && Click && !(PendingStows&(1<<Hover)) && ((Socket>=0?Worn():StoredGear())&(1<<Hover))) {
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
        else if(G.Place(Drag,GridCol,GridRow,Turned,GridMask())) {
            if(Worn()&(1<<Drag)) Wear(Drag,false);
            else DWPlaySound(this,4);
        }
        Inspect=Drag; Drag=-1;
        G.Sync(GridMask()); Save();
    }
}
