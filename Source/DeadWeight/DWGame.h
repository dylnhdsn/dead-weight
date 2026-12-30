#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "DWSim.h"
#include "DWPack.h"
#include "DWLab.h"
#include "DWGame.generated.h"

namespace DWUI
{
    inline constexpr float CampOffset=-108;
    inline constexpr float DeployX=1432,DeployY=940,DeployW=416,DeployH=74;
    inline constexpr float FieldX=1432,FieldY=490,FieldCell=52,FieldRadius=38;
    inline constexpr float FieldSlotX[]={1468,1554,1640,1726,1812},FieldSlotY[]={297,297,297,297,297};
}

class ADWMannequin;
class ADWWhitebox;
class ADWRelics;
class ADWStage;
class ACameraActor;
class UProceduralMeshComponent;

UCLASS()
class ADWPlayer : public APlayerController
{
    GENERATED_BODY()
public:
    ADWPlayer();
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaTime) override;
    UFUNCTION(Server, Unreliable) void ServerKeys(int32 Buttons);
    UFUNCTION(Client, Unreliable) void ReceiveFrame(const TArray<uint8>& FrameData);
    int32 Seat=0, Held=0, Edges=0, Previous=0;
    double LastInput=0;
    bool InCamp=true, Preview=false, Duo=false, Review=false, Smoke=false;
    int32 Kit=0, Dye=0, Skin=1, Build=0;
    DW::Raid View;
    DW::Lab Lab;
    bool InLab=false, BagOpen=false, ShowMap=false;
    bool Sheet() const { return InCamp || BagOpen; }
    DW::Pack Stash, Pouch, TryPack;
    DW::Pack& Grid() { return Preview?TryPack:InCamp?Stash:Pouch; }
    int Worn() const { return Preview?Trial:InCamp?Kit:View.F[Seat].Bag; }
    int StoredGear() const { return Preview?31&~Trial:InCamp?View.Vault[Seat]&~Kit:View.F[Seat].Stowed; }
    int Trial=0, Drag=-1, Hover=-1, Inspect=-1, Socket=-1, GridCol=-1, GridRow=-1;
    float MX=-1,MY=-1,OffsetX=0,OffsetY=0;
    bool Turned=false;
    void SetSheetInput(bool Show);
    void InventoryTick();
    UFUNCTION(Server,Reliable) void ServerWear(int32 Slot,bool Equip);
    UFUNCTION(Client,Reliable) void ClientStowRejected(int32 Slot);
    // Reserve local cells only. Actual equipment always comes from the raid.
    int32 PendingStows=0;
    bool ArtMode=false, Clean=false; float Clock=0;
    int32 ReadButtons();
    void UpdateScene(float Dt);
    void SetUpScene();
    void PlayReview();
    void SendFrame(const DW::Raid& R);
private:
    UPROPERTY() TObjectPtr<ACameraActor> Cam;
    UPROPERTY() TObjectPtr<ADWStage> Stage;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Sky;
    UPROPERTY() TArray<TObjectPtr<ADWMannequin>> Models;
    UPROPERTY() TArray<TObjectPtr<ADWRelics>> Props;
    UPROPERTY() TObjectPtr<ADWWhitebox> Room;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Shadows;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Markers;
    float CamX=-200, CamY=0, CamZ=116, Width=750;
    int32 Region=0;
    void WhiteProps();
    int32 Action[DW::Count]={}, Flashes[DW::Count]={}, LastStatus[DW::Count]={};
    int32 ReviewStep=0;
};

UCLASS()
class ADWMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ADWMode();
    virtual void BeginPlay() override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
    virtual void Tick(float Dt) override;
    void Deploy(ADWPlayer* P);
    void Save(ADWPlayer* P);
    DW::Raid Live;
    bool Running=false;
    TWeakObjectPtr<ADWPlayer> Seats[2];
private:
    double Accum=0;
    bool bTest=false;
};

UCLASS()
class ADWHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
