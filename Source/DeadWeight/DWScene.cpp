#include "DWInkTextures.h"
#include "DWGame.h"
#include "DWMannequin.h"
#include "DWWhitebox.h"
#include "DWRelics.h"
#include "DWStage.h"
#include "DWSound.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"

namespace
{
float Depth(int Lane) { return 430.f*(Lane-1); }
bool IsPackReview(int Step) { return Step==21 || Step==26 || Step==27; }
}

void ADWPlayer::SetUpScene()
{
    auto* World=GetWorld();
    if(GetNetMode()==NM_Client || Review) View.Reset();
    Cam=World->SpawnActor<ACameraActor>();
    auto* Lens=Cam->GetCameraComponent();
    Lens->SetProjectionMode(ECameraProjectionMode::Orthographic);
    Lens->SetAutoCalculateOrthoPlanes(false);
    Lens->SetOrthoNearClipPlane(5); Lens->SetOrthoFarClipPlane(20000);
    Lens->SetConstraintAspectRatio(true); Lens->SetAspectRatio(16.f/9);
    Lens->PostProcessSettings.bOverride_AutoExposureBias=true;
    Lens->PostProcessSettings.AutoExposureBias=0;
    SetViewTarget(Cam);
    auto* Ink=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/M_Ink.M_Ink"));
    Room=World->SpawnActor<ADWWhitebox>();
    Room->Setup(Ink);
    Shadows=NewObject<UProceduralMeshComponent>(Cam);
    Shadows->RegisterComponent(); Shadows->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Shadows->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Peasant/Materials/M_Shadow.M_Shadow")));
    Markers=NewObject<UProceduralMeshComponent>(Cam);
    Markers->RegisterComponent(); Markers->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Markers->SetMaterial(0,Ink);
    for(const auto& U:View.F) {
        auto* Fighter=World->SpawnActor<ADWMannequin>();
        Fighter->Setup(Ink,U.Style); Models.Add(Fighter);
    }
    if(!ArtMode) { UpdateScene(0); return; }
    Room->SetActorHiddenInGame(true);
    auto* Eclipse=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/M_Sky.M_Sky"));
    auto* Chapel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/M_Chapel.M_Chapel"));
    auto* Cinder=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/M_Cinder.M_Cinder"));
    Stage=World->SpawnActor<ADWStage>();
    Stage->Setup(Ink);
    Sky=NewObject<UProceduralMeshComponent>(Cam);
    Sky->RegisterComponent(); Sky->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sky->SetCastShadow(false);
    // Quad is parallel to the image plane, beyond every playable lane.
    TArray<FVector> Pts={FVector(-1,0,1),FVector(1,0,1),FVector(1,0,-1),FVector(-1,0,-1)};
    TArray<int32> Tris={0,1,2,2,3,0};
    TArray<FVector2D> UVs={FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)};
    for(int I=0;I<3;++I)
    {
        Sky->CreateMeshSection(I,Pts,Tris,{},UVs,{},{},false);
        UMaterialInterface* M= I==1?Chapel:I==2?Cinder:Eclipse;
        Sky->SetMaterial(I,M?M:Eclipse);
    }
    for(int I=0;I<DW::Caches+2+2*DW::Count;++I) {
        auto* Prop=World->SpawnActor<ADWRelics>();
        Prop->Setup(Ink,I<DW::Caches?0:I<DW::Caches+2?1:2+((I-DW::Caches-2)%2));
        Prop->SetActorHiddenInGame(true); Props.Add(Prop);
    }
    UpdateScene(0);
}

