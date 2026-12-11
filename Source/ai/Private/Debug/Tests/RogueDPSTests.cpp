#if WITH_DEV_AUTOMATION_TESTS
#include "RogueTestWorld.h"
#include "Misc/AutomationTest.h"
#include "Player/RogueCharacter.h"
#include "Player/RoguePlayerState.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/RogueAttributeSet.h"
#include "AbilitySystem/RogueAbilitySystemLibrary.h"
#include "AbilitySystem/RogueGameplayTags.h"
#include "Enemies/RogueEnemy.h"
#include "Enemies/Spawning/RogueSpawnSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UI/Widgets/RogueKillFeedbackWidgetBase.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Net/UnrealNetwork.h"
#include "UObject/UnrealType.h"
#include <limits>

struct FRogueDPSTestAccess
{ static void Step(URogueKillFeedbackWidgetBase* W,float DT){W->NativeTick(FGeometry(),DT);} };
namespace RogueDPSTests
{
constexpr auto Flags=EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter;
struct FFixture
{
    FTestWorldWrapper Scope;UWorld* World=nullptr;
    bool Init()
    {
        if(!RogueTestWorld::Begin(Scope,World))return false;
        World->GetSubsystem<URogueSpawnSubsystem>()->SetSpawningSuspended(true);return true;
    }
    ARogueCharacter* Player()
    {
        auto* PC=RogueTestWorld::SpawnFreshController(World);
        auto* P=World->SpawnActor<ARogueCharacter>();PC->Possess(P);P->SetActorTickEnabled(false);
        P->SetActorEnableCollision(false);P->GetCharacterMovement()->SetComponentTickEnabled(false);return P;
    }
    ARogueEnemy* Enemy(float HP)
    {
        auto* E=World->SpawnActor<ARogueEnemy>();E->ActivatePooledEnemy(nullptr,FVector(10000,0,200),FRotator::ZeroRotator);
        FRogueEnemyProfile Profile;Profile.Health=HP;Profile.Speed=0;Profile.Damage=0;Profile.ExperienceReward=0;
        E->InitializeEnemy(Profile);E->SetActorTickEnabled(false);E->SetActorEnableCollision(false);
        E->GetCharacterMovement()->SetComponentTickEnabled(false);return E;
    }
    void Step(float Seconds){for(int I=0;I<FMath::CeilToInt(Seconds/.02f);++I)Scope.TickTestWorld(.02f);}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDPSWindowTest,"Rogue.Gameplay.DPS.RollingWindowExpiresAndResets",RogueDPSTests::Flags)
bool FDPSWindowTest::RunTest(const FString& Parameters)
{
    RogueDPSTests::FFixture F;if(!F.Init())return false;
    auto* State=RogueTestWorld::SpawnFreshController(F.World)->GetPlayerState<ARoguePlayerState>();
    State->RecordOutgoingDamage(100);State->RecordOutgoingDamage(50);
    TestEqual(TEXT("Same-frame multi-target hits add up"),State->GetCurrentDamagePerSecond(),150.f);
    F.Step(.6f);State->RecordOutgoingDamage(30);
    TestEqual(TEXT("Only the last second is accumulated"),State->GetCurrentDamagePerSecond(),180.f);
    F.Step(.52f);TestEqual(TEXT("The older burst expires"),State->GetCurrentDamagePerSecond(),30.f);
    F.Step(.7f);TestEqual(TEXT("Ceasing fire returns DPS to zero"),State->GetCurrentDamagePerSecond(),0.f);
    State->RecordOutgoingDamage(std::numeric_limits<float>::infinity());State->RecordOutgoingDamage(-1);
    TestEqual(TEXT("Invalid damage cannot corrupt the display"),State->GetCurrentDamagePerSecond(),0.f);
    State->RecordOutgoingDamage(60);State->ResetDamageStatistics();
    TestEqual(TEXT("Stage/new-run cleanup clears transient statistics"),State->GetCurrentDamagePerSecond(),0.f);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDPSAttributionTest,"Rogue.Gameplay.DPS.RealDamageCreditsOwnerAndExcludesOverkill",RogueDPSTests::Flags)
bool FDPSAttributionTest::RunTest(const FString& Parameters)
{
    RogueDPSTests::FFixture F;if(!F.Init())return false;
    auto* First=F.Player();auto* Second=F.Player();
    auto* A=First->GetPlayerState<ARoguePlayerState>();auto* B=Second->GetPlayerState<ARoguePlayerState>();
    auto* Enemy=F.Enemy(100);auto* ASC=Enemy->GetAbilitySystemComponent();
    ASC->SetNumericAttributeBase(URogueAttributeSet::GetDamageReductionPercentAttribute(),.2f);
    TestTrue(TEXT("The real GAS hit succeeds"),RogueAbilitySystem::ApplyDamageToTarget(First,Enemy,50,RogueGameplayTags::Damage_Source_Projectile));
    TestEqual(TEXT("DPS uses damage after mitigation"),A->GetCurrentDamagePerSecond(),40.f);
    auto* Weapon=F.World->SpawnActor<AActor>();Weapon->SetOwner(Second);
    auto* Projectile=F.World->SpawnActor<AActor>();Projectile->SetOwner(Weapon);
    RogueAbilitySystem::ApplyDamageToTarget(Projectile,Enemy,1000,RogueGameplayTags::Damage_Source_Projectile);
    TestEqual(TEXT("Ownership chains credit the correct second player"),B->GetCurrentDamagePerSecond(),60.f);
    TestEqual(TEXT("Overkill and another player's damage do not inflate the first player"),A->GetCurrentDamagePerSecond(),40.f);
    auto* Another=F.Enemy(100);
    RogueAbilitySystem::ApplyDamageToTarget(Projectile,Another,20,RogueGameplayTags::Damage_Source_Area);
    TestEqual(TEXT("Area/DOT-style hits count alongside projectiles"),B->GetCurrentDamagePerSecond(),80.f);
    RogueAbilitySystem::ApplyDamageToTarget(F.World->SpawnActor<AActor>(),Another,10,RogueGameplayTags::Damage_Source_Area);
    TestEqual(TEXT("Unknown sources are not assigned to a nearby player"),B->GetCurrentDamagePerSecond(),80.f);
    auto* Ward=F.Enemy(100);Ward->GetAbilitySystemComponent()->SetNumericAttributeBase(URogueAttributeSet::GetHealthAttribute(),50.f);
    Ward->GetAbilitySystemComponent()->AddLooseGameplayTag(RogueGameplayTags::State_BossDamageInversion);
    RogueAbilitySystem::ApplyDamageToTarget(First,Ward,20,RogueGameplayTags::Damage_Source_Projectile);
    TestEqual(TEXT("Damage converted to Boss healing is not outgoing DPS"),A->GetCurrentDamagePerSecond(),40.f);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDPSWidgetTest,"Rogue.UI.DPS.SavedWidgetRemainsVisibleAboveKillFeedback",RogueDPSTests::Flags)
bool FDPSWidgetTest::RunTest(const FString& Parameters)
{
    auto* Class=LoadClass<URogueKillFeedbackWidgetBase>(nullptr,TEXT("/Game/UMG/HUD/WBP_KillFeedback.WBP_KillFeedback_C"));
    if(!TestNotNull(TEXT("Saved editable WBP exists"),Class))return false;
    auto* W=NewObject<URogueKillFeedbackWidgetBase>(GetTransientPackage(),Class);if(!W->Initialize())return false;
    auto* Text=Cast<UTextBlock>(W->GetWidgetFromName(TEXT("CurrentDPSText")));
    auto* Seal=Cast<UBorder>(W->GetWidgetFromName(TEXT("SpiritSeal")));
    if(!TestNotNull(TEXT("Current DPS text binding"),Text)||!TestNotNull(TEXT("Original kill panel retained"),Seal))return false;
    W->UpdateCurrentDPS(123456);TestEqual(TEXT("Large DPS stays readable"),Text->GetText().ToString(),FString(TEXT("当前秒伤  12.3万")));
    W->RegisterKills(2,false);FRogueDPSTestAccess::Step(W,.15f);
    TestTrue(TEXT("Kill feedback still fades in"),Seal->GetRenderOpacity()>.9f);
    FRogueDPSTestAccess::Step(W,2.f);
    TestEqual(TEXT("Only the kill panel fades away"),Seal->GetRenderOpacity(),0.f);
    TestEqual(TEXT("DPS parent does not disappear with the kill animation"),W->GetRenderOpacity(),1.f);
    W->UpdateCurrentDPS(0);TestEqual(TEXT("Idle DPS reads zero"),Text->GetText().ToString(),FString(TEXT("当前秒伤  0")));
    return true;
}
#endif
