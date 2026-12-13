#include "Combat/Projectiles/RogueBossAstralBarrage.h"
#include "Audio/RogueMusicSubsystem.h"

#include "AbilitySystem/RogueAbilitySystemLibrary.h"
#include "AbilitySystem/RogueGameplayTags.h"
#include "Combat/Projectiles/RogueBossAttackActor.h"
#include "Combat/Visuals/RogueCombatCameraModifier.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/Data/RogueBossSkillTypes.h"
#include "Enemies/RogueEnemy.h"
#include "Framework/RogueGameState.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraComponent.h"
#include "Combat/Visuals/RogueNiagaraMeshVisual.h"
#include "Engine/StaticMesh.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Player/RogueCharacter.h"
#include "Player/RoguePlayerQuery.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr float OrbitRadius = 390.f;
constexpr float OrbitDegreesPerSecond = 115.f;
constexpr float FullOrbitHold = .72f;
constexpr float MinimumFormationSeconds = .45f;
constexpr float ImpactTailSeconds = .68f;

int32 OrbCountFor(const FRogueBossSkillRow& Settings)
{
    return FMath::Clamp(Settings.Attack.AstralOrbCount, 1, FRogueBossAttackSettings::MaxAstralOrbCount);
}

float ShotIntervalFor(const FRogueBossSkillRow& Settings)
{
    return FMath::Clamp(Settings.PulseInterval, .25f, .6f);
}

float WarningSecondsFor(const FRogueBossSkillRow& Settings)
{
    return FMath::Clamp(Settings.Attack.WarningSeconds, .65f, 1.5f);
}
}

