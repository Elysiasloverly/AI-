#include "Player/RoguePerfectDodgeComponent.h"
#include "Combat/Visuals/RogueNiagaraMeshVisual.h"
#include "Player/RogueCharacter.h"
#include "Player/RoguePlayerBalanceAsset.h"
#include "AbilitySystem/RogueGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "Enemies/RogueEnemy.h"
#include "Combat/Visuals/RogueCombatFocusSubsystem.h"
#include "Combat/Visuals/RogueBattleCameraModifier.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

URoguePerfectDodgeComponent::URoguePerfectDodgeComponent()
{
    PrimaryComponentTick.bCanEverTick=true;PrimaryComponentTick.bStartWithTickEnabled=false;
    PrimaryComponentTick.bAllowTickOnDedicatedServer=false;PrimaryComponentTick.TickGroup=TG_PostPhysics;
    SetIsReplicatedByDefault(false);
    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> System(
        TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_DodgeSlip.NS_DodgeSlip"));
    SlipSystem = System.Object;
}
void URoguePerfectDodgeComponent::BeginDash(float Duration)
{
    const auto* Player=Cast<ARogueCharacter>(GetOwner());
    const auto* Balance=Player?Player->GetPlayerBalanceConfiguration():nullptr;
    const FRoguePerfectDodgeConfig Config=Balance?Balance->PerfectDodge:FRoguePerfectDodgeConfig();
    bConsumed=!Config.bEnabled;
    WindowUntil=GetWorld()->GetTimeSeconds()+FMath::Min(Duration,FMath::Max(0.f,Config.WindowSeconds));
}
bool URoguePerfectDodgeComponent::TryPerfectDodge(AActor* DamageSource)
{
    auto* Player=Cast<ARogueCharacter>(GetOwner());
    if(!Player || !Player->HasAuthority() || !Player->IsAlive() || bConsumed ||
        GetWorld()->GetTimeSeconds()>WindowUntil || !IsValid(DamageSource))return false;
    // 弹幕与 Boss 技能传入其敌人来源；环境、自伤和玩家武器不计入完美闪避。
    auto* Enemy=Cast<ARogueEnemy>(DamageSource);
    if(!Enemy)Enemy=Cast<ARogueEnemy>(DamageSource->GetOwner());
    if(!Enemy)Enemy=Cast<ARogueEnemy>(DamageSource->GetInstigator());
    if(!Enemy || Enemy->IsDead() || Enemy->IsAvailableInPool())return false;
    auto* ASC=Player->GetAbilitySystemComponent();
    if(!ASC || !ASC->HasMatchingGameplayTag(RogueGameplayTags::State_Dashing))return false;
    bConsumed=true;++SuccessCount;
    const auto* Balance=Player->GetPlayerBalanceConfiguration();
    const FRoguePerfectDodgeConfig Config=Balance?Balance->PerfectDodge:FRoguePerfectDodgeConfig();
    FGameplayTagContainer Tags(RogueGameplayTags::Cooldown_Dash);
    const auto Handles=ASC->GetActiveEffects(FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(Tags));
    const float Now=GetWorld()->GetTimeSeconds();
    for(const auto Handle:Handles)
    {
        const auto* Effect=ASC->GetActiveGameplayEffect(Handle);
        if(!Effect)continue;
        const float Refund=Effect->GetDuration()*FMath::Clamp(Config.CooldownRefundFraction,0.f,1.f);
        // 保留 GE 总时长，只前移起点，HUD 因而直接跳到返还后的进度。
        if(Refund>=Effect->GetTimeRemaining(Now))ASC->RemoveActiveGameplayEffect(Handle);
        else if(Refund>0)ASC->ModifyActiveEffectStartTime(Handle,-Refund);
    }
    GetWorld()->GetSubsystem<URogueCombatFocusSubsystem>()->RequestSlowMotion(Config.SlowMotionScale,Config.SlowMotionRealSeconds);
    Player->Multicast_PerfectDodgePresentation();
    return true;
}
void URoguePerfectDodgeComponent::PlayPerfectDodgePresentation()
{
    if(GetNetMode()==NM_DedicatedServer)return;
    auto* Player=Cast<ARogueCharacter>(GetOwner());
    if(!Player)return;
    if(auto* PC=Cast<APlayerController>(Player->GetController());PC && PC->IsLocalController())
        if(auto* Camera=URogueBattleCameraModifier::ForPlayer(PC))Camera->PlayDodge(VisualSeconds,Darkness);
    if (SlipSystem)
    {
        const double FootOffset = 12. - Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        FRotator Direction = Player->GetVelocity().GetSafeNormal2D().Rotation();
        if (Player->GetVelocity().IsNearlyZero()) Direction = FRotator(0, Player->GetActorRotation().Yaw, 0);
        if (auto* Particles = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), SlipSystem,
            Player->GetActorLocation() + FVector(0, 0, FootOffset), Direction, FVector::OneVector,
            true, false, ENCPoolMethod::AutoRelease))
        {
            Particles->SetVariableLinearColor(TEXT("User.Tint"), FLinearColor(.48f, .88f, 1.1f));
            Particles->SetVariableFloat(TEXT("User.Duration"), .31f);
            Particles->SetVariableVec2(TEXT("User.CoreSize"), FVector2D(55, 19));
            Particles->SetVariableVec2(TEXT("User.RingSize"), FVector2D(146));
            Particles->SetVariableVec2(TEXT("User.ShardSize"), FVector2D(6, 19));
            Particles->SetVariableInt(TEXT("User.ShardCount"), 7);
            Particles->Activate(true);
        }
    }
    VisualUntil=GetWorld()->GetRealTimeSeconds()+VisualSeconds;NextCapture=0;
    SetComponentTickEnabled(true);CaptureAfterimage();NextCapture=GetWorld()->GetRealTimeSeconds()+.055f;
}
void URoguePerfectDodgeComponent::CaptureAfterimage()
{
    if(!AfterimageMaterial || Images.Num()>=4)return;
    auto* Ghost=GetWorld()->SpawnActor<AActor>();
    Ghost->Tags.Add(TEXT("Rogue.DodgeAfterimage"));
    auto* Root=NewObject<USceneComponent>(Ghost);Ghost->SetRootComponent(Root);Root->RegisterComponent();
    auto* Material=UMaterialInstanceDynamic::Create(AfterimageMaterial,Ghost);
    int32 MeshCount=0;
    for(auto* Original:TInlineComponentArray<UStaticMeshComponent*>(GetOwner()))
    {
        if(!Original->GetStaticMesh() || !Original->IsVisible())continue;
        bool bPlayerModel=false;
        for(auto* Parent=Original->GetAttachParent();Parent;Parent=Parent->GetAttachParent())
            if(Parent->GetFName()==TEXT("Visuals"))bPlayerModel=true;
        if(!bPlayerModel || ++MeshCount>24)continue;
        auto* Copy=NewObject<UStaticMeshComponent>(Ghost);
        Copy->bDisallowNanite=true; // 半透明拖影使用此副本的普通网格回退，不改变原模型。
        Copy->SetupAttachment(Root);Copy->SetStaticMesh(Original->GetStaticMesh());
        for(int32 I=0;I<Copy->GetNumMaterials();++I)Copy->SetMaterial(I,Material);
        Copy->SetCollisionEnabled(ECollisionEnabled::NoCollision);Copy->SetGenerateOverlapEvents(false);
        Copy->SetCanEverAffectNavigation(false);Copy->SetCastShadow(false);Copy->SetReceivesDecals(false);
        Copy->RegisterComponent();Copy->SetWorldTransform(Original->GetComponentTransform());
        URogueNiagaraMeshVisual::Sync(Copy);
    }
    Images.Add({Ghost,Material,GetWorld()->GetRealTimeSeconds()});
}
void URoguePerfectDodgeComponent::TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Fn)
{
    Super::TickComponent(Delta,Type,Fn);
    const double Now=GetWorld()->GetRealTimeSeconds();
    auto* Player=Cast<ARogueCharacter>(GetOwner());
    for(int32 I=Images.Num()-1;I>=0;--I)
    {
        const float Age=Now-Images[I].Birth;
        if(auto* Mat=Images[I].Material.Get())Mat->SetScalarParameterValue(TEXT("Opacity"),.28f*(1-FMath::SmoothStep(0.f,.20f,Age)));
        if(Age>=.20f || !Player || !Player->IsAlive())
        { if(Images[I].Actor.IsValid())Images[I].Actor->Destroy();Images.RemoveAtSwap(I); }
    }
    if(Player && Player->IsAlive() && Now<VisualUntil-.12f && Now>=NextCapture)
    { CaptureAfterimage();NextCapture=Now+.055f; }
    if(Now>=VisualUntil && Images.IsEmpty())SetComponentTickEnabled(false);
}
void URoguePerfectDodgeComponent::ClearAfterimages()
{ for(const auto& Image:Images)if(Image.Actor.IsValid())Image.Actor->Destroy();Images.Empty(); }
void URoguePerfectDodgeComponent::EndPlay(const EEndPlayReason::Type Reason)
{ ClearAfterimages();Super::EndPlay(Reason); }
