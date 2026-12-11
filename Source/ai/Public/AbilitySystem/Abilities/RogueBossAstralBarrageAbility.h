#pragma once

#include "AbilitySystem/Abilities/RogueBossSkillAbility.h"
#include "RogueBossAstralBarrageAbility.generated.h"

UCLASS()
class AI_API URogueBossAstralBarrageAbility : public URogueBossSkillAbility
{
    GENERATED_BODY()

protected:
    virtual float GetMinimumCastDuration(const FRogueBossSkillRow& CastSettings) const override;
    virtual bool IsSustainedEffect() const override { return true; }
    virtual void OnChargeStarted_Implementation(const FRogueBossSkillState& Context) override;
};
