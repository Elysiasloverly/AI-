#pragma once
#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "RogueBattleCameraModifier.generated.h"

/** 本地镜头层：闪避暗屏与平滑持续震动，不修改控制器视角或角色旋转。 */
UCLASS()
class AI_API URogueBattleCameraModifier : public UCameraModifier
{
    GENERATED_BODY()
public:
    URogueBattleCameraModifier();
    static URogueBattleCameraModifier* ForPlayer(class APlayerController* Player);
    void PlayDodge(float Seconds, float Darkness);
    void SetShake(float Strength);
    virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& POV) override;
private:
    float ShakeTarget = 0.f, Shake = 0.f, DimStrength = .45f;
    double DodgeStarted = -10, DodgeUntil = -10, LastReal = 0;
};
