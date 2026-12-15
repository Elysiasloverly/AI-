#include "Combat/Visuals/RogueImpactEffect.h"

#include "Combat/Pooling/RogueCombatPoolSubsystem.h"
#include "Combat/Targeting/RogueEnemyTrackerSubsystem.h"
#include "Combat/Visuals/RogueTransientFXVisibility.h"
#include "Engine/World.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	int32 GActiveImpactEffectCount = 0;
}

ARogueImpactEffect::ARogueImpactEffect()
{
	PrimaryActorTick.bCanEverTick = false;
	SetActorEnableCollision(false);

	ImpactVisual = CreateDefaultSubobject<UNiagaraComponent>(TEXT("ImpactVisual"));
	SetRootComponent(ImpactVisual);
	ImpactVisual->SetAutoActivate(false);
	ImpactVisual->SetAutoDestroy(false);
	ImpactVisual->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> SparkAsset(
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_SparkImpact.NS_SparkImpact"));
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> LaserAsset(
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_LaserImpact.NS_LaserImpact"));
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> ExplosionAsset(
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_ExplosionImpact.NS_ExplosionImpact"));

	SparkImpact = SparkAsset.Object;
	LaserImpact = LaserAsset.Object;
	ExplosionImpact = ExplosionAsset.Object;
}

void ARogueImpactEffect::BeginPlay()
{
	Super::BeginPlay();
	DeactivateToPool();
}

void ARogueImpactEffect::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bCountedAsActive)
	{
		--GActiveImpactEffectCount;
		bCountedAsActive = false;
	}
	Super::EndPlay(EndPlayReason);
}

void ARogueImpactEffect::ActivatePooledEffect(AActor* InOwner, const FVector& InLocation, const FRotator& InRotation, ERogueImpactVisualStyle InStyle, const FVector& InScale, float InLifetime)
{
	UNiagaraSystem* System = SparkImpact;
	float VisualLifetime = .15f;
	switch (InStyle)
	{
	case ERogueImpactVisualStyle::Laser:
		System = LaserImpact;
		break;
	case ERogueImpactVisualStyle::Explosion:
		System = ExplosionImpact;
		VisualLifetime = .43f;
		break;
	case ERogueImpactVisualStyle::Spark:
		break;
	}
	if (!System)
	{
		return;
	}

	SetOwner(InOwner);
	SetActorTransform(FTransform(InRotation, InLocation, InScale), false, nullptr, ETeleportType::TeleportPhysics);
	SetActorHiddenInGame(false);
	bPoolAvailable = false;
	if (!bCountedAsActive)
	{
		++GActiveImpactEffectCount;
		bCountedAsActive = true;
	}

	ImpactVisual->SetAsset(System);
	ImpactVisual->Activate(true);
	GetWorldTimerManager().SetTimer(ReturnToPoolTimerHandle, this,
		&ARogueImpactEffect::DeactivateToPool, FMath::Max(VisualLifetime, InLifetime), false);
}

void ARogueImpactEffect::DeactivateToPool()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReturnToPoolTimerHandle);
	}
	if (bCountedAsActive)
	{
		--GActiveImpactEffectCount;
		bCountedAsActive = false;
	}
	ImpactVisual->DeactivateImmediate();
	ImpactVisual->SetAsset(nullptr);
	SetActorHiddenInGame(true);
	SetActorScale3D(FVector::OneVector);
	SetOwner(nullptr);
	bPoolAvailable = true;
}

ARogueImpactEffect* ARogueImpactEffect::SpawnImpactEffect(UWorld* World, const FVector& Location, const FRotator& Rotation, ERogueImpactVisualStyle Style, const FVector& Scale, float Lifetime, AActor* Owner)
{
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return nullptr;
	}

	if (const URogueEnemyTrackerSubsystem* Tracker = World->GetSubsystem<URogueEnemyTrackerSubsystem>())
	{
		if (Tracker->ShouldCullCombatEffects())
		{
			return nullptr;
		}
	}

	if ((Style == ERogueImpactVisualStyle::Spark && GActiveImpactEffectCount >= 18) ||
		(Style == ERogueImpactVisualStyle::Laser && GActiveImpactEffectCount >= 12))
	{
		return nullptr;
	}

	// Skip the pool checkout as well as the emitter. The gameplay hit is resolved separately.
	if (Style != ERogueImpactVisualStyle::Explosion && RogueTransientFXVisibility::CanSkipHit(
		*World, Location, 300.f * FMath::Max(1.f, float(Scale.GetAbsMax())), FMath::Max(.15f, Lifetime)))
	{
		return nullptr;
	}

	ARogueImpactEffect* ImpactEffect = nullptr;
	if (URogueCombatPoolSubsystem* Pools = World->GetSubsystem<URogueCombatPoolSubsystem>())
	{
		ImpactEffect = Pools->AcquireImpactEffect(Location, Rotation, Owner);
	}
	else
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = Owner;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ImpactEffect = World->SpawnActor<ARogueImpactEffect>(StaticClass(), Location, Rotation, SpawnParameters);
	}

	if (ImpactEffect)
	{
		ImpactEffect->ActivatePooledEffect(Owner, Location, Rotation, Style, Scale, Lifetime);
	}
	return ImpactEffect;
}
