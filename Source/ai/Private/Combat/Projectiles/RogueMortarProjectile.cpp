#include "Combat/Projectiles/RogueMortarProjectile.h"

#include "Combat/Targeting/RogueEnemyTrackerSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Misc/App.h"

ARogueMortarProjectile::ARogueMortarProjectile()
{
	// 落点指示圈由 BP 的 SCS 提供；C++ 不再创建或加载占位网格。
}

void ARogueMortarProjectile::BeginPlay()
{
	Super::BeginPlay();

	TArray<UStaticMeshComponent*> MeshComponents;
	GetComponents(MeshComponents);
	for (UStaticMeshComponent* Candidate : MeshComponents)
	{
		if (Candidate != nullptr
			&& (Candidate->ComponentHasTag(TEXT("RogueVisual.LandingIndicator"))
				|| Candidate->GetFName().ToString().StartsWith(TEXT("LandingIndicatorMesh"))))
		{
			LandingIndicatorMesh = Candidate;
			LandingIndicatorMesh->SetUsingAbsoluteLocation(true);
			LandingIndicatorMesh->SetUsingAbsoluteRotation(true);
			LandingIndicatorMesh->SetUsingAbsoluteScale(true);
			break;
		}
	}

	if (LandingIndicatorMesh != nullptr)
	{
		LandingIndicatorMesh->SetHiddenInGame(true);
	}
}

void ARogueMortarProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!SplashLandings.IsEmpty())
	{
		UpdateSplash(DeltaSeconds);
		return;
	}

	if (IsAvailableInPool() || !bMortarProjectileActive)
	{
		return;
	}

	UpdateLandingIndicator(DeltaSeconds);
}

