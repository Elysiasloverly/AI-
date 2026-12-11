#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystem/Tasks/RogueDashRootMotionSource.h"
#include "AbilitySystem/Abilities/RogueGameplayAbility_Dash.h"
#include "AbilitySystem/RogueAbilitySystemComponent.h"
#include "AbilitySystem/RogueAttributeSet.h"
#include "AbilitySystem/RogueGameplayTags.h"
#include "Enemies/Spawning/RogueSpawnSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/RogueCharacter.h"
#include "RogueTestWorld.h"
#include "Misc/AutomationTest.h"

namespace RogueDashMovementTests
{
constexpr auto Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
struct FFixture
{
    FTestWorldWrapper Scope;
    UWorld* World = nullptr;
    ARogueCharacter* Player = nullptr;
    URogueAbilitySystemComponent* ASC = nullptr;
    bool Init()
    {
        if (!RogueTestWorld::Begin(Scope, World)) return false;
        World->GetSubsystem<URogueSpawnSubsystem>()->SetSpawningSuspended(true);
        RogueTestWorld::StaticBox(World, FVector(0,0,-25), FVector(3000,3000,25));
        auto* PC = RogueTestWorld::SpawnFreshController(World);
        // This fixture creates the controller directly, without the local player login path.
        PC->SetAsLocalPlayerController();
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        Player = World->SpawnActor<ARogueCharacter>(FVector(0,0,100), FRotator::ZeroRotator, Params);
        PC->Possess(Player);
        ASC = Player->GetRogueAbilitySystemComponent();
        if (!ASC) return false;
        ASC->CancelAllAbilities();
        ASC->SetNumericAttributeBase(URogueAttributeSet::GetHealthAttribute(),100.f);
        ASC->SetNumericAttributeBase(URogueAttributeSet::GetMoveSpeedAttribute(),650.f);
        ASC->SetNumericAttributeBase(URogueAttributeSet::GetDashSpeedAttribute(),1200.f);
        ASC->SetNumericAttributeBase(URogueAttributeSet::GetDashDurationAttribute(),.3f);
        ASC->RemoveActiveEffectsWithGrantedTags(FGameplayTagContainer(RogueGameplayTags::Cooldown_Dash));
        for (int I=0;I<6;++I) Scope.TickTestWorld(1.f/60.f);
        return true;
    }
    bool Activate() { return ASC->TryActivateAbilityByClass(URogueGameplayAbility_Dash::StaticClass()); }
    void Step(float Dt, bool bMove = false)
    {
        if (bMove) Player->AddMovementInput(FVector::ForwardVector);
        Scope.TickTestWorld(Dt);
    }
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRogueDashDistanceTest,"Rogue.Gameplay.Dash.SmoothDistanceAcrossFrameRates",RogueDashMovementTests::Flags)
bool FRogueDashDistanceTest::RunTest(const FString& Parameters)
{
    for (int FPS : {30,60,144})
    {
        RogueDashMovementTests::FFixture F;
        if (!F.Init() || !F.Activate()) return false;
        const FVector Start = F.Player->GetActorLocation();
        const float Dt = 1.f / FPS;
        for(int Frame=0;Frame<FMath::CeilToInt(.3f/Dt);++Frame) F.Step(Dt);
        const float Distance = FVector::Dist2D(Start,F.Player->GetActorLocation());
        AddInfo(FString::Printf(TEXT("%d FPS: dash distance %.2f / 360 cm"),FPS,Distance));
        TestTrue(TEXT("Dash distance remains close to configured speed times duration"),FMath::Abs(Distance-360.f)<20.f);
        for(int Frame=0;Frame<6;++Frame) F.Step(Dt);
        TestFalse(TEXT("Dash protection is not left active"),F.ASC->HasMatchingGameplayTag(RogueGameplayTags::State_Dashing));
        TestTrue(TEXT("Exit velocity is within normal movement speed"),F.Player->GetVelocity().Size2D()<=651.f);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRogueDashWallTest,"Rogue.Gameplay.Dash.WallCollisionAndContinuedMovement",RogueDashMovementTests::Flags)
bool FRogueDashWallTest::RunTest(const FString& Parameters)
{
    RogueDashMovementTests::FFixture F;
    if(!F.Init()) return false;
    RogueTestWorld::StaticBox(F.World,FVector(220,0,150),FVector(20,500,150));
    if(!F.Activate()) return false;
    for(int I=0;I<30;++I) F.Step(1.f/60.f,true);
    TestTrue(TEXT("Dash cannot cross a wall"),F.Player->GetActorLocation().X<165.f);
    TestFalse(TEXT("Wall cannot leave dash protection stuck"),F.ASC->HasMatchingGameplayTag(RogueGameplayTags::State_Dashing));
    const float StartY=F.Player->GetActorLocation().Y;
    for(int I=0;I<20;++I)
    {
        F.Player->AddMovementInput(FVector::RightVector);
        F.Step(1.f/60.f);
    }
    TestTrue(TEXT("Movement continues without a release/repress after dashing"),F.Player->GetActorLocation().Y>StartY+50.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRogueDashCancelTest,"Rogue.Gameplay.Dash.CancelRemovesOnlyDashMotion",RogueDashMovementTests::Flags)
bool FRogueDashCancelTest::RunTest(const FString& Parameters)
{
    RogueDashMovementTests::FFixture F;
    if(!F.Init() || !F.Activate()) return false;
    F.Step(.04f);
    TestTrue(TEXT("CharacterMovement owns the dash source"),F.Player->GetCharacterMovement()->GetRootMotionSource(TEXT("RogueDash")).IsValid());
    F.ASC->CancelAllAbilities();
    F.Step(.02f);
    TestFalse(TEXT("Cancel cleans up dash motion"),F.Player->GetCharacterMovement()->GetRootMotionSource(TEXT("RogueDash")).IsValid());
    TestFalse(TEXT("Cancel clears dash invulnerability"),F.ASC->HasMatchingGameplayTag(RogueGameplayTags::State_Dashing));
    return true;
}
#endif
