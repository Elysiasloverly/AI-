#include "Player/RoguePlayerState.h"
#include "Engine/World.h"

void ARoguePlayerState::RecordOutgoingDamage(float ActualDamage)
{
    if (!HasAuthority() || !GetWorld() || !FMath::IsFinite(ActualDamage) || ActualDamage <= 0.f) return;
    const double Now = GetWorld()->GetTimeSeconds();
    // 合并同一帧的群伤和多段命中，避免每个弹体都分配一条记录。
    if (!DamageSamples.IsEmpty() && DamageSamples.Last().Time == Now)
        DamageSamples.Last().Damage += ActualDamage;
    else DamageSamples.Add({Now, ActualDamage});
    DamageInWindow += ActualDamage;
    RefreshDamageStatistics();
}

void ARoguePlayerState::RefreshDamageStatistics()
{
    if (!HasAuthority() || !GetWorld()) return;
    const double Cutoff = GetWorld()->GetTimeSeconds() - 1.0;
    while (FirstDamageSample < DamageSamples.Num() && DamageSamples[FirstDamageSample].Time <= Cutoff)
        DamageInWindow -= DamageSamples[FirstDamageSample++].Damage;
    if (FirstDamageSample == DamageSamples.Num())
    { DamageSamples.Reset(); FirstDamageSample=0; DamageInWindow=0; }
    else if (FirstDamageSample >= 128 && FirstDamageSample*2 >= DamageSamples.Num())
    { DamageSamples.RemoveAt(0,FirstDamageSample,EAllowShrinking::No); FirstDamageSample=0; }
    // 窗口始终为一秒，不用开火后的几毫秒作除数，避免首发数字异常飙升。
    CurrentDamagePerSecond = float(FMath::Clamp(DamageInWindow,0.0,double(MAX_flt)));
}

void ARoguePlayerState::ResetDamageStatistics()
{
    if(!HasAuthority())return;
    DamageSamples.Reset();FirstDamageSample=0;DamageInWindow=0;CurrentDamagePerSecond=0;
}

void ARoguePlayerState::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (HasAuthority()) RefreshDamageStatistics();
}
