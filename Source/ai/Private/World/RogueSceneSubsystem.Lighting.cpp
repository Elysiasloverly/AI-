#include "World/RogueSceneSubsystem.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkinnedMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/RogueGameBalanceAsset.h"
#include "Framework/RogueGameState.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"
#include "TimerManager.h"

namespace RogueBattleLighting
{
	constexpr int32 PlayerStencil = 101;
	constexpr int32 EnemyStencil = 102;
	constexpr float Interval = 0.1f;
	constexpr TCHAR MaterialPath[] = TEXT("/Game/GameAssets/Lighting/M_BattleCel.M_BattleCel");

	// Projection styles used by BattleCel.hlsl. New battle themes default to the shrine canopy.
	float ProjectionForMap(const FString& Package)
	{
		if (Package == TEXT("/Game/Map/Day/Battle_SakuraShrine_Hanami_Day")) return 5.f;
		if (Package.Contains(TEXT("Battle_Forest_"))) return 1.f;
		if (Package.Contains(TEXT("Battle_MoonBamboo_"))) return 2.f;
		if (Package.Contains(TEXT("Battle_ScarletClock_"))) return 3.f;
		if (Package.Contains(TEXT("Battle_MistyIceLake_"))) return 4.f;
		return 0.f;
	}

#if !UE_BUILD_SHIPPING
	static TAutoConsoleVariable<int32> Preview(TEXT("Rogue.BattleLight"), -1,
		TEXT("Local lighting only: -1 auto, 0 daylight, 1 moonlight, 2 sunset."), ECVF_Cheat);
#endif

	// Stage travel keeps the absolute wave counter. Match the server's clamped stage length.
	float DuskForWave(int32 Wave, int32 WavesPerStage)
	{
		const int32 Count = FMath::Clamp(WavesPerStage, 1, 99);
		if (Count == 1 || Wave <= 0) return 0.f;
		const int32 WithinStage = 1 + (Wave - 1) % Count;
		const int32 FadeWaves = FMath::DivideAndRoundUp(Count, 4);
		return FMath::Clamp(float(WithinStage - (Count - FadeWaves)) / FadeWaves, 0.f, 1.f);
	}

	// Shared world-space pattern for every camera. Do not sample the local player's position.
	FVector LightingOrigin(UWorld& World)
	{
		FVector Sum = FVector::ZeroVector;
		int32 Count = 0;
		for (TActorIterator<APlayerStart> It(&World); It; ++It)
		{
			if (It->HasAnyFlags(RF_Transient)) continue;
			Sum += It->GetActorLocation();
			++Count;
		}
		return Count ? Sum / Count : FVector::ZeroVector;
	}
}

void URogueSceneSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (BattlePostProcess || !InWorld.IsGameWorld() || InWorld.GetNetMode() == NM_DedicatedServer ||
		!FApp::CanEverRender() || InWorld.GetFeatureLevel() < ERHIFeatureLevel::SM5) return;

	const FString Package = FPackageName::GetLongPackagePath(InWorld.GetOutermost()->GetName())
		/ UGameplayStatics::GetCurrentLevelName(&InWorld, true);
	if (!Package.StartsWith(TEXT("/Game/Map/Day/Battle_")) && !Package.StartsWith(TEXT("/Game/Map/Night/Battle_"))) return;
	bNightMap = Package.StartsWith(TEXT("/Game/Map/Night/"));
	if (const auto* Balance = URogueGameBalanceAsset::GetDefaultGameBalance())
	{
		StageWaves = Balance->BattleStage.WavesPerStage;
	}

	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, RogueBattleLighting::MaterialPath);
	if (!Material)
	{
		UE_LOG(LogTemp, Error, TEXT("[BattleLight] Missing %s. Keeping map lights."), RogueBattleLighting::MaterialPath);
		return;
	}

	BattleMaterial = UMaterialInstanceDynamic::Create(Material, this);
	BattleMaterial->SetScalarParameterValue(TEXT("Projection"), RogueBattleLighting::ProjectionForMap(Package));
	const FVector Origin = RogueBattleLighting::LightingOrigin(InWorld);
	BattleMaterial->SetVectorParameterValue(TEXT("Anchor"), FLinearColor(Origin.X, Origin.Y, Origin.Z));
	for (TActorIterator<ADirectionalLight> It(&InWorld); It; ++It)
	{
		UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(It->GetLightComponent());
		if (Light && Light->IsVisible() && !It->IsHidden())
		{
			KeyLight = Light;
			Light->SetMobility(EComponentMobility::Movable);
			break;
		}
	}

	// A local unbound component covers every player camera and survives pawn changes.
	// Runtime only: no replicated actor, no level modification, no replacement of camera effects.
	BattlePostProcess = NewObject<UPostProcessComponent>(InWorld.GetWorldSettings(), NAME_None, RF_Transient);
	BattlePostProcess->bUnbound = true;
	BattlePostProcess->Priority = 40.f;
	BattlePostProcess->Settings.WeightedBlendables.Array.Emplace(1.f, BattleMaterial.Get());
	UpdateBattleLighting();
	BattlePostProcess->RegisterComponent();
	InWorld.GetTimerManager().SetTimer(LightingTimer, this, &URogueSceneSubsystem::UpdateBattleLighting,
		RogueBattleLighting::Interval, true);
	UE_LOG(LogTemp, Log, TEXT("[BattleLight] %s origin=%s night=%d stage=%d key=%d"),
		*Package, *Origin.ToCompactString(), bNightMap, StageWaves, KeyLight.IsValid());
}

