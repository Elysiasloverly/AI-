#include "AbilitySystem/Abilities/RogueBossAttackAbilities.h"
#include "Combat/Projectiles/RogueBossAttackActor.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/RogueEnemy.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Player/RogueCharacter.h"
#include "World/RogueArenaBoundary.h"

void URogueBossSkyfirePillarAbility::OnChargeStarted_Implementation(const FRogueBossSkillState& Context)
{
    auto* Enemy = GetSkillEnemy();
    if (!Enemy) return;
    FVector Landing = Context.TargetLocation;
    if (IsValid(Context.Target))
        Landing = Context.Target->GetActorLocation() - FVector(0, 0, Context.Target->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    FVector Ground;
    if (ARogueBossAttackActor::FindGround(GetWorld(), Landing, Enemy, Ground)) Landing = Ground;
    Pillar = SpawnEffect(ERogueBossAttackShape::SkyfirePillar, Landing, FVector::UpVector, false, GetCastSettings().DurationSeconds);
    TrackActorUntilSkillEnds(Pillar.Get());
}

void URogueBossSkyfirePillarAbility::OnSkillPulse_Implementation(const FRogueBossSkillState& Context)
{
    if (!Pillar.IsValid()) OnChargeStarted_Implementation(Context);
    if (Pillar.IsValid()) Pillar->Release(FVector::UpVector);
}

void URogueBossCrossfireAbility::OnSkillPulse_Implementation(const FRogueBossSkillState& Context)
{
    auto* Enemy = GetSkillEnemy();
    if (!Enemy) return;
    ARogueArenaBoundary* Boundary = nullptr;
    for (TActorIterator<ARogueArenaBoundary> It(GetWorld()); It; ++It)
        if (!It->Loops.IsEmpty()) { Boundary = *It; break; }
    // 无作者边界的测试关卡不生成任意远的攻击；正式战斗图都有闭合外轮廓。
    if (!Boundary) return;

    const auto Attack = Tuning();
    const float Yaw = float(Context.CastId % 4) * 45.f + ((Context.PulseIndex % 2) ? 0.f : 180.f);
    const FVector Direction = FRotator(0, Yaw, 0).Vector();
    const FVector Side = FVector::CrossProduct(FVector::UpVector, Direction);
    FVector Focus = IsValid(Context.Target) ? Context.Target->GetActorLocation() : Context.TargetLocation;
    if (IsValid(Context.Target)) Focus.Z -= Context.Target->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const float Spacing = FMath::Max(Attack.ImpactSpacing, Attack.Radius * 2.f + 160.f);

    // 目标靠近边缘时把三条并列弹道向场心平移，避免某枚出生在外轮廓之外。
    FBox Bounds(ForceInit);
    for (const auto& Loop : Boundary->Loops)
        if (Loop.bClosed) for (const FVector& Point : Loop.Points) Bounds += Boundary->GetActorTransform().TransformPosition(Point);
    if (!Bounds.IsValid) return;
    FVector Starts[3], Ends[3];
    bool bFound = false;
    for (int32 Attempt = 0; Attempt <= 8 && !bFound; ++Attempt)
    {
        FVector Center = FMath::Lerp(Focus, Bounds.GetCenter(), float(Attempt) / 8.f);
        Center.Z = Focus.Z + FMath::Max(10.f, Attack.Radius) * .65f;
        bFound = true;
        for (int32 Lane = 0; Lane < 3; ++Lane)
        {
            const FVector Through = Center + Side * (Spacing * (Lane - 1));
            double Back = 0, Ahead = 0;
            if (!Boundary->TryGetOuterRayDistance(Through, -Direction, Back, true)
                || !Boundary->TryGetOuterRayDistance(Through, Direction, Ahead, true) || Back + Ahead < 100.)
            { bFound = false; break; }
            Starts[Lane] = Through - Direction * FMath::Max(0., Back - 2.);
            Ends[Lane] = Through + Direction * Ahead;
        }
    }
    if (!bFound) return;
    for (int32 Lane = 0; Lane < 3; ++Lane)
    {
        const float Distance = float(FVector::Distance(Starts[Lane], Ends[Lane]));
        // 每枚都有独立预警和扫掠命中；发射后继续飞到地图另一端，而不是随施法动画截断。
        SpawnEffect(ERogueBossAttackShape::CrossfireOrb, Starts[Lane], Direction, false, 30.f, Distance);
    }
}
