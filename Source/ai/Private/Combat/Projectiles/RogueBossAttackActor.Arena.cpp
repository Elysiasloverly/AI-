#include "Combat/Projectiles/RogueBossAttackActor.h"
#include "Combat/Visuals/RogueCombatAccentEffect.h"

void ARogueBossAttackActor::AdvanceCrossfire(float Age)
{
    const float Distance = FMath::Max(1.f, Payload.TravelDistance);
    const float Traveled = FMath::Min(Distance, Age * FMath::Max(1.f, Payload.Settings.Speed));
    const FVector End = Payload.Origin + Payload.Direction.GetSafeNormal2D() * Traveled;
    // 高速弹用连续线段结算，跨帧穿过玩家也能命中；世界道具不阻断这条贯场弹道。
    if (HasAuthority()) ApplySweptDamage(GetActorLocation(), End, Payload.Settings.Radius, Payload.Damage, true);
    SetActorLocation(End);
    if (HasAuthority() && Traveled >= Distance)
    {
        if (WallImpactClass) Multicast_WallImpact(End, Payload.Direction);
        Destroy();
    }
}
