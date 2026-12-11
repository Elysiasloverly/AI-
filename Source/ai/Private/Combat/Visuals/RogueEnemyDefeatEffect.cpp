#include "Combat/Visuals/RogueEnemyDefeatEffect.h"

#include "Combat/Visuals/RogueCombatCameraModifier.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ARogueEnemyDefeatEffect::ARogueEnemyDefeatEffect()
{
    SetActorEnableCollision(false);
    NiagaraParticles = CreateDefaultSubobject<UNiagaraComponent>(TEXT("DefeatNiagara"));
    SetRootComponent(NiagaraParticles);
    NiagaraParticles->SetAutoActivate(false);
    NiagaraParticles->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    NiagaraParticles->SetCanEverAffectNavigation(false);
    NiagaraParticles->SetCastShadow(false);
    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> System(
        TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_EnemyDissolve.NS_EnemyDissolve"));
    NiagaraParticles->SetAsset(System.Object);
    SetActorHiddenInGame(true);
}

void ARogueEnemyDefeatEffect::ActivateDefeat(FVector Location, bool bBoss, float Size)
{
    UWorld* World = GetWorld();
    if (!World || World->GetNetMode() == NM_DedicatedServer || !NiagaraParticles->GetAsset() || Location.ContainsNaN()) return;

    World->GetTimerManager().ClearTimer(ReturnTimer);
    bAvailable = false;
    SetActorLocation(Location);
    SetActorHiddenInGame(false);

    const float Life = FMath::Clamp(bBoss ? BossDuration : Duration, .2f, 3.f);
    const float Scale = FMath::Clamp(Size, .25f, 4.f) * (bBoss ? FMath::Clamp(BossSize, 1.f, 4.f) : 1.f);
    NiagaraParticles->SetVariableLinearColor(TEXT("User.Tint"), bBoss ? BossTint : Tint);
    NiagaraParticles->SetVariableVec2(TEXT("User.CoreSize"), FVector2D(85.f * Scale));
    NiagaraParticles->SetVariableVec2(TEXT("User.RingSize"), FVector2D((bBoss ? 230.f : 175.f) * Scale));
    NiagaraParticles->SetVariableVec2(TEXT("User.ShardSize"), FVector2D(10.f, 25.f) * Scale);
    NiagaraParticles->SetVariableInt(TEXT("User.ShardCount"), FMath::Clamp(ShardCount + (bBoss ? 12 : 0), 0, 28));
    NiagaraParticles->SetVariableFloat(TEXT("User.Duration"), Life);
    NiagaraParticles->Activate(true);

    if (bBoss && bBossCameraKick) URogueCombatCameraModifier::PlayLocal(World, Location, BossCameraKickStrength);
    World->GetTimerManager().SetTimer(ReturnTimer, this, &ARogueEnemyDefeatEffect::Deactivate, Life + .05f, false);
}

void ARogueEnemyDefeatEffect::Deactivate()
{
    if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(ReturnTimer);
    bAvailable = true;
    SetActorHiddenInGame(true);
    NiagaraParticles->DeactivateImmediate();
    SetOwner(nullptr);
}
