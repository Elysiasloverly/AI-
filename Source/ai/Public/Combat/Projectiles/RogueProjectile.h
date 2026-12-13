#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/Weapons/RogueWeaponCombatSettings.h"
#include "Combat/Visuals/RogueCombatAccentEffect.h"
#include "Combat/Visuals/RogueNiagaraStroke.h"
#include "RogueProjectile.generated.h"

class USphereComponent;
class UProjectileMovementComponent;
class APawn;

USTRUCT(BlueprintType)
struct AI_API FRogueProjectileVisualConfig
{
	GENERATED_BODY()

	// 保留旧资产字段用于反序列化；模型尺寸统一在蓝图组件的「变换 → 缩放」中设置。
	UPROPERTY()
	float MeshScale = 0.14f;

	UPROPERTY()
	float GlowScale = 0.34f;

	UPROPERTY()
	float RingScale = 0.48f;

	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	FVector TrailOffset = FVector(-18.0f, 0.0f, 0.0f);

	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	FRotator TrailRotation = FRotator(90.0f, 0.0f, 0.0f);

	UPROPERTY()
	FVector TrailScale = FVector(0.08f, 0.08f, 0.22f);

	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	float LightIntensity = 700.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	FLinearColor LightColor = FLinearColor(0.20f, 0.55f, 1.0f);

	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	float LightAttenuationRadius = 78.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	float LightSourceRadius = 6.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	float LightSoftSourceRadius = 10.0f;

	UPROPERTY()
	float PulseSpeed = 12.0f;

	UPROPERTY()
	float CorePulseBaseScale = 0.13f;

	UPROPERTY()
	float CorePulseAmplitude = 0.03f;

	UPROPERTY()
	float GlowPulseBaseScale = 0.30f;

	UPROPERTY()
	float GlowPulseAmplitude = 0.08f;

	UPROPERTY()
	float RingPulseBaseScale = 0.42f;

	UPROPERTY()
	float RingPulseAmplitude = 0.10f;

	UPROPERTY()
	float TrailPulseBaseRadius = 0.06f;

	UPROPERTY()
	float TrailPulseRadiusAmplitude = 0.02f;

	UPROPERTY()
	float TrailPulseBaseLength = 0.20f;

	UPROPERTY()
	float TrailPulseLengthAmplitude = 0.12f;

	UPROPERTY()
	float SimplifiedMeshScale = 0.13f;

	UPROPERTY()
	float SimplifiedGlowScale = 0.30f;

	UPROPERTY()
	float SimplifiedRingScale = 0.42f;

	UPROPERTY()
	FVector SimplifiedTrailScale = FVector(0.06f, 0.06f, 0.20f);

	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	FVector ImpactEffectScale = FVector(0.17f, 0.17f, 0.17f);

	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	float ImpactEffectLifetime = 0.14f;

	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	FVector StopImpactEffectScale = FVector(0.15f, 0.15f, 0.15f);

	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	float StopImpactEffectLifetime = 0.12f;
};

UCLASS()
class AI_API ARogueProjectile : public AActor
{
	GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="外观|开火特效", meta=(DisplayName="开火闪光与碎光"))
    FRogueCombatAccentSettings FireAccent;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="外观|命中特效",meta=(DisplayName="命中特效风格"))
    ERogueWeaponImpactStyle HitVisualStyle=ERogueWeaponImpactStyle::Default;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="外观|命中特效",meta=(DisplayName="撞墙碎光"))
    FRogueCombatAccentSettings WallImpactAccent;

	ARogueProjectile();

	virtual void Tick(float DeltaSeconds) override;
	void ActivatePooledProjectile(AActor* InOwner, APawn* InInstigator, const FVector& SpawnLocation, const FRotator& SpawnRotation, const FVector& InDirection, float InSpeed, float InDamage, const FRogueProjectileCombatSettings& Combat = FRogueProjectileCombatSettings());
	void DeactivateToPool();
	bool IsAvailableInPool() const { return bPoolAvailable; }

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Visual", meta=(DisplayName="弹体与拖尾笔触"))
	FRogueNiagaraStroke FlightStroke;

	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<class UNiagaraComponent> FlightTrail;

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleProjectileStop(const FHitResult& ImpactResult);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	FRogueProjectileVisualConfig VisualConfig;

	UPROPERTY()
	float CollisionRadius = 16.0f;

	UPROPERTY()
	float PooledLifetime = 30.0f;

	FVector TravelDirection = FVector::ForwardVector;
	float Speed = 1600.0f;
	float Damage = 20.0f;
	float RemainingLifetime = 0.0f;
	bool bResolvedImpact = false;
	bool bPoolAvailable = true;
};
