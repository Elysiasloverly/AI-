#include "Combat/Projectiles/RogueIceFlameField.h"
#include "Combat/Targeting/RogueEnemyTrackerSubsystem.h"
#include "AbilitySystem/RogueAbilitySystemLibrary.h"
#include "AbilitySystem/RogueGameplayTags.h"
#include "Enemies/RogueEnemy.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

ARogueIceFlameField::ARogueIceFlameField()
{
    bReplicates=true;NetUpdateFrequency=5;MinNetUpdateFrequency=2;
    PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.bStartWithTickEnabled=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    FieldVisual = CreateDefaultSubobject<UNiagaraComponent>(TEXT("IceFlameVisual"));
    FieldVisual->SetupAttachment(RootComponent);
    FieldVisual->SetRelativeLocation(FVector(0, 0, 5));
    FieldVisual->SetAutoActivate(false);
    FieldVisual->SetCastShadow(false);
    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> FieldSystem(
        TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_IceFlameField.NS_IceFlameField"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Boundary(
        TEXT("/Game/GameAssets/ArtDirection/Niagara/M_IceFlameBoundary.M_IceFlameBoundary"));
    FieldVisual->SetAsset(FieldSystem.Object);
    FieldBoundaryMaterial = Boundary.Object;
    SetActorEnableCollision(false);SetActorHiddenInGame(true);
}

float ARogueIceFlameField::Clock() const
{
    const auto* GS=GetWorld()?GetWorld()->GetGameState():nullptr;
    return GS?GS->GetServerWorldTimeSeconds():GetWorld()->GetTimeSeconds();
}

void ARogueIceFlameField::Activate(AActor* Source,const FVector& Location,const FVector& Normal,float Radius,float DamagePerSecond,const FRogueIceFlameCombatSettings& Settings)
{
    if(GetNetMode()==NM_Client || !HasAuthority())return;
    const bool bFresh=!View.bActive;
    if(bFresh){ReleaseSlows();LastDamageTime=Clock();View.StartTime=Clock();}
    SetOwner(Source);Combat=Settings;
    DPS=bFresh?FMath::Max(0.f,DamagePerSecond):FMath::Max(DPS,DamagePerSecond);
    View.Radius=bFresh?Radius:FMath::Max(View.Radius,Radius);
    View.Location=Location;View.Normal=Normal.GetSafeNormal();View.EndTime=Clock()+FMath::Max(.1f,Settings.Lifetime);
    View.bActive=true;++View.Sequence;OnRep_View();ForceNetUpdate();
}

void ARogueIceFlameField::OnRep_View()
{
    SetActorHiddenInGame(!View.bActive);
    SetActorTickEnabled(View.bActive);
    SetActorTickInterval(GetNetMode() == NM_DedicatedServer ? .1f : .05f);
    if (!View.bActive)
    {
        FieldVisual->DeactivateImmediate();
        return;
    }

    SetActorLocationAndRotation(View.Location, FRotationMatrix::MakeFromZ(View.Normal).Rotator());
    if (GetNetMode() == NM_DedicatedServer || !FieldVisual->GetAsset()) return;

    if (!GroundMID && FieldBoundaryMaterial)
    {
        GroundMID = UMaterialInstanceDynamic::Create(FieldBoundaryMaterial, this);
        FieldVisual->SetVariableMaterial(TEXT("User.Presentation"), GroundMID);
    }
    const float DiameterScale = View.Radius / 50.f;
    FieldVisual->SetRelativeScale3D(FVector(DiameterScale, DiameterScale, FlameHeight / 90.f));
    FieldVisual->SetVariableVec2(TEXT("User.PlaneSize"), FVector2D(View.Radius * 2.f));
    UpdateVisuals();
    if (!FieldVisual->IsActive()) FieldVisual->Activate(true);
}

void ARogueIceFlameField::UpdateVisuals()
{
    if (!GroundMID) return;
    const float Now = Clock();
    const float Age = FMath::Max(0.f, Now - View.StartTime);
    const float Fade = FMath::SmoothStep(0.f, .16f, Age) * FMath::SmoothStep(0.f, .6f, View.EndTime - Now);
    GroundMID->SetVectorParameterValue(TEXT("EffectState"), FLinearColor(Age, Fade, 0.f, 0.f));
}

void ARogueIceFlameField::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);if(!View.bActive)return;
    const float Now=Clock();
    if(GetNetMode()!=NM_DedicatedServer)UpdateVisuals();
    if(GetNetMode()==NM_Client)return; // The replicated field never applies client damage or movement status.
    if(!IsValid(GetOwner())){Deactivate();return;}
    const float Until=FMath::Min(Now,View.EndTime);
    const bool bDamageDue=Until-LastDamageTime>=FMath::Max(.1f,Combat.DamageInterval) || Now>=View.EndTime;
    const float Amount=bDamageDue?DPS*FMath::Max(0.f,Until-LastDamageTime):0;
    if(bDamageDue)LastDamageTime=Until;
    TMap<TWeakObjectPtr<ARogueEnemy>,uint32> Inside;
    if(auto* Tracker=GetWorld()->GetSubsystem<URogueEnemyTrackerSubsystem>())
    {
        TArray<ARogueEnemy*> Enemies;Tracker->CollectEnemiesInRange(View.Location,View.Radius,Enemies,0,false);
        for(auto* Enemy:Enemies)
        {
            if(!IsValid(Enemy)||Enemy->IsDead())continue;
            const FVector Feet=Enemy->GetActorLocation()-FVector::UpVector*Enemy->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
            if(FMath::Abs(Feet.Z-View.Location.Z)>Combat.HeightTolerance || FVector::DistSquared2D(Feet,View.Location)>FMath::Square(View.Radius))continue;
            Inside.Add(Enemy,Enemy->GetPresentationGeneration());
            Enemy->RefreshMovementSlow(this,Combat.SlowFraction,.3f);
            if(Amount>0)RogueAbilitySystem::ApplyDamageToTarget(GetOwner(),Enemy,Amount,RogueGameplayTags::Damage_Source_Area);
        }
    }
    for(const auto& Pair:SlowedEnemies)
        if(auto* E=Pair.Key.Get();E&&!Inside.Contains(E)&&E->GetPresentationGeneration()==Pair.Value)E->ClearMovementSlow(this);
    SlowedEnemies=MoveTemp(Inside);
    if(Now>=View.EndTime)Deactivate();
}

void ARogueIceFlameField::ReleaseSlows()
{
    for(const auto& Pair:SlowedEnemies)
        if(auto* E=Pair.Key.Get();E&&E->GetPresentationGeneration()==Pair.Value)E->ClearMovementSlow(this);
    SlowedEnemies.Reset();
}
void ARogueIceFlameField::Deactivate()
{
    if(GetNetMode()==NM_Client)return;
    ReleaseSlows();View.bActive=false;++View.Sequence;OnRep_View();SetOwner(nullptr);ForceNetUpdate();
}
void ARogueIceFlameField::EndPlay(const EEndPlayReason::Type Reason)
{
    ReleaseSlows();Super::EndPlay(Reason);
}
void ARogueIceFlameField::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ARogueIceFlameField,View);}