void ARogueMortarProjectile::ActivatePooledMortar(
	AActor* InOwner,
	APawn* InInstigator,
	const FVector& SpawnLocation,
	const FVector& InTargetLocation,
	float InDamage,
	float InExplosionRadius,
	float InLaunchSpeed, const FRogueProjectileCombatSettings& Combat, const FRogueMortarFlightSettings& Flight,
	int32 InSplashCount)
{
    MortarArcParam=FMath::Clamp(Flight.ArcParam,0.f,1.f);
    MortarGravityScale=FMath::Max(.01f,Flight.GravityScale);
    MinimumLaunchSpeed=FMath::Max(1.f,Flight.MinimumLaunchSpeed);
    MinimumFlightTime=FMath::Max(.01f,Flight.MinimumFlightTime);
    MaximumFlightTime=FMath::Max(MinimumFlightTime,Flight.MaximumFlightTime);
	const FVector ArcTargetLocation = InTargetLocation + FVector(0.0f, 0.0f, 12.0f);
	const FVector TargetOffset = ArcTargetLocation - SpawnLocation;
	const FVector HorizontalOffset(TargetOffset.X, TargetOffset.Y, 0.0f);
	const float HorizontalDistance = HorizontalOffset.Size();

	FVector HorizontalDirection = HorizontalDistance > KINDA_SMALL_NUMBER
		? HorizontalOffset / HorizontalDistance
		: FVector::ZeroVector;
	if (HorizontalDirection.IsNearlyZero())
	{
		if (IsValid(InOwner))
		{
			HorizontalDirection = InOwner->GetActorForwardVector().GetSafeNormal2D();
		}
		if (HorizontalDirection.IsNearlyZero())
		{
			HorizontalDirection = FVector::ForwardVector;
		}
	}

	const float RequestedHorizontalSpeed = FMath::Max(MinimumLaunchSpeed, InLaunchSpeed);
	const float ArcTimeMultiplier = FMath::Lerp(0.85f, 1.35f, FMath::Clamp(MortarArcParam, 0.0f, 1.0f));
	const float RawFlightTime = HorizontalDistance > KINDA_SMALL_NUMBER
		? HorizontalDistance / RequestedHorizontalSpeed * ArcTimeMultiplier
		: MinimumFlightTime;
	const float FlightTime = FMath::Clamp(RawFlightTime, MinimumFlightTime, FMath::Max(MinimumFlightTime, MaximumFlightTime));
	const float HorizontalSpeed = HorizontalDistance > KINDA_SMALL_NUMBER
		? HorizontalDistance / FlightTime
		: RequestedHorizontalSpeed * 0.35f;
	const float GravityMagnitude = FMath::Abs((GetWorld() != nullptr ? GetWorld()->GetGravityZ() : -980.0f) * MortarGravityScale);
	const float VerticalSpeed = TargetOffset.Z / FlightTime + 0.5f * GravityMagnitude * FlightTime;
	const FVector LaunchVelocity = HorizontalDirection * HorizontalSpeed + FVector(0.0f, 0.0f, VerticalSpeed);
	const float LaunchSpeed = FMath::Max(MinimumLaunchSpeed, LaunchVelocity.Size());

	SplashCount = FMath::Max(0, InSplashCount);
	SplashForward = HorizontalDirection;
	ActivatePooledRocket(InOwner, InInstigator, SpawnLocation, LaunchVelocity.Rotation(), LaunchVelocity.GetSafeNormal(), LaunchSpeed, InDamage, InExplosionRadius, Combat);
	if (IsAvailableInPool() || !SplashLandings.IsEmpty()) return;

	if (ProjectileMovement != nullptr)
	{
		ProjectileMovement->ProjectileGravityScale = MortarGravityScale;
		ProjectileMovement->Velocity = LaunchVelocity;
		ProjectileMovement->InitialSpeed = LaunchVelocity.Size();
		ProjectileMovement->MaxSpeed = LaunchVelocity.Size() * 1.15f;
		ProjectileMovement->UpdateComponentVelocity();
	}

	bMortarProjectileActive = true;
	IndicatorPulseTime = 0.0f;
	TargetLocation = FVector(InTargetLocation.X, InTargetLocation.Y, LandingIndicatorHeight);

	const float IndicatorScaleXY = FMath::Max(0.45f, InExplosionRadius / LandingIndicatorScaleDivisor);
	IndicatorBaseScale = FVector(IndicatorScaleXY, IndicatorScaleXY, 0.10f);

    if (LandingStroke.IsConfigured() && GetNetMode() != NM_DedicatedServer)
    {
        FHitResult Ground;
        const FVector Lift = FVector::UpVector * 60.;
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(SpellLanding), false, this);
        if (GetWorld()->LineTraceSingleByObjectType(Ground, InTargetLocation + Lift, InTargetLocation - Lift * 30.,
            FCollisionObjectQueryParams(ECC_WorldStatic), Query))
        {
            const FVector Normal = Ground.ImpactNormal;
            LandingStroke.Draw(*GetRootComponent(), Ground.ImpactPoint + Normal * 5.,
                FRotationMatrix::MakeFromZ(Normal).Rotator(), FVector2D(InExplosionRadius * 2.),
                FLinearColor(FlightTime, InExplosionRadius, 0.f, 0.f), true, true);
            if (LandingIndicatorMesh) LandingIndicatorMesh->SetHiddenInGame(true);
            return;
        }
    }
	if (LandingIndicatorMesh != nullptr)
	{
		LandingIndicatorMesh->SetWorldLocation(TargetLocation);
		LandingIndicatorMesh->SetWorldRotation(FRotator::ZeroRotator);
		LandingIndicatorMesh->SetWorldScale3D(IndicatorBaseScale);
		LandingIndicatorMesh->SetHiddenInGame(false);
	}
}

