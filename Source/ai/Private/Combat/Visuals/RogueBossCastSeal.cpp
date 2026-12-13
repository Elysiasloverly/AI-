#include "Combat/Visuals/RogueBossCastSeal.h"

#include "AbilitySystem/Abilities/RogueBossAttackAbilities.h"
#include "AbilitySystem/Abilities/RogueBossAstralBarrageAbility.h"
#include "Combat/Projectiles/RogueBossAttackActor.h"
#include "Combat/Visuals/RogueBossMonumentLayer.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Enemies/RogueEnemy.h"
#include "Framework/RogueGameState.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Player/RogueCharacter.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
int32 ResolveSealStyle(const FRogueBossSkillRow* Skill)
{
    if (!Skill || !Skill->AbilityClass) return 0;
    const UClass* Ability = Skill->AbilityClass.Get();
    if (Ability->IsChildOf<URogueBossOctagramAbility>()) return 1;
    if (Ability->IsChildOf<URogueBossEndlessRingAbility>()) return 2;
    if (Ability->IsChildOf<URogueBossFlameCrescentsAbility>()) return 3;
    if (Ability->IsChildOf<URogueBossFrostPursuitAbility>() || Ability->IsChildOf<URogueBossFrozenRevivalAbility>()) return 4;
    if (Ability->IsChildOf<URogueBossLastBloomAbility>()) return 5;
    if (Ability->IsChildOf<URogueBossDiamondReversalAbility>()) return 6;
    if (Ability->IsChildOf<URogueBossScarletRainAbility>()) return 7;
    if (Ability->IsChildOf<URogueBossJudgmentRayAbility>() || Ability->IsChildOf<URogueBossSkyfirePillarAbility>()) return 8;
    if (Ability->IsChildOf<URogueBossVoidPrisonAbility>()) return 9;
    if (Ability->IsChildOf<URogueBossCrossfireAbility>()) return 10;
    return 0;
}

FLinearColor ResolveMonumentColor(int32 Style)
{
    switch (Style)
    {
    case 1: return FLinearColor(.39f, .72f, 1.54f);
    case 2: return FLinearColor(1.53f, .92f, .29f);
    case 4: return FLinearColor(.25f, 1.01f, 1.65f);
    case 5: return FLinearColor(.32f, 1.35f, .50f);
    case 6: return FLinearColor(1.60f, .99f, .26f);
    case 7:
    case 10: return FLinearColor(1.61f, .16f, .21f);
    case 9: return FLinearColor(.88f, .28f, 1.67f);
    default: return FLinearColor(1.56f, .49f, .12f);
    }
}
}

ARogueBossCastSeal::ARogueBossCastSeal()
{
    bReplicates = false;
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    SetActorEnableCollision(false);
    SetActorHiddenInGame(true);

    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("CastSealRoot")));
    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> SealSystem(
        TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_BossCastSeal.NS_BossCastSeal"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> SealArt(
        TEXT("/Game/GameAssets/ArtDirection/Niagara/M_BossCastSeal.M_BossCastSeal"));
    PresentationMaterial = SealArt.Object;

    Seal = CreateDefaultSubobject<UNiagaraComponent>(TEXT("GroundSigil"));
    Crown = CreateDefaultSubobject<UNiagaraComponent>(TEXT("CrownSigil"));
    for (UNiagaraComponent* Layer : {Seal.Get(), Crown.Get()})
    {
        Layer->SetupAttachment(RootComponent);
        Layer->SetAutoActivate(false);
        Layer->SetCastShadow(false);
        Layer->SetAsset(SealSystem.Object);
    }
    Crown->SetAbsolute(true, true, true);
    Seal->SetTranslucentSortPriority(3);
    Crown->SetTranslucentSortPriority(1);
}

float ARogueBossCastSeal::ServerTime() const
{
    const UWorld* World = GetWorld();
    const auto* State = World->GetGameState<ARogueGameState>();
    return State ? State->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
}

