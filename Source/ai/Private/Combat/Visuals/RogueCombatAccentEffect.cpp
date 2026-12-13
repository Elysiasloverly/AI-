#include "Combat/Visuals/RogueCombatAccentEffect.h"

#include "HAL/IConsoleManager.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#if !UE_BUILD_SHIPPING
static TAutoConsoleVariable<int32> CVarCombatAccentDebug(TEXT("Rogue.VFX.Debug"), 0,
    TEXT("Log local cast and hit Niagara systems for multiplayer verification."));
#endif

ARogueCombatAccentEffect::ARogueCombatAccentEffect()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = false;
    SetActorEnableCollision(false);
    SetActorHiddenInGame(true);

    AccentVisual = CreateDefaultSubobject<UNiagaraComponent>(TEXT("AccentVisual"));
    SetRootComponent(AccentVisual);
    AccentVisual->SetAutoActivate(false);
    AccentVisual->SetAutoDestroy(false);
    AccentVisual->SetCastShadow(false);

    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> CastAsset(
        TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_AccentCast.NS_AccentCast"));
    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> HitAsset(
        TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_AccentHit.NS_AccentHit"));
    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> BurstAsset(
        TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_AccentBurst.NS_AccentBurst"));
    CastSystem = CastAsset.Object;
    HitSystem = HitAsset.Object;
    BurstSystem = BurstAsset.Object;
}

void ARogueCombatAccentEffect::Activate(const FRogueCombatAccentSettings& Settings, const FVector& Location, const FVector& Direction, bool bImpact)
{
    if (GetNetMode() == NM_DedicatedServer)
    {
        return;
    }

    const bool bHeavy = MotionProfile == ERogueAccentMotionProfile::Burst;
    const bool bStrike = MotionProfile == ERogueAccentMotionProfile::Strike ||
        (MotionProfile == ERogueAccentMotionProfile::Legacy && bImpact);
    UNiagaraSystem* System = bHeavy ? BurstSystem.Get() : (bStrike ? HitSystem.Get() : CastSystem.Get());
    if (NiagaraOverride)
    {
        System = NiagaraOverride;
    }
    const bool bStroke = !NiagaraOverride && AccentStroke.IsConfigured();
    if (bStroke) System = AccentStroke.System;
    if (!System)
    {
        return;
    }

    const float Scale = FMath::Clamp(Settings.Scale, .1f, 4.f);
    const float Duration = FMath::Clamp(Settings.Duration, .05f, .6f);
    const FRotator Rotation = Direction.IsNearlyZero() ? FRotator::ZeroRotator : Direction.Rotation();
    SetActorLocationAndRotation(Location, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
    SetActorScale3D(NiagaraOverride ? FVector(Scale) : FVector::OneVector);
    SetActorHiddenInGame(false);
    bAvailable = false;

    if (bStroke)
    {
        AccentStroke.Bind(*AccentVisual, FVector::ZeroVector, 0.f, Duration, Scale, Settings.Tint);
    }
    else
    {
        AccentVisual->SetAsset(System);
    }
    // Keep the pool's Niagara user parameters in sync with the material on every checkout.
    if (!NiagaraOverride)
    {
        const float Core = (bHeavy ? 132.f : bStrike ? 45.f : 68.f) * Scale * CoreSizeMultiplier;
        const float Ring = (bHeavy ? 265.f : bStrike ? 78.f : 112.f) * Scale * RingSizeMultiplier;
        const float Shard = (bHeavy ? 1.8f : 1.f) * Scale * ShardDistanceMultiplier;
        AccentVisual->SetVariableLinearColor(TEXT("User.Tint"), Settings.Tint);
        AccentVisual->SetVariableFloat(TEXT("User.Duration"), Duration);
        AccentVisual->SetVariableVec2(TEXT("User.CoreSize"), FVector2D(Core, Core));
        AccentVisual->SetVariableVec2(TEXT("User.RingSize"), FVector2D(Ring, Ring));
        AccentVisual->SetVariableVec2(TEXT("User.ShardSize"), FVector2D(7.f * Shard, 22.f * Shard));
        AccentVisual->SetVariableInt(TEXT("User.RingCount"), Settings.bShowRing ? (bHeavy ? 2 : 1) : 0);
        AccentVisual->SetVariableInt(TEXT("User.ShardCount"), FMath::Clamp(Settings.ShardCount, 0, 6) * (bHeavy ? 3 : 1));
    }
    AccentVisual->Activate(true);
    const float VisibleDuration = NiagaraOverride && bHeavy ? FMath::Max(.54f, Duration) : Duration;
    GetWorldTimerManager().SetTimer(ReleaseTimer, this, &ARogueCombatAccentEffect::Deactivate, VisibleDuration, false);

#if !UE_BUILD_SHIPPING
    if (CVarCombatAccentDebug.GetValueOnGameThread())
    {
        UE_LOG(LogTemp, Display, TEXT("[CombatAccent] Mode=%d Kind=%s System=%s Tint=%s"),
            int32(GetNetMode()), bImpact ? TEXT("Hit") : TEXT("Cast"), *System->GetName(), *Settings.Tint.ToString());
    }
#endif
}

void ARogueCombatAccentEffect::Deactivate()
{
    GetWorldTimerManager().ClearTimer(ReleaseTimer);
    AccentVisual->DeactivateImmediate();
    AccentVisual->SetAsset(nullptr);
    SetActorHiddenInGame(true);
    SetOwner(nullptr);
    bAvailable = true;
}
