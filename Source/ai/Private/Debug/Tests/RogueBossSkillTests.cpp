#if WITH_DEV_AUTOMATION_TESTS
#include "Enemies/Components/RogueBossSkillComponent.h"
#include "AbilitySystem/Abilities/RogueBossSkillAbility.h"
#include "AbilitySystem/RogueAbilitySystemLibrary.h"
#include "AbilitySystem/RogueGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/RogueAttributeSet.h"
#include "Enemies/RogueEnemy.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/RogueGameMode.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/AutomationTest.h"
#include "Player/RogueCharacter.h"
#include "Player/RoguePlayerController.h"
#include "Player/RoguePlayerState.h"
#include "Progression/Meta/RogueProgressionSaveGame.h"
#include "Combat/Weapons/RogueWeaponBase.h"
#include "Combat/Projectiles/RogueBossAttackActor.h"
#include "Combat/Projectiles/RogueBossAstralBarrage.h"
#include "Combat/Projectiles/RogueBossVoidPrison.h"
#include "Components/CapsuleComponent.h"
#include "RogueTestWorld.h"
#include "Combat/Visuals/RogueCombatFocusSubsystem.h"
#include "World/RogueArenaBoundary.h"
#include "Tests/AutomationCommon.h"
#include "UObject/UnrealType.h"

namespace RogueBossSkillTests
{
    constexpr auto Flags=EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter;
    struct FFixture
    {
        FTestConsoleVariable SelfTest{TEXT("Rogue.SelfTest.WeaponUpgradeChain")};
        FTestConsoleVariable Stress{TEXT("Rogue.SelfTest.EnemyStress")};
        FTestWorldWrapper Scope; UWorld* World=nullptr; ARogueCharacter* Player=nullptr; UDataTable* Skills=nullptr;
        bool Init(FRogueBossSkillRow Row)
        {
            SelfTest.Set(TEXT("0")); Stress.Set(TEXT("0"));
            if (!Scope.CreateTestWorld(EWorldType::Game)) return false;
            World=Scope.GetTestWorld();World->GetWorldSettings()->DefaultGameMode=ARogueGameMode::StaticClass();
            if (!Scope.BeginPlayInTestWorld()) return false;
            World->GetAuthGameMode()->SetActorTickEnabled(false);
            auto* PC=World->SpawnActor<ARoguePlayerController>();
            PC->SetAsLocalPlayerController();
            const FTransform Transform(FVector(600,0,200));
            Player=World->SpawnActorDeferred<ARogueCharacter>(ARogueCharacter::StaticClass(),Transform,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
            auto* Weapons=NewObject<UDataTable>(World); Weapons->RowStruct=FRogueWeaponTableRow::StaticStruct();
            FindFProperty<FObjectProperty>(ARogueCharacter::StaticClass(),TEXT("WeaponDataTable"))->SetObjectPropertyValue_InContainer(Player,Weapons);
            Player->AutoPossessPlayer=EAutoReceiveInput::Disabled;Player->FinishSpawning(Transform);
            PC->GetPlayerState<ARoguePlayerState>()->SetProgressionSnapshotForRun(FRogueProgressionSnapshot());
            PC->Possess(Player);Player->SetActorTickEnabled(false);Player->SetActorEnableCollision(false);
            Player->GetCharacterMovement()->SetComponentTickEnabled(false);Player->GetAbilitySystemComponent()->CancelAllAbilities();
            Skills=NewObject<UDataTable>(World);Skills->RowStruct=FRogueBossSkillRow::StaticStruct();
            Row.AbilityClass=URogueBossSkillAbility::StaticClass();Row.InitialDelay=0;
            Skills->AddRow(TEXT("First"),Row);Skills->AddRow(TEXT("Second"),Row);
            return true;
        }
        ARogueEnemy* Enemy(bool Boss=true,ERogueEnemyType Type=ERogueEnemyType::Rifleman)
        {
            FActorSpawnParameters P;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            auto* E=World->SpawnActor<ARogueEnemy>(ARogueEnemy::StaticClass(),FVector(0,0,200),FRotator::ZeroRotator,P);
            E->BossSkills->bAutoUseSkills=false;
            for (FName Name:{FName(TEXT("First")),FName(TEXT("Second"))})
            { FDataTableRowHandle H;H.DataTable=Skills;H.RowName=Name;E->BossSkills->SkillSlots.Add(H); }
            E->ActivatePooledEnemy(nullptr,FVector(0,0,200),FRotator::ZeroRotator);
            InitEnemy(E,Boss,Type);return E;
        }
        void InitEnemy(ARogueEnemy* E,bool Boss,ERogueEnemyType Type=ERogueEnemyType::Rifleman)
        {
            FRogueEnemyProfile P;P.bIsBoss=Boss;P.EnemyType=Type;P.Health=1000;P.Damage=10;P.Speed=200;
            E->InitializeEnemy(P);E->SetActorTickEnabled(false);E->SetActorEnableCollision(false);
            E->GetCharacterMovement()->SetComponentTickEnabled(false);
        }
        void Step(float Seconds) { for (int32 I=0;I<FMath::CeilToInt(Seconds/.01f);++I) Scope.TickTestWorld(.01f); }
    };
}

struct FRogueAstralBarrageTestAccess
{
    static const FRogueAstralBarrageState& State(const ARogueBossAstralBarrage& Actor) { return Actor.State; }
    static int32 Resolved(const ARogueBossAstralBarrage& Actor) { return Actor.ResolvedCount; }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossAstralBarrageTest, "Rogue.Gameplay.BossSkills.AstralBarrage.SixteenWarnedStrikes",
    RogueBossSkillTests::Flags)
bool FBossAstralBarrageTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;
    FFixture F;
    if (!F.Init(FRogueBossSkillRow())) return false;
    auto* Catalog = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/Enemies/DT_BossSkills.DT_BossSkills"));
    const auto* Definition = Catalog ? Catalog->FindRow<FRogueBossSkillRow>(TEXT("AstralBarrage"), TEXT("Astral test")) : nullptr;
    if (!TestNotNull(TEXT("The shipped catalog includes Astral Barrage"), Definition)) return false;