void ARogueBossCastSeal::ApplyState(const FRogueBossSkillState& State, UMaterialInterface* Material)
{
    if (State.Phase == ERogueBossSkillPhase::Idle || !Material || !PresentationMaterial || !Seal->GetAsset())
    {
        HideSeal();
        return;
    }

    const auto* SkillRow=State.Skill.GetRow<FRogueBossSkillRow>(TEXT("Boss frozen presentation"));
    // 冰封自身带冰晶和倒计时符阵，避免再叠一面通用立体圆盘遮住冰棺。
    if (SkillRow && SkillRow->AbilityClass && SkillRow->AbilityClass->IsChildOf<URogueBossFrozenRevivalAbility>())
    { HideSeal();return; }
    auto* Enemy = Cast<ARogueEnemy>(GetOwner());
    if (!Enemy) return;
    if (!SealMaterial)
    {
        SealMaterial = UMaterialInstanceDynamic::Create(PresentationMaterial, this);
        Seal->SetVariableMaterial(TEXT("User.Presentation"), SealMaterial);
        CrownMaterial = UMaterialInstanceDynamic::Create(PresentationMaterial, this);
        CrownMaterial->SetScalarParameterValue(TEXT("Stage"), 1.f);
        Crown->SetVariableMaterial(TEXT("User.Presentation"), CrownMaterial);
    }
    const bool bNewCast = State.CastId != CastState.CastId || State.Generation != CastState.Generation;
    if (bNewCast)
    {
        const auto* Row = State.Skill.GetRow<FRogueBossSkillRow>(TEXT("Boss cast seal"));
        Style = ResolveSealStyle(Row);
        Spread = Row ? FMath::DegreesToRadians(Row->Attack.SpreadDegrees) : 0.f;
        const UCapsuleComponent* Capsule = Enemy->GetCapsuleComponent();
        CastRadius = FMath::Max(560.f, Capsule->GetScaledCapsuleRadius() * 4.9f);
        if (Style == 3 || Style == 8 || Style == 9) CastRadius = FMath::Max(CastRadius, 670.f);
        Ground = Enemy->GetActorLocation() - FVector(0, 0, Capsule->GetScaledCapsuleHalfHeight());
        FVector HitGround;
        bHasGround = ARogueBossAttackActor::FindGround(GetWorld(), Ground, Enemy, HitGround);
        if (bHasGround) Ground = HitGround;
        StartServerTime = State.PhaseStartServerTime;
        SealMaterial->SetScalarParameterValue(TEXT("Spread"), Spread);
        CrownMaterial->SetScalarParameterValue(TEXT("Spread"), Spread);
    }

    // The new sixteen-orb skill already supplies its own synchronized crown and release waves.
    bUseMonument = !SkillRow || !SkillRow->AbilityClass || !SkillRow->AbilityClass->IsChildOf<URogueBossAstralBarrageAbility>();
    if (bUseMonument && !Orbit)
    {
        Orbit = URogueBossMonumentLayer::CreateLayer(*this, 1);
        CounterOrbit = URogueBossMonumentLayer::CreateLayer(*this, 1);
        ReleaseFront = URogueBossMonumentLayer::CreateLayer(*this, 2);
    }
    if (!bUseMonument && Orbit)
    {
        Orbit->Hide();
        CounterOrbit->Hide();
        ReleaseFront->Hide();
    }

    CastState = State;
    if (State.Phase == ERogueBossSkillPhase::Recovery)
    {
        StartFade();
        return;
    }
    FadeStart = -1.f;
    SetActorHiddenInGame(false);
    SetActorTickEnabled(true);
    Tick(0.f);
    if (bNewCast || !Seal->IsActive()) Seal->Activate(true);
    if (bNewCast || !Crown->IsActive()) Crown->Activate(true);
}

void ARogueBossCastSeal::StartFade()
{
    if (FadeStart < 0.f && !IsHidden())
    {
        FadeStart = ServerTime();
    }
}

void ARogueBossCastSeal::HideSeal()
{
    StartFade();
    CastState = {};
}

