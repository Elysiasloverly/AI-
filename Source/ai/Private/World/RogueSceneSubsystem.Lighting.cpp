#include "World/RogueSceneSubsystem.h"
#include "World/RogueBattleScenery.h"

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
	constexpr float UpdateInterval = 1.f / 60.f;
	constexpr TCHAR MaterialPath[] = TEXT("/Game/GameAssets/Lighting/M_BattleCel.M_BattleCel");

	// Projection styles and palettes used by BattleCel.hlsl.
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

	// Signed progress between three baked directions. Hold the original moon
	// at the middle wave (both middle waves for even-length stages).
	float MoonForWave(int32 Wave, int32 WavesPerStage)
	{
		const int32 Count = FMath::Clamp(WavesPerStage, 1, 99);
		if (Wave <= 0 || Count == 1) return 0.f;
		const int32 Index = (Wave - 1) % Count;
		if (Count == 2) return Index == 0 ? -1.f : 1.f;
		const int32 Span = (Count - 1) / 2;
		if (Index < Span) return float(Index - Span) / Span;
		return float(FMath::Max(0, Index - (Count - 1 - Span))) / Span;
	}

	FRotator MoonRotation(float Arc)
	{
		// Match the directions baked from the night geometry in StaticLight/bake.py.
		return FRotator(-38. + FMath::Abs(Arc) * (Arc < 0.f ? 14. : 18.),
			187. + Arc * (Arc < 0.f ? 23. : 41.), 0.);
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
	RogueBattleScenery::BatchStaticProps(InWorld);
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
			// Keep the local colour cycle. Shadow directions are baked
			// from the static meshes and bound by the map's light function.
			if (Light->ComponentHasTag(TEXT("Baka.BakedSun")) && Light->LightFunctionMaterial)
			{
				BakedSun = UMaterialInstanceDynamic::Create(Light->LightFunctionMaterial, this);
				Light->SetLightFunctionMaterial(BakedSun);
				Light->SetCastShadows(false);
			}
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
	FTimerManagerTimerParameters TimerParams;
	TimerParams.bLoop = true;
	TimerParams.bMaxOncePerFrame = true;
	// UE expires timers strictly after their deadline. Offset the phase so an
	// exact 60 FPS step cannot coalesce two periods into one callback.
	TimerParams.FirstDelay = RogueBattleLighting::UpdateInterval * .5f;
	InWorld.GetTimerManager().SetTimer(LightingTimer, this, &URogueSceneSubsystem::UpdateBattleLighting,
		RogueBattleLighting::UpdateInterval, TimerParams);
	UE_LOG(LogTemp, Log, TEXT("[BattleLight] %s origin=%s night=%d stage=%d key=%d"),
		*Package, *Origin.ToCompactString(), bNightMap, StageWaves, KeyLight.IsValid());
}

