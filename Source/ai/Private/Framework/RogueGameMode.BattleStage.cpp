#include "Framework/RogueGameMode.h"
#include "Framework/RogueGameBalanceAsset.h"
#include "Framework/RogueGameState.h"
#include "Enemies/Spawning/RogueSpawnSubsystem.h"
#include "Combat/Targeting/RogueEnemyTrackerSubsystem.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/PlayerController.h"
#include "Player/RoguePlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"

namespace
{
    FString CurrentMapPackage(const UObject* Context)
    {
        const FString Folder = FPackageName::GetLongPackagePath(Context->GetWorld()->GetOutermost()->GetName());
        return Folder / UGameplayStatics::GetCurrentLevelName(Context, true);
    }
}

void ARogueGameMode::InitializeBattleStage()
{
    StageSettings = LoadedGameBalanceAsset ? LoadedGameBalanceAsset->BattleStage : FRogueBattleStageSettings();
    StageSettings.NormalizeTransitionWaves();
    StageSettings.CountdownSeconds = FMath::IsFinite(StageSettings.CountdownSeconds)
        ? FMath::Max(1.f, StageSettings.CountdownSeconds) : 30.f;
    StageSettings.NightEnemyCountMultiplier=FMath::IsFinite(StageSettings.NightEnemyCountMultiplier)?FMath::Clamp(StageSettings.NightEnemyCountMultiplier,1.f,10.f):2.f;
    StageSettings.NightSpawnRateMultiplier=FMath::IsFinite(StageSettings.NightSpawnRateMultiplier)?FMath::Clamp(StageSettings.NightSpawnRateMultiplier,1.f,10.f):2.f;
    const FString Map = CurrentMapPackage(this);
    const bool bFinal = Map == RogueBattleMaps::FinalArena;
    bDayStageMap = StageSettings.ContainsMap(Map,false);
    const bool bNight = StageSettings.ContainsMap(Map,true);
    StageView.Phase = bNight ? ERogueBattleStage::Night : ERogueBattleStage::Day;
    StageView.EnemyAttackSpeedMultiplier = 1.f;
    StageView.EnemyCountMultiplier = bNight ? StageSettings.NightEnemyCountMultiplier : 1.f;
    StageView.EnemySpawnRateMultiplier = bNight ? StageSettings.NightSpawnRateMultiplier : 1.f;
    if (URogueRunTravelSubsystem* Travel = GetGameInstance() ? GetGameInstance()->GetSubsystem<URogueRunTravelSubsystem>() : nullptr)
    {
        bContinuingStageRun = (bNight || bDayStageMap || bFinal) && UGameplayStatics::HasOption(OptionsString, TEXT("RogueStageContinue"))
            && Travel->Consume(Map, RunState);
        if (!bContinuingStageRun) { Travel->Reset(); }
    }
    // 由实际加载的包决定是否允许最终 Boss 出场。直接在编辑器打开也可单独试战。
    RunState.bInFinalArena = bFinal;
    if (bFinal)
    {
        RunState.CurrentWave = VictoryWave;
        RunState.SpawnTimer = 0.f;
    }
    // 直接打开黑夜地图也从白天结束后的波次开始；正常入口始终进入白天。
    if (bNight && !bContinuingStageRun)
    {
        RunState.CurrentWave = StageSettings.GetTransitionEndWave(0) + 1;
        RunState.BattleStageIndex = 1;
    }
    PushRunStateToGameState();
    UE_LOG(LogTemp, Log, TEXT("[RogueStage] Map=%s Wave=%d Continue=%d Count=%.2f SpawnRate=%.2f AttackSpeed=%.2f"),
        *Map, RunState.CurrentWave, bContinuingStageRun, StageView.EnemyCountMultiplier, StageView.EnemySpawnRateMultiplier, StageView.EnemyAttackSpeedMultiplier);
}