void URogueSceneSubsystem::UpdateBattleLighting()
{
	if (!BattleMaterial) return;
	int32 Override = -1;
#if !UE_BUILD_SHIPPING
	Override = FMath::Clamp(RogueBattleLighting::Preview.GetValueOnGameThread(), -1, 2);
#endif
	const bool bMoon = Override < 0 ? bNightMap : Override == 1;
	const auto* State = GetWorld()->GetGameState<ARogueGameState>();
	const float Target = Override >= 0 ? (Override == 2 ? 1.f : 0.f)
		: (bMoon || !State ? 0.f : RogueBattleLighting::DuskForWave(State->GetCurrentWave(), StageWaves));
	const int32 NextLook = bMoon ? 1 : 0;
	if (NextLook == ActiveLook && Dusk == Target) return;

	// A new day or leaving a forced sunset resets the preview immediately.
	Dusk = (Dusk < 0.f || Override >= 0 || ActiveLook != NextLook || Dusk > Target) ? Target
		: FMath::FInterpConstantTo(Dusk, Target, RogueBattleLighting::Interval, .08f);
	ActiveLook = NextLook;
	const FRotator Rotation = bMoon ? FRotator(-38., 187., 0.) : FRotator(-48.+24.*Dusk, 180.+90.*Dusk, 0.);
	const FVector TowardSun = -Rotation.Vector();
	if (auto* Light = KeyLight.Get())
	{
		const FLinearColor Day(1.f, .939f, .777f);
		const FLinearColor Evening(1.f, .64f, .33f);
		Light->SetWorldRotation(Rotation);
		Light->SetLightColor(bMoon ? FLinearColor(.49f, .68f, 1.f) : FMath::Lerp(Day, Evening, Dusk), false);
		Light->SetIntensity(bMoon ? .4f : FMath::Lerp(3.8f, 2.6f, Dusk));
	}
	BattleMaterial->SetScalarParameterValue(TEXT("Night"), float(NextLook));
	BattleMaterial->SetScalarParameterValue(TEXT("Dusk"), Dusk);
	BattleMaterial->SetVectorParameterValue(TEXT("SunDir"), FLinearColor(TowardSun.X, TowardSun.Y, TowardSun.Z));
}

void URogueSceneSubsystem::MarkBattleMeshes(AActor& Actor, bool bPlayer)
{
	if (Actor.GetNetMode() == NM_DedicatedServer || !FApp::CanEverRender()) return;
	const auto* Scene = Actor.GetWorld()->GetSubsystem<URogueSceneSubsystem>();
	if (!Scene || !Scene->BattleMaterial) return;

	// Called once on each peer after blueprint construction. Pool reuse retains the same components.
	TInlineComponentArray<UMeshComponent*> Meshes(&Actor);
	for (UMeshComponent* Part : Meshes)
	{
		if (Part->IsEditorOnly()) continue;
		if (const UStaticMeshComponent* Static = Cast<UStaticMeshComponent>(Part))
		{
			const UStaticMesh* Mesh = Static->GetStaticMesh();
			if (!Mesh || Mesh->GetOutermost()->GetName().StartsWith(TEXT("/Engine/BasicShapes/"))) continue;
		}
		else if (!Part->IsA<USkinnedMeshComponent>()) continue;
		Part->SetCustomDepthStencilValue(bPlayer ? RogueBattleLighting::PlayerStencil : RogueBattleLighting::EnemyStencil);
		Part->SetRenderCustomDepth(true);
	}
}

void URogueSceneSubsystem::OnWorldEndPlay(UWorld& InWorld)
{
	InWorld.GetTimerManager().ClearTimer(LightingTimer);
	if (IsValid(BattlePostProcess)) BattlePostProcess->DestroyComponent();
	BattlePostProcess = nullptr;
	BattleMaterial = nullptr;
	KeyLight.Reset();
	Dusk = -1.f;
	ActiveLook = INDEX_NONE;
	Super::OnWorldEndPlay(InWorld);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRogueBattleLightTiming, "Rogue.World.BattleLight.WaveTiming",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FRogueBattleLightTiming::RunTest(const FString&)
{
	using RogueBattleLighting::DuskForWave;
	TestEqual(TEXT("No snapshot"), DuskForWave(0,20), 0.f);
	TestEqual(TEXT("Daylight"), DuskForWave(15,20), 0.f);
	TestEqual(TEXT("First dusk wave"), DuskForWave(16,20), .2f);
	TestEqual(TEXT("Sunset"), DuskForWave(20,20), 1.f);
	TestEqual(TEXT("Return to day"), DuskForWave(41,20), 0.f);
	TestEqual(TEXT("Final boss wave"), DuskForWave(100,20), 1.f);
	TestEqual(TEXT("Short stage"), DuskForWave(6,7), .5f);
	TestEqual(TEXT("Guard corrupt lengths"), DuskForWave(1,0), 0.f);
	TestEqual(TEXT("Clock day"), RogueBattleLighting::ProjectionForMap(TEXT("/Game/Map/Day/Battle_ScarletClock_Day")), 3.f);
	TestEqual(TEXT("Lake night"), RogueBattleLighting::ProjectionForMap(TEXT("/Game/Map/Night/Battle_MistyIceLake_Night")), 4.f);
	TestEqual(TEXT("Hanami garden"), RogueBattleLighting::ProjectionForMap(TEXT("/Game/Map/Day/Battle_SakuraShrine_Hanami_Day")), 5.f);
	TestEqual(TEXT("Original shrine"), RogueBattleLighting::ProjectionForMap(TEXT("/Game/Map/Day/Battle_SakuraShrine_Day")), 0.f);
	TestEqual(TEXT("Canopy fallback"), RogueBattleLighting::ProjectionForMap(TEXT("Battle_New_Day")), 0.f);
	return true;
}
#endif
