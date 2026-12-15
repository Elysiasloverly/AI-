#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Combat/Targeting/RogueEnemyTrackerSubsystem.h"
#include "Combat/Projectiles/RogueProjectile.h"
#include "Combat/Visuals/RogueCombatAccentEffect.h"
#include "Combat/Weapons/RogueWeaponBase.h"
#include "Enemies/RogueEnemy.h"
#include "Enemies/Spawning/RogueSpawnSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/RogueGameMode.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Player/RogueCharacter.h"

namespace RogueSpellPreview
{
// Standalone PIE only. Use a disposable session, no changes to the weapon table or equipment saves.
static void Run(const TArray<FString>& Args, UWorld* World)
{
    if (!World || World->WorldType != EWorldType::PIE || World->GetNetMode() != NM_Standalone ||
        !World->GetAuthGameMode<ARogueGameMode>() || !World->GetFirstPlayerController() || Args.IsEmpty()) return;
    auto* Player = Cast<ARogueCharacter>(World->GetFirstPlayerController()->GetPawn());
    if (!Player || Player->GetWeapons().IsEmpty()) return;
    const bool bMix = Args[0] == TEXT("All");
    auto Enabled = [&](const ARogueWeaponBase& Weapon)
    {
        return bMix || StaticEnum<ERogueUpgradeType>()->GetNameStringByValue(int64(Weapon.GetCountUpgradeType())) == Args[0] + TEXT("Count");
    };
    bool bKnown = false;
    for (ARogueWeaponBase* W : Player->GetWeapons()) if (W && Enabled(*W)) bKnown = true;
    if (!bKnown) return;
    UClass* EnemyClass = LoadClass<ARogueEnemy>(nullptr, TEXT("/Game/BP/Enemy/Assault/BP_EnemyAssault.BP_EnemyAssault_C"));
    if (!EnemyClass) return;
    World->GetAuthGameMode()->SetActorTickEnabled(false);
    World->GetSubsystem<URogueSpawnSubsystem>()->SetSpawningSuspended(true);
    for (TActorIterator<ARogueEnemy> E(World); E; ++E) E->DeactivateToPool();
    for (TActorIterator<ARogueProjectile> P(World); P; ++P) if (!P->IsAvailableInPool()) P->DeactivateToPool();
    for (TActorIterator<ARogueCombatAccentEffect> A(World); A; ++A) if (!A->IsAvailableInPool()) A->Deactivate();
    for (ARogueWeaponBase* W : Player->GetWeapons())
    {
        if (!W) continue;
        W->OnOwnerDied();
        auto& Config = W->GetConfig();
        Config.Count = Enabled(*W) ? (W->GetCountUpgradeType() == ERogueUpgradeType::ScytheCount ? 3 : 1) : 0;
        if (Args[0] == TEXT("Scythe") && W->GetCountUpgradeType() == ERogueUpgradeType::ScytheCount)
        {
            // Exercise both directions on the disposable PIE copy, including the one-blade silhouette.
            if (Args.Contains(TEXT("Reverse"))) Config.RotationSpeed = -FMath::Abs(Config.RotationSpeed);
            if (Args.Contains(TEXT("Solo"))) Config.Count = 1;
        }
        Config.MaxCount = Config.Count;
        if (Enabled(*W) && W->GetCountUpgradeType() == ERogueUpgradeType::LaserCount) Config.RefractionCount = 2;
        if (Enabled(*W) && W->GetCountUpgradeType() == ERogueUpgradeType::FrostBladeCount)
        {
            FRogueUpgradeOption Card;
            Card.Type = ERogueUpgradeType::FrostBladeWave;
            Card.Magnitude = 1;
            Player->ApplyUpgrade(Card);
            if (!bMix && (Args.Contains(TEXT("Fan")) || Args.Contains(TEXT("Pair"))))
            {
                Card.Type = ERogueUpgradeType::FrostBladeWaveCount;
                Card.Magnitude = Args.Contains(TEXT("Fan")) ? 2 : 1;
                Player->ApplyUpgrade(Card);
            }
        }
    }
    if (Args[0] == TEXT("Mortar") && Args.Num() > 1)
    {
        const int32 Count = FMath::Clamp(FCString::Atoi(*Args[1]), 0, 24);
        FRogueUpgradeOption Card;
        Card.Type = ERogueUpgradeType::MortarSplashCount;
        Card.Magnitude = 1.f;
        for (int32 Index = 0; Index < Count; ++Index) Player->ApplyUpgrade(Card);
    }
    const FVector Side = FRotator(0., -80., 0.).RotateVector(FVector::RightVector);
    const FVector Far = FVector::CrossProduct(Side, FVector::UpVector);
    const bool bClose = Args[0] == TEXT("Scythe") || Args[0] == TEXT("FrostBlade");
    const double D = bClose ? (Args[0] == TEXT("Scythe") ? 225. : 350.) : 845.;
    TArray<FVector2D> Spots = {{D,D*.18}};
    if (bMix || Args[0] == TEXT("Laser") || Args[0] == TEXT("Talisman"))
    {
        Spots.Add({730.,594.});
        Spots.Add({1140.,400.});
        if (bMix) { Spots.Add({-285.,45.}); Spots.Add({150.,-228.}); Spots.Add({-760.,525.}); }
    }
    for (const FVector2D& Spot : Spots)
    {
        const FVector Location = Player->GetActorLocation() + Side*Spot.X + Far*Spot.Y - FVector::UpVector*16.;
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        ARogueEnemy* Target = World->SpawnActor<ARogueEnemy>(EnemyClass, Location, (-Side).Rotation(), Params);
        if (!Target) continue;
        Target->ActivatePooledEnemy(nullptr, Location, (-Side).Rotation());
        FRogueEnemyProfile Profile;
        Profile.Health=100000; Profile.Speed=0; Profile.Damage=0; Profile.ExperienceReward=0;
        Target->InitializeEnemy(Profile);
        Target->SetActorTickEnabled(false);
        Target->GetCharacterMovement()->SetComponentTickEnabled(false);
        Target->GetAbilitySystemComponent()->CancelAllAbilities();
        World->GetSubsystem<URogueEnemyTrackerSubsystem>()->RegisterEnemy(Target);
    }
    UE_LOG(LogTemp, Display, TEXT("[SpellPreview] %s ready"), *Args[0]);
}
}
static FAutoConsoleCommandWithWorldAndArgs PlayerArtCommand(
    TEXT("Rogue.Test.PlayerArt"), TEXT("Standalone PIE only. Use a weapon row name or All. Scythe accepts Solo and Reverse. FrostBlade accepts Pair or Fan. Mortar accepts a splash count (0-24). Restart PIE after preview."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RogueSpellPreview::Run));
#endif