bool ARogueGameMode::TickBattleStage(float DeltaSeconds)
{
    if (RunState.bInFinalArena) return false;
    if (StageView.Phase == ERogueBattleStage::Day || StageView.Phase == ERogueBattleStage::Night)
    {
        const bool bFinal = RunState.CurrentWave == VictoryWave;
        if (!bFinal && ((!bDayStageMap && StageView.Phase == ERogueBattleStage::Day)
            || RunState.CurrentWave < StageSettings.GetTransitionEndWave(RunState.BattleStageIndex))) return false;

        const auto* Spawn = GetWorld()->GetSubsystem<URogueSpawnSubsystem>();
        if (!Spawn || !(bFinal ? Spawn->HasFinishedNormalSpawning(RunState)
                              : Spawn->HasFinishedWaveSpawning(RunState))) return false;
        StageView.bFinalDestination = bFinal;
        BeginBattleStageClearing();
    }
    if (StageView.Phase == ERogueBattleStage::Clearing)
    {
        const URogueEnemyTrackerSubsystem* Tracker = GetWorld()->GetSubsystem<URogueEnemyTrackerSubsystem>();
        if (Tracker && Tracker->GetActiveEnemyCount() == 0 && !RunState.bBossAlive)
        {
            StageView.Phase = ERogueBattleStage::Countdown;
            const double Duration = StageView.bFinalDestination ? RogueBattleMaps::FinalCountdown : StageSettings.CountdownSeconds;
            StageView.CountdownDeadline = GetWorld()->GetTimeSeconds() + Duration;
            if (!StageView.bFinalDestination) QueueWaveShopDrop();
            UE_LOG(LogTemp, Log, TEXT("[RogueStage] Wave cleared; stage countdown %.2f seconds."), Duration);
        }
    }
    else if (StageView.Phase == ERogueBattleStage::Countdown
        && GetWorld()->GetTimeSeconds() >= StageView.CountdownDeadline
        && GetWorld()->GetTimeSeconds() >= NextTravelAttemptTime)
    {
        TravelToNextBattleStage();
    }
    PushRunStateToGameState();
    return true;
}

void ARogueGameMode::BeginBattleStageClearing()
{
    StageView.bNextStageIsNight = !StageView.bFinalDestination && (RunState.BattleStageIndex % 2) == 0;
    StageView.Phase=ERogueBattleStage::Clearing;
    if (auto* Spawn=GetWorld()->GetSubsystem<URogueSpawnSubsystem>()) Spawn->SetSpawningSuspended(true);
    UE_LOG(LogTemp,Log,TEXT("[RogueStage] Wave %d spawning stopped; clearing before %s."),RunState.CurrentWave,
        StageView.bFinalDestination ? TEXT("SkyMirror") : (StageView.bNextStageIsNight ? TEXT("night") : TEXT("day")));
}

void ARogueGameMode::TravelToNextBattleStage()
{
    if (!HasAuthority() || RunState.bGameOver || StageView.Phase != ERogueBattleStage::Countdown) { return; }
    NextTravelAttemptTime = GetWorld()->GetTimeSeconds() + 5.;
    const FString Destination = StageView.bFinalDestination ? FString(RogueBattleMaps::FinalArena)
        : StageSettings.ChooseMap(StageView.bNextStageIsNight,CurrentMapPackage(this));
    if (Destination.IsEmpty() || Destination == CurrentMapPackage(this) || !FPackageName::DoesPackageExist(Destination))
    {
        UE_LOG(LogTemp, Error, TEXT("[RogueStage] Next battle map is invalid: %s. Check the destination asset and cook list. Retrying."), *Destination);
        return;
    }
    URogueRunTravelSubsystem* Travel = GetGameInstance() ? GetGameInstance()->GetSubsystem<URogueRunTravelSubsystem>() : nullptr;
    if (!Travel) { return; }
    TArray<ARoguePlayerState*> Players;
    for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        ARoguePlayerState* State = It->Get() ? It->Get()->GetPlayerState<ARoguePlayerState>() : nullptr;
        if (State && !State->IsOnlyASpectator())
        {
            if (!State->IsBaseAttributesInitialized()) { return; }
            Players.Add(State);
        }
    }
    for (ARoguePlayerState* State : Players) { State->PrepareStageTravel(); }
    FRogueRunState Continuation = RunState;
    if (!StageView.bFinalDestination)
    {
        ++Continuation.CurrentWave;
        ++Continuation.BattleStageIndex;
    }
    Continuation.SpawnTimer = 0;
    Travel->Prepare(Destination, Continuation);
    StageView.Phase = ERogueBattleStage::Travelling;
    PushRunStateToGameState();
    FURL URL(nullptr, *Destination, TRAVEL_Absolute);
    URL.AddOption(TEXT("RogueStageContinue=1"));
    if (GetNetMode() == NM_ListenServer) { URL.AddOption(TEXT("listen")); }
    bUseSeamlessTravel = true;
    // 单机也走 seamless ServerTravel：PlayerState 的显式成长快照使用同一条恢复路径。
    if (!GetWorld()->ServerTravel(URL.ToString(), true))
    {
        Travel->Reset();
        for (ARoguePlayerState* State : Players) { State->CancelStageTravel(); }
        StageView.Phase = ERogueBattleStage::Countdown;
        StageView.CountdownDeadline = GetWorld()->GetTimeSeconds() + 5.;
        UE_LOG(LogTemp, Error, TEXT("[RogueStage] ServerTravel rejected; retry in 5 seconds: %s"), *Destination);
    }
}
