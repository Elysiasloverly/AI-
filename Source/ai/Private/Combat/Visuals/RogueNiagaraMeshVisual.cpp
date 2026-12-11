#include "Combat/Visuals/RogueNiagaraMeshVisual.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Misc/App.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

URogueNiagaraMeshVisual::URogueNiagaraMeshVisual()
{
    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> System(
        TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_AuthoredMesh.NS_AuthoredMesh"));
    SetAsset(System.Object);
    SetAutoActivate(false);
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetCanEverAffectNavigation(false);
    SetCastShadow(false);
}

void URogueNiagaraMeshVisual::Sync(UStaticMeshComponent* Source)
{
    if (!Source || !Source->IsRegistered() || !FApp::CanEverRender()) return;
    AActor* Owner = Source->GetOwner();
    if (!Owner || Owner->GetNetMode() == NM_DedicatedServer) return;

    URogueNiagaraMeshVisual* Visual = nullptr;
    for (USceneComponent* Child : Source->GetAttachChildren())
    {
        Visual = Cast<URogueNiagaraMeshVisual>(Child);
        if (Visual) break;
    }

    UStaticMesh* Mesh = Source->GetStaticMesh();
    const bool bShow = Mesh && Source->IsVisible() && !Source->bHiddenInGame && !Owner->IsHidden();
    if (!Visual && bShow && GetDefault<URogueNiagaraMeshVisual>()->GetAsset())
    {
        Visual = NewObject<URogueNiagaraMeshVisual>(Owner);
        Visual->SetupAttachment(Source);
        Visual->SetTranslucentSortPriority(Source->TranslucencySortPriority);
        Visual->RegisterComponent();
        Source->SetRenderInMainPass(false);
        Source->SetRenderInDepthPass(false);
    }
    if (!Visual) return;

    Visual->SetVisibility(bShow);
    if (!bShow)
    {
        if (Visual->IsActive()) Visual->DeactivateImmediate();
        return;
    }

    bool bRebind = Visual->BoundMesh != Mesh;
    if (bRebind)
    {
        Visual->BoundMesh = Mesh;
        Visual->SetVariableStaticMesh(TEXT("User.Mesh"), Mesh);
        Visual->SetSystemFixedBounds(Mesh->GetBoundingBox().ExpandBy(10.f));
    }
    const int32 OldSlots = Visual->BoundMaterials.Num();
    const int32 NewSlots = FMath::Min(Source->GetNumMaterials(), 8);
    Visual->BoundMaterials.SetNum(FMath::Max(OldSlots, NewSlots));
    for (int32 Slot = 0; Slot < Visual->BoundMaterials.Num(); ++Slot)
    {
        UMaterialInterface* Material = Slot < NewSlots ? Source->GetMaterial(Slot) : nullptr;
        if (Visual->BoundMaterials[Slot] != Material)
        {
            Visual->BoundMaterials[Slot] = Material;
            const FName Parameter = Slot == 0 ? FName(TEXT("User.Presentation"))
                : FName(*FString::Printf(TEXT("User.Material%d"), Slot));
            Visual->SetVariableMaterial(Parameter, Material);
            bRebind = true;
        }
    }
    const TArray<float>& PrimitiveData = Source->GetCustomPrimitiveData().Data;
    for (int32 Index = 0; Index < PrimitiveData.Num(); ++Index)
    {
        Visual->SetCustomPrimitiveDataFloat(Index, PrimitiveData[Index]);
    }
    if (bRebind || !Visual->IsActive()) Visual->Activate(true);
}
