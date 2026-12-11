#pragma once

#include "NiagaraComponent.h"
#include "RogueBossMonumentLayer.generated.h"

class UMaterialInstanceDynamic;

enum class ERogueMonumentShape : uint8
{
    Seal, Diadem, Corona, Beam, Crescent, Lattice, ShockFront
};

UCLASS(Transient)
class URogueBossMonumentLayer : public UNiagaraComponent
{
    GENERATED_BODY()

public:
    URogueBossMonumentLayer();
    static URogueBossMonumentLayer* CreateLayer(AActor& Owner, int32 SortPriority);
    void Draw(const FVector& Center, const FRotator& Facing, const FVector2D& Diameter,
        ERogueMonumentShape Shape, const FLinearColor& Tint, float Age, float Progress, float Opacity, float Flash = 0.f);
    void Hide();

private:
    UPROPERTY() TObjectPtr<UMaterialInterface> Art;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Animation;
};
