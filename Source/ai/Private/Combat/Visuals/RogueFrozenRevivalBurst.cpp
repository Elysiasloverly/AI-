#include "Combat/Visuals/RogueFrozenRevivalBurst.h"

#include "Combat/Projectiles/RogueBossAttackActor.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

ARogueFrozenRevivalBurst::ARogueFrozenRevivalBurst()
{
    SetActorEnableCollision(false);
    Burst = CreateDefaultSubobject<UNiagaraComponent>(TEXT("ThawBurst"));
    SetRootComponent(Burst);
    Burst->SetAutoActivate(false);
    Burst->SetCastShadow(false);
    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> System(
        TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_FrozenRevivalBurst.NS_FrozenRevivalBurst"));
    Burst->SetAsset(System.Object);
}

void ARogueFrozenRevivalBurst::InitializeBurst(const FVector& Center, float Radius, float Height, bool bRevived)
{
    if (GetNetMode() == NM_DedicatedServer) { Destroy(); return; }

    FVector Ground;
    if (!ARogueBossAttackActor::FindGround(GetWorld(), Center, this, Ground))
        Ground = Center - FVector(0, 0, FMath::Max(100.f, Height) * .45f);
    SetActorLocation(Ground + FVector(0, 0, 14));
    const float Size = FMath::Max(60.f, Radius);
    const float Life = FMath::Clamp(Duration, .2f, 2.f);
    Burst->SetVariableLinearColor(TEXT("User.Tint"), bRevived ? FLinearColor(.29f, 1.05f, 1.45f) : FLinearColor(.36f, .74f, 1.15f));
    Burst->SetVariableVec2(TEXT("User.CoreSize"), FVector2D(Size * (bRevived ? 2.8f : 1.7f)));
    Burst->SetVariableVec2(TEXT("User.RingSize"), FVector2D(Size * (bRevived ? 6.3f : 4.2f)));
    Burst->SetVariableVec2(TEXT("User.ShardSize"), FVector2D(Size * .12f, Size * .32f));
    Burst->SetVariableInt(TEXT("User.ShardCount"), bRevived ? 37 : 22);
    Burst->SetVariableFloat(TEXT("User.Duration"), Life);
    Burst->Activate(true);
    SetLifeSpan(Life + .1f);
}
