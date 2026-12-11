#include "World/RogueArtAmbience.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

ARogueArtAmbience::ARogueArtAmbience()
{
    PrimaryActorTick.bCanEverTick=false;
    bReplicates=false;
    SetActorEnableCollision(false);
    Motes=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Motes"));
    SetRootComponent(Motes);
    Motes->SetMobility(EComponentMobility::Static);
    Motes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Motes->SetGenerateOverlapEvents(false);
    Motes->SetCanEverAffectNavigation(false);
    Motes->SetCastShadow(false);
    Motes->bReceivesDecals=false;
    Motes->BoundsScale=1.12f;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
    Motes->SetStaticMesh(Plane.Object);

    NiagaraMotes = CreateDefaultSubobject<UNiagaraComponent>(TEXT("NiagaraMotes"));
    NiagaraMotes->SetupAttachment(RootComponent);
    NiagaraMotes->SetAutoActivate(false);
    NiagaraMotes->SetCastShadow(false);
    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> System(
        TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_MapAmbience.NS_MapAmbience"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(
        TEXT("/Game/GameAssets/ArtDirection/Niagara/M_MapAmbience.M_MapAmbience"));
    NiagaraMotes->SetAsset(System.Object);
    NiagaraArt = Material.Object;
}

void ARogueArtAmbience::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Rebuild();
}

void ARogueArtAmbience::Rebuild()
{
    if(!Motes)return;
    Motes->ClearInstances();
    if (GetNetMode() == NM_DedicatedServer) return;
    if (NiagaraMotes->GetAsset() && NiagaraArt)
    {
        NiagaraMotes->DeactivateImmediate();
        if (Count <= 0) return;

        FLinearColor Tint(.7f, .95f, 1.f);
        float Opacity = .36f;
        float DriftSpeed = .42f;
        if (const auto* Material = Motes->GetMaterial(0))
        {
            Material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Tint")), Tint);
            Material->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Opacity")), Opacity);
            Material->GetScalarParameterValue(FMaterialParameterInfo(TEXT("DriftSpeed")), DriftSpeed);
        }
        if (!NiagaraMaterial) NiagaraMaterial = UMaterialInstanceDynamic::Create(NiagaraArt, this);
        NiagaraMaterial->SetVectorParameterValue(TEXT("EffectState"), FLinearColor(Opacity, DriftSpeed, float(Seed % 64), 0.f));
        NiagaraMotes->SetVariableMaterial(TEXT("User.Presentation"), NiagaraMaterial);
        NiagaraMotes->SetVariableLinearColor(TEXT("User.Tint"), Tint);
        NiagaraMotes->SetVariableInt(TEXT("User.Count"), FMath::Clamp(Count, 0, 192));
        const FVector HalfExtent = Extent.GetAbs().ComponentMax(FVector::OneVector);
        NiagaraMotes->SetVariableVec3(TEXT("User.VolumeSize"), HalfExtent * 2.f);
        NiagaraMotes->SetVariableVec2(TEXT("User.MoteSize"), FVector2D(FMath::Max(1.f, MinSize), FMath::Max(MinSize, MaxSize)));
        NiagaraMotes->SetRandomSeedOffset(Seed);
        NiagaraMotes->SetSystemFixedBounds(FBox(-HalfExtent - 60.f, HalfExtent + 60.f));
        NiagaraMotes->SetCullDistance(FMath::Max(100, DrawDistance));
        NiagaraMotes->Activate(true);
        return;
    }
    Motes->SetCullDistances(FMath::Max(0,DrawDistance-1500),FMath::Max(100,DrawDistance));
    FRandomStream Random(Seed);
    const float Small=FMath::Max(1.f,MinSize),Large=FMath::Max(Small,MaxSize);
    for(int32 I=0;I<FMath::Clamp(Count,0,192);++I)
    {
        const FVector Location(Random.FRandRange(-FMath::Abs(Extent.X),FMath::Abs(Extent.X)),
            Random.FRandRange(-FMath::Abs(Extent.Y),FMath::Abs(Extent.Y)),
            Random.FRandRange(-FMath::Abs(Extent.Z),FMath::Abs(Extent.Z)));
        const float Size=Random.FRandRange(Small,Large)/100.f;
        // Broad face angled toward the overhead gameplay view, rather than edge-on vertical cards.
        const FRotator Rotation(Random.FRandRange(-35.f,35.f),Random.FRandRange(0.f,360.f),0);
        Motes->AddInstance(FTransform(Rotation,Location,FVector(Size,Size,Size)));
    }
}

void ARogueArtAmbience::BeginPlay()
{
    Super::BeginPlay();
    Rebuild();
}
