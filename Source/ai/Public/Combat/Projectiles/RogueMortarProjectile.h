#pragma once

#include "CoreMinimal.h"
#include "Combat/Projectiles/RogueRocketProjectile.h"
#include "Combat/Visuals/RogueNiagaraStroke.h"
#include "RogueMortarProjectile.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;

UCLASS()
class AI_API ARogueMortarProjectile : public ARogueRocketProjectile
{
	GENERATED_BODY()

public:
	ARogueMortarProjectile();

	virtual void Tick(float DeltaSeconds) override;
	virtual void DeactivateToPool() override;

	void ActivatePooledMortar(
		AActor* InOwner,
		APawn* InInstigator,
		const FVector& SpawnLocation,
		const FVector& InTargetLocation,
		float InDamage,
		float InExplosionRadius,
		float InLaunchSpeed,
        const FRogueProjectileCombatSettings& Combat = FRogueProjectileCombatSettings(18.f),
        const FRogueMortarFlightSettings& Flight = FRogueMortarFlightSettings(),
		int32 InSplashCount = 0);

protected:
	virtual void BeginPlay() override;
	virtual void FinishImpact(const FVector& Location, float BaseDamage, float Radius) override;

private:
    UPROPERTY(EditDefaultsOnly, Category="Visual", meta=(DisplayName="霜玉落点"))
    FRogueNiagaraStroke LandingStroke;

	void UpdateLandingIndicator(float DeltaSeconds);
	void UpdateSplash(float DeltaSeconds);

	/** 同一主弹只保留一组落点和一个时钟，小霜玉不需要额外的 Actor、碰撞或网络广播。 */
	UPROPERTY(Transient)
	TArray<FRogueNiagaraStroke> SplashStrokes;
	TArray<FVector> SplashLandings;
	FVector SplashOrigin = FVector::ZeroVector;
	FVector SplashForward = FVector::ForwardVector;
	int32 SplashCount = 0;
	float SplashAge = 0.f;
	float SplashRadius = 0.f;
	float SplashDamage = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> LandingIndicatorMesh;

	UPROPERTY()
	float MortarArcParam = 0.74f;

	UPROPERTY()
	float MortarGravityScale = 1.0f;

	UPROPERTY()
	float MinimumLaunchSpeed = 680.0f;

	UPROPERTY()
	float MinimumFlightTime = 0.65f;

	UPROPERTY()
	float MaximumFlightTime = 2.8f;

	UPROPERTY(EditDefaultsOnly, Category = "Mortar")
	float LandingIndicatorHeight = 6.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Mortar")
	float LandingIndicatorScaleDivisor = 140.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Mortar")
	float LandingIndicatorPulseSpeed = 4.8f;

	UPROPERTY(EditDefaultsOnly, Category = "Mortar")
	float LandingIndicatorPulseAmplitude = 0.14f;

	FVector TargetLocation = FVector::ZeroVector;
	FVector IndicatorBaseScale = FVector(1.0f, 1.0f, 0.12f);
	float IndicatorPulseTime = 0.0f;
	bool bMortarProjectileActive = false;
};
