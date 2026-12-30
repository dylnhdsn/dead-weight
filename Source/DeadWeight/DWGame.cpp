#include "DWGame.h"
#include "DWStage.h"
#include "DWRelics.h"
#include "DWSound.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameSession.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/MemoryReader.h"

namespace
{
FString Profile() { return FPaths::ProjectSavedDir()/TEXT("Hideout.txt"); }
bool Flag(const TCHAR* Name) { return FParse::Param(FCommandLine::Get(),Name); }

// Compact display-only snapshots. Inputs, loot ownership and damage remain server-side.
void Snapshot(FArchive& Ar, DW::Raid& R)
{
    auto Field=[&](int& Value) {
        uint32 Raw=uint32(FMath::Abs(Value))*2+(Value<0?1:0);
        Ar.SerializeIntPacked(Raw);
        if(Ar.IsLoading()) Value=int32(Raw>>1)*(Raw&1?-1:1);
    };
    Field(R.Frame); Field(R.Humans);
    for(auto& U:R.F)
    {
        Field(U.X); Field(U.Lane); Field(U.Face); Field(U.Style); Field(U.HP); Field(U.MaxHP);
        Field(U.Act); Field(U.Age); Field(U.Duration); Field(U.Focus); Field(U.Bag); Field(U.Stowed); Field(U.Meter);
        Field(U.Freeze); Field(U.Stun); Field(U.Mark); Field(U.ImpactMove); Field(U.Flash); Field(U.Dest); Field(U.From);
        Field(U.Z); Field(U.Walking); Field(U.Progress); Field(U.Status); Field(U.Kills); Field(U.Reserve);
        Field(U.Partner); Field(U.Cool); Field(U.Combo); Field(U.LastItem); Field(U.Mana); Field(U.LastDI); Field(U.Owner); Field(U.Victim);
    }
    for(auto& C:R.Chests) { Field(C.X); Field(C.Lane); Field(C.Items); }
    for(auto& S:R.Shots) { Field(S.X); Field(S.Lane); Field(S.DX); Field(S.Life); }
}
}

