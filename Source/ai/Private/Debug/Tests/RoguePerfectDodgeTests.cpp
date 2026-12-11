#if WITH_DEV_AUTOMATION_TESTS
#include "RogueTestWorld.h"
#include "Misc/AutomationTest.h"
#include "Player/RogueCharacter.h"
#include "Player/RoguePerfectDodgeComponent.h"
#include "Player/RoguePlayerBalanceAsset.h"
#include "AbilitySystem/RogueAbilitySystemComponent.h"
#include "AbilitySystem/Abilities/RogueGameplayAbility_Dash.h"
#include "AbilitySystem/RogueAttributeSet.h"
#include "AbilitySystem/RogueAbilitySystemLibrary.h"
#include "AbilitySystem/RogueGameplayTags.h"
#include "Combat/Visuals/RogueCombatFocusSubsystem.h"
#include "Enemies/RogueEnemy.h"
#include "Enemies/Spawning/RogueSpawnSubsystem.h"
#include "GameFramework/WorldSettings.h"
#include "UObject/UnrealType.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"

namespace RoguePerfectDodgeTests
{
constexpr auto Flags=EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter;
struct FFixture
{
    FTestWorldWrapper Scope;UWorld* World=nullptr;ARogueCharacter* Player=nullptr;ARogueEnemy* Enemy=nullptr;
    URogueAbilitySystemComponent* ASC=nullptr;
    bool Init(UClass* PlayerClass=ARogueCharacter::StaticClass())
    {
        if(!RogueTestWorld::Begin(Scope,World))return false;
        World->GetSubsystem<URogueSpawnSubsystem>()->SetSpawningSuspended(true);
        RogueTestWorld::StaticBox(World,FVector(0,0,-25),FVector(3000,3000,25));
        auto* PC=RogueTestWorld::SpawnFreshController(World);
        PC->SetAsLocalPlayerController();
        FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        Player=World->SpawnActor<ARogueCharacter>(PlayerClass,FVector(0,0,100),FRotator::ZeroRotator,Params);PC->Possess(Player);
        auto* Config=NewObject<URoguePlayerBalanceAsset>(World);
        FindFProperty<FObjectProperty>(ARogueCharacter::StaticClass(),TEXT("LoadedPlayerBalanceAsset"))->SetObjectPropertyValue_InContainer(Player,Config);
        ASC=Player->GetRogueAbilitySystemComponent();if(!ASC)return false;
        ASC->SetNumericAttributeBase(URogueAttributeSet::GetMaxHealthAttribute(),100.f);
        ASC->SetNumericAttributeBase(URogueAttributeSet::GetHealthAttribute(),100.f);
        ASC->SetNumericAttributeBase(URogueAttributeSet::GetDashDurationAttribute(),.3f);
        ASC->SetNumericAttributeBase(URogueAttributeSet::GetDashCooldownDurationAttribute(),4.f);
        Enemy=World->SpawnActor<ARogueEnemy>(FVector(1000,0,100),FRotator::ZeroRotator,Params);
        Enemy->ActivatePooledEnemy(Player,FVector(1000,0,100),FRotator::ZeroRotator);Enemy->SetActorTickEnabled(false);
        return ASC->TryActivateAbilityByClass(URogueGameplayAbility_Dash::StaticClass());
    }
    float Remaining() const
    {
        const auto Values=ASC->GetActiveEffectsTimeRemaining(FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(FGameplayTagContainer(RogueGameplayTags::Cooldown_Dash)));
        return Values.IsEmpty()?0.f:Values[0];
    }
    bool Hit(AActor* Source=nullptr)
    { return RogueAbilitySystem::ApplyDamageToTarget(Source?Source:Enemy,Player,10.f,RogueGameplayTags::Damage_Source_Projectile); }
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPerfectDodgeRefundTest,"Rogue.Gameplay.PerfectDodge.EnemyHitRefundsHalfOnlyOnce",RoguePerfectDodgeTests::Flags)
bool FPerfectDodgeRefundTest::RunTest(const FString& Parameters)
{
    RoguePerfectDodgeTests::FFixture F;if(!F.Init())return false;
    const float Before=F.Remaining();
    TestFalse(TEXT("A real enemy hit is dodged"),F.Hit());
    TestEqual(TEXT("One registered perfect dodge"),F.Player->PerfectDodgeFeedback->GetSuccessCount(),1);
    TestTrue(TEXT("Refund is half the total four-second cooldown"),FMath::IsNearlyEqual(F.Remaining(),Before-2.f,.02f));
    const float After=F.Remaining();F.Hit();
    TestEqual(TEXT("Multiple overlapping hits cannot farm more refunds"),F.Player->PerfectDodgeFeedback->GetSuccessCount(),1);
    TestEqual(TEXT("Repeated hits do not reduce cooldown again"),F.Remaining(),After);
    TestEqual(TEXT("Health is preserved"),F.Player->GetRogueAttributeSet()->GetHealth(),100.f);
    TestTrue(TEXT("Authority starts slow motion"),F.World->GetWorldSettings()->TimeDilation<.5f);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPerfectDodgeWindowTest,"Rogue.Gameplay.PerfectDodge.WindowAndNonEnemyProtection",RoguePerfectDodgeTests::Flags)
bool FPerfectDodgeWindowTest::RunTest(const FString& Parameters)
{
    RoguePerfectDodgeTests::FFixture F;if(!F.Init())return false;
    F.Hit(F.World->SpawnActor<AActor>());
    TestEqual(TEXT("Environment/self damage cannot reward a perfect dodge"),F.Player->PerfectDodgeFeedback->GetSuccessCount(),0);
    F.ASC->AddLooseGameplayTag(RogueGameplayTags::State_Invulnerable);F.Hit();
    TestEqual(TEXT("Revival protection cannot reward a perfect dodge"),F.Player->PerfectDodgeFeedback->GetSuccessCount(),0);
    F.ASC->RemoveLooseGameplayTag(RogueGameplayTags::State_Invulnerable);
    for(int I=0;I<6;++I)F.Scope.TickTestWorld(.02f);
    const float Before=F.Remaining();F.Hit();
    TestEqual(TEXT("Late dash immunity is not a perfect dodge"),F.Player->PerfectDodgeFeedback->GetSuccessCount(),0);
    TestEqual(TEXT("Late hit does not refund cooldown"),F.Remaining(),Before);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatFocusRestoreTest,"Rogue.Gameplay.PerfectDodge.SlowMotionRestoresPreviousSpeed",RoguePerfectDodgeTests::Flags)
bool FCombatFocusRestoreTest::RunTest(const FString& Parameters)
{
    FTestWorldWrapper Scope;UWorld* World=nullptr;if(!RogueTestWorld::Begin(Scope,World))return false;
    auto* Focus=World->GetSubsystem<URogueCombatFocusSubsystem>();
    World->GetWorldSettings()->SetTimeDilation(.8f);
    Focus->RequestSlowMotion(.25f,.2f);Focus->RequestSlowMotion(.4f,.1f);
    TestTrue(TEXT("Concurrent requests do not multiply dilation"),FMath::IsNearlyEqual(World->GetWorldSettings()->TimeDilation,.2f));
    for(int I=0;I<30;++I)Scope.TickTestWorld(.02f);
    TestTrue(TEXT("Real-time expiry restores the prior speed"),FMath::IsNearlyEqual(World->GetWorldSettings()->TimeDilation,.8f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPerfectDodgeGhostTest,"Rogue.Gameplay.PerfectDodge.ActualBlueprintAfterimageSupportsNanite",RoguePerfectDodgeTests::Flags)
bool FPerfectDodgeGhostTest::RunTest(const FString& Parameters)
{
    auto* Class=LoadClass<ARogueCharacter>(nullptr,TEXT("/Game/BP/Player/BP_RogueCharacter.BP_RogueCharacter_C"));
    if(!TestNotNull(TEXT("Actual player Blueprint"),Class))return false;
    RoguePerfectDodgeTests::FFixture F;if(!F.Init(Class))return false;
    F.Hit();int32 Meshes=0;
    for(TActorIterator<AActor> It(F.World);It;++It)if(It->ActorHasTag(TEXT("Rogue.DodgeAfterimage")))
    {
        TestFalse(TEXT("Ghosts are local presentation only"),It->GetIsReplicated());
        for(auto* Mesh:TInlineComponentArray<UStaticMeshComponent*>(*It))
        {
            ++Meshes;
            TestTrue(TEXT("Translucent ghost explicitly uses the mesh fallback"),Mesh->bDisallowNanite);
            TestEqual(TEXT("Ghost cannot block movement or projectiles"),Mesh->GetCollisionEnabled(),ECollisionEnabled::NoCollision);
        }
    }
    TestTrue(TEXT("Configured player creates actual model afterimages"),Meshes>0);
    return true;
}
#endif
