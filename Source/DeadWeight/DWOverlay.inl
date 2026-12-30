// One field inventory, in the same Canvas pass and camera as combat.
using namespace DWUI;
const float DX=(W-1920.f)*.5f, ScreenY=(H-1080.f)*.5f, DY=ScreenY+(P->InCamp?CampOffset:0.f);
const float Left=DX+FieldX, Right=Left+FieldCell*DW::Pack::Cols, Center=(Left+Right)*.5f;
const float Top=DY+FieldY;
const DW::Pack& Pack=P->Grid();
const int Equipped=P->Worn(), Carried=P->StoredGear(), HeldItem=P->Drag;
const int Selected=HeldItem>=0?HeldItem:P->Inspect;
const TCHAR* Names[]={TEXT("Bone quarrel"),TEXT("Ash seal"),TEXT("Falchion pommel"),TEXT("Bell shield"),TEXT("Horned crown")};
const TCHAR* Effects[]={TEXT("Bolt     U      15f startup   /   86 damage"),TEXT("Pillar     I      21f startup   /   147 damage"),TEXT("Blocked jab    +2f   /   +35 cm pushback"),TEXT("Melee block    65 cm recoil"),TEXT("Incoming strike damage    -15%")};
auto Edge=[&](float X,float Y,float A,float B,FLinearColor C) {
    Box(X,Y,A,1.5f,C); Box(X,Y+B-1.5f,A,1.5f,C);
    Box(X,Y,1.5f,B,C); Box(X+A-1.5f,Y,1.5f,B,C);
};

