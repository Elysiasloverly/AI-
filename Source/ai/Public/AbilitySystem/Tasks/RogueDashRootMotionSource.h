#pragma once

#include "CoreMinimal.h"
#include "GameFramework/RootMotionSource.h"
#include "RogueDashRootMotionSource.generated.h"

/** 冲刺的水平速度包络。由 CharacterMovement 扫掠、滑墙并保存/复制根运动状态。
 * 积分归一到 1，调整起落节奏不会额外增加 Speed × Duration 的理论距离。 */
USTRUCT()
struct AI_API FRogueDashRootMotionSource : public FRootMotionSource_ConstantForce
{
    GENERATED_BODY()

    FRogueDashRootMotionSource();
    UPROPERTY() float AccelerationFraction = .12f;
    UPROPERTY() float DecelerationFraction = .40f;
    UPROPERTY() float StartSpeedRatio = .10f;
    UPROPERTY() float EndSpeedRatio = .15f;

    /** 归一时间 [0,1] 对应的累计距离，用积分求每帧位移，避免低帧率跳过加减速。 */
    float DistanceFraction(float TimeFraction) const;
    virtual FRootMotionSource* Clone() const override;
    virtual bool Matches(const FRootMotionSource* Other) const override;
    virtual UScriptStruct* GetScriptStruct() const override;
    virtual bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess) override;
    virtual void PrepareRootMotion(float SimulationTime, float MovementTickTime,
        const ACharacter& Character, const UCharacterMovementComponent& MoveComponent) override;
};

template<> struct TStructOpsTypeTraits<FRogueDashRootMotionSource> : TStructOpsTypeTraitsBase2<FRogueDashRootMotionSource>
{
    enum { WithNetSerializer = true, WithCopy = true };
};