    auto Row = *Definition;
    Row.InitialDelay = 0.f;
    Row.Attack.AstralOrbCount = FRogueBossAttackSettings::DefaultAstralOrbCount;
    F.Skills->AddRow(TEXT("First"), Row);
    RogueTestWorld::StaticBox(F.World, FVector(0, 0, 100), FVector(2100, 2100, 10),
        FRotator::ZeroRotator, ECollisionEnabled::QueryOnly);
    auto* Boss = F.Enemy();
    auto* Skills = Boss->BossSkills.Get();
    auto* ASC = F.Player->GetAbilitySystemComponent();
    ASC->SetNumericAttributeBase(URogueAttributeSet::GetMaxHealthAttribute(), 1000.f);
    ASC->SetNumericAttributeBase(URogueAttributeSet::GetHealthAttribute(), 1000.f);
    ASC->SetNumericAttributeBase(URogueAttributeSet::GetArmorAttribute(), 0.f);
    const auto Health = [&] { return ASC->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute()); };
    const float InitialHealth = Health();
    const FTransform Start = F.Player->GetActorTransform();
    if (!TestTrue(TEXT("Real GAS slot starts the sequence"), Skills->TryStartSkill(0))) return false;

    TActorIterator<ARogueBossAstralBarrage> Actors(F.World);
    auto* Barrage = Actors ? *Actors : nullptr;
    if (!TestNotNull(TEXT("The barrage begins during charge"), Barrage)) return false;
    const auto& State = FRogueAstralBarrageTestAccess::State(*Barrage);
    F.Step(Row.ChargeSeconds + .6f);
    TestEqual(TEXT("All sixteen orbit before the first shot"), State.Strikes.Num(), 0);
    F.Step(.19f);
    if (!TestEqual(TEXT("The first warning opens on its own"), State.Strikes.Num(), 1)) return false;
    const FVector FirstGround = State.Strikes[0].Ground;
    F.Player->SetActorLocation(Start.GetLocation() + FVector(0, 530, 0));
    TestTrue(TEXT("The warning stays at the committed position"), FirstGround.Equals(FVector(600, 0, 110), 2.f));
    F.Step(.83f);
    TestEqual(TEXT("Leaving the first warned zone avoids the damage"), Health(), InitialHealth);
    TestEqual(TEXT("The first shot resolves just once"), FRogueAstralBarrageTestAccess::Resolved(*Barrage), 1);

    const int32 OrbCount = Row.Attack.AstralOrbCount;
    for (int32 Step = 0; Step < 570 && FRogueAstralBarrageTestAccess::Resolved(*Barrage) < OrbCount; ++Step)
        F.Step(.01f);
    TestEqual(TEXT("Every orb chose a ground location"), State.Strikes.Num(), OrbCount);
    TestEqual(TEXT("Every orb resolved"), FRogueAstralBarrageTestAccess::Resolved(*Barrage), OrbCount);
    TestTrue(TEXT("Staying inside later warned circles takes damage"), Health() < InitialHealth);
    for (int32 Index = 0; Index < State.Strikes.Num(); ++Index)
    {
        const auto& Strike = State.Strikes[Index];
        TestNearlyEqual(TEXT("Every impact grants the configured warning window"), Strike.ImpactAt - Strike.WarningAt,
            Row.Attack.WarningSeconds, .02f);
        TestTrue(TEXT("The ground warns before the orb takes flight"), Strike.WarningAt < Strike.LaunchAt);
        if (Index > 0) TestTrue(TEXT("Orbs launch and land in order"), Strike.ImpactAt > State.Strikes[Index - 1].ImpactAt);
    }
    Skills->CancelCurrentSkill();
    TestTrue(TEXT("Ending the skill retires the cosmetic actor"), Barrage->IsActorBeingDestroyed());

    F.InitEnemy(Boss, true);
    if (!TestTrue(TEXT("A fresh execution can start"), Skills->TryStartSkill(0))) return false;
    F.Step(Row.ChargeSeconds + .8f);
    Skills->CancelCurrentSkill();
    const float OnCancel = Health();
    F.Step(1.15f);
    TestEqual(TEXT("Cancelling an armed shot prevents its pending hit"), Health(), OnCancel);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossAstralBarrageCustomCountTest, "Rogue.Gameplay.BossSkills.AstralBarrage.CustomOrbCount",
    RogueBossSkillTests::Flags)
bool FBossAstralBarrageCustomCountTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;
    const auto* Catalog = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/Enemies/DT_BossSkills.DT_BossSkills"));
    const auto* Definition = Catalog ? Catalog->FindRow<FRogueBossSkillRow>(TEXT("AstralBarrage"), TEXT("Astral count test")) : nullptr;
    if (!TestNotNull(TEXT("The shipped Astral Barrage row exists"), Definition)) return false;

    for (const int32 Count : {1, FRogueBossAttackSettings::MaxAstralOrbCount})
    {
        FFixture F;
        if (!F.Init(FRogueBossSkillRow())) return false;
        auto Row = *Definition;
        Row.InitialDelay = 0.f;
        Row.ChargeSeconds = .5f;
        Row.DurationSeconds = .2f;
        Row.Attack.DamageScale = 0.f;
        Row.Attack.AstralOrbCount = Count;
        F.Skills->AddRow(TEXT("First"), Row);
        RogueTestWorld::StaticBox(F.World, FVector(0, 0, 100), FVector(2100, 2100, 10),
            FRotator::ZeroRotator, ECollisionEnabled::QueryOnly);
        auto* Skills = F.Enemy()->BossSkills.Get();
        if (!TestTrue(TEXT("The configured skill starts"), Skills->TryStartSkill(0))) return false;
        TActorIterator<ARogueBossAstralBarrage> Actors(F.World);
        auto* Barrage = Actors ? *Actors : nullptr;
        if (!TestNotNull(TEXT("The configured skill spawns its barrage"), Barrage)) return false;
        const auto& State = FRogueAstralBarrageTestAccess::State(*Barrage);
        TestEqual(TEXT("The shared presentation state carries the configured count"), State.OrbCount, Count);

        const float Deadline = Row.ChargeSeconds + ARogueBossAstralBarrage::GetMinimumCastDuration(Row);
        for (int32 Step = 0; Step < FMath::CeilToInt(Deadline / .01f) && IsValid(Barrage)
            && FRogueAstralBarrageTestAccess::Resolved(*Barrage) < Count; ++Step)
        {
            F.Step(.01f);
        }
        TestEqual(TEXT("The full configured volley was warned"), State.Strikes.Num(), Count);
        TestEqual(TEXT("A short authored duration still allows the last impact"), FRogueAstralBarrageTestAccess::Resolved(*Barrage), Count);
        F.Step(1.f);
        TestFalse(FString::Printf(TEXT("The %d-orb barrage has left the world"), Count),
            static_cast<bool>(TActorIterator<ARogueBossAstralBarrage>(F.World)));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossSlotsRoleTest,"Rogue.Gameplay.BossSkills.BossOnlyGrantAndIndependentOrdinaryAbilities",RogueBossSkillTests::Flags)
bool FBossSlotsRoleTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;FFixture F;if(!F.Init(FRogueBossSkillRow()))return false;
    auto* Normal=F.Enemy(false);auto* Boss=F.Enemy();auto* Healer=F.Enemy(true,ERogueEnemyType::AuraHealer);
    TestNull(TEXT("Normal enemy receives no Boss ability"),Normal->GetAbilitySystemComponent()->FindAbilitySpecFromClass(URogueBossSkillAbility::StaticClass()));
    TestFalse(TEXT("Normal enemy cannot activate a slot"),Normal->BossSkills->TryStartSkill(0));
    auto* Spec=Boss->GetAbilitySystemComponent()->FindAbilitySpecFromClass(URogueBossSkillAbility::StaticClass());
    if(!TestNotNull(TEXT("Boss receives its configured GAS skill"),Spec))return false;
    TestFalse(TEXT("Direct GAS activation cannot bypass coordinator eligibility"),Boss->GetAbilitySystemComponent()->TryActivateAbility(Spec->Handle));
    TestTrue(TEXT("Boss slot activates through coordinator"),Boss->BossSkills->TryStartSkill(0));
    TestTrue(TEXT("Charging suppresses ordinary attack entry"),Boss->AreNormalAttacksSuppressed());
    TestFalse(TEXT("Blueprint ordinary fire entry is blocked during exclusive skill"),Boss->ExecuteRangedAttack());
    TestTrue(TEXT("Movement is paused during the configured skill"),Boss->IsBossSkillBlockingMovement());
    TestTrue(TEXT("Healer Boss can receive skills independently of ordinary healer exclusions"),Healer->BossSkills->TryStartSkill(0));
    auto* Flyer=F.Enemy(true,ERogueEnemyType::SkyMoth);
    Flyer->SetActorTickEnabled(true);
    const FVector HoverPosition=Flyer->GetActorLocation();
    TestTrue(TEXT("Flying boss starts charging"),Flyer->BossSkills->TryStartSkill(0));
    F.Step(.24f);
    TestTrue(TEXT("Charging freezes flight bob and horizontal movement"),Flyer->GetActorLocation().Equals(HoverPosition,.1f));
    Boss->BossSkills->CancelCurrentSkill();
    TestFalse(TEXT("Cancellation releases ordinary attack gate"),Boss->AreNormalAttacksSuppressed());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossChargeBurstTest,"Rogue.Gameplay.BossSkills.ChargeBurstRecoveryAndPerSlotCooldown",RogueBossSkillTests::Flags)
