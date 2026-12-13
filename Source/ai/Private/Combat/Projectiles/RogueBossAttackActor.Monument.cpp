#include "Combat/Projectiles/RogueBossAttackActor.h"

#include "Combat/Visuals/RogueBossMonumentLayer.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"

void ARogueBossAttackActor::UpdateMonumentLayers(float Age, const FVector& BeamDirection, float BeamLength)
{
    if (!FApp::CanEverRender() || GetNetMode() == NM_DedicatedServer || bVisualsRetired) return;

    int32 Used = 0;
    const auto Draw = [&](FVector Center, FRotator Facing, FVector2D Size, ERogueMonumentShape Shape,
        FLinearColor Tint, float Progress, float Opacity, float Flash = 0.f)
    {
        if (Opacity <= .002f) return;
        if (!MonumentLayers.IsValidIndex(Used))
            MonumentLayers.Add(URogueBossMonumentLayer::CreateLayer(*this,
                Shape == ERogueMonumentShape::FrostLock ? 5 : (Used == 0 ? 1 : 2)));
        if (auto* Layer = MonumentLayers[Used++].Get())
        {
            if (Shape == ERogueMonumentShape::FrostRupture && Layer->TranslucencySortPriority != 0)
                Layer->SetTranslucentSortPriority(0);
            Layer->Draw(Center, Facing, Size, Shape, Tint, Age, Progress, Opacity, Flash);
        }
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
    const float Charge = FMath::Clamp(Age / FMath::Max(.01f, Payload.WarmupSeconds), 0.f, 1.f);
    const float Channel = FMath::Clamp(Age / FMath::Max(.01f, Payload.ActiveSeconds), 0.f, 1.f);
    const float Flash = FMath::Exp(-Age * 7.f);
    const FLinearColor Ruby(1.6f, .11f, .21f);
    const FLinearColor Amber(1.55f, .48f, .07f);
    const FLinearColor Glacial(.22f, .99f, 1.73f);
    const FLinearColor Jade(.32f, 1.34f, .48f);

    switch (Payload.Shape)
    {
    case ERogueBossAttackShape::Beam:
    {
        const float Width = FMath::Max(1.f, Settings.BeamHalfWidth);
        const FLinearColor Scale(BeamLength / Width, 0.f, 0.f);
        const FVector Aperture = Origin + BeamDirection * 43.f;
        if (Payload.bReleased && BeamLength > 0.f)
        {
            const FVector Mid = Origin + BeamDirection * BeamLength * .5f;
            const float Fade = 1.f - .6f * FMath::SmoothStep(.91f, 1.f, Channel);
            const FRotator Axis = FRotationMatrix::MakeFromXY(BeamDirection, FVector::UpVector).Rotator();
            Draw(Mid, Axis + FRotator(0, 0, 7.f), FVector2D(BeamLength, Width * 2.44f),
                ERogueMonumentShape::Judgment, Scale, Channel, Fade, Flash);
            Draw(Mid, Axis + FRotator(0, 0, 97.f), FVector2D(BeamLength, Width * 2.78f),
                ERogueMonumentShape::Judgment, Scale, Channel, Fade * .62f, Flash);
            DrawFacing(Aperture, FVector2D(Width * (5.3f + Flash * 1.50f)),
                ERogueMonumentShape::Aperture, Amber, Channel, Fade, Flash);
        }
        else
        {
            DrawFacing(Aperture, FVector2D(Width * FMath::Lerp(2.2f, 5.3f, Charge)),
                ERogueMonumentShape::Aperture, Amber, Charge, FMath::SmoothStep(0.f, .18f, Age));
        }
        break;
    }
    case ERogueBossAttackShape::SkyfirePillar:
    {
        const float Height = FMath::Max(300.f, Settings.ColumnHeight);
        const bool bFire = Payload.bReleased;
        const float Fade = bFire ? 1.f - FMath::SmoothStep(.945f, 1.f, Channel) : FMath::SmoothStep(0.f, .16f, Age);
        const float Impact = bFire ? FMath::Exp(-Age * 4.7f) : 0.f;
        const float Gather = bFire ? 1.f : Charge;
        const FVector Up = FVector::UpVector;
        const FVector Floor = Origin + 17.f * Up;
        // The outermost red line is at 97% of the sprite radius.
        Draw(Floor, FRotator::ZeroRotator, FVector2D(2.f * Radius / .97f),
            ERogueMonumentShape::FireSeal, Ruby, Gather, Fade, Impact);

        // Open sequentially in the air and converge as the strike lands.
        for (int32 Tier = 0; Tier < 3; ++Tier)
        {
            const float Sign = Tier == 1 ? -1.f : 1.f;
            const float Open = FMath::SmoothStep(Tier * .21f, .47f + Tier * .21f, Gather);
            const float Spin = Sign * (bFire ? 69.f + Age * 28.f : 69.f * Charge);
            const float Lift = (bFire ? .11f + .16f * Tier : .075f + .18f * Tier) * Height;
            const float Altitude = Lift * Open + (bFire ? .063f * Height * Impact : 0.f);
            const float Scale = (bFire ? .59f + Tier * .24f : .81f + Tier * .28f) * Open;
            Draw(Floor + Up * Altitude, FRotator(0, Spin, 0), FVector2D(Radius * Scale),
                ERogueMonumentShape::SolarRing, FLinearColor(1.21f, Sign * .65f, 0.f),
                Gather, Fade * Open * (bFire ? .81f : .93f), Impact);
        }

        // Vertical art faces the local camera about Z. The Niagara atlas places
        // its X axis along the beam. Camera transforms and hit logic are untouched.
        FVector Across = FVector::RightVector;
        if (const APlayerController* PC = GetWorld()->GetFirstPlayerController())
        {
            FVector Eye;
            FRotator Look;
            PC->GetPlayerViewPoint(Eye, Look);
            Across = FRotationMatrix(FRotator(0, Look.Yaw, 0)).GetUnitAxis(EAxis::Y);
        }
        const FRotator Vertical = FRotationMatrix::MakeFromXY(Up, Across).Rotator();
        const float RainHeight = Height * (bFire ? .97f : .35f + .55f * Gather);
        Draw(Floor + Up * RainHeight * .5f, Vertical, FVector2D(RainHeight, Radius * 1.91f),
            ERogueMonumentShape::FireRain, Amber, Gather, Fade * (.39f + .57f * Gather), Impact);
        if (bFire)
        {
            const float Fall = FMath::SmoothStep(0.f, .16f, Age);
            const float Length = Height * Fall;
            Draw(Origin + Up * (Height - Length * .5f), Vertical,
                FVector2D(Length, Radius * (1.48f + .25f * Impact)), ERogueMonumentShape::SolarStream,
                Amber, Channel, Fade * Fall, Impact);
            const float Shock = FMath::Clamp(Age / .67f, 0.f, 1.f);
            Draw(Floor + 9.f * Up, FRotator::ZeroRotator, FVector2D(Radius * 2.07f),
                ERogueMonumentShape::FireShock, Amber, Shock, Fade * (1.f - Shock), Impact);
        }
        break;
    }
    case ERogueBossAttackShape::CrossfireOrb:
    {
        if (!GetDefault<URogueBossMonumentLayer>()->HasCrossfireArt()) break;
        const FVector Aim = Payload.Direction.GetSafeNormal2D();
        const float Distance = FMath::Max(1.f, Payload.TravelDistance);
        // Opposing volleys get different colours even when the camera turns.
        const float Side = (FMath::Abs(Aim.X) > .001 ? Aim.X : Aim.Y) < 0. ? 1.f : 0.f;
        const float Ready = FMath::Clamp(Age / FMath::Max(.4f, Settings.WarningSeconds), 0.f, 1.f);
        const bool bMoving = Payload.bReleased;
        float Scale = 1.f;
        float Fade = 1.f;
        FVector Normal = FVector::UpVector;
        if (const APlayerController* PC = GetWorld()->GetFirstPlayerController())
        {
            FVector Eye;
            FRotator View;
            PC->GetPlayerViewPoint(Eye, View);
            Normal = (Eye - Origin).GetSafeNormal();
        }

        if (!bMoving)
        {
            // Radius, start and end come from the authoritative sweep. The two
            // possible directions occupy opposite halves of the warning strip.
            const FVector Center = Payload.Origin + Aim * (Distance * .5f)
                + FVector(0, 0, 14.f - Radius * .65f);
            Draw(Center, Aim.Rotation(), FVector2D(Distance, 2.f * Radius),
                ERogueMonumentShape::CrossfireLane, FLinearColor(Side, Distance / Radius, 0.f),
                Ready, .68f + .31f * Ready);
            Scale = FMath::Lerp(.22f, 1.f, FMath::SmoothStep(0.f, 1.f, Ready));
        }
        else
        {
            const float Travel = FMath::Clamp(float((Origin - Payload.Origin).Dot(Aim)), 0.f, Distance);
            Fade = FMath::SmoothStep(0.f, Radius, Distance - Travel);
            // No trails beyond the launch edge. Roll the ribbon around the
            // movement axis toward this viewer, never into the adjacent lanes.
            const float Tail = FMath::Clamp(Travel, 1.f, Radius * 8.25f);
            const FRotator Facing = FRotationMatrix::MakeFromXZ(Aim, Normal).Rotator();
            Draw(Origin - Aim * (Tail * .5f), Facing, FVector2D(Tail, Radius * 2.79f),
                ERogueMonumentShape::CrossfireTrail, FLinearColor(Side, Tail / Radius, 1.f),
                1.f, Fade, Flash);
        }

        const FRotator Disc = FRotationMatrix::MakeFromZX(Normal, Aim).Rotator();
        Draw(Origin, Disc, FVector2D(Radius * Scale * 4.04f),
            ERogueMonumentShape::CrossfireSun, FLinearColor(Side, 1.f, bMoving ? 1.f : 0.f),
            bMoving ? 1.f : Ready, Fade, bMoving ? Flash : 0.f);
        break;
    }
    case ERogueBossAttackShape::RollingBall:
    {
        const float Form = Payload.bReleased ? 1.f : FMath::Lerp(.40f, 1.f, Charge);
        const FLinearColor Tint = Amber;
        DrawFacing(Origin + FVector(0, 0, Radius * .22f), FVector2D(Radius * 4.14f * Form),
            ERogueMonumentShape::SunWheel, Tint, Charge, .9f, Payload.bReleased ? Flash : Charge);
        const FVector Aim = Payload.Direction.GetSafeNormal2D();
        const float Tail = Radius * 6.3f;
        if (Payload.bReleased)
            Draw(Origin - Aim * Tail * .42f, FRotationMatrix::MakeFromXZ(Aim, FVector::UpVector).Rotator(),
                FVector2D(Tail, Radius * 2.48f), ERogueMonumentShape::SunTail, Tint, 1.f, .86f, Flash);
        break;
    }
    case ERogueBossAttackShape::FlameWave:
    {
        const FVector Aim = Payload.Direction.GetSafeNormal2D();
        const float Growth = GetFlameWaveScale(Origin);
        const float Width = Settings.WaveHalfWidth * Growth * 2.f;
        Draw(Origin + FVector(0, 0, 28), Aim.Rotation() + FRotator(0, 0, 9), FVector2D(Width * .65f, Width * 1.12f),
            ERogueMonumentShape::FlameArc, Ruby, Channel, 1.f, Flash);
        Draw(Origin - Aim * 71.f, Aim.Rotation() + FRotator(0, 0, -11), FVector2D(Width * .56f, Width * 1.05f),
            ERogueMonumentShape::FlameArc, Amber, Channel, .48f, Flash);
        break;
    }
    case ERogueBossAttackShape::Meteor:
    case ERogueBossAttackShape::IceSpike:
    {
        const bool bIce = Payload.Shape == ERogueBossAttackShape::IceSpike;
        const float WarnSeconds = FMath::Max(.4f, Settings.WarningSeconds);
        const float Time = FMath::Max(0.f, Age - WarnSeconds);
        const float Ready = FMath::Clamp(Age / WarnSeconds, 0.f, 1.f);
        const float Blaze = FMath::Exp(-Time * 8.f);
        const FVector Up = FVector::UpVector;
        if (bIce && GetDefault<URogueBossMonumentLayer>()->HasFrostArt())
        {
            // A fixed edge at the true damage radius. A new lock always reads over the previous debris.
            if (Age < WarnSeconds)
            {
                Draw(Origin + Up * 18.f, FRotator::ZeroRotator, FVector2D(Radius * 3.f),
                    ERogueMonumentShape::FrostLock, Glacial, Ready, 1.f, 0.f);
            }
            else
            {
                const float Wave = FMath::Clamp(Time / .27f, 0.f, 1.f);
                Draw(Origin + Up * 12.f, FRotator::ZeroRotator, FVector2D(Radius * 5.35f),
                    ERogueMonumentShape::FrostRupture, FLinearColor(Time, 0.f, 0.f), Wave,
                    1.f - FMath::SmoothStep(.12f, .41f, Time), Blaze);
            }
            break;
        }
        if (bIce)
        {
            const float Melt = 1.f - FMath::SmoothStep(.37f, .79f, Time);
            Draw(Origin + Up * 18.f, FRotator(0, -Age * 48.f, 0), FVector2D(Radius * 2.72f),
                ERogueMonumentShape::Rime, Glacial, Ready, Melt, Age < WarnSeconds ? 0.f : Blaze);
            const float Rise = FMath::SmoothStep(0.f, .085f, Time);
            DrawFacing(Origin + Up * Radius * 1.78f * Rise, FVector2D(Radius * 3.75f, Radius * 6.05f * Rise),
                ERogueMonumentShape::Shatter, Glacial, Ready, Rise * Melt, Blaze);
        }
        else if (Age < WarnSeconds)
        {
            DrawFacing(Body->GetComponentLocation(), FVector2D(Radius * 4.21f),
                ERogueMonumentShape::RedStar, Ruby, Ready, .98f, Ready);
        }
        else
        {
            const float Burn = 1.f - FMath::SmoothStep(FMath::Max(0.f, Settings.FireSeconds - .65f), Settings.FireSeconds, Time);
            Draw(Origin + Up * 21.f, FRotator(0, 17, 0), FVector2D(Radius * 2.57f),
                ERogueMonumentShape::Caldera, Ruby, FMath::Clamp(Time / .54f, 0.f, 1.f), Burn * (.72f + .28f * Blaze), Blaze);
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
        const auto Shape = bIce ? ERogueMonumentShape::Reliquary :
            (bHeal ? ERogueMonumentShape::Lotus : ERogueMonumentShape::Guardian);
        const float Rise = FMath::SmoothStep(0.f, .36f, Age);
        const float Pulse = .5f + .5f * FMath::Cos(Age * 6.2831853f);
        const float Height = bIce ? Settings.ColumnHeight : Radius * 2.65f;
        const float Floor = bIce ? Origin.Z - Height * .43f : VisualGroundZ;
        const FVector Base(Origin.X, Origin.Y, Floor + 18.f);
        const float Span = FMath::Max(bIce ? 940.f : 1140.f, Radius * (bIce ? 4.2f : 6.21f));
        Draw(Base, FRotator(0, Age * (bHeal ? 18.f : -13.f), 0), FVector2D(Span * (1.f + .06f * Pulse)),
            Shape, Tint, Channel, Rise * .85f, Pulse);
        DrawFacing(Base + FVector(0, 0, Height * .69f), FVector2D(Span * (.75f + Rise * .25f)),
            Shape, Tint, Channel, Rise * .93f, Flash);
        const float Phase = FMath::Frac(Age * (bIce ? .48f : .72f));
        Draw(Base + FVector(0, 0, Height * (.26f + .92f * Phase)), FRotator(0, -Age * 45.f, 0),
            FVector2D(Span * (.61f + .32f * Phase)), Shape, Tint, Channel,
            Rise * FMath::Sin(Phase * UE_PI) * .61f, Pulse);
        break;
    }
    }

    for (int32 Index = Used; Index < MonumentLayers.Num(); ++Index)
        if (auto* Layer = MonumentLayers[Index].Get()) Layer->Hide();
}