#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "RogueGameplayAbility_Dash.generated.h"

class URogueAbilityTask_Dash;

/** 玩家冲刺：GAS 提交冷却与状态，任务通过 CharacterMovement 的 RootMotionSource 移动。
 * 使用 LocalPredicted 激活；移动来源参与保存与复制，仍需实测不同延迟下的方向与校正。 */
UCLASS()
class AI_API URogueGameplayAbility_Dash : public UGameplayAbility
{
	GENERATED_BODY()

public:
	URogueGameplayAbility_Dash();

	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

private:
	/** 位移任务结束 → 结束技能 */
	UFUNCTION()
	void HandleDashFinished();

	UPROPERTY(Transient)
	TObjectPtr<URogueAbilityTask_Dash> DashTask;
};
