#include "Combat/Visuals/RogueRevivalBurst.h"

#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

ARogueRevivalBurst::ARogueRevivalBurst()
{
	PrimaryActorTick.bCanEverTick = false;
	SetActorEnableCollision(false);

	RevivalVisual = CreateDefaultSubobject<UNiagaraComponent>(TEXT("RevivalVisual"));
	SetRootComponent(RevivalVisual);
	RevivalVisual->SetAutoActivate(false);
	RevivalVisual->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> RevivalSystem(
		TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_PlayerRevival.NS_PlayerRevival"));
	RevivalVisual->SetAsset(RevivalSystem.Object);
}

void ARogueRevivalBurst::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_DedicatedServer && RevivalVisual->GetAsset())
	{
		RevivalVisual->Activate(true);
	}
	SetLifeSpan(.92f);
}