void ARogueMortarProjectile::FinishImpact(const FVector& Location, float BaseDamage, float Radius)
{
	UWorld* World = GetWorld();
	if (SplashCount <= 0 || Radius <= 0.f || !World || !IsValid(GetOwner()))
	{
		DeactivateToPool();
		return;
	}

	// 主球已爆炸，立刻释放索敌占位。散落阶段只借用这枚池化弹体的计时和特效组件。
	if (auto* Tracker = World->GetSubsystem<URogueEnemyTrackerSubsystem>())
	{
		Tracker->ReleaseWeaponTarget(this);
	}
	bMortarProjectileActive = false;
	LandingStroke.Hide();
	SpellStroke.Hide();
	if (LandingIndicatorMesh) LandingIndicatorMesh->SetHiddenInGame(true);
	if (!SpellStroke.IsConfigured()) SetActorHiddenInGame(true);

	SplashOrigin = Location;
	SplashAge = 0.f;
	SplashDamage = BaseDamage * .5f;
	SplashRadius = Radius * .5f;
	SplashLandings.Reset(SplashCount);

	const bool bRender = GetNetMode() != NM_DedicatedServer && FApp::CanEverRender();
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(FrostPearlLanding), false, this);
	for (int32 Index = 0; Index < SplashCount; ++Index)
	{
		// 第一颗沿入射方向，第二颗反向，更多时按 360° / N 均分整圆。
		const FVector Radial = SplashForward.RotateAngleAxis(360.0 * Index / SplashCount, FVector::UpVector);
		FVector Landing = Location + Radial * Radius;
		// 爆炸按二维距离结算，专服无需查询地表高度。
		if (bRender)
		{
			FHitResult Ground;
			if (World->LineTraceSingleByObjectType(Ground, Landing + FVector::UpVector * 60.,
				Landing - FVector::UpVector * 1800., FCollisionObjectQueryParams(ECC_WorldStatic), Query)
				&& Ground.ImpactNormal.Z >= .5)
			{
				Landing.Z = Ground.ImpactPoint.Z + LandingIndicatorHeight;
			}
		}
		SplashLandings.Add(Landing);
	}

	if (bRender && SpellStroke.IsConfigured())
	{
		// 只复制素材，不共享主弹的 Niagara 组件和动态材质。下次出池复用已创建的笔触。
		while (SplashStrokes.Num() < SplashCount)
		{
			FRogueNiagaraStroke& Stroke = SplashStrokes.AddDefaulted_GetRef();
			Stroke.System = SpellStroke.System;
			Stroke.Artwork = SpellStroke.Artwork;
			Stroke.Size = SpellStroke.Size;
		}
	}
}

void ARogueMortarProjectile::UpdateSplash(float DeltaSeconds)
{
	constexpr float FlightSeconds = .5f;
	SplashAge += DeltaSeconds;
	if (SplashAge >= FlightSeconds)
	{
		for (const FVector& Landing : SplashLandings)
		{
			ResolveBlast(Landing, SplashDamage, SplashRadius);
		}
		DeactivateToPool();
		return;
	}

	if (SplashStrokes.Num() < SplashCount) return;
	const float Alpha = SplashAge / FlightSeconds;
	const float Height = FMath::Clamp(.96f * SplashRadius, 95.f, 240.f);
	const FVector Lift = FVector::UpVector * (4.f * Height);
	const FVector2D Dims = SpellStroke.Size * (.52f * FMath::Clamp(SplashRadius / 160.f, .8f, 1.45f));
	for (int32 Index = 0; Index < SplashCount; ++Index)
	{
		const FVector Travel = SplashLandings[Index] - SplashOrigin;
		const FVector Position = SplashOrigin + Travel * Alpha + Lift * (Alpha * (1.f - Alpha));
		const FVector Velocity = (Travel + Lift * (1.f - 2.f * Alpha)) / FlightSeconds;
		const FVector Axis = Velocity.GetSafeNormal();
		SplashStrokes[Index].Draw(*GetRootComponent(), Position - Axis * (.28 * Dims.X),
			FRogueNiagaraStroke::AlongView(*GetRootComponent(), Axis), Dims,
			FLinearColor(Velocity.Size(), 1.f, Dims.X, Dims.Y));
	}
}

void ARogueMortarProjectile::DeactivateToPool()
{
	for (int32 Index = 0; Index < FMath::Min(SplashLandings.Num(), SplashStrokes.Num()); ++Index)
	{
		SplashStrokes[Index].Hide();
	}
	SplashLandings.Reset();
	SplashCount = 0;
	SplashAge = 0.f;
    LandingStroke.Hide();
	bMortarProjectileActive = false;
	IndicatorPulseTime = 0.0f;

	if (LandingIndicatorMesh != nullptr)
	{
		LandingIndicatorMesh->SetHiddenInGame(true);
	}

	Super::DeactivateToPool();
}

void ARogueMortarProjectile::UpdateLandingIndicator(float DeltaSeconds)
{
	if (LandingIndicatorMesh == nullptr)
	{
		return;
	}

	IndicatorPulseTime += DeltaSeconds;
	const float PulseAlpha = 1.0f + FMath::Sin(IndicatorPulseTime * LandingIndicatorPulseSpeed) * LandingIndicatorPulseAmplitude;
	LandingIndicatorMesh->SetWorldLocation(TargetLocation);
	LandingIndicatorMesh->SetWorldScale3D(IndicatorBaseScale * PulseAlpha);
}
