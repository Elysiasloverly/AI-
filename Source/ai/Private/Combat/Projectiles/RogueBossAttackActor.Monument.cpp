#include "Combat/Projectiles/RogueBossAttackActor.h"

#include "Combat/Visuals/RogueBossMonumentLayer.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"

void ARogueBossAttackActor::UpdateMonumentLayers(float Age, const FVector& BeamDirection, float BeamLength)
{
    if (!FApp::CanEverRender() || bVisualsRetired) return;

    int32 Used = 0;
    const auto Draw = [&](FVector Center, FRotator Facing, FVector2D Size, ERogueMonumentShape Shape,
        FLinearColor Tint, float Progress, float Opacity, float Flash = 0.f)
    {
        if (Opacity <= .002f) return;
        if (!MonumentLayers.IsValidIndex(Used))
            MonumentLayers.Add(URogueBossMonumentLayer::CreateLayer(*this, Used == 0 ? 1 : 2));
        if (auto* Layer = MonumentLayers[Used++].Get()) Layer->Draw(Center, Facing, Size, Shape, Tint, Age, Progress, Opacity, Flash);
    };
    const auto DrawFacing = [&](FVector Center, FVector2D Size, ERogueMonumentShape Shape,
        FLinearColor Tint, float Progress, float Opacity, float Flash = 0.f)
    {
        FVector Normal(0, -.7, .7);
        if (const auto* PC = GetWorld()->GetFirstPlayerController())
        {
            FVector Eye;
            FRotator Look;
            PC->GetPlayerViewPoint(Eye, Look);
            Normal = (Eye - Center).GetSafeNormal();
        }
        const FRotator Facing = FRotationMatrix::MakeFromZY(Normal, FVector::UpVector).Rotator();
        Draw(Center, Facing, Size, Shape, Tint, Progress, Opacity, Flash);
    };

    const FVector Origin = GetActorLocation();
    const auto& Settings = Payload.Settings;
    const float Radius = FMath::Max(10.f, Settings.Radius);
    const float Charge = FMath::Clamp(Age / Payload.WarmupSeconds, 0.f, 1.f);
    const float Channel = FMath::Clamp(Age / Payload.ActiveSeconds, 0.f, 1.f);
    const float Flash = FMath::Exp(-Age * 7.f);
    const FLinearColor Ruby(1.6f, .11f, .21f);
    const FLinearColor Amber(1.55f, .48f, .07f);
    const FLinearColor Glacial(.22f, .99f, 1.73f);
    const FLinearColor Jade(.32f, 1.34f, .48f);

    switch (Payload.Shape)
    {
    case ERogueBossAttackShape::Beam:
    {
        const float Width = Settings.BeamHalfWidth;
        const FVector Aperture = Origin + BeamDirection * 43.f;
        if (Payload.bReleased && BeamLength > 0.f)
        {
            const FVector Mid = Origin + BeamDirection * BeamLength * .5f;
            const float Fade = 1.f - .6f * FMath::SmoothStep(.91f, 1.f, Channel);
            const FRotator Axis = FRotationMatrix::MakeFromXY(BeamDirection, FVector::UpVector).Rotator();
            Draw(Mid, Axis + FRotator(0, 0, 7.f), FVector2D(BeamLength, Width * 2.65f),
                ERogueMonumentShape::Beam, Amber, Channel, Fade, Flash);
            Draw(Mid, Axis + FRotator(0, 0, 97.f), FVector2D(BeamLength, Width * 3.14f),
                ERogueMonumentShape::Beam, Ruby, Channel, Fade * .76f, Flash);
            DrawFacing(Aperture, FVector2D(Width * (4.2f + Flash * 1.50f)),
                ERogueMonumentShape::Diadem, Amber, Channel, Fade, Flash);
        }
        else
        {
            DrawFacing(Aperture, FVector2D(Width * FMath::Lerp(1.8f, 4.8f, Charge)),
                ERogueMonumentShape::Diadem, Amber, Charge, FMath::SmoothStep(0.f, .18f, Age));
        }
        break;
    }
    case ERogueBossAttackShape::SkyfirePillar:
    {
        const float Height = Settings.ColumnHeight;
        if (Payload.bReleased && Body->IsVisible())
        {
            const float Rise = FMath::SmoothStep(0.f, .16f, Age);
            const FVector Mid = Origin + FVector(0, 0, Height * (1.f - Rise * .5f));
            for (float Yaw : {22.f, 112.f})
            {
                const FVector Across = FRotator(0, Yaw, 0).Vector();
                Draw(Mid, FRotationMatrix::MakeFromXY(FVector::UpVector, Across).Rotator(),
                    FVector2D(Height * Rise, Radius * 2.65f), ERogueMonumentShape::Beam,
                    Amber, Channel, 1.f - FMath::SmoothStep(.91f, 1.f, Channel), Flash);
            }
            const float Shock = FMath::Clamp(Age / .66f, 0.f, 1.f);
            Draw(Origin + FVector(0, 0, 25), FRotator(0, Age * 20, 0), FVector2D(Radius * 3.6f),
                ERogueMonumentShape::ShockFront, Amber, Shock, 1.f - Shock, Flash);
        }
        else
        {
            Draw(Origin + FVector(0, 0, Height), FRotator(0, Age * -37.f, 0), FVector2D(Radius * (2.f + Charge * 2.6f)),
                ERogueMonumentShape::Diadem, Ruby, Charge, FMath::SmoothStep(0.f, .29f, Age));
        }
        break;
    }
    case ERogueBossAttackShape::RollingBall:
    case ERogueBossAttackShape::CrossfireOrb:
    {
        const float Form = Payload.bReleased ? 1.f : FMath::Lerp(.40f, 1.f, Charge);
        const bool bCrossfire = Payload.Shape == ERogueBossAttackShape::CrossfireOrb;
        const FLinearColor Tint = bCrossfire ? Ruby : Amber;
        DrawFacing(Origin + FVector(0, 0, Radius * .22f), FVector2D(Radius * 3.75f * Form),
            ERogueMonumentShape::Corona, Tint, Charge, .9f, Payload.bReleased ? Flash : Charge);
        const FVector Aim = Payload.Direction.GetSafeNormal2D();
        const float Tail = Radius * (bCrossfire ? 8.8f : 6.3f);
        if (Payload.bReleased)
            Draw(Origin - Aim * Tail * .42f, FRotationMatrix::MakeFromXY(Aim, FVector::UpVector).Rotator(),
                FVector2D(Tail, Radius * 2.9f), ERogueMonumentShape::Beam, Tint, 1.f, .86f, Flash);
        break;
    }
    case ERogueBossAttackShape::FlameWave:
    {
        const FVector Aim = Payload.Direction.GetSafeNormal2D();
        const float Growth = GetFlameWaveScale(Origin);
        const float Width = Settings.WaveHalfWidth * Growth * 2.f;
        Draw(Origin + FVector(0, 0, 28), Aim.Rotation() + FRotator(0, 0, 18), FVector2D(Width * .42f, Width * 1.13f),
            ERogueMonumentShape::Crescent, Ruby, Channel, .91f, Flash);
        Draw(Origin - Aim * 59.f, Aim.Rotation() + FRotator(0, 0, -18), FVector2D(Width * .38f, Width * 1.04f),
            ERogueMonumentShape::Crescent, Amber, Channel, .58f, Flash);
        break;
    }
    case ERogueBossAttackShape::Meteor:
    case ERogueBossAttackShape::IceSpike:
    {
        const bool bIce = Payload.Shape == ERogueBossAttackShape::IceSpike;
        const float WarnSeconds = FMath::Max(.4f, Settings.WarningSeconds);
        const float Time = FMath::Max(0.f, Age - WarnSeconds);
        if (!bIce && Time == 0.f && Body->IsVisible())
            DrawFacing(Body->GetComponentLocation(), FVector2D(Radius * 4.3f), ERogueMonumentShape::Corona,
                Ruby, Charge, .95f, Charge);
        if (Age >= WarnSeconds)
        {
            const float P = FMath::Clamp(Time / (bIce ? .7f : .43f), 0.f, 1.f);
            const float Diameter = Radius * (bIce ? 3.5f : 3.13f);
            Draw(Origin + FVector(0, 0, 23), FRotator(0, Age * 18.f, 0), FVector2D(Diameter),
                ERogueMonumentShape::ShockFront, bIce ? Glacial : Ruby, P, FMath::Square(1.f - P), 1.f - P);
        }
        break;
    }
    case ERogueBossAttackShape::HealAura:
    case ERogueBossAttackShape::GoldenWard:
    case ERogueBossAttackShape::FrozenRevival:
    {
        const bool bIce = Payload.Shape == ERogueBossAttackShape::FrozenRevival;
        const bool bHeal = Payload.Shape == ERogueBossAttackShape::HealAura;
        const FLinearColor Tint = bIce ? Glacial : (bHeal ? Jade : Amber);
        const float Intro = FMath::SmoothStep(0.f, .37f, Age);
        const float Height = bIce ? Settings.ColumnHeight : Radius * 3.8f;
        const float Floor = bIce ? Origin.Z - Height * .42f : VisualGroundZ;
        const FVector Center(Origin.X, Origin.Y, Floor + Height * .64f);
        for (float Angle : {0.f, 120.f, 240.f})
        {
            const FRotator Orbit(0, Age * (bIce ? 20.f : 33.f) + Angle, 0);
            Draw(Center + Orbit.Vector() * Radius * (bIce ? 1.17f : 1.35f), Orbit + FRotator(0, 90, 90),
                FVector2D(Radius * 1.62f, Height * 1.20f), ERogueMonumentShape::Lattice, Tint, Channel, Intro * .73f, Flash);
        }
        Draw(Center + FVector(0, 0, Height * .62f), FRotator(0, Age * -27.f, 0), FVector2D(Radius * 3.95f),
            ERogueMonumentShape::Diadem, Tint, Channel, Intro * .81f, Flash);
        break;
    }
    }

    for (int32 Index = Used; Index < MonumentLayers.Num(); ++Index)
        if (auto* Layer = MonumentLayers[Index].Get()) Layer->Hide();
}
