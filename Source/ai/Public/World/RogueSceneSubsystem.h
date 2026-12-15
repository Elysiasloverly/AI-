// 场景优化子系统 —— 管理关卡环境的性能优化
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Framework/RogueGameModeConfig.h"
#include "RogueSceneSubsystem.generated.h"

class UMaterialInstanceDynamic;
class UPostProcessComponent;
class UDirectionalLightComponent;

UCLASS()
class AI_API URogueSceneSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void OnWorldEndPlay(UWorld& InWorld) override;

	/** 给角色外观写入轮廓编号，跳过技能、血条和脚下标记。 */
	static void MarkBattleMeshes(AActor& Actor, bool bPlayer);

	/** 按配置关闭部分光源/雾/天空/后处理并调整主光源；会改变画面，性能收益需实测。
	 *  操作当前 World，不保证每项组件设置自动跨端同步。 */
	void OptimizeLevelEnvironment(const FRogueSceneOptimizationSettings& Settings);

private:
	void UpdateBattleLighting();

	UPROPERTY(Transient)
	TObjectPtr<UPostProcessComponent> BattlePostProcess;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BattleMaterial;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BakedSun;
	TWeakObjectPtr<UDirectionalLightComponent> KeyLight;
	FTimerHandle LightingTimer;
	double LastLightingTime = 0.;
	bool bNightMap = false;
	int32 StageWaves = 20;
	float Dusk = -1.f;
	float NightArc = 0.f;
	int32 LastNightWave = 0;
	int32 ActiveLook = INDEX_NONE;

	void DisableActorRendering(AActor* Actor) const;
};
