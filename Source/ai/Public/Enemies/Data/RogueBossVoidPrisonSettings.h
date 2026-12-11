#pragma once
#include "CoreMinimal.h"
#include "RogueBossVoidPrisonSettings.generated.h"
class ARogueBossVoidPrison;

/** 封锁的战斗数值；墙的透明度、颜色和可见高度仍在效果 BP。 */
USTRUCT(BlueprintType)
struct AI_API FRogueBossVoidPrisonSettings
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(DisplayName="虚空墙蓝图"))
    TSubclassOf<ARogueBossVoidPrison> EffectClass;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(DisplayName="中央区域内切半径",ClampMin="500",Units="cm",ToolTip="三面墙到中央的距离。空间不足时会在保证 Boss 留在区内的前提下缩小。"))
    float Radius=1400;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(DisplayName="墙体碰撞厚度",ClampMin="10",Units="cm"))
    float Thickness=70;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(DisplayName="墙体碰撞高度",ClampMin="500",Units="cm",ToolTip="实际阻挡高度。光幕高度由 BP 单独控制；墙体始终忽略 Camera 通道。"))
    float CollisionHeight=1500;
};