bool FBossChargeBurstTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;FRogueBossSkillRow R;R.ChargeSeconds=.12f;R.DurationSeconds=.26f;R.PulseInterval=.1f;R.RecoverySeconds=.12f;R.Cooldown=.5f;
    FFixture F;if(!F.Init(R))return false;auto* E=F.Enemy();auto* C=E->BossSkills.Get();
    TestTrue(TEXT("Real GAS ability enters its charge"),C->TryStartSkill(0));
    TestFalse(TEXT("Second slot cannot interrupt an active cast"),C->TryStartSkill(1));
    F.Step(.08f);TestEqual(TEXT("No attack during warning"),C->GetSkillState().PulseIndex,0);
    F.Step(.07f);TestEqual(TEXT("First pulse after charge"),C->GetSkillState().PulseIndex,1);
    F.Step(.11f);TestEqual(TEXT("Second pulse is delayed"),C->GetSkillState().PulseIndex,2);
    F.Step(.11f);TestEqual(TEXT("Every configured pulse executes"),C->GetSkillState().PulseIndex,3);
    TestEqual(TEXT("The cast stays active after its third pulse until the deadline"),C->GetSkillState().Phase,ERogueBossSkillPhase::Firing);
    F.Step(.06f);
    TestEqual(TEXT("Duration expiry enters recovery"),C->GetSkillState().Phase,ERogueBossSkillPhase::Recovery);
    F.Step(.15f);TestFalse(TEXT("Recovery finishes the ability"),C->IsCasting());
    TestFalse(TEXT("Successful completion is distinguished from cancellation"),C->GetSkillState().bCancelled);
    TestTrue(TEXT("Cooldown starts after completion"),C->GetSkillCooldownRemaining(0)>.3f);
    TestFalse(TEXT("Used slot respects cooldown"),C->TryStartSkill(0));
    TestTrue(TEXT("Another slot has its own cooldown"),C->TryStartSkill(1));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossCancelLifecycleTest,"Rogue.Gameplay.BossSkills.CancelChargeAndBurstOnPoolReuseOrDeath",RogueBossSkillTests::Flags)
bool FBossCancelLifecycleTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;FRogueBossSkillRow R;R.ChargeSeconds=.15f;R.DurationSeconds=.8f;R.PulseInterval=.1f;
    FFixture F;if(!F.Init(R))return false;auto* E=F.Enemy();auto* C=E->BossSkills.Get();
    C->TryStartSkill(0);const int32 OldId=C->GetSkillState().CastId;
    E->DeactivateToPool();F.Step(.5f);
    TestFalse(TEXT("Pooling immediately ends charge"),C->IsCasting());
    TestEqual(TEXT("Cancelled charge never fires later"),C->GetSkillState().PulseIndex,0);
    E->ActivatePooledEnemy(nullptr,FVector(0,0,200),FRotator::ZeroRotator);F.InitEnemy(E,false);
    TestFalse(TEXT("A reused normal enemy has no Boss slots"),C->TryStartSkill(0));
    TestNull(TEXT("Old Boss GAS specs are removed"),E->GetAbilitySystemComponent()->FindAbilitySpecFromClass(URogueBossSkillAbility::StaticClass()));
    E->ActivatePooledEnemy(nullptr,FVector(0,0,200),FRotator::ZeroRotator);F.InitEnemy(E,true);
    C->TryStartSkill(0);F.Step(.18f);
    TestEqual(TEXT("New lifecycle starts a fresh burst"),C->GetSkillState().PulseIndex,1);
    TestTrue(TEXT("Cast identifiers distinguish pooled lifecycles"),C->GetSkillState().CastId>OldId);
    E->GetAbilitySystemComponent()->SetNumericAttributeBase(URogueAttributeSet::GetHealthAttribute(),0);
    F.Step(.5f);
    TestFalse(TEXT("Zero-health enemy cannot continue a sustained skill"),C->IsCasting());
    TestEqual(TEXT("Remaining shots are not emitted after death"),C->GetSkillState().PulseIndex,1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossHitchAndTargetTest,"Rogue.Gameplay.BossSkills.NoHitchCatchUpAndTargetLossCancellation",RogueBossSkillTests::Flags)
bool FBossHitchAndTargetTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;FRogueBossSkillRow R;R.ChargeSeconds=0;R.DurationSeconds=3.f;R.PulseInterval=.1f;
    FFixture F;if(!F.Init(R))return false;auto* E=F.Enemy();auto* C=E->BossSkills.Get();
    TestTrue(TEXT("Zero-charge sustained skill starts"),C->TryStartSkill(0));
    TestEqual(TEXT("First shot is immediate"),C->GetSkillState().PulseIndex,1);
    F.Step(.02f); // 将新建的 pending timer 转入运行中，再模拟一次长帧。
    F.Scope.TickTestWorld(1.f);
    TestEqual(TEXT("One long frame does not dump the remaining volley"),C->GetSkillState().PulseIndex,2);
    F.Player->GetAbilitySystemComponent()->SetNumericAttributeBase(URogueAttributeSet::GetHealthAttribute(),0);
    F.Step(.2f);TestFalse(TEXT("A dead or downed target cancels sustained fire"),C->IsCasting());
    TestEqual(TEXT("No later pulse targets a dead player"),C->GetSkillState().PulseIndex,2);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossOwnedResourceTest,"Rogue.Gameplay.BossSkills.ForcedStopCleansResourcesAndInstantSkillCompletes",RogueBossSkillTests::Flags)
bool FBossOwnedResourceTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;FFixture F;if(!F.Init(FRogueBossSkillRow()))return false;
    auto* E=F.Enemy();auto* C=E->BossSkills.Get();C->TryStartSkill(0);
    auto* Spec=E->GetAbilitySystemComponent()->FindAbilitySpecFromClass(URogueBossSkillAbility::StaticClass());
    auto* Ability=Spec?Cast<URogueBossSkillAbility>(Spec->GetPrimaryInstance()):nullptr;
    if(!TestNotNull(TEXT("Real GAS skill instance exists"),Ability))return false;
    auto* Area=F.World->SpawnActor<AActor>();Ability->TrackActorUntilSkillEnds(Area);
    Ability->SetCanBeCanceled(false);C->CancelCurrentSkill();
    TestFalse(TEXT("Lifecycle stop overrides ordinary uninterruptible setting"),C->IsCasting());
    TestTrue(TEXT("Owned sustained area is destroyed on stop"),Area->IsActorBeingDestroyed());
    F.Step(.3f);TestEqual(TEXT("Forced stop does not leave the charge timer running"),C->GetSkillState().PulseIndex,0);
    FRogueBossSkillRow Channel;Channel.AbilityClass=URogueBossSkillAbility::StaticClass();Channel.InitialDelay=0;
    Channel.ChargeSeconds=.1f;Channel.DurationSeconds=.3f;Channel.RecoverySeconds=.2f;
    F.Skills->AddRow(TEXT("First"),Channel);F.InitEnemy(E,true);C->TryStartSkill(0);
    auto* Beam=F.World->SpawnActor<AActor>();
    Spec=E->GetAbilitySystemComponent()->FindAbilitySpecFromClass(URogueBossSkillAbility::StaticClass());
    CastChecked<URogueBossSkillAbility>(Spec->GetPrimaryInstance())->TrackActorUntilSkillEnds(Beam);
    F.Step(.2f);TestEqual(TEXT("A channel can hold after its last pulse"),C->GetSkillState().Phase,ERogueBossSkillPhase::Firing);
    TestFalse(TEXT("Owned area remains through the active channel"),Beam->IsActorBeingDestroyed());
    F.Step(.25f);TestEqual(TEXT("Channel moves into recovery"),C->GetSkillState().Phase,ERogueBossSkillPhase::Recovery);
    TestTrue(TEXT("Sustained area is removed before the recovery window"),Beam->IsActorBeingDestroyed());
    C->CancelCurrentSkill();
    FRogueBossSkillRow Instant;Instant.AbilityClass=URogueBossSkillAbility::StaticClass();Instant.InitialDelay=0;
    Instant.ChargeSeconds=0;Instant.DurationSeconds=0;Instant.RecoverySeconds=0;F.Skills->AddRow(TEXT("First"),Instant);
    F.InitEnemy(E,true);
    TestTrue(TEXT("Synchronous zero-duration skill is considered a successful activation"),C->TryStartSkill(0));
    TestFalse(TEXT("Instant skill leaves no occupied slot"),C->IsCasting());
    TestEqual(TEXT("Instant skill still executes exactly one pulse"),C->GetSkillState().PulseIndex,1);
    TestFalse(TEXT("Instant completion is not marked cancelled"),C->GetSkillState().bCancelled);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossEmergencySkillsTest,"Rogue.Gameplay.BossSkills.NineSkills.HealOnceAndConvertExactlyThreeTimes",RogueBossSkillTests::Flags)
