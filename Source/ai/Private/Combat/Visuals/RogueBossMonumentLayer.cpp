#include "Combat/Visuals/RogueBossMonumentLayer.h"

#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

URogueBossMonumentLayer::URogueBossMonumentLayer()
{
    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> System(
        TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_BossMonument.NS_BossMonument"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(
        TEXT("/Game/GameAssets/ArtDirection/Niagara/M_BossMonument.M_BossMonument"));
    SetAsset(System.Object);
    Art = Material.Object;
    SetAutoActivate(false);
    SetCastShadow(false);
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetCanEverAffectNavigation(false);
}

URogueBossMonumentLayer* URogueBossMonumentLayer::CreateLayer(AActor& Owner, int32 SortPriority)
{
    if (!FApp::CanEverRender() || Owner.GetNetMode() == NM_DedicatedServer) return nullptr;
    auto* Layer = NewObject<URogueBossMonumentLayer>(&Owner);
    Layer->SetupAttachment(Owner.GetRootComponent());
    Layer->SetAbsolute(true, true, true);
    Layer->SetTranslucentSortPriority(SortPriority);
    Layer->RegisterComponent();
    return Layer;
}

void URogueBossMonumentLayer::Draw(const FVector& Center, const FRotator& Facing, const FVector2D& Diameter,
    ERogueMonumentShape Shape, const FLinearColor& Tint, float Age, float Progress, float Opacity, float Flash)
{
    if (Opacity <= .002f)
    {
        Hide();
        return;
    }
    if (!GetAsset() || !Art) return;
    if (!Animation)
    {
        Animation = UMaterialInstanceDynamic::Create(Art, this);
        SetVariableMaterial(TEXT("User.Presentation"), Animation);
    }
    Animation->SetScalarParameterValue(TEXT("EffectTime"), Age);
    Animation->SetVectorParameterValue(TEXT("Tint"), Tint);
    Animation->SetVectorParameterValue(TEXT("EffectState"), FLinearColor(Progress, Opacity, float(Shape), Flash));
    SetVariableVec2(TEXT("User.PlaneSize"), Diameter);
    SetWorldLocationAndRotation(Center, Facing);
    if (!IsActive()) Activate(true);
}

void URogueBossMonumentLayer::Hide()
{
    if (IsActive()) DeactivateImmediate();
}
