#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RoguePerfectDodgeComponent.generated.h"
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UNiagaraSystem;

/** 服务端登记真实被闪避的攻击；本地只播放外观，不能自行返还冷却。 */
UCLASS(ClassGroup=(Custom),meta=(BlueprintSpawnableComponent,DisplayName="完美闪避反馈"))
class AI_API URoguePerfectDodgeComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    URoguePerfectDodgeComponent();
    void BeginDash(float Duration);
    bool TryPerfectDodge(AActor* DamageSource);
    void PlayPerfectDodgePresentation();
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="表现",meta=(DisplayName="冲刺拖影材质")) TObjectPtr<UMaterialInterface> AfterimageMaterial;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="表现",meta=(DisplayName="暗屏程度",ClampMin="0",ClampMax="0.7")) float Darkness=.42f;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="表现",meta=(DisplayName="画面效果时长",ClampMin="0.1",ClampMax="1")) float VisualSeconds=.45f;
    int32 GetSuccessCount() const { return SuccessCount; }
    int32 GetAfterimageCount() const { return Images.Num(); }
    double GetVisualDeadline() const { return VisualUntil; }
protected:
    virtual void TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Fn) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UPROPERTY() TObjectPtr<UNiagaraSystem> SlipSystem;
    void CaptureAfterimage();
    void ClearAfterimages();
    double WindowUntil=-1, VisualUntil=-1, NextCapture=0;
    bool bConsumed=true;
    int32 SuccessCount=0;
    struct FAfterimage { TWeakObjectPtr<AActor> Actor; TWeakObjectPtr<UMaterialInstanceDynamic> Material; double Birth=0; };
    TArray<FAfterimage> Images;
};
