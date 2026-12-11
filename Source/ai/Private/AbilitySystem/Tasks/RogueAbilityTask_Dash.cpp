#include "AbilitySystem/Tasks/RogueAbilityTask_Dash.h"
#include "AbilitySystem/Tasks/RogueDashRootMotionSource.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/RogueCharacter.h"

URogueAbilityTask_Dash::URogueAbilityTask_Dash() { bTickingTask = true; }

URogueAbilityTask_Dash* URogueAbilityTask_Dash::Dash(UGameplayAbility* OwningAbility, FVector Direction, float Speed, float Duration)
{
    auto* Task = NewAbilityTask<URogueAbilityTask_Dash>(OwningAbility);
    if (Task)
    {
        Task->DashDirection = Direction.GetSafeNormal2D();
        Task->DashSpeed = Speed;
        Task->TimeRemaining = Duration;
    }
    return Task;
}

void URogueAbilityTask_Dash::Activate()
{
    Super::Activate();
    auto* Character = Cast<ARogueCharacter>(GetAvatarActor());
    if (!Character || !Character->IsAlive() || !FMath::IsFinite(DashSpeed) || DashSpeed <= 0.f ||
        !FMath::IsFinite(TimeRemaining) || TimeRemaining <= 0.f || DashDirection.IsNearlyZero())
    {
        FinishDash();
        return;
    }
    Movement = Character->GetCharacterMovement();
    if (!Movement.IsValid()) { FinishDash(); return; }
    auto Source = MakeShared<FRogueDashRootMotionSource>();
    Source->InstanceName = TEXT("RogueDash");
    Source->AccumulateMode = ERootMotionAccumulateMode::Override;
    Source->Priority = 600;
    Source->Force = DashDirection * DashSpeed;
    Source->Duration = TimeRemaining;
    const FVector2D Blend = Character->GetDashBlendFractions();
    Source->AccelerationFraction = Blend.X;
    Source->DecelerationFraction = Blend.Y;
    Source->StartSpeedRatio = FMath::Clamp(float(FVector::DotProduct(Movement->Velocity, DashDirection)) / DashSpeed, .06f, 1.f);
    Source->EndSpeedRatio = FMath::Clamp(Movement->MaxWalkSpeed / DashSpeed, .06f, .3f);
    Source->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
    Source->FinishVelocityParams.ClampVelocity = Movement->MaxWalkSpeed;
    RootMotionID = Movement->ApplyRootMotionSource(Source);
}

void URogueAbilityTask_Dash::TickTask(float DeltaTime)
{
    Super::TickTask(DeltaTime);
    auto* Character = Cast<ARogueCharacter>(GetAvatarActor());
    if (!Character || !Character->IsAlive() || !Movement.IsValid()) { FinishDash(); return; }

    // 位移只由 CharacterMovement 执行，任务负责生命周期和朝向，不再二次推坐标。
    Character->SetActorRotation(FMath::RInterpConstantTo(Character->GetActorRotation(),
        DashDirection.Rotation(), DeltaTime, 1440.f));
    TimeRemaining -= FMath::Max(0.f, DeltaTime);
    if (TimeRemaining <= 0.f) FinishDash();
}

void URogueAbilityTask_Dash::FinishDash()
{
    if (bFinished) return;
    bFinished = true;
    if (ShouldBroadcastAbilityTaskDelegates()) OnDashFinished.Broadcast();
    EndTask();
}

void URogueAbilityTask_Dash::OnDestroy(bool bAbilityEnded)
{
    // 正常结束、濒死、外部取消都移除本任务的来源，避免残留位移或抹掉其他技能。
    if (Movement.IsValid() && RootMotionID != uint16(INDEX_NONE)) Movement->RemoveRootMotionSourceByID(RootMotionID);
    Super::OnDestroy(bAbilityEnded);
}
