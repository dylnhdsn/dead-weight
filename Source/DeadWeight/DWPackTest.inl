// Included in ADWPlayer::PlayerTick after Super and Mode, before normal input handling.
// UE processes accumulated input in Super::PlayerTick. Queue one edge per tick and
// let the regular controller, inventory and raid paths perform every state change.
static const bool bRunPackTest=Flag(TEXT("DWPackTest"));
if(bRunPackTest && GetNetMode()==NM_Standalone)
{
    struct FPackTap
    {
        FKey Key;
        bool Open;
        bool Hidden=false;
        bool AlsoTab=false;
    };
    static const FPackTap Script[]={
        {EKeys::Enter,false},             // Deploy from the empty hideout.
        {EKeys::E,false},                 // Loot the starting pommel.
        {EKeys::Tab,true},
        {EKeys::Three,true},              // Stow, then re-equip on the next tap.
        {EKeys::Three,true},
        {EKeys::Tab,false},
        {EKeys::F2,false,true},           // Hide HUD in combat.
        {EKeys::Tab,true},                // Tab must restore it.
        {EKeys::F2,true},                 // An open pack must stay visible.
        {EKeys::Tab,false},
        {EKeys::F2,true,false,true},      // Both presses in one input frame.
        {EKeys::Tab,false}
    };
    enum class EPackPhase { Press, Release, Verify, Finished };
    static EPackPhase Phase=EPackPhase::Press;
    static int Index=0, SentFrame=0, OpenFrame=0, OpenTicks=0;
    static double Deadline=FPlatformTime::Seconds()+20.;
    static uint64 LastFrame=MAX_uint64;
    if(Phase==EPackPhase::Finished || LastFrame==GFrameCounter) return;
    LastFrame=GFrameCounter;
    // If Tab ever pauses the world, still reach the failure report and exit.
    bShouldPerformFullTickWhenPaused=true;
    auto FailPack=[&](const TCHAR* Why)
    {
        UE_LOG(LogTemp,Error,TEXT("DW_PACK_FAIL step=%d reason=%s frame=%d camp=%d open=%d clean=%d cursor=%d bag=%d stowed=%d"),
            Index,Why,View.Frame,int(InCamp),int(BagOpen),int(Clean),int(bShowMouseCursor),
            View.F[0].Bag,View.F[0].Stowed);
        Phase=EPackPhase::Finished;
        FPlatformMisc::RequestExitWithStatus(false,1);
    };
    auto DrivePack=[&]()
    {
        if(FPlatformTime::Seconds()>Deadline) { FailPack(TEXT("input or simulation timed out")); return; }
        if(GetWorld()->IsPaused()) { FailPack(TEXT("world paused")); return; }
        if(!Mode || Seat!=0 || Review || InLab) { FailPack(TEXT("expected standalone raid")); return; }
        if(Index==0 && Phase==EPackPhase::Press)
        {
            int SX=0,SY=0;
            GetViewportSize(SX,SY);
            if(SX<=0 || SY<=0 || !GetHUD()) return;
            if(!InCamp || !Sheet() || !bShowMouseCursor || Clean || Preview || Kit || Mode->Live.Vault[0])
            { FailPack(TEXT("expected a visible empty test hideout")); return; }
        }
        if(Phase==EPackPhase::Verify)
        {
            const FPackTap& Expected=Script[Index];
            const DW::Unit& Hero=Mode->Live.F[Seat];
            if(!Mode->Running || !Hero.Alive() || InCamp || Preview || ShowMap)
            { FailPack(TEXT("raid inactive or another screen open")); return; }
            if(BagOpen!=Expected.Open || Sheet()!=Expected.Open || bool(bShowMouseCursor)!=Expected.Open
                || Clean!=Expected.Hidden || !GetHUD<ADWHUD>() || !GetHUD()->bShowHUD)
            { FailPack(TEXT("pack, HUD or cursor state")); return; }
            if(BagOpen && (Held || Edges)) { FailPack(TEXT("combat input leaked through pack")); return; }
            // At high render rates the E edge may still be waiting for the next 60 Hz tick.
            if(Index==1 && Mode->Live.Frame<=SentFrame) return;
            const int WornMask=Index==0 || Index==3 ? 0 : DW::Pommel;
            const int StowedMask=Index==3 ? DW::Pommel : 0;
            if(Hero.Bag!=WornMask || Hero.Stowed!=StowedMask || Worn()!=WornMask
                || StoredGear()!=StowedMask || PendingStows || (Index>=1 && Mode->Live.Chests[0].Items))
            { FailPack(TEXT("server and displayed equipment did not match")); return; }
            if(Index==3 && Grid().At(Grid().X[2],Grid().Y[2],StoredGear())!=2)
            { FailPack(TEXT("stowed pommel missing from grid")); return; }
            if(Index==4 && (Grid().X[2]>=0 || Grid().Y[2]>=0))
            { FailPack(TEXT("equipped pommel still occupies the grid")); return; }
            if(Index==2) OpenFrame=Mode->Live.Frame;
            if(Index==4)
            {
                OpenTicks=Mode->Live.Frame-OpenFrame;
                if(OpenTicks<3 || View.Frame<OpenFrame+3) return;
            }
            if(++Index==int(UE_ARRAY_COUNT(Script)))
            {
                UE_LOG(LogTemp,Display,TEXT("DW_PACK_PASS taps=%d live_ticks_with_pack=%d frame=%d"),
                       Index,OpenTicks,Mode->Live.Frame);
                Phase=EPackPhase::Finished;
                FPlatformMisc::RequestExitWithStatus(false,0);
                return;
            }
            Phase=EPackPhase::Press;
        }
        const FPackTap& KeyStep=Script[Index];
        const bool Pressing=Phase==EPackPhase::Press;
        if(!Pressing && (!WasInputKeyJustPressed(KeyStep.Key)
            || (KeyStep.AlsoTab && !WasInputKeyJustPressed(EKeys::Tab))))
        { FailPack(TEXT("queued key was not seen by player input")); return; }
        auto QueueEdge=[&](const FKey& Key)
        {
            InputKey(FInputKeyEventArgs::CreateSimulated(Key,Pressing?IE_Pressed:IE_Released,Pressing?1.f:0.f));
        };
        QueueEdge(KeyStep.Key);
        if(KeyStep.AlsoTab) QueueEdge(EKeys::Tab);
        if(!Pressing) SentFrame=Mode->Live.Frame;
        Phase=Pressing ? EPackPhase::Release : EPackPhase::Verify;
    };
    DrivePack();
    if(Phase==EPackPhase::Finished) return;
}
