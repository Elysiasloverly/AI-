#include "Combat/Visuals/RogueBossMonumentLayer.h"

#include "Engine/StaticMesh.h"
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
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> SkyfireMaterial(
        TEXT("/Game/GameAssets/SeasonAtlas/M_SkyfireRite.M_SkyfireRite"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> CrossfireMaterial(
        TEXT("/Game/GameAssets/SeasonAtlas/M_Crossfire.M_Crossfire"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> VoidSealMaterial(
        TEXT("/Game/GameAssets/SeasonAtlas/M_VoidSeal.M_VoidSeal"));
    VoidSealArt = VoidSealMaterial.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> PrayerMaterial(
        TEXT("/Game/GameAssets/SeasonAtlas/M_Prayer.M_Prayer"));
    PrayerArt = PrayerMaterial.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> SolarMaterial(
        TEXT("/Game/GameAssets/SeasonAtlas/M_Solar.M_Solar"));
    SolarArt = SolarMaterial.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> ImpactMaterial(
        TEXT("/Game/GameAssets/SeasonAtlas/M_Impact.M_Impact"));
    ImpactArt = ImpactMaterial.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> BloomMaterial(
        TEXT("/Game/GameAssets/SeasonAtlas/M_Bloom.M_Bloom"));
    BloomArt = BloomMaterial.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> FrostMaterial(
        TEXT("/Game/GameAssets/SeasonAtlas/M_FrostPursuit.M_FrostPursuit"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> FrostMesh(
        TEXT("/Game/GameAssets/SeasonAtlas/SM_Season_FrostBloom/StaticMeshes/SM_Season_FrostBloom.SM_Season_FrostBloom"));
    FrostArt = FrostMaterial.Object;
    FrostBloom = FrostMesh.Object;
    CrossfireArt = CrossfireMaterial.Object;
    SkyfireArt = SkyfireMaterial.Object;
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
    UMaterialInterface* BaseMaterial = Art.Get();
    if (Shape >= ERogueMonumentShape::FrostLock) BaseMaterial = FrostArt.Get();
    else if (Shape >= ERogueMonumentShape::Lotus) BaseMaterial = BloomArt.Get();
    else if (Shape >= ERogueMonumentShape::RedStar) BaseMaterial = ImpactArt.Get();
    else if (Shape >= ERogueMonumentShape::SunWheel) BaseMaterial = SolarArt.Get();
    else if (Shape >= ERogueMonumentShape::WindRose) BaseMaterial = PrayerArt.Get();
    else if (Shape >= ERogueMonumentShape::PrisonMoon) BaseMaterial = VoidSealArt.Get();
    else if (Shape >= ERogueMonumentShape::CrossfireLane) BaseMaterial = CrossfireArt.Get();
    else if (Shape >= ERogueMonumentShape::FireSeal) BaseMaterial = SkyfireArt.Get();
    if (!GetAsset() || !BaseMaterial) { Hide(); return; }
    if (!Animation || Animation->Parent != BaseMaterial)
    {
        Animation = UMaterialInstanceDynamic::Create(BaseMaterial, this);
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