#include "AbilitySystem/Abilities/RogueBossAttackAbilities.h"
#include "Combat/Projectiles/RogueBossAttackActor.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkinnedMeshComponent.h"
#include "Enemies/RogueEnemy.h"
#include "Engine/World.h"

void URogueBossFrozenRevivalAbility::OnSkillPulse_Implementation(const FRogueBossSkillState& Context)
{
    auto* Enemy=GetSkillEnemy();if (!Enemy) return;
    auto Attack=Tuning();
    Attack.Radius=Enemy->GetCapsuleComponent()->GetScaledCapsuleRadius()*1.7f;
    Attack.ColumnHeight=Enemy->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*2.8f;
    FVector Center=Enemy->GetActorLocation();
    FBox ModelBounds(ForceInit);
    TInlineComponentArray<UMeshComponent*> Meshes(Enemy);
    for (auto* Mesh:Meshes)
    {
        // 模型可能比胶囊大，也可能带相对偏移；排除血条 Widget 和 Boss 的独立施法符阵。
        if (!Mesh->IsVisible() || (!Mesh->IsA<UStaticMeshComponent>() && !Mesh->IsA<USkinnedMeshComponent>())) continue;
        const auto Bounds=Mesh->CalcBounds(Mesh->GetComponentTransform());
        if (Bounds.BoxExtent.GetMax()>1.f) ModelBounds+=Bounds.GetBox();
    }
    if (ModelBounds.IsValid)
    {
        Center=ModelBounds.GetCenter();const FVector Extent=ModelBounds.GetExtent();
        Attack.Radius=FMath::Max(Attack.Radius,float(FMath::Max(Extent.X,Extent.Y))*1.18f);
        Attack.ColumnHeight=FMath::Max(Attack.ColumnHeight,float(Extent.Z)*2.35f);
    }
    FActorSpawnParameters Params;Params.Owner=Enemy;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Effect=GetWorld()->SpawnActor<ARogueBossAttackActor>(Attack.EffectClass?Attack.EffectClass.Get():ARogueBossAttackActor::StaticClass(),Center,FRotator::ZeroRotator,Params);
    if (Effect)
    {
        Effect->InitializeAttack(Enemy,ERogueBossAttackShape::FrozenRevival,Attack,Center,FVector::UpVector,0,GetCastSettings().DurationSeconds,true);
        TrackActorUntilSkillEnds(Effect);
    }
}