ADWMode::ADWMode()
{
    PlayerControllerClass=ADWPlayer::StaticClass();
    HUDClass=ADWHUD::StaticClass();
    DefaultPawnClass=nullptr;
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
}
void ADWMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);
    if(ADWPlayer* P=Cast<ADWPlayer>(NewPlayer))
    {
        int I=Seats[0].IsValid()?1:0;
        if(Seats[I].IsValid()) { GameSession->KickPlayer(P,FText::FromString(TEXT("Raid full"))); return; }
        Seats[I]=P; P->Seat=I; Live.Humans|=1<<I;
        UE_LOG(LogTemp,Display,TEXT("DW joined slot %d"),I);
    }
}
void ADWMode::Logout(AController* Exiting)
{
    for(int I=0;I<2;++I) if(Seats[I].Get()==Exiting) { Seats[I].Reset(); Live.Humans&=~(1<<I); }
    Super::Logout(Exiting);
}
void ADWMode::BeginPlay()
{
    Super::BeginPlay();
    bTest=Flag(TEXT("DWSmoke")) || Flag(TEXT("DWReview")) || Flag(TEXT("DWTest")) || Flag(TEXT("DWPackTest"));
    Live.Reset(); Running=GetNetMode()!=NM_Standalone || Flag(TEXT("DWSmoke")) || Flag(TEXT("DWTest"));
    if(GetNetMode()==NM_DedicatedServer) Live.Humans=0;
    if(auto* P=Seats[0].Get())
    {
        if(!bTest && GetNetMode()==NM_Standalone)
        {
            FString Text;
            if(FFileHelper::LoadFileToString(Text,*Profile())) {
                int Values[5]={}; const TCHAR* Labels[]={TEXT("Gear="),TEXT("Wins="),TEXT("Dye="),TEXT("Skin="),TEXT("Body=")};
                for(int I=0;I<5;++I) FParse::Value(*Text,Labels[I],Values[I]);
                Live.Vault[0]=Values[0]&31; Live.Score[0]=FMath::Max(0,Values[1]);
                P->Dye=Values[2]&3; P->Skin=Values[3]&3; P->Build=Values[4]&3;
                for(int I=0;I<5;++I) {
                    int Code=-1; FParse::Value(*Text,*FString::Printf(TEXT("Pos%d="),I),Code);
                    if(Code>=0 && Code<96) { P->Stash.X[I]=Code%8; P->Stash.Y[I]=(Code/8)%6; P->Stash.Rotated[I]=Code>=48; }
                }
                P->Stash.Sync(Live.Vault[0]);
            }
        }
        P->View=Live; P->InCamp=!Running;
    }
    UE_LOG(LogTemp,Display,TEXT("DW ready mode=%d"),int32(GetNetMode()));
}
void ADWMode::Save(ADWPlayer* P)
{
    if(!P || P->InLab || bTest || GetNetMode()!=NM_Standalone) return;
    FString Data=FString::Printf(TEXT("Gear=%d Wins=%d Dye=%d Skin=%d Body=%d"),Live.Vault[0],Live.Score[0],P->Dye,P->Skin,P->Build);
    for(int I=0;I<5;++I) {
        int Code=P->Stash.X[I]+8*P->Stash.Y[I]+48*P->Stash.Rotated[I];
        Data+=FString::Printf(TEXT(" Pos%d=%d"),I,Code);
    }
    if(!FFileHelper::SaveStringToFile(Data,*Profile())) UE_LOG(LogTemp,Warning,TEXT("Could not write hideout"));
}
void ADWMode::Deploy(ADWPlayer* P)
{
    if(!P || GetNetMode()!=NM_Standalone) return;
    Live.Reset();
    Live.F[0].Face=-1; Live.F[1].X=Live.F[1].Origin=-615; Live.F[1].Face=1;
    Live.F[2].X=Live.F[2].Origin=-1290; Live.Chests[9].X=-700;
    Live.F[0].Bag=P->Kit & Live.Vault[0]; Live.Vault[0]&=~Live.F[0].Bag;
    if(P->Duo) Live.Step(DW::Pair);
    P->Preview=false; P->InCamp=false; P->SetSheetInput(false); P->View=Live; P->Kit=0; P->Held=P->Edges=0;
    Running=true; Accum=0; Save(P);
}
void ADWMode::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Running) return;
    Accum+=FMath::Min(0.2f,Dt);
    bool Changed=false;
    while(Accum>=1./60.)
    {
        Accum-=1./60.;
        int Buttons[2]={};
        for(int I=0;I<2;++I)
            if(auto* P=Seats[I].Get()) {
                if(GetWorld()->GetTimeSeconds()-P->LastInput<.4) Buttons[I]=P->Held|P->Edges;
                P->Edges=0;
            }
        const int Before=Live.F[0].Status;
        if(Flag(TEXT("DWSmoke"))) Buttons[0]=Live.Frame==0?DW::Use:(Live.Frame<45?DW::Right:DW::Light);
        auto* Host=Seats[0].Get();
        if(Host && Host->InLab) Host->Lab.Step(Live,Buttons[0]);
        else Live.Step(Buttons[0],Buttons[1]);
        if(Before!=Live.F[0].Status) Save(Seats[0].Get());
        if(Live.Frame%3==0) Changed=true;
        if(Flag(TEXT("DWSmoke")) && Live.Frame==120)
        {
            bool Ok=Live.F[0].Bag==DW::Pommel && Live.F[0].X>-340 && Live.F[0].HP>0 && Seats[0].IsValid();
            if(Ok) { UE_LOG(LogTemp,Display,TEXT("DW_SMOKE_PASS")); }
            else { UE_LOG(LogTemp,Error,TEXT("Smoke scenario failed")); }
            FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
        }
        if(GetNetMode()!=NM_Standalone && !Live.F[0].Alive() && !Live.F[1].Alive() && (Buttons[0]&DW::Restart || Buttons[1]&DW::Restart)) Live.Reset();
    }
    for(auto& Ref:Seats) if(auto* P=Ref.Get())
    {
        if(P->IsLocalController()) P->View=Live;
        else if(Changed) P->SendFrame(Live);
    }
}
ADWPlayer::ADWPlayer()
{
    bAutoManageActiveCameraTarget=false;
}
void ADWPlayer::ServerKeys_Implementation(int32 Buttons)
{
    if(Seat==1 && !IsLocalController() && LastInput==0 && Flag(TEXT("DWTest"))) { UE_LOG(LogTemp,Display,TEXT("DW remote input seat 1")); }
    Buttons&=(0x1ffff | DW::Feint);
    Edges|=Buttons&~Held; Held=Buttons; LastInput=GetWorld()->GetTimeSeconds();
}
void ADWPlayer::SendFrame(const DW::Raid& R)
{
    DW::Raid Copy=R; TArray<uint8> Data;
    FMemoryWriter Ar(Data); Ar<<Seat; Snapshot(Ar,Copy); ReceiveFrame(Data);
}
void ADWPlayer::ReceiveFrame_Implementation(const TArray<uint8>& Data)
{
    FMemoryReader Ar(Data); Ar<<Seat; Snapshot(Ar,View);
    // Release reservations on confirmation, gear loss or raid end, even with Tab closed.
    PendingStows &= View.F[Seat].Alive() ? View.F[Seat].Bag : 0;
    if(!Previous) { UE_LOG(LogTemp,Display,TEXT("DW received frame %d seat %d"),View.Frame,Seat); Previous=1; }
    InCamp=false;
}
void ADWPlayer::BeginPlay()
{
    Super::BeginPlay();
    if(!IsLocalController()) return;
    Smoke=Flag(TEXT("DWSmoke")); Review=Flag(TEXT("DWReview"));
    if(GetNetMode()!=NM_Standalone || Smoke || Flag(TEXT("DWTest"))) InCamp=false;
    ArtMode=Flag(TEXT("DWArt")); if(!Smoke) SetUpScene();
    SetSheetInput(InCamp && !Review && !Smoke);
}
int32 ADWPlayer::ReadButtons()
{
    int32 K=0;
    auto Map=[&](FKey Key,int32 B){ if(IsInputKeyDown(Key)||WasInputKeyJustPressed(Key)) K|=B; };
    Map(EKeys::A,DW::Right); Map(EKeys::D,DW::Left); Map(EKeys::R,DW::Feint); Map(EKeys::W,DW::Far); Map(EKeys::S,DW::Near);
    Map(EKeys::C,DW::Down); Map(EKeys::LeftShift,DW::Guard); Map(EKeys::SpaceBar,DW::Jump);
    Map(EKeys::J,DW::Light); Map(EKeys::K,DW::Heavy); Map(EKeys::L,DW::Grab); Map(EKeys::U,DW::Shoot);
    Map(EKeys::I,DW::Cast); Map(EKeys::Q,DW::Switch); Map(EKeys::E,DW::Use); Map(EKeys::F,DW::Break);
    Map(EKeys::T,DW::Tag); Map(EKeys::Enter,DW::Restart);
    return K;
}
void ADWPlayer::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if(!IsLocalController() || Smoke) return;
    Clock+=Dt;
    auto* Mode=GetWorld()->GetAuthGameMode<ADWMode>();
    #include "DWPackTest.inl"
    auto Tap=[&](FKey Key){return WasInputKeyJustPressed(Key);};
    if(!Sheet() && Tap(EKeys::F2)) Clean=!Clean;
    if(Review && Mode) { PlayReview(); UpdateScene(Dt); return; }
    if(Mode && GetNetMode()==NM_Standalone && (InCamp || InLab) && Tap(EKeys::F3)) {
        InLab=!InLab; InCamp=!InLab; BagOpen=Preview=Clean=false; Held=Edges=0;
        Mode->Running=InLab; SetSheetInput(InCamp);
        if(InLab) Lab.Reset(Mode->Live);
        else { Mode->Live.Reset(); Mode->Live.Humans=1; }
        View=Mode->Live; UpdateScene(0); return;
    }
    if(InLab && Mode) {
        const FKey Actions[]={EKeys::F4,EKeys::F5,EKeys::F6,EKeys::F7,EKeys::F8,EKeys::F9,EKeys::F10};
        for(int I=0;I<7;++I) if(Tap(Actions[I])) Lab.Command(Mode->Live,I+4);
    }
    if(!InCamp && !InLab && ((Tap(EKeys::Tab) && View.F[Seat].Alive()) || (BagOpen && !View.F[Seat].Alive()))) {
        BagOpen=View.F[Seat].Alive() && !BagOpen; SetSheetInput(BagOpen); Clean=false;
        Held=Edges=0;
    }
    ShowMap=!Sheet() && !InLab && View.F[Seat].Alive() && IsInputKeyDown(EKeys::M);
    if(Sheet()) InventoryTick();
    if(!InCamp)
    {
        int K=BagOpen?0:ReadButtons();
        if(HasAuthority()) ServerKeys_Implementation(K);
        else ServerKeys(K);
        if(!View.F[Seat].Alive() && !InLab && Mode && GetNetMode()==NM_Standalone && (Tap(EKeys::Enter)||Tap(EKeys::H)))
        {
            Mode->Running=false; InCamp=true; Preview=BagOpen=false; SetSheetInput(true); DWPlaySound(this,9);
        }
    }
    UpdateScene(Dt);
}
