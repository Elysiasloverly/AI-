#pragma once
#include "CoreMinimal.h"
#include "GameFramework/RootMotionSource.h"
#include "RogueBossPullRootMotionSource.generated.h"

/** 单次预警拉拽的平滑位移，交给 CharacterMovement 扫掠、复制与校正。 */
USTRUCT()
struct AI_API FRogueBossPullRootMotionSource : public FRootMotionSource_MoveToForce
{
    GENERATED_BODY()
    virtual FRootMotionSource* Clone() const override;
    virtual UScriptStruct* GetScriptStruct() const override;
    virtual void PrepareRootMotion(float SimulationTime,float MovementTickTime,
        const ACharacter& Character,const UCharacterMovementComponent& Movement) override;
};
template<> struct TStructOpsTypeTraits<FRogueBossPullRootMotionSource> : TStructOpsTypeTraitsBase2<FRogueBossPullRootMotionSource>
{
    enum { WithNetSerializer=true, WithCopy=true };
};