void ADWPlayer::UpdateScene(float Dt)
{
    if(!Cam || !Room) return;
    // Use a single idle sample for the three pack comparisons. Restore the running
    // review clock before the next tick, including when the scene updates twice.
    TGuardValue<float> PoseClock(Clock,Review && IsPackReview(ReviewStep-1) ? 30.25f : Clock);
    if(GetViewTarget()!=Cam) SetViewTarget(Cam);
    auto& Hero=View.F[Seat];
    // Use the active pair's midpoint, limit the pull when a third party walks away.
    int J=Hero.Focus;
    if(J<0 || !View.F[J].Alive() || View.F[J].Lane!=Hero.Lane) J=View.Enemy(Seat);
    float Gap=J>=0?View.F[J].X-Hero.X:Hero.Face*185.f;
    const float ActiveY=Hero.Act==DW::Shift?FMath::Lerp(Depth(Hero.From),Depth(Hero.Dest),Hero.Age/18.f):Depth(Hero.Lane);
    float Desired=FMath::Clamp(Hero.X+FMath::Clamp(Gap*.5f,-142.f,142.f),-13980.f,13980.f);
    const float Zoom=FMath::GetMappedRangeValueClamped(FVector2D(288,655),FVector2D(742,965),FMath::Abs(Gap));
    float TargetZ=118.f+Hero.Z*.52f;
    if(J>=0 && FMath::Abs(Gap)<420) TargetZ=FMath::Max(TargetZ,118.f+View.F[J].Z*.47f);
    auto Chase=[&](float From,float To,float Rate){ return Dt<=0 || InCamp?To:FMath::FInterpTo(From,To,Dt,Rate); };
    CamX=Chase(CamX,InCamp?-210.f:Desired,8.f);
    CamY=Chase(CamY,InCamp?0:ActiveY,13.f);
    CamZ=Chase(CamZ,InCamp?93:TargetZ,14.f);
    Width=Chase(Width,InCamp?440.f:Zoom+Hero.Z*.42f,7.f);
    const FRotator Aim(-8,90,0);
    const FVector Up=FRotationMatrix(Aim).GetUnitAxis(EAxis::Z);
    const FVector Center(CamX,CamY,CamZ);
    Cam->SetActorLocationAndRotation(Center-Aim.Vector()*3200,Aim);
    Cam->GetCameraComponent()->SetOrthoWidth(Width);
    if(ArtMode)
    {
        if(InCamp || Hero.X<-1560) Region=1;
        else if(Hero.X>1560) Region=0;
        else if(FMath::Abs(Hero.X)<1400) Region=2;
        for(int I=0;I<3;++I) Sky->SetMeshSectionVisible(I,I==Region);
        Sky->SetWorldLocationAndRotation(Center+Aim.Vector()*3800+Up*(InCamp?48:80)
            +FVector(InCamp?-55:-CamX*.036f,0,0),FRotator(0,0,8.f));
        Sky->SetWorldScale3D(InCamp?FVector(528,1,215):FVector(850,1,355));
        Stage->SetActorHiddenInGame(InCamp);
        if(!InCamp) Stage->Animate(CamX,Clock);
    }
    else Room->Animate(CamX,Clock);
    WhiteProps();
    for(auto& P:Props) P->SetActorHiddenInGame(true);
    auto Show=[&](int Id,int X,int Lane,float Phase,float Z=0.f){
        if(FMath::Abs(X-CamX)>1080) return;
        auto* Prop=Props[Id].Get(); Prop->SetActorHiddenInGame(false);
        Prop->SetActorLocation(FVector(X,Depth(Lane),Z)); Prop->Animate(Clock,Phase);
    };
    if(!InCamp && ArtMode)
    {
        for(int I=0;I<DW::Caches;++I)
            if(const auto& C=View.Chests[I]; C.Items) Show(I,C.X,C.Lane,0);
        Show(DW::Caches,-DW::ExitX,0,Hero.Lane==0?Hero.Progress/90.f:0);
        Show(DW::Caches+1,DW::ExitX,2,Hero.Lane==2?Hero.Progress/90.f:0);
    }
    for(int I=0;I<DW::Count;++I)
    {
        auto& U=View.F[I]; auto* Model=Models[I].Get(); auto S=View.Shots[I];
        if(ArtMode && !InCamp && S.Life && !DWSpellSheet()) {
            int Id=DW::Caches+2+I*2;
            if(S.DX) {
                Props[Id]->SetActorScale3D(FVector(S.DX>0?1:-1,1,1));
                Show(Id,S.X,S.Lane,0,95);
            } else if(S.Life<=9) Show(Id+1,S.X,S.Lane,1-S.Life/9.f);
        }
        bool Hide=InCamp ? I!=Seat : FMath::Abs(U.X-CamX)>1200 || U.Status==DW::Escaped || (U.Status==DW::Dead && U.Age>=59);
        bool OtherLane=!InCamp && U.Lane!=Hero.Lane && U.Act!=DW::Shift;
        if(OtherLane && (FMath::Abs(U.X-Hero.X)<172 || (J>=0 && FMath::Abs(U.X-View.F[J].X)<165))) Hide=true;
        Model->SetActorHiddenInGame(Hide);
        if(Hide) continue;
        Model->SetActorScale3D(FVector(OtherLane?.66f:1.f));
        bool Alt=U.Partner==2;
        int Gear=InCamp?Worn():U.Bag;
        Model->Equip(Gear);
        if(I<2) Model->Customize((GetNetMode()==NM_Standalone && I==Seat?Dye:I)^(Alt?3:0),
            I==Seat?Skin:2,Alt?2:I==Seat?Build:0);
        if(InCamp)
        {
            const FVector Spot(CamX+60,0,0);
            Model->SetActorLocation(Spot); Model->Pose(-1,0,0,FMath::FloorToFloat(Clock*24)/24,0,0);
            continue;
        }
        float Phase=U.Duration?FMath::Clamp(float(U.Age)/U.Duration,0.f,1.f):0;
        if(U.Attacking())
        {
            auto Move=DW::Moves[U.Act];
            int Release=Move.Startup+Move.Active-1;
            Phase=U.Age<=Move.Startup?.35f*U.Age/Move.Startup:
                U.Age<=Release?.35f:.35f+.65f*(U.Age-Release)/Move.Recovery;
        }
        float Y=U.Act==DW::Shift?FMath::SmoothStep(0.f,1.f,Phase)*(Depth(U.Dest)-Depth(U.From))+Depth(U.From):Depth(U.Lane);
        Model->SetActorLocation(FVector(U.X,Y,U.Z));
        float Bright=U.Mark==DW::Hit||U.Mark==DW::Counter||U.Mark==DW::Punish?FMath::Max(0.f,(U.Flash-10)/6.f):0.f;
        Model->Pose(U.Face,U.Act,Phase,FMath::FloorToFloat(Clock*24)/24,float(FMath::Abs(U.Walking)),Bright);
        if(U.Flash>Flashes[I])
        {
            int Sound=Bright>0?1:U.Mark==DW::Block||U.Mark==DW::Cover?2:U.Mark==DW::Loot?4:0;
            if(Sound) DWPlaySound(this,Sound);
        }
        if(U.Act!=Action[I]) {
            int Sound=U.Act==DW::Cleave?7:U.Act==DW::Burst?8:U.Act==DW::Bolt||U.Act==DW::Pillar?3:U.Act==DW::Knockout?5:0;
            if(Sound) DWPlaySound(this,Sound);
        }
        if(U.Status==DW::Escaped && LastStatus[I]!=U.Status) DWPlaySound(this,6);
        Action[I]=U.Act; Flashes[I]=U.Flash; LastStatus[I]=U.Status;
    }
}