bool FBossEmergencySkillsTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;
    FFixture F; if (!F.Init(FRogueBossSkillRow())) return false;
    const auto* Catalog=LoadObject<UDataTable>(nullptr,TEXT("/Game/Data/Enemies/DT_BossSkills.DT_BossSkills"));
    if (!TestNotNull(TEXT("Shipped catalog"),Catalog)) return false;
    auto* E=F.Enemy(); auto* C=E->BossSkills.Get();
    E->DeactivateToPool();
    const FName Heal(TEXT("LastBloom")),Ward(TEXT("DiamondReversal"));
    for (const FName Name:{Heal,Ward})
    {
        const auto* Actual=Catalog->FindRow<FRogueBossSkillRow>(Name,TEXT("Low-health skill test"));
        if (!TestNotNull(TEXT("Real skill definition"),Actual)) return false;
        auto Row=*Actual; Row.Cooldown=0; Row.RecoverySeconds=.05f;
        Row.DurationSeconds=Name==Ward ? .35f : .2f;
        F.Skills->AddRow(Name,Row);
        FDataTableRowHandle H; H.DataTable=F.Skills;H.RowName=Name;C->SkillSlots.Add(H);
    }
    E->ActivatePooledEnemy(nullptr,FVector(0,0,200),FRotator::ZeroRotator); F.InitEnemy(E,true);
    auto* ASC=E->GetAbilitySystemComponent();
    const float Max=E->GetMaxHealth();
    auto SetHP=[&](float Fraction){ ASC->SetNumericAttributeBase(URogueAttributeSet::GetHealthAttribute(),Max*Fraction); };
    TestFalse(TEXT("Cannot heal or convert at full health"),C->TryStartSkill(2) || C->TryStartSkill(3));
    SetHP(.5f); TestFalse(TEXT("Half health does not satisfy strict ward threshold"),C->TryStartSkill(3));
    SetHP(.26f); TestTrue(TEXT("Real heal can start below a third"),C->TryStartSkill(2));
    F.Step(2.6f); TestNearlyEqual(TEXT("Heals all the way to the real maximum"),E->GetCurrentHealth(),Max,.01f);
    SetHP(.24f); TestFalse(TEXT("Spent heal cannot start again"),C->TryStartSkill(2));
    for (int32 Use=0; Use<3; ++Use)
    {
        SetHP(.42f);
        TestTrue(TEXT("One of three ward uses starts"),C->TryStartSkill(3));F.Step(.29f);
        TestTrue(TEXT("Ward grants inversion only during release"),ASC->HasMatchingGameplayTag(RogueGameplayTags::State_BossDamageInversion));
        const float Before=E->GetCurrentHealth();
        RogueAbilitySystem::ApplyDamageToTarget(F.Player,E,25,RogueGameplayTags::Damage_Source_Projectile);
        TestNearlyEqual(TEXT("A genuine player damage GE restores the same amount"),E->GetCurrentHealth(),Before+25,.01f);
        F.Step(.65f);TestFalse(TEXT("Inversion tag is cleared before the next cast"),ASC->HasMatchingGameplayTag(RogueGameplayTags::State_BossDamageInversion));
    }
    SetHP(.42f);TestFalse(TEXT("Fourth ward attempt is rejected"),C->TryStartSkill(3));
    const float Before=E->GetCurrentHealth();
    RogueAbilitySystem::ApplyDamageToTarget(F.Player,E,25,RogueGameplayTags::Damage_Source_Projectile);
    TestTrue(TEXT("Damage after ward reduces health again"),E->GetCurrentHealth()<Before);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossBoundaryLaserTest,"Rogue.Gameplay.BossSkills.NineSkills.BeamReachesOuterBoundaryThroughCover",RogueBossSkillTests::Flags)
bool FBossBoundaryLaserTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;
    FFixture F;
    if (!F.Init(FRogueBossSkillRow())) return false;
    auto* Boundary=F.World->SpawnActor<ARogueArenaBoundary>();
    FRogueBoundaryLoop Hole;
    Hole.Points={{300,-100,0},{390,-100,0},{390,100,0},{300,100,0}};
    FRogueBoundaryLoop Outer;
    Outer.Points={{-1200,-800,0},{1200,-800,0},{1200,800,0},{-1200,800,0}};
    Boundary->Loops={Hole,Outer};
    Boundary->RebuildWalls();
    RogueTestWorld::StaticBox(F.World, FVector(220,0,200), FVector(28,110,120),
        FRotator::ZeroRotator, ECollisionEnabled::QueryOnly);

    const FVector Origin(0,0,200);
    double Distance=0.;
    TestTrue(TEXT("The ray intersects the outer outline"),Boundary->TryGetOuterRayDistance(Origin,FVector::ForwardVector,Distance));
    TestNearlyEqual(TEXT("The nearer closed water hole is skipped"),Distance,1200.,.1);

    auto* Boss=F.Enemy();
    auto* Beam=F.World->SpawnActor<ARogueBossAttackActor>();
    FRogueBossAttackSettings Attack;
    Attack.BeamRange=140.f; // Only used when a level has no authored boundary.
    Attack.BeamHalfWidth=55.f;
    const float Health=F.Player->GetAbilitySystemComponent()->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute());
    Beam->InitializeAttack(Boss,ERogueBossAttackShape::Beam,Attack,Origin,FVector::ForwardVector,5.f,5.f,true);
    F.Step(.1f);
    TestTrue(TEXT("A player behind a prop and beyond the fallback length receives damage"),F.Player->GetAbilitySystemComponent()->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute())<Health);
    const float AfterFirstHit=F.Player->GetAbilitySystemComponent()->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute());
    F.Player->SetActorLocation(FVector(1350,0,200));
    F.Step(.45f);
    TestNearlyEqual(TEXT("A player beyond the map boundary receives no further damage"),F.Player->GetAbilitySystemComponent()->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute()),AfterFirstHit,.01f);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossFlameWaveGrowthTest,"Rogue.Gameplay.BossSkills.NineSkills.FlameWaveGrowsWithTravel",RogueBossSkillTests::Flags)
bool FBossFlameWaveGrowthTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;
    FFixture F;
    if (!F.Init(FRogueBossSkillRow())) return false;
    auto* Boss=F.Enemy();
    auto* Wave=F.World->SpawnActor<ARogueBossAttackActor>();
    FRogueBossAttackSettings Attack;
    Attack.Speed=1000.f;
    Attack.WaveHalfWidth=100.f;
    Attack.WaveGrowthDistance=1000.f;
    Attack.WaveMaxScale=2.f;
    F.Player->SetActorLocation(FVector(190,180,200));
    const float Health=F.Player->GetAbilitySystemComponent()->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute());
    Wave->InitializeAttack(Boss,ERogueBossAttackShape::FlameWave,Attack,FVector(0,0,200),FVector::ForwardVector,5.f,30.f,true);
    F.Step(.31f);
    TestNearlyEqual(TEXT("The narrow wave misses a player off to the side"),F.Player->GetAbilitySystemComponent()->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute()),Health,.01f);
    F.Player->SetActorLocation(FVector(920,180,200));
    F.Step(.78f);
    TestTrue(TEXT("The grown wave hits the same lateral offset farther downrange"),F.Player->GetAbilitySystemComponent()->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute())<Health);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossDurationDeadlineTest,"Rogue.Gameplay.BossSkills.DurationDeadlineAndNoPulseCap",RogueBossSkillTests::Flags)
