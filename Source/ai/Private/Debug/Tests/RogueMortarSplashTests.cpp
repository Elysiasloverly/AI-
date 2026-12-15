#if WITH_DEV_AUTOMATION_TESTS

#include "RogueTestWorld.h"
#include "Combat/Projectiles/RogueMortarProjectile.h"
#include "Combat/Targeting/RogueEnemyTrackerSubsystem.h"
#include "Enemies/RogueEnemy.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRogueMortarSplashTest,
	"Rogue.Gameplay.MortarSplash.RadialDamageAndPoolReuse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FRogueMortarSplashTest::RunTest(const FString&)
{
	FTestWorldWrapper Fixture;
	UWorld* World = nullptr;
	if (!RogueTestWorld::Begin(Fixture, World)) return false;
	AActor* Owner = World->SpawnActor<AActor>();
	UClass* ProjectileClass = LoadClass<ARogueMortarProjectile>(nullptr,
		TEXT("/Game/BP/Projectiles/BP_RogueMortarProjectile.BP_RogueMortarProjectile_C"));
	if (!TestNotNull(TEXT("The current frost pearl blueprint loads"), ProjectileClass)) return false;
	ARogueMortarProjectile* Pearl = World->SpawnActor<ARogueMortarProjectile>(ProjectileClass);
	if (!TestNotNull(TEXT("The frost pearl spawns"), Pearl)) return false;
	auto* Movement = Pearl->FindComponentByClass<UProjectileMovementComponent>();
	if (!TestNotNull(TEXT("The frost pearl has projectile movement"), Movement)) return false;

	const FVector Center(10000., 0., 300.);
	auto EnemyAt = [World, Center](FVector Offset)
	{
		const FVector Location = Center + Offset;
		ARogueEnemy* Enemy = World->SpawnActor<ARogueEnemy>(Location, FRotator::ZeroRotator);
		Enemy->ActivatePooledEnemy(nullptr, Location, FRotator::ZeroRotator);
		FRogueEnemyProfile Profile;
		Profile.Health = 5000.f;
		Enemy->InitializeEnemy(Profile);
		Enemy->SetActorEnableCollision(false);
		Enemy->SetActorTickEnabled(false);
		World->GetSubsystem<URogueEnemyTrackerSubsystem>()->RegisterEnemy(Enemy);
		return Enemy;
	};
	TArray<ARogueEnemy*> Ring;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		Ring.Add(EnemyAt(FVector(400., 0., 0.).RotateAngleAxis(90. * Index, FVector::UpVector)));
	}
	ARogueEnemy* Middle = EnemyAt(FVector::ZeroVector);
	ARogueEnemy* Beyond = EnemyAt(FVector(601., 0., 0.));
	auto Launch = [Owner, Pearl, Center](int32 Count, float Damage)
	{
		Pearl->ActivatePooledMortar(Owner, nullptr, Center - FVector(700., 0., 100.), Center, Damage,
			400.f, 760.f, FRogueProjectileCombatSettings(18.f), FRogueMortarFlightSettings(), Count);
		Pearl->SetActorLocation(Center);
	};

	for (const int32 Count : { 4, 1, 2, 0 })
	{
		Launch(Count, 100.f);
		Movement->StopSimulating(FHitResult());
		TestEqual(TEXT("Only a real splash retains the parent for the second flight"),
			Pearl->IsAvailableInPool(), Count == 0);
		const float CenterAfterImpact = Middle->GetCurrentHealth();
		TArray<float> AfterImpact;
		for (ARogueEnemy* Enemy : Ring) AfterImpact.Add(Enemy->GetCurrentHealth());
		Pearl->Tick(.25f);
		for (int32 Index = 0; Index < Ring.Num(); ++Index)
		{
			TestEqual(TEXT("No splash damage in midair"), Ring[Index]->GetCurrentHealth(), AfterImpact[Index]);
		}
		Pearl->Tick(.26f);
		TestTrue(TEXT("Child impacts never split again"), Pearl->IsAvailableInPool());
		Pearl->Tick(.6f);
		for (int32 Index = 0; Index < Ring.Num(); ++Index)
		{
			const bool bHit = Count == 4 || (Count == 2 && Index % 2 == 0) || (Count == 1 && Index == 0);
			TestTrue(TEXT("Each equally spaced landing deals half damage once"),
				FMath::IsNearlyEqual(AfterImpact[Index] - Ring[Index]->GetCurrentHealth(), bHit ? 50.f : 0.f, .01f));
		}
		TestEqual(TEXT("No second hit at the parent center"), Middle->GetCurrentHealth(), CenterAfterImpact);
		TestEqual(TEXT("Child radius ends at half the parent radius"), Beyond->GetCurrentHealth(), 5000.f);
	}

	const float Before = Ring[0]->GetCurrentHealth();
	Launch(4, 0.f);
	Movement->StopSimulating(FHitResult());
	TestFalse(TEXT("Cosmetic projectiles still show the splash"), Pearl->IsAvailableInPool());
	Pearl->Tick(.6f);
	TestEqual(TEXT("A cosmetic splash deals no damage"), Ring[0]->GetCurrentHealth(), Before);
	Launch(4, 100.f);
	Pearl->Tick(31.f);
	TestTrue(TEXT("Flight expiry without impact cancels the splash"), Pearl->IsAvailableInPool());
	TestEqual(TEXT("Expired flight deals no damage"), Ring[0]->GetCurrentHealth(), Before);
	return true;
}

#endif