// Scripted review uses the same presentation path as play and never touches a profile.
void ADWPlayer::PlayReview()
{
    auto* Mode=GetWorld()->GetAuthGameMode<ADWMode>();
    if(!Mode) return;
    Mode->Running=false;
    // A long shader or asset load must not skip a screenshot.
    static int Captured=-1;
    if(ReviewStep==0) Captured=-1;
    const int Step=FMath::Min(FMath::FloorToInt(Clock/1.4f),Captured+1);
    if(Step>=28) {
        if(!FScreenshotRequest::IsScreenshotRequested() || Clock>42.f) FPlatformMisc::RequestExit(false);
        return;
    }
    if(ReviewStep!=Step+1) {
        ReviewStep=Step+1;
        InCamp=Step<=2; Preview=Step==2; BagOpen=false; ShowMap=Step==11; InLab=Step==12; Trial=0; Inspect=Step==0?-1:2;
        View.Reset(); View.Vault[0]=Step==0?0:31; Kit=Step==1?9:0;
        auto& H=View.F[0]; auto& T=View.F[1];
        if(Step>=3) { for(auto& C:View.Chests) if(FMath::Abs(C.X-H.X)<320) C.Items=0; H.Focus=1; T.X=H.X-265; T.Face=1; H.Face=-1; View.F[2].X=-1290; View.F[6].X=124; }
        if(Step>3) { H.Bag=31; H.Focus=1; T.X=H.X-146; T.Face=1; T.Bag=12; }
        if(Step==4) { H.Act=DW::Cleave; H.Age=22; H.Duration=46; T.Act=DW::Stagger; T.Flash=14; T.Mark=DW::Counter; }
        if(Step==5) { H.Act=DW::StandGuard; H.Mark=DW::Cover; H.ImpactMove=DW::Sweep; H.Flash=13; T.Act=DW::Cleave; T.Age=22; T.Duration=46;
            auto& B=View.F[2]; B.X=H.X+142; B.Face=-1; B.Act=DW::Sweep; B.Age=10; B.Duration=29; }
        if(Step==6) { H.Act=DW::Pillar; H.Age=21; H.Duration=49; T.X-=241; View.Shots[0]={T.X,1,0,6,0}; }
        if(Step==7) { H.X=-DW::ExitX; H.Lane=0; H.Progress=53; H.Act=DW::Channel; }
        if(Step==8) { H.X=2470; H.Face=1; T.Face=-1; H.Lane=2; H.Progress=0; T.X=2860; T.Lane=2; View.Shots[0]={2670,2,16,25,0}; }
        if(Step==9) { H.Status=DW::Escaped; H.Kills=3; }
        if(Step==10) { H.Status=DW::Dead; H.HP=0; H.Act=DW::Knockout; H.Age=40; H.Duration=45; }
        if(Step==11) { View.Reset(); }
        if(Step==12) {
            Lab.Reset(View); Lab.Command(View,5);
            for(int N=0;N<108;++N) Lab.Step(View,N%32==0?DW::Light:N%32==12?DW::Heavy:0);
        }
        if(Step>=13 && Step<=19) {
            View.Reset(); H.X=(16-Step)*4000+123; T.X=H.X-252; H.Face=-1; T.Face=1; H.Focus=1;
            for(int I=2;I<DW::Count;++I) if(FMath::Abs(View.F[I].X-H.X)<500) View.F[I].Status=DW::Escaped;
        }
        if(Step==20) { H.Partner=1; H.Reserve=455; H.HP=540; H.MaxHP=700; H.Cool=83;
            T.Partner=2; T.Reserve=615; T.HP=404; T.MaxHP=700; T.X=H.X-260; }
        if(IsPackReview(Step)) {
            BagOpen=Step!=26; H.Bag=4; T.X=H.X-234; H.Stowed=27;
            Drag=Hover=Socket=GridCol=GridRow=-1; Turned=false;
            MX=MY=-1; OffsetX=OffsetY=0;
        }
        if(Step==22) { H.X=9800; T.X=10100; H.Face=1; H.Focus=-1; }
        if(Step==23) { H.Act=DW::Jab; H.Age=5; H.Duration=16; H.Bag=0; T.X=H.X-115; }
        if(Step==24) { H.Act=DW::Pillar; H.Age=20; H.Duration=48; T.X=H.X-330; View.Shots[0]={T.X,1,0,18,0}; }
        if(Step==25) { H.Act=DW::Bolt; H.Age=13; H.Duration=39; T.X=H.X-300; }
        Grid().Sync(StoredGear());
        if(Step==27) {
            // Hold the bone quarrel over a free 3x1 footprint without committing the drop.
            Drag=Inspect=0; Turned=true; GridCol=2; GridRow=4;
            OffsetX=Grid().H(Drag)*.5f; OffsetY=Grid().W(Drag)*.5f;
            MX=DWUI::FieldX+(GridCol+OffsetX)*DWUI::FieldCell;
            MY=DWUI::FieldY+(GridRow+OffsetY)*DWUI::FieldCell;
        }
        UpdateScene(0);
        return;
    }
    if(Clock-1.4f*Step>.84f && Captured!=Step) {
        if(IsPackReview(Step)) {
            static FTransform OpenCamera;
            static float OpenWidth=0;
            const float LensWidth=Cam->GetCameraComponent()->OrthoWidth;
            if(Step==21) { OpenCamera=Cam->GetActorTransform(); OpenWidth=LensWidth; }
            const bool SameCamera=OpenCamera.Equals(Cam->GetActorTransform(),.001f)
                && FMath::IsNearlyEqual(OpenWidth,LensWidth,.001f);
            const bool ValidDrag=Step==27 ? Drag==0 && Turned && Grid().Fits(Drag,GridCol,GridRow,Turned,StoredGear())
                                          : Drag<0;
            if(!SameCamera || InCamp || BagOpen!=(Step!=26) || !ValidDrag) {
                UE_LOG(LogTemp,Error,TEXT("DWReview pack %d failed: camera=%d open=%d drag=%d"),Step,int(SameCamera),int(BagOpen),int(ValidDrag));
            } else {
                UE_LOG(LogTemp,Display,TEXT("DWReview pack %d PASS open=%d item=%d width=%.2f"),Step,int(BagOpen),Drag,LensWidth);
            }
        }
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Progress/%s-%02d.png"),ArtMode?TEXT("Art"):TEXT("Box"),Step)),true,false);
        Captured=Step;
    }
}
