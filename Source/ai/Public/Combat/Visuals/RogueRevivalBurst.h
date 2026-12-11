#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RogueRevivalBurst.generated.h"

class UNiagaraComponent;

UCLASS(Blueprintable)
class AI_API ARogueRevivalBurst : public AActor
{
	GENERATED_BODY()

public:
	ARogueRevivalBurst();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="复活表现")
	TObjectPtr<UNiagaraComponent> RevivalVisual;
};
