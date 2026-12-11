#include "AbilitySystem/Abilities/RogueBossAstralBarrageAbility.h"

#include "Combat/Projectiles/RogueBossAstralBarrage.h"
#include "Enemies/RogueEnemy.h"
#include "Engine/World.h"

float URogueBossAstralBarrageAbility::GetMinimumCastDuration(const FRogueBossSkillRow& CastSettings) const
{
    return ARogueBossAstralBarrage::GetMinimumCastDuration(CastSettings);
}

void URogueBossAstralBarrageAbility::OnChargeStarted_Implementation(const FRogueBossSkillState& Context)
{
    ARogueEnemy* Boss = GetSkillEnemy();
    if (!Boss || !Boss->HasAuthority()) return;

    FActorSpawnParameters Spawn;
    Spawn.Owner = Boss;
    Spawn.Instigator = Boss;
    Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    if (auto* Barrage = GetWorld()->SpawnActor<ARogueBossAstralBarrage>(Boss->GetActorLocation(), FRotator::ZeroRotator, Spawn))
    {
        Barrage->Initialize(Context.Target, GetCastSettings());
        TrackActorUntilSkillEnds(Barrage);
    }
}
