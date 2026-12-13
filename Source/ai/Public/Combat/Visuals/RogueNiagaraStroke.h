#pragma once

#include "CoreMinimal.h"
#include "RogueNiagaraStroke.generated.h"

class USceneComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UNiagaraComponent;
class UNiagaraSystem;

/** Optional single-particle artwork. Only blueprints with both assets assigned opt in. */
USTRUCT(BlueprintType)
struct AI_API FRogueNiagaraStroke
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category="Niagara")
    TObjectPtr<UNiagaraSystem> System;

    UPROPERTY(EditAnywhere, Category="Niagara")
    TObjectPtr<UMaterialInterface> Artwork;

    UPROPERTY(EditAnywhere, Category="Niagara", meta=(Units="cm"))
    FVector2D Size = FVector2D(180., 180.);

    bool IsConfigured() const { return System && Artwork && Size.X > 0. && Size.Y > 0.; }

    // Flight uses the travel axis. Short accents face the viewer, even for upward hit normals.
    void Bind(UNiagaraComponent& Component, const FVector& Axis, float Speed, float Duration,
              float Scale = 1.f, FLinearColor Tint = FLinearColor::White);

    // Persistent strokes reuse one local emitter and its MID. Pinned art remains behind on a moving parent.
    void Draw(USceneComponent& Parent, const FVector& Center, const FRotator& Rotation, const FVector2D& Canvas,
              const FLinearColor& State, bool bPinned = false, bool bRestart = false);
    void Hide();
    static FRotator AlongView(const USceneComponent& Parent, const FVector& Direction);

private:
    UPROPERTY(Transient)
    TObjectPtr<UNiagaraComponent> Layer;

    FVector2D LastCanvas = FVector2D::ZeroVector;
    FLinearColor LastState = FLinearColor::Transparent;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> Instance;
};