void ARogueBossCastSeal::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (FadeStart >= 0.f)
    {
        const float Fade = 1.f - FMath::SmoothStep(0.f, .24f, ServerTime() - FadeStart);
        if (Fade <= 0.f)
        {
            Seal->DeactivateImmediate();
            Crown->DeactivateImmediate();
            if (Orbit) { Orbit->Hide(); CounterOrbit->Hide(); ReleaseFront->Hide(); }
            SetActorHiddenInGame(true);
            SetActorTickEnabled(false);
            FadeStart = -1.f;
            return;
        }
        FLinearColor GroundFrame = SealFrame;
        FLinearColor AirFrame = CrownFrame;
        GroundFrame.G *= Fade;
        AirFrame.G *= Fade;
        SealMaterial->SetVectorParameterValue(TEXT("EffectState"), GroundFrame);
        CrownMaterial->SetVectorParameterValue(TEXT("EffectState"), AirFrame);
        if (Orbit) { Orbit->Hide(); CounterOrbit->Hide(); ReleaseFront->Hide(); }
        return;
    }
    const auto* Enemy = Cast<ARogueEnemy>(GetOwner());
    const auto* GameState = GetWorld()->GetGameState<ARogueGameState>();
    if (!Enemy || Enemy->IsDead() || Enemy->IsAvailableInPool() || !Enemy->IsBoss()
        || Enemy->GetPresentationGeneration() != CastState.Generation || (GameState && GameState->IsGameOver()))
    {
        HideSeal();
        return;
    }

    const float Now = ServerTime();
    const float PhaseAge = FMath::Max(0.f, Now - CastState.PhaseStartServerTime);
    const float PhaseLength = FMath::Max(.05f, CastState.PhaseEndServerTime - CastState.PhaseStartServerTime);
    const float Progress = FMath::Clamp(PhaseAge / PhaseLength, 0.f, 1.f);
    const float Age = FMath::Max(0.f, Now - StartServerTime);
    const float Pulse = CastState.PulseIndex > 0 ? FMath::Exp(-PhaseAge * 14.f) : 0.f;
    float Yaw = Style == 1 ? Enemy->GetActorRotation().Yaw : 0.f;
    if (Style == 3)
    {
        const FVector Aim = IsValid(CastState.Target) ? CastState.Target->GetActorLocation() : CastState.TargetLocation;
        Yaw = (Aim - Enemy->GetActorLocation()).Rotation().Yaw;
    }
    FVector Position = Enemy->GetActorLocation();
    Position.Z = Ground.Z + (bHasGround ? 9.f : 12.f);
    const float Size = CastRadius * (.93f + .07f * FMath::SmoothStep(0.f, .24f, Age));
    SetActorLocationAndRotation(Position, FRotator(0, Yaw, 0));
    Seal->SetVariableVec2(TEXT("User.PlaneSize"), FVector2D(Size * 2.f));

    const bool bCharging = CastState.Phase == ERogueBossSkillPhase::Charging;
    const bool bVolley = Style == 1 || Style == 2;
    const bool bFrost = Style == 4 && Orbit && GetDefault<URogueBossMonumentLayer>()->HasFrostArt();
    const float DisplayWeight = bCharging ? 1.f : FMath::Lerp(.38f, 1.f, Pulse);
    SealFrame = FLinearColor(Progress, FMath::SmoothStep(0.f, .11f, Age) * (Style == 3 ? .55f : .78f) * DisplayWeight, Style, Pulse);
    if (bVolley) SealFrame.G *= .15f;
    if (bFrost) SealFrame.G = 0.f;
    SealMaterial->SetVectorParameterValue(TEXT("EffectState"), SealFrame);

    // 每端面向本地镜头放置开口符阵，中心留空，让 Boss 的身体和动作仍然清晰。
    FVector CameraLocation;
    FRotator CameraRotation;
    FVector Facing(0, -1, 1);
    FVector CrownCenter(Position.X, Position.Y, Ground.Z + Size * 1.02f);
    if (const auto* Controller = GetWorld()->GetFirstPlayerController())
    {
        Controller->GetPlayerViewPoint(CameraLocation, CameraRotation);
        Facing = (CameraLocation - CrownCenter).GetSafeNormal();
    }
    const float CrownSize = Size * (.86f + .11f * Pulse) * (Style==3 ? .88f : 1.f);
    Crown->SetWorldLocationAndRotation(CrownCenter - Facing * 85.f, FRotationMatrix::MakeFromZ(Facing).Rotator());
    Crown->SetVariableVec2(TEXT("User.PlaneSize"), FVector2D(CrownSize * 2.f));
    CrownFrame = FLinearColor(Progress, FMath::SmoothStep(.05f, .36f, Age) * (Style == 3 ? .34f : .62f) * DisplayWeight, Style, Pulse);
    if (bVolley || bFrost) CrownFrame.G = 0.f;
    CrownMaterial->SetVectorParameterValue(TEXT("EffectState"), CrownFrame);

    if (!Orbit || !bUseMonument) return;

    if (bFrost)
    {
        // A single floating crest behind the caster leaves the ground to the locks.
        const FVector Center = CrownCenter - Facing * 124.f - FVector::UpVector * Size * .37f;
        const FRotator Face = FRotationMatrix::MakeFromZY(Facing, FVector::UpVector).Rotator();
        const float Bloom = FMath::SmoothStep(0.f, .24f, Age);
        Orbit->Draw(Center, Face, FVector2D(Size * (1.58f + .063f * Pulse)),
            ERogueMonumentShape::FrostCrest, FLinearColor::White, Age, Progress, .88f * Bloom, Pulse);
        CounterOrbit->Hide();
        ReleaseFront->Hide();
        return;
    }
    if (bVolley)
    {
        // Follow the caster's replicated yaw for Octagram. The repeated ring has its own cadence.
        const bool bSpin = Style == 1;
        const auto Shape = bSpin ? ERogueMonumentShape::WindRose : ERogueMonumentShape::Beads;
        const float Form = FMath::SmoothStep(.01f, .24f, Age);
        const float Turn = bSpin ? Yaw : -Age * 24.f;
        const float Travel = FMath::Frac(Age * (bSpin ? 1.25f : 2.f));
        Orbit->Draw(Position + FVector(0, 0, 8), FRotator(0, Turn, 0), FVector2D(Size * 2.50f),
            Shape, FLinearColor::White, Age, Progress, Form, Pulse);
        CounterOrbit->Draw(CrownCenter + FVector(0, 0, Size * .21f), FRotator(0, Turn, bSpin ? 9.f : -11.f),
            FVector2D(Size * 1.38f), Shape, FLinearColor::White, Age, Progress, Form * .57f, Pulse);
        ReleaseFront->Draw(Position + FVector(0, 0, 19), FRotator(0, Turn, 0),
            FVector2D(Size * (1.33f + Travel * 2.62f)), Shape, FLinearColor::White,
            Age, Progress, Form * .61f * FMath::Sin(UE_PI * Travel), Pulse);
        return;
    }
    const FLinearColor Tint = ResolveMonumentColor(Style);
    const float Rise = FMath::SmoothStep(.04f, .42f, Age);
    const float RingSize = Size * (2.40f + .25f * Pulse);
    const FVector High = CrownCenter + FVector(0, 0, Size * .47f);
    Orbit->Draw(CrownCenter, FRotator(19, Age * 31.f, 12), FVector2D(RingSize),
        ERogueMonumentShape::Diadem, Tint, Progress, Rise * (bCharging ? .88f : .61f * Pulse), Pulse);
    CounterOrbit->Draw(High, FRotator(-21, -Age * 24.f, -9), FVector2D(RingSize * .77f),
        ERogueMonumentShape::Seal, Tint, Progress, Rise * (bCharging ? .56f : .36f * Pulse), Pulse);
    const float Wave = FMath::Clamp(PhaseAge / .67f, 0.f, 1.f);
    ReleaseFront->Draw(Position + FVector(0, 0, 21), FRotator(0, Yaw + Age * 8.f, 0), FVector2D(Size * 4.1f),
        ERogueMonumentShape::ShockFront, Tint, Wave, CastState.PulseIndex > 0 ? FMath::Square(1.f - Wave) : 0.f, Pulse);
}