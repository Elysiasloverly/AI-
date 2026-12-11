#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RogueImpactEffect.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;

UENUM()
enum class ERogueImpactVisualStyle : uint8
{
	Spark,
	Laser,
	Explosion
};

UCLASS()
class AI_API ARogueImpactEffect : public AActor
{
	GENERATED_BODY()

public:
	ARogueImpactEffect();

	void ActivatePooledEffect(AActor* InOwner, const FVector& InLocation, const FRotator& InRotation, ERogueImpactVisualStyle InStyle, const FVector& InScale, float InLifetime);
	void DeactivateToPool();
	bool IsAvailableInPool() const { return bPoolAvailable; }

	static ARogueImpactEffect* SpawnImpactEffect(UWorld* World, const FVector& Location, const FRotator& Rotation, ERogueImpactVisualStyle Style, const FVector& Scale, float Lifetime = 0.16f, AActor* Owner = nullptr);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Visual")
	TObjectPtr<UNiagaraComponent> ImpactVisual;

	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	TObjectPtr<UNiagaraSystem> SparkImpact;

	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	TObjectPtr<UNiagaraSystem> LaserImpact;

	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	TObjectPtr<UNiagaraSystem> ExplosionImpact;

	FTimerHandle ReturnToPoolTimerHandle;
	bool bPoolAvailable = true;
	bool bCountedAsActive = false;
};
