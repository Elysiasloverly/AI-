#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/Actor.h"
#include "RogueBossAstralBarrage.generated.h"

class ARogueCharacter;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNiagaraComponent;
class UNiagaraSystem;
struct FRogueBossSkillRow;

USTRUCT()
struct FRogueAstralStrike
{
    GENERATED_BODY()

    UPROPERTY() FVector_NetQuantize Ground;
    UPROPERTY() FVector_NetQuantize Departure;
    UPROPERTY() float WarningAt = 0.f;
    UPROPERTY() float LaunchAt = 0.f;
    UPROPERTY() float ImpactAt = 0.f;
};

USTRUCT()
struct FRogueAstralBarrageState
{
    GENERATED_BODY()

    UPROPERTY() FVector_NetQuantize CrownOrigin;
    UPROPERTY() float StartedAt = 0.f;
    UPROPERTY() float FormationSeconds = 1.8f;
    UPROPERTY() float ImpactRadius = 185.f;
    UPROPERTY() int32 OrbCount = 0;
    UPROPERTY() uint32 Generation = 0;
    UPROPERTY() bool bInitialized = false;
    UPROPERTY() TArray<FRogueAstralStrike> Strikes;
};

/** Server-owned sequence. Clients reconstruct the crown, trajectories and warned circles from server time. */
UCLASS()
class AI_API ARogueBossAstralBarrage : public AActor
{
    GENERATED_BODY()

public:
    static float GetMinimumCastDuration(const FRogueBossSkillRow& Settings);
    ARogueBossAstralBarrage();
    void Initialize(ARogueCharacter* Target, const FRogueBossSkillRow& Settings);
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    UPROPERTY(Replicated) FRogueAstralBarrageState State;
    UPROPERTY() TObjectPtr<UNiagaraSystem> OrbSystem;
    UPROPERTY() TObjectPtr<UNiagaraSystem> CrownSystem;
    UPROPERTY() TObjectPtr<UNiagaraSystem> TrailSystem;
    UPROPERTY() TObjectPtr<UNiagaraSystem> WarningSystem;
    UPROPERTY() TObjectPtr<UNiagaraSystem> ImpactSystem;
    UPROPERTY() TObjectPtr<UMaterialInterface> WarningArt;
    UPROPERTY() TObjectPtr<class UStaticMesh> MeridianMesh;
    UPROPERTY(Transient) TObjectPtr<UNiagaraComponent> Meridian;
    UPROPERTY(Transient) TObjectPtr<UNiagaraComponent> Crown;
    UPROPERTY(Transient) TArray<TObjectPtr<UNiagaraComponent>> Orbs;
    UPROPERTY(Transient) TArray<TObjectPtr<UNiagaraComponent>> Trails;
    UPROPERTY(Transient) TArray<TObjectPtr<UNiagaraComponent>> Warnings;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> WarningMIDs;
    TWeakObjectPtr<ARogueCharacter> PreferredTarget;
    FGuid SpawnCycle;
    int32 ResolvedCount = 0;
    int32 PresentedCount = 0;
    float NextWarningAt = 0.f;
    float ShotInterval = .36f;
    float WarningSeconds = .86f;
    float Damage = 0.f;

    float ServerTime() const;
    FVector CrownOrigin() const;
    float OrbBirthAge(int32 Index) const;
    FVector OrbitLocation(int32 Index, float Time) const;
    bool QueueStrike(float Now);
    void ResolveStrike(const FRogueAstralStrike& Strike);
    void UpdatePresentation(float Now);
    UNiagaraComponent* AddVisual(UNiagaraSystem* System);
    void PlayImpact(const FRogueAstralStrike& Strike, int32 Index);

    friend struct FRogueAstralBarrageTestAccess;
};
