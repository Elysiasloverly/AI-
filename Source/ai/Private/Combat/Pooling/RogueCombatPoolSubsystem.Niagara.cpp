#include "Combat/Pooling/RogueCombatPoolSubsystem.h"

#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "NiagaraSystem.h"

namespace RogueNiagaraWarmup
{
	// These are already hard references on native combat classes. Do not load
	// additional abilities, effects or their blueprints just to warm them.
	constexpr const TCHAR* ResidentEffects[] = {
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_AuthoredMesh.NS_AuthoredMesh"),
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_SparkImpact.NS_SparkImpact"),
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_AccentHit.NS_AccentHit"),
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_AccentBurst.NS_AccentBurst"),
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_EnemyDissolve.NS_EnemyDissolve"),
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_DodgeSlip.NS_DodgeSlip"),
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_OfudaFlightTrail.NS_OfudaFlightTrail"),
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_IceFlameField.NS_IceFlameField"),
		// Boss attacks otherwise submit their first compile mid-cast, in several
		// successive bursts for the warning, orbit, trail and impact.
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_BossHazardWarning.NS_BossHazardWarning"),
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_BossCastSeal.NS_BossCastSeal"),
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_BossMonument.NS_BossMonument"),
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_BossAstralCrown.NS_BossAstralCrown"),
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_BossAstralOrb.NS_BossAstralOrb"),
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_BossAstralWarning.NS_BossAstralWarning"),
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_BossAstralTrail.NS_BossAstralTrail"),
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_BossAstralImpact.NS_BossAstralImpact"),
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_SkyfallWarning.NS_SkyfallWarning"),
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_ShopLanding.NS_ShopLanding")
	};

	// Projectile and spell blueprints may not be resident on a joining client.
	constexpr const TCHAR* BlueprintEffects[] = {
		TEXT("/Game/GameAssets/SeasonAtlas/NS_FrostShot.NS_FrostShot"),
		TEXT("/Game/GameAssets/SeasonAtlas/NS_PlayerSpell.NS_PlayerSpell")
	};

	bool RequestIfPending(UObject* Object)
	{
		UNiagaraSystem* System = Cast<UNiagaraSystem>(Object);
		if (!IsValid(System) || System->HasAnyFlags(RF_NeedLoad | RF_NeedPostLoad | RF_NeedPostLoadSubobjects))
		{
			return false;
		}

#if WITH_EDITOR
		if (!System->NeedsRequestCompile() || System->HasActiveCompilations()) return false;
		// Niagara polls active jobs on world tick. Never wait, force a recompile
		// or activate a component to get an effect ready.
		System->RequestCompile(false);
#else
		// Cooked effects already have scripts. The engine deduplicates asset PSO requests
		// and ignores these on platforms without PSO precaching.
		System->PrecacheAssetPSOs();
#endif
		return true;
	}
}

void URogueCombatPoolSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (!InWorld.IsGameWorld() || InWorld.GetNetMode() == NM_DedicatedServer || IsRunningCommandlet()
		|| !FApp::CanEverRender() || !UGameplayStatics::GetCurrentLevelName(&InWorld, true).StartsWith(TEXT("Battle_")))
	{
		return;
	}

	// Runs before actor BeginPlay (including pool creation), once per combat world.
	const double Start = FPlatformTime::Seconds();
	int32 Requests = 0;
	for (const TCHAR* Path : RogueNiagaraWarmup::ResidentEffects)
	{
		Requests += RogueNiagaraWarmup::RequestIfPending(FSoftObjectPath(Path).ResolveObject());
	}
	TArray<FSoftObjectPath> Missing;
	for (const TCHAR* Path : RogueNiagaraWarmup::BlueprintEffects)
	{
		const FSoftObjectPath Asset(Path);
		if (UObject* Object = Asset.ResolveObject())
		{
			Requests += RogueNiagaraWarmup::RequestIfPending(Object);
		}
		else
		{
			Missing.Add(Asset);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[RogueNiagaraWarmup] Requested=%d AsyncLoads=%d SubmitMs=%.2f"),
		Requests, Missing.Num(), (FPlatformTime::Seconds() - Start) * 1000.0);
	if (!Missing.IsEmpty() && UAssetManager::IsInitialized())
	{
		NiagaraWarmupHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Missing),
			FStreamableDelegate::CreateWeakLambda(this, [this]()
			{
				if (!NiagaraWarmupHandle || !GetWorld() || GetWorld()->bIsTearingDown) return;
				NiagaraWarmupHandle->ForEachLoadedAsset([](UObject* Object)
				{
					RogueNiagaraWarmup::RequestIfPending(Object);
				});
			}));
	}
}

void URogueCombatPoolSubsystem::Deinitialize()
{
	if (NiagaraWarmupHandle)
	{
		NiagaraWarmupHandle->CancelHandle();
		NiagaraWarmupHandle.Reset();
	}
	Super::Deinitialize();
}
