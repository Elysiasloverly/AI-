#include "Enemies/Components/RogueBossSkillComponent.h"
#include "AbilitySystem/RogueAbilitySystemLibrary.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "AbilitySystem/GameplayEffects/RogueDamageEffect.h"
#include "AbilitySystem/RogueGameplayTags.h"
#include "AbilitySystem/RogueAttributeSet.h"
#include "GameFramework/Pawn.h"
#include "GameplayEffect.h"
#include "Player/RogueCharacter.h"
#include "Player/RoguePerfectDodgeComponent.h"
#include "Player/RoguePlayerState.h"
#include "Enemies/RogueEnemy.h"
#include "Framework/RogueGameMode.h"
#include "Engine/World.h"

namespace
{
ARoguePlayerState* ResolveDamagePlayer(AActor* Source)
{
    // 只认实际来源的所有权/Instigator，不按敌人的位置给附近玩家凭空记伤害。
    for(int32 Depth=0;IsValid(Source) && Depth<8;++Depth)
    {
        if(auto* Player=Cast<ARogueCharacter>(Source))return Player->GetPlayerState<ARoguePlayerState>();
        if(auto* State=Cast<ARoguePlayerState>(Source))return State;
        if(Cast<ARogueEnemy>(Source))return nullptr;
        if(auto* Player=Cast<ARogueCharacter>(Source->GetInstigator()))return Player->GetPlayerState<ARoguePlayerState>();
        AActor* Parent=Source->GetOwner();if(Parent==Source)break;Source=Parent;
    }
    return nullptr;
}
}

