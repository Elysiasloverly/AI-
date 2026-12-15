#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RogueSkyMirror.generated.h"

class UBoxComponent;
class UMaterialInstanceDynamic;
class USceneCaptureComponent2D;
class USpringArmComponent;
class UStaticMeshComponent;

/** Only placed in Sky Mirror. Collision is present on the server and clients.
 * The water renders the sky analytically and reflects the gates and local combatants. */
UCLASS()
class AI_API ARogueSkyMirror : public AActor
{
    GENERATED_BODY()
public:
    ARogueSkyMirror();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mirror")
    TObjectPtr<UStaticMeshComponent> Water;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mirror")
    TObjectPtr<UStaticMeshComponent> Sky;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mirror")
    TObjectPtr<UBoxComponent> Floor;

private:
    // Give up the introductory camera immediately when the player moves it.
    float OpeningAge = 0.f;
    FRotator OpeningRotation = FRotator::ZeroRotator;
    bool bOpening = true;
    TWeakObjectPtr<USpringArmComponent> OpeningArm;
    FVector OriginalOffset = FVector::ZeroVector;
    float OriginalArmLength = 0.f;
    void RestoreOpeningArm();
    TWeakObjectPtr<class ARogueEnemy> Boss;
    double NextBossLookup = 0.;
    UPROPERTY(VisibleAnywhere, Category="Mirror")
    TObjectPtr<USceneCaptureComponent2D> Reflection;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> Surface;
};