bool FBossDurationDeadlineTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;
    FRogueBossSkillRow Row;
    Row.ChargeSeconds=0; Row.DurationSeconds=.25f; Row.PulseInterval=.1f;
    FFixture F;
    if (!F.Init(Row)) return false;
    auto* Boss=F.Enemy(); auto* Skills=Boss->BossSkills.Get();
    TestTrue(TEXT("A short timed cast starts"),Skills->TryStartSkill(0));
    F.Step(.02f);
    F.Scope.TickTestWorld(1.f);
    TestEqual(TEXT("A hitch beyond the deadline emits no late attack"),Skills->GetSkillState().PulseIndex,1);
    TestEqual(TEXT("An expired duration immediately enters recovery"),Skills->GetSkillState().Phase,ERogueBossSkillPhase::Recovery);
    Skills->CancelCurrentSkill();

    Row.DurationSeconds=12.f; Row.PulseInterval=.02f; Row.InitialDelay=0; Row.RecoverySeconds=0;
    Row.AbilityClass=URogueBossSkillAbility::StaticClass();
    F.Skills->AddRow(TEXT("First"),Row); F.InitEnemy(Boss,true);
    TestTrue(TEXT("A long fast cast starts"),Skills->TryStartSkill(0));
    F.Step(12.1f);
    TestTrue(TEXT("Duration-based casting can emit more than 256 pulses"),Skills->GetSkillState().PulseIndex>256);
    TestFalse(TEXT("The long cast ends at its duration"),Skills->IsCasting());

    FRogueBossSkillRow Legacy;
    Legacy.PulseCount=4; Legacy.PulseInterval=.5f; Legacy.ReleaseHoldSeconds=.5f;
    TestNearlyEqual(TEXT("Old asset timings migrate to a duration"),Legacy.Sanitized().DurationSeconds,2.f,.001f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossSustainedDurationTest,"Rogue.Gameplay.BossSkills.SustainedEffectsRespectDuration",RogueBossSkillTests::Flags)
bool FBossSustainedDurationTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;
    const auto* Catalog=LoadObject<UDataTable>(nullptr,TEXT("/Game/Data/Enemies/DT_BossSkills.DT_BossSkills"));
    if (!TestNotNull(TEXT("Real skill catalog"),Catalog)) return false;
    for (const FName Name : {FName(TEXT("RollingSuns")),FName(TEXT("JudgmentRay")),FName(TEXT("LastBloom")),FName(TEXT("DiamondReversal"))})
    {
        FFixture F;
        if (!F.Init(FRogueBossSkillRow())) return false;
        const auto* Actual=Catalog->FindRow<FRogueBossSkillRow>(Name,TEXT("Duration regression"));
        if (!TestNotNull(Name.ToString(),Actual)) return false;
        auto Row=*Actual;
        // 时间线测试使用独立配置，策划调整正式 DT 的数值不会让生命周期测试失效。
        Row.DurationSeconds=10.f;
        Row.PulseInterval=.5f;
        Row.ChargeSeconds=0; Row.InitialDelay=0; Row.RecoverySeconds=0;
        Row.Attack.DamageScale=0; // 只观测生命周期，让玩家留在场上直到技能结束。
        F.Skills->AddRow(TEXT("First"),Row);
        auto* Boss=F.Enemy(); auto* Skills=Boss->BossSkills.Get();
        auto* ASC=Boss->GetAbilitySystemComponent();
        ASC->SetNumericAttributeBase(URogueAttributeSet::GetHealthAttribute(),200.f);
        TestTrue(TEXT("A real sustained skill starts without charge"),Skills->TryStartSkill(0));
        F.Step(6.f);
        TestTrue(TEXT("The effect is still casting beyond the old five-second duration"),Skills->IsCasting());
        if (Name==TEXT("RollingSuns"))
        {
            int32 Count=0;
            for (TActorIterator<ARogueBossAttackActor> It(F.World); It; ++It)
                if (It->GetOwner()==Boss && !It->IsActorBeingDestroyed()) ++Count;
            TestTrue(TEXT("Rolling fireballs continue in successive three-ball groups"),Count>3);
            TestTrue(TEXT("Rolling fireballs keep pulsing during the duration"),Skills->GetSkillState().PulseIndex>2);
        }
        if (Name==TEXT("JudgmentRay"))
        {
            int32 Count=0;
            for (TActorIterator<ARogueBossAttackActor> It(F.World); It; ++It)
                if (It->GetOwner()==Boss && !It->IsActorBeingDestroyed()) ++Count;
            TestEqual(TEXT("A continuous laser keeps exactly one beam"),Count,1);
            TestEqual(TEXT("A continuous laser only starts once"),Skills->GetSkillState().PulseIndex,1);
        }
        if (Name==TEXT("LastBloom"))
        {
            TestTrue(TEXT("Healing follows elapsed time"),Boss->GetCurrentHealth()>200.f);
            TestTrue(TEXT("Healing has not prematurely completed"),Boss->GetCurrentHealth()<Boss->GetMaxHealth());
        }
        if (Name==TEXT("DiamondReversal"))
            TestTrue(TEXT("The ward remains active beyond its old four-second lifetime"),ASC->HasMatchingGameplayTag(RogueGameplayTags::State_BossDamageInversion));
        F.Step(4.2f);
        TestFalse(TEXT("The sustained skill ends at its configured deadline"),Skills->IsCasting());
        if (Name==TEXT("LastBloom"))
            TestNearlyEqual(TEXT("Normal completion finishes healing"),Boss->GetCurrentHealth(),Boss->GetMaxHealth(),.01f);
        TestFalse(TEXT("No inversion tag survives completion"),ASC->HasMatchingGameplayTag(RogueGameplayTags::State_BossDamageInversion));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossTrackingBeamTest, "Rogue.Gameplay.BossSkills.JudgmentRay.TracksWithoutSnapping",
    RogueBossSkillTests::Flags)
bool FBossTrackingBeamTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;
    FFixture F;
    if (!F.Init(FRogueBossSkillRow())) return false;
    const auto* Catalog = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/Enemies/DT_BossSkills.DT_BossSkills"));
    const auto* Definition = Catalog ? Catalog->FindRow<FRogueBossSkillRow>(TEXT("JudgmentRay"), TEXT("Beam tracking test")) : nullptr;
    if (!TestNotNull(TEXT("The shipped Judgment Ray row exists"), Definition)) return false;
    auto Row = *Definition;
    Row.ChargeSeconds = .3f;
    Row.DurationSeconds = 5.f;
    Row.InitialDelay = 0.f;
    Row.PulseInterval = .1f;
    Row.Attack.BeamTrackingDegreesPerSecond = 12.f;
    Row.Attack.BeamHalfWidth = 55.f;
    Row.Attack.DamageScale = 1.f;
    F.Skills->AddRow(TEXT("First"), Row);

    RogueTestWorld::StaticBox(F.World, FVector(0, 0, 100), FVector(2100, 2100, 10),
        FRotator::ZeroRotator, ECollisionEnabled::QueryOnly);
    auto* Boss = F.Enemy();
    auto* ASC = F.Player->GetAbilitySystemComponent();
    ASC->SetNumericAttributeBase(URogueAttributeSet::GetMaxHealthAttribute(), 1000.f);
    ASC->SetNumericAttributeBase(URogueAttributeSet::GetHealthAttribute(), 1000.f);
    ASC->SetNumericAttributeBase(URogueAttributeSet::GetArmorAttribute(), 0.f);
    const auto Health = [&] { return ASC->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute()); };
    const float StartHealth = Health();
    if (!TestTrue(TEXT("The real Judgment Ray ability starts"), Boss->BossSkills->TryStartSkill(0))) return false;
    TActorIterator<ARogueBossAttackActor> Actors(F.World);
    auto* Beam = Actors ? *Actors : nullptr;
    if (!TestNotNull(TEXT("The beam spawns with the charge warning"), Beam)) return false;
    const FVector Origin = Beam->GetActorLocation();
    F.Player->SetActorLocation(Origin + FRotator(0, 23, 0).Vector() * 800.);
    F.Step(.28f);
    const double BeforeRelease = Beam->GetAttackDirection().Rotation().Yaw;
    TestTrue(TEXT("Charge warns along the slowly moving beam"), BeforeRelease > 1. && BeforeRelease < 4.);
    F.Step(.04f);
    TestTrue(TEXT("Release continues the warned direction"), Beam->GetAttackDirection().Rotation().Yaw < 5.);
    F.Step(.48f);
    TestNearlyEqual(TEXT("Tracking is capped in degrees per second"), Beam->GetAttackDirection().Rotation().Yaw, 9.6, .25);
    TestEqual(TEXT("The player takes no damage while outside the sweeping lane"), Health(), StartHealth);
    F.Step(1.5f);
    TestNearlyEqual(TEXT("The beam catches up and stops at the target"), Beam->GetAttackDirection().Rotation().Yaw, 23., .1);
    TestTrue(TEXT("The rotated beam applies damage in the new lane"), Health() < StartHealth);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossCommonShakeTest,"Rogue.Gameplay.BossSkills.CameraFeedback.CommonChargeAndCancel",RogueBossSkillTests::Flags)
