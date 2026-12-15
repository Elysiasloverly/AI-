#include "Framework/RogueGameMode.h"
#include "Framework/RogueGameState.h"
#include "Enemies/Spawning/RogueSpawnSubsystem.h"
#include "Enemies/RogueEnemy.h"
#include "Player/RogueCharacter.h"
#include "Player/RoguePlayerState.h"
#include "Combat/Weapons/RogueWeaponBase.h"
#include "Combat/Projectiles/RogueProjectile.h"
#include "Combat/Projectiles/RogueReturningTalisman.h"
#include "Combat/Projectiles/RogueRocketProjectile.h"
#include "Combat/Projectiles/RogueEnemyProjectile.h"
#include "Combat/Projectiles/RogueBossAttackActor.h"
#include "Combat/Projectiles/RogueEnemySkyfallProjectile.h"
#include "Combat/Visuals/RogueLaserBeam.h"
#include "Combat/Projectiles/RogueOrbitingBlade.h"
#include "World/RogueExperiencePickup.h"
#include "World/RogueShopTerminal.h"
#include "EngineUtils.h"

bool ARogueGameMode::CompleteRunIfVictoryReached()
{
    if (!HasAuthority() || RunState.bGameOver || RunState.CurrentWave < VictoryWave) return false;
    // 最终波清场后关闭权威闸门；回收残余弹体与特效不重复结算奖励。
    RunState.CurrentWave = VictoryWave;
    RunState.bVictory = RunState.bGameOver = true;
    RunState.bBossAlive = false;
    RunState.SpawnTimer = 0;
    if (auto* Spawns=GetWorld()->GetSubsystem<URogueSpawnSubsystem>()) Spawns->SetSpawningSuspended(true);
    for (TActorIterator<ARogueCharacter> It(GetWorld()); It; ++It) It->FinalizeForVictory();
    for (TActorIterator<ARoguePlayerState> It(GetWorld()); It; ++It)
    {
        It->ResetUpgradeState(); It->GetShopRuntime().CloseShop();
        It->ApplyShopSnapshot(false, TArray<FRogueShopOffer>(), 0, 0.f); It->ForceNetUpdate();
    }
    RetireCombatActors();
    PushRunStateToGameState();
    if (auto* State=GetGameState<ARogueGameState>()) State->ForceNetUpdate();
    UE_LOG(LogTemp,Log,TEXT("[RogueVictory] Wave=%d Time=%.2f Defeated=%d"),RunState.CurrentWave,RunState.RunTimeSeconds,RunState.EnemiesDefeated);
    return true;
}

// 胜利和失败共用收尾；直接清退不会走敌人击杀奖励路径。
void ARogueGameMode::RetireCombatActors()
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Rogue_RetireCombatActors);
    const double Start = FPlatformTime::Seconds();
    RunState.SpawnTimer = 0;
    if (auto* Spawns = GetWorld()->GetSubsystem<URogueSpawnSubsystem>()) Spawns->SetSpawningSuspended(true);
    if (ARogueShopTerminal* Terminal = LevelShopTerminal.Get()) { Terminal->Destroy(); }
    // 先收集再清退，防止武器、Boss 的清理回调在遍历世界时连带销毁其它对象。
    TArray<AActor*> Retire;
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        AActor* A = *It;
        if (A->IsA<ARogueWeaponBase>() || A->IsA<ARogueEnemy>() || A->IsA<ARogueProjectile>()
            || A->IsA<ARogueRocketProjectile>() || A->IsA<ARogueEnemyProjectile>()
            || A->IsA<ARogueBossAttackActor>() || A->IsA<ARogueEnemySkyfallProjectile>()
            || A->IsA<ARogueReturningTalisman>() || A->IsA<ARogueLaserBeam>()
            || A->IsA<ARogueOrbitingBlade>() || A->IsA<ARogueExperiencePickup>()) Retire.Add(A);
    }

    const bool bNetworked = GetNetMode() != NM_Standalone;
    int32 AlreadyInactive = 0;
    int32 Returned = 0;
    int32 Destroyed = 0;
    auto RetirePooled = [&](auto* Actor, bool bForceDestroy = false)
    {
        if (Actor->IsAvailableInPool()) ++AlreadyInactive;
        // 保留联机复制对象的销毁通知，避免离开网络相关范围后客户端留下残影。
        else if (bForceDestroy || (bNetworked && Actor->GetIsReplicated()))
        {
            Actor->Destroy();
            ++Destroyed;
        }
        else
        {
            // 复用正常的停用路径，同帧停止战斗，组件在卸载地图时释放。
            Actor->DeactivateToPool();
            ++Returned;
        }
    };
    for (AActor* A : Retire)
    {
        if (!IsValid(A) || A->IsActorBeingDestroyed()) continue;
        if (auto* Enemy = Cast<ARogueEnemy>(A)) RetirePooled(Enemy, bNetworked || Enemy->IsBoss());
        else if (auto* Shot = Cast<ARogueProjectile>(A)) RetirePooled(Shot);
        else if (auto* EnemyShot = Cast<ARogueEnemyProjectile>(A)) RetirePooled(EnemyShot);
        else if (auto* Rocket = Cast<ARogueRocketProjectile>(A)) RetirePooled(Rocket); // 包含迫击炮的虚函数
        else if (auto* Beam = Cast<ARogueLaserBeam>(A)) RetirePooled(Beam);
        else if (auto* Blade = Cast<ARogueOrbitingBlade>(A)) RetirePooled(Blade);
        else if (auto* Pickup = Cast<ARogueExperiencePickup>(A)) RetirePooled(Pickup);
        else { A->Destroy(); ++Destroyed; }
    }
    UE_LOG(LogTemp, Log, TEXT("[RogueCleanup] Wave=%d Returned=%d Destroyed=%d Inactive=%d TimeMs=%.2f"),
        RunState.CurrentWave, Returned, Destroyed, AlreadyInactive, (FPlatformTime::Seconds() - Start) * 1000.0);
}