ARogueBossAstralBarrage::ARogueBossAstralBarrage()
{
    bReplicates = true;
    bAlwaysRelevant = true;
    SetReplicateMovement(false);
    SetNetUpdateFrequency(20.f);
    PrimaryActorTick.bCanEverTick = true;
    SetActorEnableCollision(false);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("BarrageRoot")));

    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> OrbAsset(TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_BossAstralOrb.NS_BossAstralOrb"));
    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> CrownAsset(TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_BossAstralCrown.NS_BossAstralCrown"));
    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> TrailAsset(TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_BossAstralTrail.NS_BossAstralTrail"));
    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> WarningAsset(TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_BossAstralWarning.NS_BossAstralWarning"));
    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> ImpactAsset(TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_BossAstralImpact.NS_BossAstralImpact"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> WarningMaterial(TEXT("/Game/GameAssets/ArtDirection/Niagara/M_AstralWarning.M_AstralWarning"));
    OrbSystem = OrbAsset.Object;
    CrownSystem = CrownAsset.Object;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Frame(TEXT("/Game/GameAssets/SeasonAtlas/SM_Season_Meridian/StaticMeshes/SM_Season_Meridian.SM_Season_Meridian"));
    MeridianMesh = Frame.Object;
    TrailSystem = TrailAsset.Object;
    WarningSystem = WarningAsset.Object;
    ImpactSystem = ImpactAsset.Object;
    WarningArt = WarningMaterial.Object;
}

float ARogueBossAstralBarrage::GetMinimumCastDuration(const FRogueBossSkillRow& Settings)
{
    // The ordinary firing phase starts after ChargeSeconds. Budget the remaining
    // orbit hold, every launch, the final warning/impact and its visible tail.
    return FMath::Max(0.f, MinimumFormationSeconds - Settings.ChargeSeconds) + FullOrbitHold
        + (OrbCountFor(Settings) - 1) * ShotIntervalFor(Settings)
        + WarningSecondsFor(Settings) + ImpactTailSeconds + .1f;
}

void ARogueBossAstralBarrage::Initialize(ARogueCharacter* Target, const FRogueBossSkillRow& Settings)
{
    const auto* Boss = Cast<ARogueEnemy>(GetOwner());
    if (!HasAuthority() || !Boss || State.bInitialized) return;

    PreferredTarget = Target;
    SpawnCycle = Boss->GetSpawnCycleId();
    State.Generation = Boss->GetPresentationGeneration();
    State.CrownOrigin = CrownOrigin();
    State.StartedAt = ServerTime();
    State.FormationSeconds = FMath::Max(MinimumFormationSeconds, Settings.ChargeSeconds);
    State.ImpactRadius = FMath::Clamp(Settings.Attack.Radius, 80.f, 380.f);
    WarningSeconds = WarningSecondsFor(Settings);
    ShotInterval = ShotIntervalFor(Settings);
    NextWarningAt = State.StartedAt + State.FormationSeconds + FullOrbitHold;
    Damage = Boss->GetContactDamage() * FMath::Max(0.f, Settings.Attack.DamageScale);
    State.OrbCount = OrbCountFor(Settings);
    State.Strikes.Reserve(State.OrbCount);
    State.bInitialized = true;
    ForceNetUpdate();
}

float ARogueBossAstralBarrage::ServerTime() const
{
    const auto* GameState = GetWorld()->GetGameState();
    return GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

FVector ARogueBossAstralBarrage::CrownOrigin() const
{
    if (const auto* Boss = Cast<ARogueEnemy>(GetOwner()))
    {
        const double HalfHeight = Boss->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        return Boss->GetActorLocation() + FVector(0, 0, HalfHeight + 170.);
    }
    return State.CrownOrigin;
}

float ARogueBossAstralBarrage::OrbBirthAge(int32 Index) const
{
    const float Progress = float(Index) / FMath::Max(1, State.OrbCount - 1);
    return State.FormationSeconds * FMath::Lerp(.07f, .76f, Progress);
}

FVector ARogueBossAstralBarrage::OrbitLocation(int32 Index, float Time) const
{
    const float Age = FMath::Max(0.f, Time - State.StartedAt);
    const float Born = OrbBirthAge(Index);
    const float Form = FMath::SmoothStep(Born, Born + State.FormationSeconds * .2f, Age);
    const float Angle = FMath::DegreesToRadians(Index * (360.f / State.OrbCount) + Age * OrbitDegreesPerSecond);
    float Sin, Cos;
    FMath::SinCos(&Sin, &Cos, Angle);
    return CrownOrigin() + FVector(Cos * OrbitRadius * Form, Sin * OrbitRadius * Form,
        (1.f - Form) * 100.f + FMath::Sin(Angle * 2.f) * 34.f);
}

bool ARogueBossAstralBarrage::QueueStrike(float Now)
{
    ARogueCharacter* Target = PreferredTarget.Get();
    if (!IsValid(Target) || !Target->IsAlive())
    {
        Target = RoguePlayerQuery::FindNearestAlivePlayer(GetWorld(), GetActorLocation());
        PreferredTarget = Target;
    }
    if (!Target) return false;

    FVector Ground;
    if (!ARogueBossAttackActor::FindGround(GetWorld(), Target->GetActorLocation(), Target, Ground)) return false;

    const int32 Index = State.Strikes.Num();
    FRogueAstralStrike& Strike = State.Strikes.AddDefaulted_GetRef();
    Strike.Ground = Ground;
    Strike.WarningAt = Now;
    Strike.ImpactAt = Now + WarningSeconds;
    Strike.LaunchAt = Now + .23f;
    Strike.Departure = OrbitLocation(Index, Strike.LaunchAt);
    ForceNetUpdate();
    return true;
}

void ARogueBossAstralBarrage::ResolveStrike(const FRogueAstralStrike& Strike)
{
    if (Damage <= 0.f) return;

    TArray<ARogueCharacter*, TInlineAllocator<4>> Players;
    RoguePlayerQuery::CollectAlivePlayers(GetWorld(), Players);
    for (auto* Player : Players)
    {
        const FVector Location = Player->GetActorLocation();
        const double Feet = Location.Z - Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        if (FMath::Abs(Feet - Strike.Ground.Z) > 170. || FVector::DistSquared2D(Location, Strike.Ground) > FMath::Square(State.ImpactRadius))
        {
            continue;
        }
        RogueAbilitySystem::ApplyDamageToTarget(GetOwner(), Player, Damage, RogueGameplayTags::Damage_Source_Area);
    }
}

UNiagaraComponent* ARogueBossAstralBarrage::AddVisual(UNiagaraSystem* System)
{
    if (!System) return nullptr;

    auto* Visual = NewObject<UNiagaraComponent>(this);
    Visual->SetAutoActivate(false);
    Visual->SetAsset(System);
    Visual->SetupAttachment(RootComponent);
    Visual->SetCastShadow(false);
    Visual->RegisterComponent();
    return Visual;
}

void ARogueBossAstralBarrage::PlayImpact(const FRogueAstralStrike& Strike, int32 Index)
{
    if (auto* Audio=URogueMusicSubsystem::GetAudioSystem(this))
        Audio->PlayEventSound(TEXT("AstralFall"), .43f, .095f, true);
    if (!ImpactSystem) return;
    auto* Burst = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), ImpactSystem,
        FVector(Strike.Ground) + FVector(0, 0, 15), FRotator::ZeroRotator, FVector::OneVector,
        true, false, ENCPoolMethod::AutoRelease);
    if (!Burst) return;

    const float Radius = State.ImpactRadius;
    const bool bFinal = Index == State.OrbCount - 1;
    Burst->SetVariableLinearColor(TEXT("User.Tint"), bFinal ? FLinearColor(1.f, .78f, .28f) : FLinearColor(.82f, .40f, 1.f));
    Burst->SetVariableVec2(TEXT("User.CoreSize"), FVector2D(Radius * .7f));
    Burst->SetVariableVec2(TEXT("User.RingSize"), FVector2D(Radius * 2.f));
    Burst->SetVariableVec2(TEXT("User.ShardSize"), FVector2D(10.f, 52.f));
    Burst->SetVariableInt(TEXT("User.ShardCount"), bFinal ? 54 : 17);
    Burst->SetVariableFloat(TEXT("User.Duration"), .57f);
    Burst->Activate(true);
    URogueCombatCameraModifier::PlayLocal(GetWorld(), Strike.Ground, bFinal ? .58f : .17f);
}

void ARogueBossAstralBarrage::UpdatePresentation(float Now)
{
    if (Orbs.IsEmpty())
    {
        if (Now-State.StartedAt<.25f)
            if (auto* Audio=URogueMusicSubsystem::GetAudioSystem(this))
                Audio->PlayEventSound(TEXT("AstralCrown"), .54f, .45f, true);
        Orbs.SetNum(State.OrbCount);
        Trails.SetNum(State.OrbCount);
        Warnings.SetNum(State.OrbCount);
        WarningMIDs.SetNum(State.OrbCount);
        // All rings, inlays and suspended jewels share one Niagara mesh renderer.
        if (MeridianMesh)
        {
            Meridian = AddVisual(GetDefault<URogueNiagaraMeshVisual>()->GetAsset());
            if (Meridian)
            {
                Meridian->SetVariableStaticMesh(TEXT("User.Mesh"), MeridianMesh);
                Meridian->SetVariableMaterial(TEXT("User.Presentation"), MeridianMesh->GetMaterial(0));
                Meridian->SetSystemFixedBounds(MeridianMesh->GetBoundingBox().ExpandBy(30.f));
            }
        }
        Crown = AddVisual(CrownSystem);
        if (Crown)
        {
            Crown->SetVariableVec2(TEXT("User.PlaneSize"), FVector2D(OrbitRadius * (State.OrbCount > 16 ? 5.24f : 3.76f)));
            Crown->SetWorldLocation(CrownOrigin());
            Crown->Activate(true);
        }
    }
    const float Age = Now - State.StartedAt;
    const int32 Tiers = FMath::DivideAndRoundUp(int32(State.OrbCount), 16);
    const FVector OrbitCenter = CrownOrigin();
    const bool bLast = State.Strikes.Num() == State.OrbCount;
    const float Fold = bLast ? FMath::SmoothStep(0.f, .38f, Now-State.Strikes.Last().LaunchAt) : 0.f;
    const float Rise = FMath::SmoothStep(0.f, FMath::Max(.25f, State.FormationSeconds*.68f), Age);
    const float Spread = FMath::Lerp(1.f,1.29f,FMath::Clamp((Tiers-1)*.5f,0.f,1.f));
    if (Meridian && Fold < 1.f)
    {
        const float Open = FMath::Max(.01f, Rise*(1.f-Fold));
        const FRotator Spin(6.f*FMath::Sin(Age*1.3f),32.f*Age,6.f*FMath::Cos(Age*1.3f));
        Meridian->SetWorldLocationAndRotation(OrbitCenter+FVector(0,0,145.f+45.f*Fold),Spin);
        Meridian->SetWorldScale3D(FVector(Spread*Open,Spread*Open,FMath::Sqrt(Open)));
        if (!Meridian->IsActive()) Meridian->Activate(true);
    }
    else if (Meridian && Meridian->IsActive()) Meridian->DeactivateImmediate();
    if (Crown)
    {
        Crown->SetWorldLocationAndRotation(OrbitCenter + FVector(0, 0, 128.f), FRotator(0, -Age * 29.f, 0));
        if (State.Strikes.Num() == State.OrbCount && Now >= State.Strikes.Last().LaunchAt && Crown->IsActive()) Crown->DeactivateImmediate();
    }

    for (int32 Index = 0; Index < State.OrbCount; ++Index)
    {
        const FRogueAstralStrike* Strike = State.Strikes.IsValidIndex(Index) ? &State.Strikes[Index] : nullptr;
        if (Strike && Now >= Strike->ImpactAt)
        {
            if (Orbs[Index]) { Orbs[Index]->DestroyComponent(); Orbs[Index] = nullptr; }
            if (Trails[Index]) { Trails[Index]->DestroyComponent(); Trails[Index] = nullptr; }
            if (Warnings[Index])
            {
                // Reuse the decal for a brief, non-red afterimage. The warning ends on the server hit.
                const bool bFinisher = Index + 1 == State.OrbCount;
                const float Fade = (Now - Strike->ImpactAt) / (bFinisher ? .54f : .21f);
                if (Fade < 1.f && WarningMIDs[Index])
                {
                    WarningMIDs[Index]->SetVectorParameterValue(TEXT("EffectState"),
                        FLinearColor(1.f, 1.f, bFinisher ? 1.f : 0.f, FMath::Max(.001f, Fade)));
                }
                else
                {
                    Warnings[Index]->DestroyComponent();
                    Warnings[Index] = nullptr;
                    WarningMIDs[Index] = nullptr;
                }
            }
            if (Index >= PresentedCount)
            {
                PresentedCount = Index + 1;
                if (Now - Strike->ImpactAt < .25f) PlayImpact(*Strike, Index);
            }
            continue;
        }

        if (Age < OrbBirthAge(Index)) continue;

        const bool bInFlight = Strike && Now >= Strike->LaunchAt;
        FVector Location = OrbitLocation(Index, Now);
        // Keep the authoritative launch point and ground strike unchanged.
        // Split dense casts across elevated orbits and blend back during flight.
        const float Tier = Tiers > 1 ? float(Index % Tiers) / (Tiers - 1) : 0.f;
        const float Form = FMath::SmoothStep(OrbBirthAge(Index), OrbBirthAge(Index) + State.FormationSeconds * .20f, Age);
        const float Clock = bInFlight ? Strike->LaunchAt : Now;
        const float Azimuth = FMath::DegreesToRadians(Index * (360.f / State.OrbCount)
            + (Clock - State.StartedAt) * OrbitDegreesPerSecond);
        const FVector Offset = FVector(FMath::Cos(Azimuth), FMath::Sin(Azimuth), 0) * (96.f + 335.f * Tier)
            + FVector(0, 0, 102.f + 265.f * Tier + 60.f * FMath::Sin(3.f * Azimuth));
        Location += Offset * Form;
        if (bInFlight)
        {
            const float T = FMath::Clamp((Now - Strike->LaunchAt) / (Strike->ImpactAt - Strike->LaunchAt), 0.f, 1.f);
            Location = FMath::Lerp(FVector(Strike->Departure), FVector(Strike->Ground), T);
            Location.Z += 285.f * FMath::Sin(T * UE_PI);
            Location += Offset * (1.f - FMath::SmoothStep(0.f, .84f, T));
        }
        if (!Orbs[Index]) Orbs[Index] = AddVisual(OrbSystem);
        if (Orbs[Index])
        {
            Orbs[Index]->SetWorldLocation(Location);
            const float Pulse = .15f * FMath::Cos(Age * 4.f + Index);
            const float OrbSize = bInFlight ? (Index+1 == State.OrbCount ? 3.25f : 2.6f)
                : (Strike ? 2.45f : (Tiers > 1 ? 1.82f : 2.02f) + Pulse) * (.28f+.72f*Form);
            Orbs[Index]->SetWorldScale3D(FVector(OrbSize));
            if (!Orbs[Index]->IsActive()) Orbs[Index]->Activate(true);
        }
        if (bInFlight && !Trails[Index]) Trails[Index] = AddVisual(TrailSystem);
        if (Trails[Index])
        {
            Trails[Index]->SetWorldLocation(Location);
            if (!Trails[Index]->IsActive())
            {
                Trails[Index]->SetVariableFloat(TEXT("User.Width"), 209.f);
                Trails[Index]->SetVariableFloat(TEXT("User.Duration"), .35f);
                Trails[Index]->Activate(true);
            }
        }

        if (!Strike || Now < Strike->WarningAt) continue;
        const float Progress = FMath::Clamp((Now - Strike->WarningAt) / (Strike->ImpactAt - Strike->WarningAt), 0.f, 1.f);
        if (!Warnings[Index] && WarningArt)
        {
            Warnings[Index] = AddVisual(WarningSystem);
            if (Warnings[Index])
            {
                WarningMIDs[Index] = UMaterialInstanceDynamic::Create(WarningArt, Warnings[Index]);
                Warnings[Index]->SetVariableMaterial(TEXT("User.Presentation"), WarningMIDs[Index]);
                Warnings[Index]->SetVariableVec3(TEXT("User.DecalSize"), FVector(260.f, State.ImpactRadius * 2.f, State.ImpactRadius * 2.f));
                Warnings[Index]->SetWorldLocation(FVector(Strike->Ground) + FVector(0, 0, 8));
            }
        }
        if (Warnings[Index])
        {
            WarningMIDs[Index]->SetVectorParameterValue(TEXT("EffectState"), FLinearColor(Progress, 1.f, Index == State.OrbCount - 1 ? 1.f : 0.f, 0.f));
            if (!Warnings[Index]->IsActive()) Warnings[Index]->Activate(true);
        }
    }
}

void ARogueBossAstralBarrage::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!State.bInitialized || State.OrbCount <= 0) return;
    const float Now = ServerTime();

    if (HasAuthority())
    {
        const auto* Boss = Cast<ARogueEnemy>(GetOwner());
        const auto* GameState = GetWorld()->GetGameState<ARogueGameState>();
        if ((GameState && GameState->IsGameOver()) || !IsValid(Boss) || Boss->IsDead() || Boss->IsAvailableInPool() || Boss->GetSpawnCycleId() != SpawnCycle
            || Boss->GetPresentationGeneration() != State.Generation)
        {
            Destroy();
            return;
        }

        if (State.Strikes.Num() < State.OrbCount && Now >= NextWarningAt)
        {
            const bool bQueued = QueueStrike(Now);
            NextWarningAt = bQueued ? FMath::Max(NextWarningAt + ShotInterval, Now + ShotInterval * .5f) : Now + .12f;
        }
        while (ResolvedCount < State.Strikes.Num() && Now >= State.Strikes[ResolvedCount].ImpactAt)
        {
            ResolveStrike(State.Strikes[ResolvedCount++]);
        }
        if (ResolvedCount == State.OrbCount && Now >= State.Strikes.Last().ImpactAt + ImpactTailSeconds)
        {
            Destroy();
            return;
        }
    }

    if (GetNetMode() != NM_DedicatedServer && FApp::CanEverRender()) UpdatePresentation(Now);
}

void ARogueBossAstralBarrage::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ARogueBossAstralBarrage, State);
}
