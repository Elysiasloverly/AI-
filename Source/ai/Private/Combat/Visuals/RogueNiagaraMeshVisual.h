#pragma once

#include "NiagaraComponent.h"
#include "RogueNiagaraMeshVisual.generated.h"

class UStaticMeshComponent;

/** Draws a cosmetic Blueprint mesh through Niagara while following its authored transform. */
UCLASS(Transient)
class URogueNiagaraMeshVisual : public UNiagaraComponent
{
    GENERATED_BODY()

public:
    URogueNiagaraMeshVisual();

    static void Sync(UStaticMeshComponent* Source);

private:
    UPROPERTY(Transient) TObjectPtr<UStaticMesh> BoundMesh;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInterface>> BoundMaterials;
};
