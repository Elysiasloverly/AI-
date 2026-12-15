#include "World/RogueBattleScenery.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"

namespace RogueBattleScenery
{
	static TAutoConsoleVariable<int32> EnableInstancing(TEXT("Rogue.Scenery.Instancing"), 1,
		TEXT("Group identical static battle decorations at map startup. 0 uses the authored actors."));

	void BatchStaticProps(UWorld& World)
	{
		AWorldSettings* Owner = World.GetWorldSettings();
		if (!Owner || !EnableInstancing.GetValueOnGameThread()) return;

		// Only include the two authored decoration layers. The old environment mesh, water,
		// gameplay collision, attached shadow children and any hand-added meshes keep their own passes.
		static const FName Atlas(TEXT("Baka.SeasonAtlas"));
		static const FName Study(TEXT("Baka.Hanami.Prototype"));
		using FKey = TTuple<UStaticMesh*, UMaterialInterface*, int32, bool>;
		TMap<FKey,TArray<UStaticMeshComponent*>> Groups;
		for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
		{
			if (!(It->ActorHasTag(Atlas) || It->ActorHasTag(Study)) || It->IsHidden() || It->GetActorEnableCollision()) continue;
			UStaticMeshComponent* C = It->GetStaticMeshComponent();
			if (!C || C->Mobility != EComponentMobility::Static || !C->IsVisible() || C->bHiddenInGame ||
				C->GetCollisionEnabled() != ECollisionEnabled::NoCollision || C->bRenderCustomDepth ||
				!C->GetStaticMesh() || C->GetNumMaterials() != 1 || C->GetComponentTransform().GetDeterminant() <= 0.) continue;
			UMaterialInterface* Paint = C->GetMaterial(0);
			if (!Paint || !Paint->GetName().EndsWith(TEXT("Pigment"))) continue;
			Groups.FindOrAdd(FKey(C->GetStaticMesh(), Paint, FMath::RoundToInt(C->LDMaxDrawDistance),
				bool(C->CastShadow))).Add(C);
		}

		int32 Instances = 0, Batches = 0;
		for (const auto& Group : Groups)
		{
			const auto& Sources = Group.Value;
			if (Sources.Num() < 8) continue;
			UStaticMeshComponent* First = Sources[0];
			UMaterialInterface* Paint = First->GetMaterial(0);
			if (!Paint->CheckMaterialUsage_Concurrent(MATUSAGE_InstancedStaticMeshes)) continue;
			TArray<FTransform> Transforms;
			Transforms.Reserve(Sources.Num());
			for (UStaticMeshComponent* C : Sources) Transforms.Add(C->GetComponentTransform());

			// ISM uses per-instance view culling. Keep each layer's original distance limit
			// and all transforms in world space, including nonuniform scale and animated petals.
			UInstancedStaticMeshComponent* Batch = NewObject<UInstancedStaticMeshComponent>(Owner, NAME_None, RF_Transient);
			Batch->SetMobility(EComponentMobility::Static);
			Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Batch->SetGenerateOverlapEvents(false);
			Batch->SetCanEverAffectNavigation(false);
			Batch->SetStaticMesh(First->GetStaticMesh());
			Batch->SetMaterial(0, Paint);
			Batch->SetCastShadow(First->CastShadow);
			Batch->SetCullDistances(0, Group.Key.Get<2>());
			Batch->AddInstances(Transforms, false, true, false);
			Batch->RegisterComponent();
			if (!Batch->IsRegistered() || Batch->GetInstanceCount() != Sources.Num())
			{
				Batch->DestroyComponent();
				continue;
			}
			// Visibility changes must not propagate to separately authored shadow proxies.
			for (UStaticMeshComponent* C : Sources) C->SetVisibility(false, false);
			Instances += Sources.Num();
			++Batches;
		}
		UE_LOG(LogTemp, Log, TEXT("[BattleScenery] %d static props in %d instance groups"), Instances, Batches);
	}
}