bool FBossCommonShakeTest::RunTest(const FString& Parameters)
{
    RogueBossSkillTests::FFixture F;FRogueBossSkillRow Row;Row.bEnableCameraShake=true;
    if(!F.Init(Row))return false;
    auto* Boss=F.Enemy();auto* Focus=F.World->GetSubsystem<URogueCombatFocusSubsystem>();
    TestTrue(TEXT("Base skill starts charging"),Boss->BossSkills->TryStartSkill(0));
    TestTrue(TEXT("Common charge starts camera feedback"),Focus->GetShakeSourceCount()>0);
    Boss->BossSkills->CancelCurrentSkill();
    TestEqual(TEXT("Cancellation clears charge shake"),Focus->GetShakeSourceCount(),0);
    FRogueBossAttackSettings Settings;Settings.bEnableCameraShake=true;
    auto* Effect=F.World->SpawnActor<ARogueBossAttackActor>();
    Effect->InitializeAttack(Boss,ERogueBossAttackShape::RollingBall,Settings,FVector(100,0,200),FVector::ForwardVector,1,4,true);
    F.Step(.02f);
    TestTrue(TEXT("Released fireball keeps feedback after the ability stops"),Focus->GetShakeSourceCount()>0);
    Effect->Destroy();
    TestEqual(TEXT("Final fireball destruction clears feedback"),Focus->GetShakeSourceCount(),0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossSkyfirePillarTest,"Rogue.Gameplay.BossSkills.ArenaAdditions.SkyfireWarningDamageAndCleanup",RogueBossSkillTests::Flags)
bool FBossSkyfirePillarTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;
    FFixture F;
    if (!F.Init(FRogueBossSkillRow())) return false;
    const auto* Catalog=LoadObject<UDataTable>(nullptr,TEXT("/Game/Data/Enemies/DT_BossSkills.DT_BossSkills"));
    const auto* Entry=Catalog?Catalog->FindRow<FRogueBossSkillRow>(TEXT("SkyfirePillar"),TEXT("Skyfire lifecycle")):nullptr;
    if (!TestNotNull(TEXT("Skyfire skill is in the shipped catalog"),Entry)) return false;
    auto Row=*Entry;
    Row.ChargeSeconds=.25f; Row.DurationSeconds=1.2f; Row.PulseInterval=.5f; Row.InitialDelay=0;
    Row.Attack.Radius=180; Row.Attack.DamageScale=.2f; Row.Attack.ColumnHeight=2000;
    F.Skills->AddRow(TEXT("First"),Row);
    auto* Boss=F.Enemy();
    auto* ASC=F.Player->GetAbilitySystemComponent();
    const float Before=ASC->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute());
    TestTrue(TEXT("Skyfire begins charging"),Boss->BossSkills->TryStartSkill(0));
    F.Step(.15f);
    TestNearlyEqual(TEXT("Charging telegraph deals no damage"),ASC->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute()),Before,.001f);
    F.Step(.15f);
    const float First=ASC->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute());
    TestTrue(TEXT("Released column deals damage"),First<Before);
    F.Step(.25f);
    TestNearlyEqual(TEXT("Column respects the configured tick interval"),ASC->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute()),First,.001f);
    F.Step(.28f);
    TestTrue(TEXT("Column applies repeated damage rather than a single hit"),ASC->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute())<First);
    F.Player->SetActorLocation(FVector(1000,0,200));
    const float Escaped=ASC->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute());
    F.Step(.25f);
    TestNearlyEqual(TEXT("Locked landing does not follow a dodging player"),ASC->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute()),Escaped,.001f);
    Boss->BossSkills->CancelCurrentSkill();
    int32 Living=0;
    for(TActorIterator<ARogueBossAttackActor> It(F.World);It;++It)
        if(It->GetOwner()==Boss&&!It->IsActorBeingDestroyed()) ++Living;
    TestEqual(TEXT("Cancellation removes the damaging column"),Living,0);
    TestEqual(TEXT("Cancellation releases common camera feedback"),F.World->GetSubsystem<URogueCombatFocusSubsystem>()->GetShakeSourceCount(),0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossCrossfireSweepTest,"Rogue.Gameplay.BossSkills.ArenaAdditions.CrossfireSweepsThroughCoverAndExpires",RogueBossSkillTests::Flags)
bool FBossCrossfireSweepTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;
    FFixture F;
    if (!F.Init(FRogueBossSkillRow())) return false;
    auto* Boss=F.Enemy();
    F.Player->SetActorLocation(FVector(0,0,200));
    RogueTestWorld::StaticBox(F.World,FVector(-600,0,200),FVector(60,200,200),FRotator::ZeroRotator,ECollisionEnabled::QueryOnly);
    auto* Orb=F.World->SpawnActor<ARogueBossAttackActor>();
    FRogueBossAttackSettings Settings;
    Settings.Radius=100; Settings.Speed=3000; Settings.WarningSeconds=.4f;
    Orb->InitializeAttack(Boss,ERogueBossAttackShape::CrossfireOrb,Settings,FVector(-1200,0,200),FVector::ForwardVector,3,30,false,nullptr,.4f,2400);
    auto* ASC=F.Player->GetAbilitySystemComponent();
    const float Before=ASC->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute());
    F.Step(.35f);
    TestNearlyEqual(TEXT("The full-lane warning is harmless"),ASC->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute()),Before,.001f);
    F.Step(.1f);
    F.Scope.TickTestWorld(.55f);
    TestNearlyEqual(TEXT("A long frame still hits a player behind cover exactly once"),ASC->GetNumericAttribute(URogueAttributeSet::GetHealthAttribute()),Before-3,.001f);
    TestFalse(TEXT("Interior cover does not destroy the cross-map fireball"),Orb->IsActorBeingDestroyed());
    F.Step(.5f); // UWorld 会限制长帧 Delta；继续小步走到完整横穿距离。
    TestTrue(TEXT("The fireball ends at its planned map edge"),Orb->IsActorBeingDestroyed());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossCrossfireVolleyTest,"Rogue.Gameplay.BossSkills.ArenaAdditions.ThreeParallelLanesAndRepeatedVolleys",RogueBossSkillTests::Flags)
bool FBossCrossfireVolleyTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;
    FFixture F;
    if(!F.Init(FRogueBossSkillRow()))return false;
    auto* Boundary=F.World->SpawnActor<ARogueArenaBoundary>();
    FRogueBoundaryLoop Outer;Outer.Points={{-5000,-5000,0},{5000,-5000,0},{5000,5000,0},{-5000,5000,0}};
    Boundary->Loops={Outer};Boundary->RebuildWalls();
    double Distance=0;
    TestFalse(TEXT("Out-of-map lane centers are rejected"),Boundary->TryGetOuterRayDistance(FVector(6000,0,0),-FVector::ForwardVector,Distance,true));
    const auto* Catalog=LoadObject<UDataTable>(nullptr,TEXT("/Game/Data/Enemies/DT_BossSkills.DT_BossSkills"));
    const auto* Entry=Catalog?Catalog->FindRow<FRogueBossSkillRow>(TEXT("Crossfire"),TEXT("Crossfire volley")):nullptr;
    if(!TestNotNull(TEXT("Crossfire is in the shipped catalog"),Entry))return false;
    auto Row=*Entry;Row.ChargeSeconds=0;Row.DurationSeconds=1.6f;Row.PulseInterval=.5f;Row.InitialDelay=0;
    Row.Attack.DamageScale=0;Row.Attack.Speed=1000;Row.Attack.WarningSeconds=.4f;
    F.Skills->AddRow(TEXT("First"),Row);
    auto* Boss=F.Enemy();
    TestTrue(TEXT("Crossfire starts"),Boss->BossSkills->TryStartSkill(0));
    TArray<ARogueBossAttackActor*> First;
    for(TActorIterator<ARogueBossAttackActor> It(F.World);It;++It)if(It->GetOwner()==Boss&&!It->IsActorBeingDestroyed())First.Add(*It);
    if(!TestEqual(TEXT("Each volley creates exactly three projectiles"),First.Num(),3))return false;
    for(int32 I=1;I<3;++I)
        TestTrue(TEXT("Three fireballs have parallel directions"),First[0]->GetAttackDirection().Equals(First[I]->GetAttackDirection(),.001));
    TestTrue(TEXT("Lanes leave a gap between fireballs"),FVector::Distance(First[0]->GetActorLocation(),First[1]->GetActorLocation())>Row.Attack.Radius*2.f);
    F.Step(.55f);
    int32 Living=0;for(TActorIterator<ARogueBossAttackActor> It(F.World);It;++It)if(It->GetOwner()==Boss&&!It->IsActorBeingDestroyed())++Living;
    TestEqual(TEXT("The next pulse adds another three fireballs"),Living,6);
    Boss->DeactivateToPool();F.Step(.03f);
    Living=0;for(TActorIterator<ARogueBossAttackActor> It(F.World);It;++It)if(It->GetOwner()==Boss&&!It->IsActorBeingDestroyed())++Living;
    TestEqual(TEXT("Pooling the Boss removes all pending and released volleys"),Living,0);
    return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossVoidPrisonCollisionTest,"Rogue.Gameplay.BossSkills.VoidPrison.WarningPullAndPlayerOnlyWalls",RogueBossSkillTests::Flags)
bool FBossVoidPrisonCollisionTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;FFixture F;
    if(!F.Init(FRogueBossSkillRow()))return false;
    RogueTestWorld::StaticBox(F.World,FVector(0,0,-50),FVector(6500,6500,50),FRotator::ZeroRotator,ECollisionEnabled::QueryAndPhysics);
    auto* Boundary=F.World->SpawnActor<ARogueArenaBoundary>();
    FRogueBoundaryLoop Outer;Outer.Points={{-6000,-6000,0},{6000,-6000,0},{6000,6000,0},{-6000,6000,0}};
    Boundary->Loops={Outer};Boundary->RebuildWalls();
    auto* Boss=F.Enemy();
    F.Player->SetActorEnableCollision(true);F.Player->SetActorLocation(FVector(3600,0,100));
    auto* Movement=F.Player->GetCharacterMovement();Movement->SetComponentTickEnabled(true);Movement->SetMovementMode(MOVE_Walking);
    auto* Prison=F.World->SpawnActor<ARogueBossVoidPrison>();
    FRogueBossVoidPrisonSettings Settings;Settings.Radius=1200;
    if(!TestTrue(TEXT("Three-wall prison finds a valid map layout"),Prison->InitializePrison(Boss,Settings,1.5f)))return false;
    TestEqual(TEXT("Three full-map wall segments have six endpoints"),Prison->GetWallEnds().Num(),6);
    TestTrue(TEXT("The Boss remains inside the central triangle"),Prison->ContainsPoint(Boss->GetActorLocation(),80));
    const float StartDistance=FVector::Dist2D(F.Player->GetActorLocation(),Prison->GetPrisonCenter());
    auto QueryWall=[&]()
    {
        const FVector Mid=(Prison->GetWallEnds()[0]+Prison->GetWallEnds()[1])*.5f;
        const FVector Along=(Prison->GetWallEnds()[1]-Prison->GetWallEnds()[0]).GetSafeNormal2D();
        FVector Across=FVector::CrossProduct(Along,FVector::UpVector);
        const FVector Center(Mid.X,Mid.Y,100);
        FHitResult Hit;FCollisionObjectQueryParams Objects;Objects.AddObjectTypesToQuery(ARogueBossVoidPrison::CollisionChannel);
        return F.World->SweepSingleByObjectType(Hit,Center-Across*180,Center+Across*180,FQuat::Identity,Objects,FCollisionShape::MakeCapsule(42,96));
    };
    TestFalse(TEXT("Warning does not block players"),QueryWall());
    F.Step(.7f);
    TestFalse(TEXT("Wall is still only a warning before 1.5 seconds"),Prison->IsFormed());
    TestTrue(TEXT("Player is pulled toward the center during the warning"),FVector::Dist2D(F.Player->GetActorLocation(),Prison->GetPrisonCenter())<StartDistance-100);
    F.Step(.85f);
    TestTrue(TEXT("Walls activate after the warning deadline"),Prison->IsFormed());
    TestTrue(TEXT("Player ends safely inside the center region"),Prison->ContainsPoint(F.Player->GetActorLocation(),120));
    TestTrue(TEXT("Activated wall is queryable and blocking"),QueryWall());
    TestEqual(TEXT("Player capsule blocks the private wall channel"),F.Player->GetCapsuleComponent()->GetCollisionResponseToChannel(ARogueBossVoidPrison::CollisionChannel),ECR_Block);
    TestEqual(TEXT("Enemies can reach players through the wall"),Boss->GetCapsuleComponent()->GetCollisionResponseToChannel(ARogueBossVoidPrison::CollisionChannel),ECR_Ignore);
    const FVector Mid=(Prison->GetWallEnds()[0]+Prison->GetWallEnds()[1])*.5f;
    const FVector Across=FVector::CrossProduct((Prison->GetWallEnds()[1]-Prison->GetWallEnds()[0]).GetSafeNormal2D(),FVector::UpVector);
    FHitResult CameraHit;FCollisionQueryParams Query;Query.AddIgnoredActor(Boss);Query.AddIgnoredActor(F.Player);
    TestFalse(TEXT("Camera probe can cross the wall without spring-arm retraction"),F.World->SweepSingleByChannel(CameraHit,FVector(Mid.X,Mid.Y,300)-Across*150,FVector(Mid.X,Mid.Y,300)+Across*150,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(12),Query));
    F.Step(11.f);TestFalse(TEXT("Wall has no ten-second skill timeout"),Prison->IsActorBeingDestroyed());
    F.Player->SetActorLocation(FVector(3600,0,100));F.Step(.4f);
    TestTrue(TEXT("A player returning outside after revival is recalled inside"),Prison->ContainsPoint(F.Player->GetActorLocation(),100));
    Boss->DeactivateToPool();F.Step(.03f);
    TestTrue(TEXT("Boss pooling removes its prison"),Prison->IsActorBeingDestroyed());
    TestFalse(TEXT("Collision is gone with the Boss"),QueryWall());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossVoidPrisonInstantTest,"Rogue.Gameplay.BossSkills.VoidPrison.InstantCastPersistsAndCannotStack",RogueBossSkillTests::Flags)
bool FBossVoidPrisonInstantTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;FFixture F;
    if(!F.Init(FRogueBossSkillRow()))return false;
    RogueTestWorld::StaticBox(F.World,FVector(0,0,-50),FVector(6500,6500,50),FRotator::ZeroRotator,ECollisionEnabled::QueryAndPhysics);
    auto* Boundary=F.World->SpawnActor<ARogueArenaBoundary>();
    FRogueBoundaryLoop Outer;Outer.Points={{-6000,-6000,0},{6000,-6000,0},{6000,6000,0},{-6000,6000,0}};
    Boundary->Loops={Outer};Boundary->RebuildWalls();
    const auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/Data/Enemies/DT_BossSkills.DT_BossSkills"));
    const auto* Entry=Table?Table->FindRow<FRogueBossSkillRow>(TEXT("VoidPrison"),TEXT("Instant prison")):nullptr;
    if(!TestNotNull(TEXT("Prison is available in the live catalog"),Entry))return false;
    TestEqual(TEXT("Cast is instant"),Entry->DurationSeconds,0.f);
    TestNearlyEqual(TEXT("Wall warning and pull last 1.5 seconds"),Entry->Attack.WarningSeconds,1.5f,.001f);
    auto Row=*Entry;Row.InitialDelay=0;Row.RecoverySeconds=0;
    F.Skills->AddRow(TEXT("First"),Row);F.Skills->AddRow(TEXT("Second"),Row);
    auto* Boss=F.Enemy();TestTrue(TEXT("Instant skill starts"),Boss->BossSkills->TryStartSkill(0));
    TestFalse(TEXT("Boss is free to cast other skills immediately"),Boss->BossSkills->IsCasting());
    TestTrue(TEXT("A second configured slot can execute"),Boss->BossSkills->TryStartSkill(1));
    int32 Count=0;ARogueBossVoidPrison* Prison=nullptr;
    for(TActorIterator<ARogueBossVoidPrison> It(F.World);It;++It)
        if(!It->IsActorBeingDestroyed()){++Count;Prison=*It;}
    if(!TestEqual(TEXT("Repeated activation does not stack walls"),Count,1))return false;
    TestTrue(TEXT("Pull installs its own network movement source"),F.Player->GetCharacterMovement()->HasRootMotionSources());
    Boss->GetAbilitySystemComponent()->SetNumericAttributeBase(URogueAttributeSet::GetHealthAttribute(),0);
    F.Player->GetCharacterMovement()->SetComponentTickEnabled(true);
    F.Step(.03f);
    TestTrue(TEXT("Death during warning removes the prison"),Prison->IsActorBeingDestroyed());
    TestFalse(TEXT("Death during warning clears only the prison pull"),F.Player->GetCharacterMovement()->HasRootMotionSources());
    return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossFrozenRevivalTest,"Rogue.Gameplay.BossSkills.FrozenRevival.FreezeReviveOnceWithoutDeathReward",RogueBossSkillTests::Flags)
bool FBossFrozenRevivalTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;FFixture F;if(!F.Init(FRogueBossSkillRow()))return false;
    const auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/Data/Enemies/DT_BossSkills.DT_BossSkills"));
    const auto* Entry=Table?Table->FindRow<FRogueBossSkillRow>(TEXT("FrozenRevival"),TEXT("Frozen revival")):nullptr;
    if(!TestNotNull(TEXT("Frozen revival is in the live catalog"),Entry))return false;
    auto Row=*Entry;Row.InitialDelay=0;Row.DurationSeconds=.4f;Row.RecoverySeconds=0;
    F.Skills->AddRow(TEXT("First"),Row);F.Skills->AddRow(TEXT("Second"),FRogueBossSkillRow());
    RogueTestWorld::StaticBox(F.World,FVector(0,0,-50),FVector(6500,6500,50),FRotator::ZeroRotator,ECollisionEnabled::QueryAndPhysics);
    auto* Boundary=F.World->SpawnActor<ARogueArenaBoundary>();
    FRogueBoundaryLoop Outer;Outer.Points={{-6000,-6000,0},{6000,-6000,0},{6000,6000,0},{-6000,6000,0}};
    Boundary->Loops={Outer};Boundary->RebuildWalls();
    auto* Boss=F.Enemy();const float Max=Boss->GetMaxHealth();auto* ASC=Boss->GetAbilitySystemComponent();
    auto* Prison=F.World->SpawnActor<ARogueBossVoidPrison>();
    TestTrue(TEXT("An existing prison is created for this Boss"),Prison->InitializePrison(Boss,FRogueBossVoidPrisonSettings(),.1f));
    F.Step(.15f);
    TestFalse(TEXT("A fatal reaction cannot fire from the ordinary AI scheduler"),Boss->BossSkills->TryStartSkill(0));
    float ActualDamage=0;
    RogueAbilitySystem::ApplyDamageToTarget(F.Player,Boss,Max*3,RogueGameplayTags::Damage_Source_Projectile,&ActualDamage);
    TestNearlyEqual(TEXT("Refilling frozen health does not erase first-life damage accounting"),ActualDamage,Max,.01f);
    TestNearlyEqual(TEXT("First fatal hit gives a full frozen health bar with the same maximum"),Boss->GetCurrentHealth(),Max,.01f);
    TestNearlyEqual(TEXT("Frozen maximum health is unchanged"),Boss->GetMaxHealth(),Max,.01f);
    TestFalse(TEXT("First fatal hit does not apply a death tag"),ASC->HasMatchingGameplayTag(RogueGameplayTags::State_Dead));
    TestFalse(TEXT("First fatal hit does not pool or reward the Boss"),Boss->IsAvailableInPool());
    TestFalse(TEXT("The first life ending does not remove the Boss prison"),Prison->IsActorBeingDestroyed());
    TestTrue(TEXT("Frozen Boss cannot move or use ordinary attacks"),Boss->BossSkills->SuppressesMovement()&&Boss->BossSkills->SuppressesNormalAttacks());
    RogueAbilitySystem::ApplyDamageToTarget(F.Player,Boss,100,RogueGameplayTags::Damage_Source_Projectile);
    TestNearlyEqual(TEXT("Frozen Boss is still vulnerable"),Boss->GetCurrentHealth(),Max-100,.01f);
    F.Step(.5f);
    TestNearlyEqual(TEXT("Essence landing preserves the remaining frozen health"),Boss->GetCurrentHealth(),Max-100,.01f);
    TestNearlyEqual(TEXT("Revival leaves maximum health unchanged"),Boss->GetMaxHealth(),Max,.01f);
    TestFalse(TEXT("Revival releases movement suppression"),Boss->BossSkills->SuppressesMovement());
    RogueAbilitySystem::ApplyDamageToTarget(F.Player,Boss,Max*3,RogueGameplayTags::Damage_Source_Projectile);F.Step(.05f);
    TestTrue(TEXT("After one revival the next fatal hit really kills the Boss"),Boss->IsAvailableInPool());
    TestTrue(TEXT("Real death also removes the persistent prison"),Prison->IsActorBeingDestroyed());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossFrozenExecutionTest,"Rogue.Gameplay.BossSkills.FrozenRevival.KillBeforeEssenceCannotResurrectPooledBoss",RogueBossSkillTests::Flags)
bool FBossFrozenExecutionTest::RunTest(const FString&)
{
    using namespace RogueBossSkillTests;FFixture F;if(!F.Init(FRogueBossSkillRow()))return false;
    const auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/Data/Enemies/DT_BossSkills.DT_BossSkills"));
    const auto* Entry=Table?Table->FindRow<FRogueBossSkillRow>(TEXT("FrozenRevival"),TEXT("Frozen execution")):nullptr;
    if(!TestNotNull(TEXT("Frozen definition"),Entry))return false;
    auto Row=*Entry;Row.InitialDelay=0;Row.DurationSeconds=.4f;Row.RecoverySeconds=0;
    F.Skills->AddRow(TEXT("First"),Row);F.Skills->AddRow(TEXT("Second"),FRogueBossSkillRow());
    auto* Boss=F.Enemy();const float Max=Boss->GetMaxHealth();
    RogueAbilitySystem::ApplyDamageToTarget(F.Player,Boss,Max*3,RogueGameplayTags::Damage_Source_Projectile);F.Step(.3f);
    RogueAbilitySystem::ApplyDamageToTarget(F.Player,Boss,Max*3,RogueGameplayTags::Damage_Source_Projectile);F.Step(.05f);
    TestTrue(TEXT("Destroying the frozen bar before impact kills immediately"),Boss->IsAvailableInPool());
    int32 Effects=0;for(TActorIterator<ARogueBossAttackActor> It(F.World);It;++It)if(It->GetOwner()==Boss&&!It->IsActorBeingDestroyed())++Effects;
    TestEqual(TEXT("Execution removes the falling essence and ice shell"),Effects,0);
    F.Step(.5f);TestTrue(TEXT("The old landing deadline never revives a killed Boss"),Boss->IsAvailableInPool());
    Boss->ActivatePooledEnemy(nullptr,FVector(0,0,200),FRotator::ZeroRotator);F.InitEnemy(Boss,true);
    F.Step(.5f);TestNearlyEqual(TEXT("Old callbacks do not modify a reused Boss"),Boss->GetCurrentHealth(),Boss->GetMaxHealth(),.01f);
    return true;
}

#endif