bool RogueAbilitySystem::ApplyDamageToTarget(AActor* SourceActor, AActor* TargetActor, float DamageAmount, FGameplayTag SourceTag, float* OutDamageDealt, uint8 HitVisualStyle)
{
	if (OutDamageDealt != nullptr)
	{
		*OutDamageDealt = 0.0f;
	}

	if (DamageAmount <= 0.0f || !IsValid(TargetActor))
	{
		return false;
	}

	// 以权威 RunState 为准；结算状态尚未复制到 GameState 时也必须停止伤害。
	if (const UWorld* World = TargetActor->GetWorld())
	{
		const ARogueGameMode* Mode = World->GetAuthGameMode<ARogueGameMode>();
		if (Mode && Mode->IsGameOver()) return false;
	}

	// 玩家生命状态是权威判据，不能依赖死亡 GE 是否已经施加或清理完毕。
	const ARogueCharacter* TargetCharacter = Cast<ARogueCharacter>(TargetActor);
	if (TargetCharacter != nullptr && !TargetCharacter->IsAlive())
	{
		return false;
	}
	const ARogueEnemy* TargetEnemy = Cast<ARogueEnemy>(TargetActor);
	if (TargetEnemy != nullptr && (TargetEnemy->IsDead() || TargetEnemy->IsAvailableInPool()))
	{
		return false;
	}

	// GetAbilitySystemComponentFromActor 会走 IAbilitySystemInterface，
	// 所以玩家（ASC 在 PlayerState 上）和敌人（ASC 在自己身上）都能取到。
	UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::Get().GetAbilitySystemComponentFromActor(TargetActor);
	if (TargetASC == nullptr)
	{
		return false;
	}

	// 服务端权威。注意用的是 IsOwnerActorAuthoritative() 而不是 Actor 上的 HasAuthority()：
	// 玩家的 ASC 挂在 PlayerState 上，权威性由 OwnerActor 决定。
	if (!TargetASC->IsOwnerActorAuthoritative())
	{
		return false;
	}
	// 暂停/设置菜单的保护独立保留；商店与升级选卡不提供免伤。
	ARoguePlayerState* PlayerState = TargetCharacter ? TargetCharacter->GetPlayerState<ARoguePlayerState>() : nullptr;
	if (PlayerState && PlayerState->IsPauseMenuOpen())
	{
		return false;
	}

	const URogueAttributeSet* TargetAttributes = TargetASC->GetSet<URogueAttributeSet>();
	// 出池开启碰撞与写入新档案之间，旧生命可能仍为0；不能在这段窗口排死亡。
	if (TargetEnemy != nullptr && (TargetAttributes == nullptr || TargetAttributes->GetHealth() <= 0.0f))
	{
		return false;
	}

	// 死亡、濒死、复活保护和正在冲刺都在创建伤害 Spec 前拦截。
	// GE 标签要求在 UE 5.5 可用 TargetTagRequirements 组件配置；这里保留显式业务检查。
	if (TargetASC->HasMatchingGameplayTag(RogueGameplayTags::State_Dead)
		|| TargetASC->HasMatchingGameplayTag(RogueGameplayTags::State_Downed)
		|| TargetASC->HasMatchingGameplayTag(RogueGameplayTags::State_Invulnerable))
	{
		return false;
	}

    if (TargetCharacter && TargetASC->HasMatchingGameplayTag(RogueGameplayTags::State_Dashing))
    {
        if (TargetCharacter->PerfectDodgeFeedback) TargetCharacter->PerfectDodgeFeedback->TryPerfectDodge(SourceActor);
        return false;
    }

	FGameplayEffectContextHandle Context = TargetASC->MakeEffectContext();
	Context.AddSourceObject(SourceActor);

	// Context 初始来自目标 ASC。仅 Pawn 来源在这里覆盖 Instigator/EffectCauser；
	// 武器/弹体等非 Pawn 只写入了 SourceObject，EffectCauser 仍可能是目标 Avatar。
	// 因此当前上下文还不能为所有来源提供可靠的击杀归属。
	if (APawn* InstigatorPawn = Cast<APawn>(SourceActor))
	{
		Context.AddInstigator(InstigatorPawn, SourceActor);
	}

	FGameplayEffectSpecHandle SpecHandle = TargetASC->MakeOutgoingSpec(URogueDamageEffect::StaticClass(), 1.0f, Context);
	if (!SpecHandle.IsValid())
	{
		return false;
	}

	SpecHandle.Data->SetSetByCallerMagnitude(RogueGameplayTags::Data_Damage, DamageAmount);
    if(HitVisualStyle>0&&HitVisualStyle<=6)
        SpecHandle.Data->SetSetByCallerMagnitude(FName(TEXT("Visual.WeaponImpactStyle")),float(HitVisualStyle));

	// 通过访问器添加动态资产标签；它们描述此次 Spec，不等于授予目标的状态标签。
	if (SourceTag.IsValid())
	{
		SpecHandle.Data->AddDynamicAssetTag(SourceTag);
	}

	const float BeforeTotal = TargetAttributes != nullptr
		? TargetAttributes->GetHealth() + TargetAttributes->GetArmor()
		: 0.0f;

    auto* BossSkills=TargetEnemy && TargetEnemy->IsBoss()?TargetEnemy->BossSkills.Get():nullptr;
    const bool HadFatalReaction=BossSkills && BossSkills->HasConsumedFatalReaction();
	const bool bApplied = TargetASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get()).WasSuccessfullyApplied();
	if (bApplied && TargetEnemy != nullptr && TargetEnemy->IsBoss() && TargetAttributes != nullptr && TargetAttributes->GetHealth() <= 0.0f)
	{
		UE_LOG(LogTemp, Log, TEXT("[BossLifecycle] LethalHit Enemy=%s Spawn=%s Before=%.2f Damage=%.2f Source=%s Tag=%s"),
			*GetNameSafe(TargetEnemy), *TargetEnemy->GetSpawnCycleId().ToString(), BeforeTotal, DamageAmount,
			*GetNameSafe(SourceActor), *SourceTag.ToString());
	}

    const float AfterTotal = TargetAttributes ? TargetAttributes->GetHealth()+TargetAttributes->GetArmor() : BeforeTotal;
    // 冰封换血不是本次伤害的抵消：第一条血被打空时仍按原剩余血/甲记录秒伤与吸血。
    const bool TriggeredFatalReaction=!HadFatalReaction && BossSkills && BossSkills->HasConsumedFatalReaction();
    const float ActualDamage = bApplied ? (TriggeredFatalReaction?BeforeTotal:FMath::Max(0.f,BeforeTotal-AfterTotal)) : 0.f;
    if(OutDamageDealt)*OutDamageDealt=ActualDamage;
    if(TargetEnemy && ActualDamage>0)
        if(auto* Player=ResolveDamagePlayer(SourceActor))Player->RecordOutgoingDamage(ActualDamage);

	return bApplied;
}
