#include "Combat/Projectiles/RogueBossAttackActor.h"
#include "Components/StaticMeshComponent.h"
#include "Combat/Visuals/RogueBossMonumentLayer.h"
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
    // Retain the exact hazard footprint. A slim central ray supports the Niagara
    // stream, while the new solar wheels and embers replace the opaque shell.
    const float Length = FMath::Max(1.f, Height * Intro);
    const FVector Mid(0, 0, Height - Length * .5f);
    ArenaLayer(Body, Mid, BaseBodyScale * FVector(Radius / 50.f * .043f, Radius / 50.f * .043f, Length / 100.f),
        FRotator(0, Age * 17.f, 0), Age, Fade * Intro * .45f, Warmup, Flash);
    Glow->SetVisibility(false);
    Trail->SetVisibility(false);
    Accent->SetVisibility(false);
    DrawHazardWarning(FVector(0, 0, 10.f), FVector(Radius / 50.f, Radius / 50.f, 1), FRotator::ZeroRotator,
        Age, Fade * (Active ? .45f : .86f), Active ? 1.f : Warmup, Flash, Active ? 1.f : 0.f);
}

void ARogueBossAttackActor::UpdateCrossfireVisuals(float Age)
{
    // UpdateMonumentLayers draws both the telegraph and the moving projectile.
    // Keep the previous presentation available if the renderer is missing.
    if (GetDefault<URogueBossMonumentLayer>()->HasCrossfireArt())
    {
        HideHazardWarning();
        for (UStaticMeshComponent* Part : {Body.Get(), Glow.Get(), Accent.Get(), Trail.Get()})
            Part->SetVisibility(false);
        return;
    }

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
    DrawHazardWarning(LaneMid, FVector(Payload.TravelDistance / 100.f, Radius / 50.f, 1), Aim.Rotation(),
        Age, Active ? .65f * (1.f - FMath::SmoothStep(0.f, .22f, Age)) : .8f, Warmup, Flash, Active ? 1.f : 0.f);
    ArenaLayer(Trail, -Aim * Radius * 1.9f + Ground, FVector(Radius / 50.f * 3.7f, Radius / 50.f, 1),
        Aim.Rotation(), Age, Active ? EndFade * .65f : 0.f, Warmup, Flash);
}