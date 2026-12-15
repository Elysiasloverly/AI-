// 激光武器 —— 激光爆发 + 折射链逻辑
#include "Combat/Weapons/RogueWeapon_Laser.h"
#include "Combat/Visuals/RogueLaserBeam.h"
#include "Combat/Targeting/RogueEnemyTrackerSubsystem.h"
#include "AbilitySystem/Abilities/RogueWeaponAbility.h"
#include "AbilitySystem/RogueAttributeSet.h"

#include "Player/RogueCharacter.h"
#include "Enemies/RogueEnemy.h"
#include "AbilitySystem/RogueAbilitySystemLibrary.h"
#include "AbilitySystem/RogueGameplayTags.h"
#include "Kismet/GameplayStatics.h"

ARogueWeapon_Laser::ARogueWeapon_Laser()
{
	FireAbilityClass = URogueWeaponAbility_Laser::StaticClass();
}

void ARogueWeapon_Laser::CollectFireTargets(TArray<ARogueEnemy*>& OutTargets) const
{
	// 当前策略：射程内取 `max(8, 数量×3)` 个候选。
	CollectEnemiesInRange(GetEffectiveRange(), OutTargets, FMath::Max(8, GetEffectiveCount() * 3));
}

void ARogueWeapon_Laser::FireAtTargets(const TArray<ARogueEnemy*>& Targets)
{
	if (Targets.Num() == 0)
	{
		return;
	}

	FireLaserBurst(Targets);
}

// 生效数值：激光的换算系数（攻速 ×2.0/下限 0.35、折射范围 ×0.45）由本武器定义。
// 升级只改玩家 ASC 上的加成属性，这里负责"基础值 + 加成×本武器系数"。

float ARogueWeapon_Laser::GetEffectiveCooldown() const
{
	const FRogueWeaponBonusValues& Bonuses = GetWeaponBonusValues();
	const float Bonus = Bonuses.AttackSpeed;
	const FRogueWeaponTableRow& WeaponConfig = GetConfig();
	const float MinCooldown = WeaponConfig.MinCooldown >= 0.0f ? WeaponConfig.MinCooldown : 0.0f;
	return FMath::Max(MinCooldown, WeaponConfig.Cooldown - Bonus * WeaponConfig.CooldownReductionScale);
}

float ARogueWeapon_Laser::GetEffectiveRefractionRange() const
{
	const FRogueWeaponBonusValues& Bonuses = GetWeaponBonusValues();
	const float Bonus = Bonuses.AttackRange;
	const FRogueWeaponTableRow& WeaponConfig = GetConfig();
	return WeaponConfig.RefractionRange + Bonus * WeaponConfig.RefractionRangeBonusScale;
}

float ARogueWeapon_Laser::GetEffectiveRefractionDamageScale() const
{
	return FMath::Clamp(Config.RefractionDamageScale + GetWeaponBonusValues().LaserRefractionRetention, 0.0f, 1.0f);
}

void ARogueWeapon_Laser::FireLaserBurst(const TArray<ARogueEnemy*>& Enemies)
{
	ARogueCharacter* OwnerChar = GetOwnerCharacter();
	if (OwnerChar == nullptr)
	{
		return;
	}

	const FVector BeamOriginBase = OwnerChar->GetActorLocation() + FVector(0.0f, 0.0f, 70.0f);
	const int32 EffectiveCount = GetEffectiveCount();
	const FVector LateralDirection = GetOwnerCameraRightVector();
	const int32 HalfCount = EffectiveCount / 2;
	const float BeamSpacing = 34.0f;

    // 先分配所有主光束，再分配折射段，避免前一束的折射抢占下一束的空闲目标。
    TArray<ARogueEnemy*> PrimaryTargets;
    for (int32 Index=0;Index<EffectiveCount;++Index)
    {
        if (ARogueEnemy* Enemy=SelectDistributedTarget(Enemies,PrimaryTargets)) { PrimaryTargets.Add(Enemy); }
        else { break; }
    }
    TArray<ARogueEnemy*> VolleyTargets=PrimaryTargets;
	bool bAudioTagged = false;
	for (int32 LaserIndex = 0; LaserIndex < PrimaryTargets.Num(); ++LaserIndex)
	{
        ARogueEnemy* TargetEnemy=PrimaryTargets[LaserIndex];
        if (!IsValid(TargetEnemy) || TargetEnemy->IsDead() || TargetEnemy->IsAvailableInPool())
        {
            TargetEnemy=SelectDistributedTarget(Enemies,VolleyTargets);
            if (!TargetEnemy) { continue; }
            VolleyTargets.Add(TargetEnemy);
        }
		const float OffsetIndex = static_cast<float>(LaserIndex - HalfCount);
		const float LateralOffset = EffectiveCount % 2 == 0 ? (OffsetIndex + 0.5f) * BeamSpacing : OffsetIndex * BeamSpacing;
		const FVector BeamOrigin = BeamOriginBase + LateralDirection * LateralOffset;
		const FVector TargetLocation = TargetEnemy->GetActorLocation() + FVector(0.0f, 0.0f, 40.0f);
		RogueAbilitySystem::ApplyDamageToTarget(OwnerChar, TargetEnemy, GetEffectiveDamage(), RogueGameplayTags::Damage_Source_Beam);
		SpawnLaserBeam(BeamOrigin, TargetLocation, false, true, -1.f, !bAudioTagged);
		bAudioTagged = true;

		if (GetEffectiveRefractionCount() > 0)
		{
			FireLaserRefractionChain(TargetEnemy, TargetLocation, GetEffectiveDamage(), VolleyTargets);
		}
	}
}