void URogueSceneSubsystem::UpdateBattleLighting()
{
	if (!BattleMaterial) return;
	// Advance by elapsed game time even if a slow frame spans several timer periods.
	// Sample before the idle return so a new wave never inherits the time spent waiting.
	const double Now = GetWorld()->GetTimeSeconds();
	const float Elapsed = static_cast<float>(FMath::Max(0.0, Now - LastLightingTime));
	LastLightingTime = Now;
	int32 Override = -1;
#if !UE_BUILD_SHIPPING
	Override = FMath::Clamp(RogueBattleLighting::Preview.GetValueOnGameThread(), -1, 2);
#endif
	const bool bMoon = Override < 0 ? bNightMap : Override == 1;
	const auto* State = GetWorld()->GetGameState<ARogueGameState>();
	const float Target = Override >= 0 ? (Override == 2 ? 1.f : 0.f)
		: (bMoon || !State ? 0.f : RogueBattleLighting::DuskForWave(State->GetCurrentWave(), StageWaves));
	const int32 NextLook = bMoon ? 1 : 0;
	const int32 NightWave = bMoon && Override < 0 && State ? State->GetCurrentWave() : 0;
	const float MoonTarget = RogueBattleLighting::MoonForWave(NightWave, StageWaves);
	const bool bJoiningNight = LastNightWave <= 0 || NightWave < LastNightWave;
	LastNightWave = NightWave;
	if (NextLook == ActiveLook && Dusk == Target && NightArc == MoonTarget) return;

	// A new day or leaving a forced sunset resets the preview immediately.
	Dusk = (Dusk < 0.f || Override >= 0 || ActiveLook != NextLook || Dusk > Target) ? Target
		: FMath::FInterpConstantTo(Dusk, Target, Elapsed, .08f);
	// Join mid-stage at the replicated wave. Blend subsequent advances locally.
	NightArc = (bJoiningNight || Override >= 0 || !bMoon) ? MoonTarget
		: FMath::FInterpConstantTo(NightArc, MoonTarget, Elapsed, .04f);
	ActiveLook = NextLook;
	const FRotator Rotation = bMoon ? RogueBattleLighting::MoonRotation(NightArc) : FRotator(-48.+24.*Dusk, 180.+90.*Dusk, 0.);
	const FVector TowardSun = -Rotation.Vector();
	if (auto* Light = KeyLight.Get())
	{
		const FLinearColor Day(1.f, .939f, .777f);
		const FLinearColor Evening(1.f, .64f, .33f);
		Light->SetWorldRotation(Rotation);
		if (bMoon)
		{
			const float Rise = FMath::Max(-NightArc, 0.f);
			const float Dawn = FMath::SmoothStep(.38f, 1.f, NightArc);
			const FLinearColor Moon = FMath::Lerp(FLinearColor(.49f,.68f,1.f), FLinearColor(.78f,.59f,1.f), Rise);
			Light->SetLightColor(FMath::Lerp(Moon, FLinearColor(1.f,.792f,.678f), Dawn), false);
			Light->SetIntensity(.4f + .09f * Rise + .49f * Dawn);
		}
		else
		{
			Light->SetLightColor(FMath::Lerp(Day, Evening, Dusk), false);
			Light->SetIntensity(FMath::Lerp(3.8f, 2.6f, Dusk));
		}
	}
	BattleMaterial->SetScalarParameterValue(TEXT("Night"), float(NextLook));
	BattleMaterial->SetScalarParameterValue(TEXT("Dusk"), Dusk);
	BattleMaterial->SetVectorParameterValue(TEXT("SunDir"), FLinearColor(TowardSun.X, TowardSun.Y, TowardSun.Z));
	if (BakedSun)
	{
		BakedSun->SetScalarParameterValue(TEXT("Moonlight"), float(NextLook));
		BakedSun->SetScalarParameterValue(TEXT("Twilight"), Dusk);
		if (bNightMap) BakedSun->SetScalarParameterValue(TEXT("NightArc"), NightArc);
	}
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
	BakedSun = nullptr;
	KeyLight.Reset();
	LastLightingTime = 0.;
	Dusk = -1.f;
	NightArc = 0.f;
	LastNightWave = 0;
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
	using RogueBattleLighting::MoonForWave;
	TestEqual(TEXT("Waiting for state"), MoonForWave(0,20), 0.f);
	TestEqual(TEXT("Moonrise"), MoonForWave(21,20), -1.f);
	TestEqual(TEXT("Midnight starts"), MoonForWave(30,20), 0.f);
	TestEqual(TEXT("Midnight holds"), MoonForWave(31,20), 0.f);
	TestEqual(TEXT("Moonset"), MoonForWave(40,20), 1.f);
	TestEqual(TEXT("Short night"), MoonForWave(5,3), 0.f);
	TestEqual(TEXT("Two waves"), MoonForWave(4,2), 1.f);
	TestEqual(TEXT("Only one wave"), MoonForWave(10,1), 0.f);
	TestEqual(TEXT("Invalid stage length"), MoonForWave(21,0), 0.f);
	for (int32 Wave = 21; Wave <= 40; ++Wave)
	{
		TestEqual(TEXT("Both nights share the same arc"), MoonForWave(Wave,20), MoonForWave(Wave+40,20));
		if (Wave > 21) TestTrue(TEXT("Moon moves forward"), MoonForWave(Wave,20) >= MoonForWave(Wave-1,20));
	}
	TestTrue(TEXT("Midnight matches the original"), RogueBattleLighting::MoonRotation(0.f).Equals(FRotator(-38.,187.,0.)));
	TestTrue(TEXT("Moonrise matches the bake"), RogueBattleLighting::MoonRotation(-1.f).Equals(FRotator(-24.,164.,0.)));
	TestTrue(TEXT("Moonset matches the bake"), RogueBattleLighting::MoonRotation(1.f).Equals(FRotator(-20.,228.,0.)));
	TestEqual(TEXT("Clock day"), RogueBattleLighting::ProjectionForMap(TEXT("/Game/Map/Day/Battle_ScarletClock_Day")), 3.f);
	TestEqual(TEXT("Lake night"), RogueBattleLighting::ProjectionForMap(TEXT("/Game/Map/Night/Battle_MistyIceLake_Night")), 4.f);
	TestEqual(TEXT("Hanami garden"), RogueBattleLighting::ProjectionForMap(TEXT("/Game/Map/Day/Battle_SakuraShrine_Hanami_Day")), 5.f);
	TestEqual(TEXT("Original shrine"), RogueBattleLighting::ProjectionForMap(TEXT("/Game/Map/Day/Battle_SakuraShrine_Day")), 0.f);
	TestEqual(TEXT("Canopy fallback"), RogueBattleLighting::ProjectionForMap(TEXT("Battle_New_Day")), 0.f);
	return true;
}
#endif
