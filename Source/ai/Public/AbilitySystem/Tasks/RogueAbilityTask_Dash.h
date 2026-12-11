#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "RogueAbilityTask_Dash.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FRogueDashTaskDelegate);

class UCharacterMovementComponent;

/** 冲刺任务：向 CharacterMovement 注册带加减速包络的 RootMotionSource。
 * 任务结束或取消时只移除自身来源；碰撞、滑墙及移动预测由角色移动组件处理。 */
UCLASS()
class AI_API URogueAbilityTask_Dash : public UAbilityTask
{
	GENERATED_BODY()

public:
	URogueAbilityTask_Dash();

	/** 正常到期或角色失效时通知能力；外部取消不额外广播完成。 */
	UPROPERTY(BlueprintAssignable)
	FRogueDashTaskDelegate OnDashFinished;

	virtual void Activate() override;
	virtual void TickTask(float DeltaTime) override;
	virtual void OnDestroy(bool bAbilityEnded) override;

	/** 创建任务。惯例写法：静态工厂 + NewAbilityTask，便于蓝图与调试器识别实例名。 */
	UFUNCTION(BlueprintCallable, Category = "Ability|Tasks",
		meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE"))
	static URogueAbilityTask_Dash* Dash(UGameplayAbility* OwningAbility, FVector Direction, float Speed, float Duration);

private:
	void FinishDash();
	TWeakObjectPtr<UCharacterMovementComponent> Movement;
	uint16 RootMotionID = uint16(INDEX_NONE);
	bool bFinished = false;
	FVector DashDirection = FVector::ZeroVector;
	float DashSpeed = 0.0f;
	float TimeRemaining = 0.0f;
};
