#include "AbilitySystem/Abilities/RogueBossAttackAbilities.h"
#include "Combat/Projectiles/RogueBossVoidPrison.h"
#include "Enemies/RogueEnemy.h"
#include "Engine/World.h"
#include "EngineUtils.h"

void URogueBossVoidPrisonAbility::OnSkillPulse_Implementation(const FRogueBossSkillState& Context)
{
    auto* Boss=GetSkillEnemy();if (!Boss || !Boss->HasAuthority()) return;
    // DT 即使把整场限次改成 0，同一位存活 Boss 也只保留一个封锁区。
    for (TActorIterator<ARogueBossVoidPrison> It(GetWorld());It;++It)
        if (It->GetOwner()==Boss && !It->IsActorBeingDestroyed()) return;
    const auto Attack=Tuning();
    FActorSpawnParameters Spawn;Spawn.Owner=Boss;Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Prison=GetWorld()->SpawnActor<ARogueBossVoidPrison>(Attack.VoidPrison.EffectClass?Attack.VoidPrison.EffectClass.Get():ARogueBossVoidPrison::StaticClass(),Boss->GetActorLocation(),FRotator::ZeroRotator,Spawn);
    if (Prison && !Prison->InitializePrison(Boss,Attack.VoidPrison,Attack.WarningSeconds)) Prison->Destroy();
}