const FrameArt Art{*this,UI};
const FLinearColor Silver(.78f,.69f,.56f), Dust(.50f,.446f,.365f), Paper(.99f,.898f,.723f);
const float GridWidth=FieldCell*DW::Pack::Cols,GridHeight=FieldCell*DW::Pack::Rows;
auto Icon=[&](int I,float X,float Y,float A,float B,bool Turn,float Alpha) {
    DrawLoot(I,X*UI,Y*UI,A*UI,B*UI,Turn,Alpha);
};
const float Height=P->InCamp?1040.f:870.f;
const float Rim=Left-49;
Art.Panel({Rim+3,DY+128,514,Height},FLinearColor(0,0,0,.64f));
Art.Panel({Rim,DY+120,514,Height});
Type(P->InCamp?(P->Preview?TEXT("FITTING"):TEXT("HIDEOUT")):TEXT("INVENTORY"),Center,DY+224,37,Paper,.5f,262);
if(P->InCamp) Type(P->Duo?TEXT("Duo"):TEXT("Solo"),Right,DY+224,24,Dust,1);
else Keycap(TEXT("TAB"),Right-56,DY+224,54);
for(int I=0;I<5;++I) {
    const float X=DX+FieldSlotX[I],Y=DY+FieldSlotY[I];
    const bool Has=Equipped&(1<<I);
    const bool Over=P->Socket==I;
    const auto Tint=Over?(HeldItem<0 || HeldItem==I?FLinearColor(2.f,1.9f,1.65f):Scarlet):Has?FLinearColor(1.6f,1.42f,1.14f):FLinearColor::White;
    Art.Socket({X-39,Y-39,78,78},Tint);
    Icon(I,X,Y,61,61,false,Has && I!=HeldItem?1.f:Over?.66f:.42f);
    Type(FString::FromInt(I+1),X-24,Y-22,17,Has?Bone:Ash,.5f);
}
const TCHAR* StatNames[]={TEXT("Life"),TEXT("Jab on block"),TEXT("Shield recoil"),TEXT("Reduction")};
const FString Values[]={FString::FromInt(P->InCamp?(P->Duo?700:1200):Hero.HP),Equipped&4?TEXT("+2f"):TEXT("-1f"),Equipped&8?TEXT("65 cm"):TEXT("0 cm"),Equipped&16?TEXT("15%"):TEXT("0%")};
for(int I=0;I<4;++I) {
    float X=Left+(I%2)*221,Y=DY+366+(I/2)*34;
    Type(StatNames[I],X,Y,24,Dust,0,129);
    Type(Values[I],X+194,Y,25,Paper,1,66);
}
Art.Divider(Left,DY+427,GridWidth,18);
int Used=0;
for(int I=0;I<5;++I) if(Carried&(1<<I)) Used+=Pack.W(I)*Pack.H(I);
Type(P->InCamp?(P->Preview?TEXT("TRIAL GEAR"):TEXT("STASH")):TEXT("PACK"),Left,DY+458,29,Paper);
Type(FString::Printf(TEXT("%d / %d"),Used,DW::Pack::Cols*DW::Pack::Rows),Right,DY+458,25,Silver,1);
Art.Grid({Left,Top,GridWidth,GridHeight},DW::Pack::Cols,DW::Pack::Rows);
for(int I=0;I<5;++I) if((Carried&(1<<I)) && Pack.X[I]>=0) {
    float X=Left+Pack.X[I]*FieldCell,Y=Top+Pack.Y[I]*FieldCell;
    float A=Pack.W(I)*FieldCell,B=Pack.H(I)*FieldCell;
    const bool Over=P->Hover==I && P->Socket<0;
    Box(X+1,Y+1,A-2,B-2,Over?FLinearColor(.127f,.074f,.032f,.66f):FLinearColor(.004f,.003f,.003f,.58f));
    if(Over) Edge(X+1,Y+1,A-2,B-2,Silver);
    Icon(I,X+A*.5f,Y+B*.5f,A-6,B-6,Pack.Rotated[I],I==HeldItem?.21f:1.f);
}
if(Selected>=0 && Selected<DW::Pack::Slots) {
    Type(Names[Selected],Left,DY+845,31,Paper,0,266);
    Type(Equipped&(1<<Selected)?TEXT("Equipped"):Carried&(1<<Selected)?TEXT("Stowed"):TEXT("Missing"),Right,DY+845,24,Dust,1,125);
    Type(Effects[Selected],Left,DY+880,24,Silver,0,415);
} else if(!Carried) {
    Type(P->InCamp?TEXT("Your stash is empty"):TEXT("Your pack is empty"),Center,DY+845,28,Paper,.5f);
    Type(P->InCamp?TEXT("Extract with gear to keep it."):TEXT("Loot a chest to find gear."),Center,DY+880,24,Silver,.5f);
} else {
    Type(TEXT("Drag to move gear"),Center,DY+845,28,Paper,.5f);
    Type(TEXT("Only equipped gear grants bonuses"),Center,DY+880,24,Silver,.5f);
}
Type(HeldItem<0?TEXT("Right-click to equip or stow"):TEXT("R  Rotate      Right-click to cancel"),Center,DY+922,21,Dust,.5f,348);
if(P->InCamp) {
    #include "DWHideout.inl"
}
if(HeldItem>=0 && HeldItem<DW::Pack::Slots) {
    const bool Swap=P->Turned!=Pack.Rotated[HeldItem];
    int NX=Swap?Pack.H(HeldItem):Pack.W(HeldItem), NY=Swap?Pack.W(HeldItem):Pack.H(HeldItem);
    const bool Fits=Pack.Fits(HeldItem,P->GridCol,P->GridRow,P->Turned,Carried|P->PendingStows);
    for(int Y=P->GridRow;Y<P->GridRow+NY;++Y) for(int X=P->GridCol;X<P->GridCol+NX;++X) {
        if(X<0 || Y<0 || X>=DW::Pack::Cols || Y>=DW::Pack::Rows) continue;
        const float A=Left+FieldCell*X,B=Top+FieldCell*Y;
        auto Lit=Fits?Aqua:Scarlet;
        Edge(A,B,FieldCell,FieldCell,Lit); Lit.A=.34f;
        Box(A+2,B+2,FieldCell-4,FieldCell-4,Lit);
    }
    Icon(HeldItem,DX+P->MX+(NX*.5f-P->OffsetX)*FieldCell,ScreenY+P->MY+(NY*.5f-P->OffsetY)*FieldCell,
        NX*FieldCell-7,NY*FieldCell-7,P->Turned,.92f);
}
