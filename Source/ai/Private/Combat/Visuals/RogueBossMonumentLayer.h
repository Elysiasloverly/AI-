#pragma once

#include "NiagaraComponent.h"
#include "RogueBossMonumentLayer.generated.h"

class UMaterialInstanceDynamic;
class UStaticMesh;

enum class ERogueMonumentShape : uint8
{
    Seal, Diadem, Corona, Beam, Crescent, Lattice, ShockFront,
    // M_SkyfireRite keeps mode 11 unused so existing shockwaves stay on 12.
    FireSeal = 7, SolarRing, FireRain, SolarStream, FireShock = 12,
    // M_Crossfire modes. Keep existing sprite indices stable.
    CrossfireLane = 13, CrossfireTrail, CrossfireSun,
    PrisonMoon = 16, PrisonSpire, PrisonSeal,
    WindRose = 19, Beads,
    SunWheel = 21, SunTail, Judgment, Aperture, FlameArc,
    RedStar = 26, Caldera, Shatter, Rime,
    Lotus = 30, Guardian, Reliquary,
    FrostLock = 33, FrostRupture, FrostCrest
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
    UStaticMesh* GetFrostBloom() const { return FrostBloom.Get(); }
    bool HasFrostArt() const { return FrostArt != nullptr && FrostBloom != nullptr && GetAsset() != nullptr; }
    bool HasCrossfireArt() const { return CrossfireArt != nullptr && GetAsset() != nullptr; }

private:
    UPROPERTY() TObjectPtr<UMaterialInterface> Art;
    UPROPERTY() TObjectPtr<UMaterialInterface> SkyfireArt;
    UPROPERTY() TObjectPtr<UMaterialInterface> CrossfireArt;
    UPROPERTY() TObjectPtr<UMaterialInterface> VoidSealArt;
    UPROPERTY() TObjectPtr<UMaterialInterface> PrayerArt;
    UPROPERTY() TObjectPtr<UMaterialInterface> SolarArt;
    UPROPERTY() TObjectPtr<UMaterialInterface> ImpactArt;
    UPROPERTY() TObjectPtr<UMaterialInterface> BloomArt;
    UPROPERTY() TObjectPtr<UMaterialInterface> FrostArt;
    UPROPERTY() TObjectPtr<UStaticMesh> FrostBloom;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Animation;
};