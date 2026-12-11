#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RogueCombatFocusSubsystem.generated.h"

/** 一处管理短暂慢动作，避免多个玩家同时闪避时相互覆盖恢复值。 */
UCLASS()
class AI_API URogueCombatFocusSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    void RequestSlowMotion(float Scale, float RealSeconds);
    void SetShakeSource(UObject* Source, bool bActive, float Strength);
    int32 GetShakeSourceCount() const { return ShakeSources.Num(); }
    virtual void Tick(float DeltaTime) override;
    virtual bool IsTickable() const override;
    virtual bool IsTickableWhenPaused() const override { return true; }
    virtual TStatId GetStatId() const override;
    virtual void Deinitialize() override;
protected:
    virtual bool DoesSupportWorldType(EWorldType::Type Type) const override;
private:
    void UpdateLocalShake();
    TMap<TWeakObjectPtr<UObject>,float> ShakeSources;
    bool bSlowing = false;
    float BaseDilation = 1.f, SlowScale = .25f;
    double UntilReal = 0;
};
