#include "AbilitySystem/Tasks/RogueDashRootMotionSource.h"

FRogueDashRootMotionSource::FRogueDashRootMotionSource()
{
    // 最后一帧只消耗剩余时长；不把一次长帧变成额外冲刺距离。
    Settings.UnSetFlag(ERootMotionSourceSettingsFlags::DisablePartialEndTick);
    Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
}

float FRogueDashRootMotionSource::DistanceFraction(float TimeFraction) const
{
    const float T = FMath::Clamp(TimeFraction, 0.f, 1.f);
    const float A = FMath::Clamp(AccelerationFraction, .02f, .4f);
    const float D = FMath::Clamp(DecelerationFraction, .05f, .5f);
    const float Start = FMath::Clamp(StartSpeedRatio, 0.f, 1.f);
    const float End = FMath::Clamp(EndSpeedRatio, 0.f, 1.f);
    const float Peak = (1.f - .5f * A * Start - .5f * D * End) / (1.f - .5f * (A + D));
    // SmoothStep(u)=3u²-2u³ 的积分，让速度与加速度在分段交界连续。
    const auto Integral = [](float U) { return U * U * U * (1.f - .5f * U); };
    if (T < A)
        return Start * T + (Peak - Start) * A * Integral(T / A);
    const float Accelerated = .5f * A * (Start + Peak);
    if (T <= 1.f - D)
        return Accelerated + Peak * (T - A);
    const float Tail = T - (1.f - D);
    return Accelerated + Peak * (1.f - D - A) + Peak * Tail +
        (End - Peak) * D * Integral(Tail / D);
}

FRootMotionSource* FRogueDashRootMotionSource::Clone() const { return new FRogueDashRootMotionSource(*this); }
UScriptStruct* FRogueDashRootMotionSource::GetScriptStruct() const { return StaticStruct(); }

bool FRogueDashRootMotionSource::Matches(const FRootMotionSource* Other) const
{
    if (!FRootMotionSource_ConstantForce::Matches(Other)) return false;
    const auto* Dash = static_cast<const FRogueDashRootMotionSource*>(Other);
    return FMath::IsNearlyEqual(AccelerationFraction, Dash->AccelerationFraction) &&
        FMath::IsNearlyEqual(DecelerationFraction, Dash->DecelerationFraction) &&
        FMath::IsNearlyEqual(StartSpeedRatio, Dash->StartSpeedRatio) &&
        FMath::IsNearlyEqual(EndSpeedRatio, Dash->EndSpeedRatio);
}

bool FRogueDashRootMotionSource::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
    if (!FRootMotionSource_ConstantForce::NetSerialize(Ar, Map, bOutSuccess)) return false;
    Ar << AccelerationFraction << DecelerationFraction << StartSpeedRatio << EndSpeedRatio;
    bOutSuccess = !Ar.IsError();
    return bOutSuccess;
}

void FRogueDashRootMotionSource::PrepareRootMotion(float SimulationTime, float MovementTickTime,
    const ACharacter& Character, const UCharacterMovementComponent& MoveComponent)
{
    RootMotionParams.Clear();
    if (Duration > SMALL_NUMBER && MovementTickTime > SMALL_NUMBER)
    {
        const float Distance = Duration * (DistanceFraction((GetTime() + SimulationTime) / Duration) -
            DistanceFraction(GetTime() / Duration));
        RootMotionParams.Set(FTransform(Force * (Distance / MovementTickTime)));
    }
    SetTime(GetTime() + SimulationTime);
}