void ARogueWeapon_Laser::FireLaserRefractionChain(ARogueEnemy* InitialTarget, const FVector& InitialImpactLocation, float InitialDamage, TArray<ARogueEnemy*>& VolleyTargets)
{
	ARogueCharacter* OwnerChar = GetOwnerCharacter();
	if (!IsValid(InitialTarget) || GetEffectiveRefractionCount() <= 0 || InitialDamage <= 0.0f || OwnerChar == nullptr)
	{
		return;
	}

	TArray<TObjectPtr<ARogueEnemy>> HitEnemies;
	HitEnemies.Add(InitialTarget);

	ARogueEnemy* CurrentTarget = InitialTarget;
	FVector CurrentStartLocation = InitialImpactLocation;
	// 每跳继承上一段的面板伤害，再独立结算新目标的防御，避免残血目标截断后续弹射。
	const float Retention = GetEffectiveRefractionDamageScale();
	float CurrentDamage = InitialDamage;

	for (int32 RefractionIndex = 0; RefractionIndex < GetEffectiveRefractionCount(); ++RefractionIndex)
	{
		CurrentDamage *= Retention;
		if (!IsValid(CurrentTarget) || CurrentDamage <= FMath::Max(0.f, Config.LaserRefractionMinDamage))
		{
			break;
		}

        auto* Tracker=GetWorld()->GetSubsystem<URogueEnemyTrackerSubsystem>();
        TArray<ARogueEnemy*> Candidates;
        if (Tracker) { Tracker->CollectEnemiesInRange(CurrentTarget->GetActorLocation(),GetEffectiveRefractionRange(),Candidates); }
        Candidates.RemoveAll([&HitEnemies](ARogueEnemy* Enemy){return HitEnemies.Contains(Enemy);});
        ARogueEnemy* NextTarget=SelectDistributedTarget(Candidates,VolleyTargets);
		if (!IsValid(NextTarget))
		{
			break;
		}

		const FVector NextImpactLocation = NextTarget->GetActorLocation() + FVector(0.0f, 0.0f, 40.0f);
		// 折射段：同样属于光束伤害
		RogueAbilitySystem::ApplyDamageToTarget(OwnerChar, NextTarget, CurrentDamage, RogueGameplayTags::Damage_Source_Beam);
		SpawnLaserBeam(CurrentStartLocation, NextImpactLocation);

		HitEnemies.Add(NextTarget);
        VolleyTargets.Add(NextTarget);
		CurrentTarget = NextTarget;
		CurrentStartLocation = NextImpactLocation;
	}
}

void ARogueWeapon_Laser::PlayCosmeticFire(const FRogueWeaponCosmeticFire& Fire)
{
	// 光束没有弹体要复现，要的只是"从哪到哪再画一条线"（含折射的每一段，
	// 服务端每段都会各自广播一次）。
	// 这里**不要**补 BroadcastCosmeticFire：SpawnLaserBeam 内部已经广播过了，
	// 而且本函数本来就只在不权威的客户端上跑。
	PlayCosmeticBeam(Fire);
}
