#include "Combat/Projectiles/RogueBossAttackActor.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
// 只写表现参数；命中、预警和截止时间仍由服务器 Payload 决定。
void ArenaLayer(UStaticMeshComponent* Mesh, const FVector& Offset, const FVector& Scale,
    const FRotator& Rotation, float Age, float Opacity, float Progress = 0, float Flash = 0, float Phase = 0)
{
    Mesh->SetVisibility(Mesh->GetStaticMesh() && Opacity > .002f);
    if (!Mesh->IsVisible()) return;
    Mesh->SetRelativeTransform(FTransform(Rotation, Offset, Scale));
    if (auto* Material = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0)))
    {
        Material->SetScalarParameterValue(TEXT("EffectAge"), Age);
        Material->SetScalarParameterValue(TEXT("Opacity"), Opacity);
        Material->SetScalarParameterValue(TEXT("Progress"), Progress);
        Material->SetScalarParameterValue(TEXT("Flash"), Flash);
        Material->SetScalarParameterValue(TEXT("Phase"), Phase);
    }
}
}

void ARogueBossAttackActor::UpdateSkyfireVisuals(float Age)
{
    const auto& Settings = Payload.Settings;
    const float Radius = FMath::Max(10.f, Settings.Radius);
    const float Height = FMath::Max(300.f, Settings.ColumnHeight);
    const float Warmup = FMath::Clamp(Age / Payload.WarmupSeconds, 0.f, 1.f);
    const bool Active = Payload.bReleased;
    const float Fade = Active ? 1.f - FMath::SmoothStep(FMath::Max(0.f, Payload.ActiveSeconds - .45f), Payload.ActiveSeconds, Age) : 1.f;
    const float Intro = Active ? FMath::SmoothStep(0.f, .16f, Age) : 0.f;
    const float Flash = Active ? FMath::Exp(-Age * 7.f) : 0.f;
    // 下端在极短的落束阶段从天空推进到地面，避免光柱硬切出现。
    const float Bottom = Height * (1.f - Intro);
    const float Length = FMath::Max(1.f, Height - Bottom);
    const FVector Mid(0, 0, (Height + Bottom) * .5f);
    ArenaLayer(Body, Mid, BaseBodyScale * FVector(Radius / 50.f * .57f, Radius / 50.f * .57f, Length / 100.f),
        FRotator(0, Age * 17.f, 0), Age, Active ? Fade * Intro : 0.f, Warmup, Flash);
    ArenaLayer(Glow, Mid, BaseGlowScale * FVector(Radius / 50.f, Radius / 50.f, Length / 100.f),
        FRotator(0, -Age * 32.f, 0), Age, Active ? Fade * Intro : 0.f, Warmup, Flash);
    ArenaLayer(Warning, FVector(0, 0, 10.f), FVector(Radius / 50.f, Radius / 50.f, 1), FRotator::ZeroRotator,
        Age, Fade * (Active ? .7f : 1.f), Active ? 1.f : Warmup, Flash, Active ? 1.f : 0.f);
    ArenaLayer(Trail, FVector(0, 0, 14.f), FVector(Radius / 50.f * 1.12f, Radius / 50.f * 1.12f, 1),
        FRotator(0, -Age * 25.f, 0), Age, Active ? Intro * Fade * .85f : 0.f, Intro, Flash, 1);
    const float Aperture = Radius / 50.f * (Active ? 1.3f + .22f * Flash : .4f + .7f * Warmup);
    ArenaLayer(Accent, FVector(0, 0, Height), FVector(Aperture, Aperture, 1), FRotator(0, Age * 31.f, 0),
        Age, Fade * (Active ? 1.f : FMath::SmoothStep(0.f, .25f, Warmup)), Warmup, Flash);
}

void ARogueBossAttackActor::UpdateCrossfireVisuals(float Age)
{
    const auto& Settings = Payload.Settings;
    const float Radius = FMath::Max(10.f, Settings.Radius);
    const FVector Aim = Payload.Direction.GetSafeNormal2D();
    const bool Active = Payload.bReleased;
    const float Warmup = FMath::Clamp(Age / FMath::Max(.4f, Settings.WarningSeconds), 0.f, 1.f);
    const float Flash = Active ? FMath::Exp(-Age * 8.f) : 0.f;
    const float Form = Active ? 1.f : .28f + Warmup * .72f;
    const float Remaining = float(FVector::Distance(GetActorLocation(), Payload.Origin + Aim * Payload.TravelDistance));
    const float EndFade = Active ? FMath::Clamp(Remaining / FMath::Max(40.f, Radius), 0.f, 1.f) : 1.f;
    ArenaLayer(Body, FVector::ZeroVector, BaseBodyScale * FVector(Radius / 50.f * Form),
        FRotator(Age * 110.f, Age * 77.f, 0), Age, EndFade, Warmup, Flash);
    const FRotator TailRotation = FQuat::FindBetweenNormals(FVector::UpVector, -Aim).Rotator();
    const float Tail = Radius * (Active ? 5.8f : 1.7f);
    ArenaLayer(Glow, -Aim * Tail * .48f, BaseGlowScale * FVector(Radius / 50.f, Radius / 50.f, Tail / 100.f),
        TailRotation, Age, EndFade * (Active ? .9f : .3f * Warmup), Warmup, Flash);
    ArenaLayer(Accent, FVector::ZeroVector, FVector(Radius / 50.f * Form * 1.15f),
        FRotator(Age * 31.f, -Age * 51.f, 0), Age, EndFade * .42f, Warmup, Flash);

    const FVector Ground(0, 0, 11.f - Radius * .65f);
    const FVector LaneMid = Payload.Origin + Aim * Payload.TravelDistance * .5f - GetActorLocation() + Ground;
    ArenaLayer(Warning, LaneMid, FVector(Payload.TravelDistance / 100.f, Radius / 50.f, 1), Aim.Rotation(),
        Age, Active ? .65f * (1.f - FMath::SmoothStep(0.f, .22f, Age)) : .8f, Warmup, Flash, Active ? 1.f : 0.f);
    ArenaLayer(Trail, -Aim * Radius * 1.9f + Ground, FVector(Radius / 50.f * 3.7f, Radius / 50.f, 1),
        Aim.Rotation(), Age, Active ? EndFade * .65f : 0.f, Warmup, Flash);
}
