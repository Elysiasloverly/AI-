#include "RogueEditorAssetUtils.h"

#include "AbilitySystem/Abilities/RogueBossAstralBarrageAbility.h"
#include "Enemies/Data/RogueBossSkillTypes.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMesh.h"
#include "NiagaraDecalRendererProperties.h"
#include "NiagaraMeshRendererProperties.h"
#include "NiagaraRibbonRendererProperties.h"
#include "NiagaraSpriteRendererProperties.h"
#include "NiagaraSystem.h"
#include "NiagaraTypes.h"

UNiagaraRendererProperties* URogueEditorAssetUtils::MakeNiagaraPresentationRenderer(
    UNiagaraSystem* System, UMaterialInterface* Material, FName RendererType, bool bMaterialOverride)
{
    if (!System || !Material)
    {
        return nullptr;
    }

    const FNiagaraVariable MaterialVariable(FNiagaraTypeDefinition(UMaterialInterface::StaticClass()), TEXT("User.Presentation"));
    if (bMaterialOverride)
    {
        auto& Parameters = System->GetExposedParameters();
        Parameters.AddParameter(MaterialVariable);
        Parameters.SetUObject(Material, Parameters.IndexOf(MaterialVariable));
    }

    if (RendererType == TEXT("Decal"))
    {
        UNiagaraDecalRendererProperties* Renderer = NewObject<UNiagaraDecalRendererProperties>();
        Renderer->Material = Material;
        Renderer->MaterialParameterBinding.SetDefaultParameter(MaterialVariable);
        System->GetExposedParameters().SetParameterValue(FVector3f(400.f, 450.f, 450.f),
            FNiagaraVariable(FNiagaraTypeDefinition::GetVec3Def(), TEXT("User.DecalSize")), true);
        return Renderer;
    }

    if (RendererType == TEXT("Mesh"))
    {
        auto& Parameters = System->GetExposedParameters();
        const FNiagaraVariable MeshVariable(FNiagaraTypeDefinition(UStaticMesh::StaticClass()), TEXT("User.Mesh"));
        auto* DefaultMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
        Parameters.AddParameter(MeshVariable);
        Parameters.SetUObject(DefaultMesh, Parameters.IndexOf(MeshVariable));

        auto* Renderer = NewObject<UNiagaraMeshRendererProperties>();
        Renderer->SourceMode = ENiagaraRendererSourceDataMode::Emitter;
        auto& Slot = Renderer->Meshes.AddDefaulted_GetRef();
        Slot.Mesh = DefaultMesh;
        Slot.MeshParameterBinding.AliasedParameter = MeshVariable;
        Slot.MeshParameterBinding.ResolvedParameter = MeshVariable;
        Renderer->bOverrideMaterials = true;
        auto& Override = Renderer->OverrideMaterials.AddDefaulted_GetRef();
        Override.ExplicitMat = Material;
        Override.UserParamBinding.Parameter = MaterialVariable;
        for (int32 Index = 1; Index < 8; ++Index)
        {
            const FNiagaraVariable ExtraSlot(FNiagaraTypeDefinition(UMaterialInterface::StaticClass()),
                FName(*FString::Printf(TEXT("User.Material%d"), Index)));
            Parameters.AddParameter(ExtraSlot);
            Renderer->OverrideMaterials.AddDefaulted_GetRef().UserParamBinding.Parameter = ExtraSlot;
        }
        return Renderer;
    }

    if (RendererType == TEXT("Ribbon"))
    {
        UNiagaraRibbonRendererProperties* Renderer = NewObject<UNiagaraRibbonRendererProperties>();
        Renderer->Material = Material;
        auto& Parameters = System->GetExposedParameters();
        Parameters.SetParameterValue(.32f, FNiagaraVariable(FNiagaraTypeDefinition::GetFloatDef(), TEXT("User.Duration")), true);
        Parameters.SetParameterValue(10.f, FNiagaraVariable(FNiagaraTypeDefinition::GetFloatDef(), TEXT("User.Width")), true);
        return Renderer;
    }

    UNiagaraSpriteRendererProperties* Renderer = NewObject<UNiagaraSpriteRendererProperties>();
    Renderer->Material = Material;
    if (bMaterialOverride)
    {
        Renderer->MaterialUserParamBinding.Parameter = MaterialVariable;
    }
    if (RendererType == TEXT("Plane"))
    {
        Renderer->FacingMode = ENiagaraSpriteFacingMode::CustomFacingVector;
        Renderer->Alignment = ENiagaraSpriteAlignment::CustomAlignment;
        System->GetExposedParameters().SetParameterValue(FVector2f(100.f, 100.f),
            FNiagaraVariable(FNiagaraTypeDefinition::GetVec2Def(), TEXT("User.PlaneSize")), true);
    }
    if (RendererType == TEXT("Ambience"))
    {
        auto& Parameters = System->GetExposedParameters();
        Parameters.SetParameterValue(FVector3f(13000, 13000, 700),
            FNiagaraVariable(FNiagaraTypeDefinition::GetVec3Def(), TEXT("User.VolumeSize")), true);
        Parameters.SetParameterValue(FVector2f(8, 12),
            FNiagaraVariable(FNiagaraTypeDefinition::GetVec2Def(), TEXT("User.MoteSize")), true);
        Parameters.SetParameterValue(FLinearColor(.7f, .95f, 1.f),
            FNiagaraVariable(FNiagaraTypeDefinition::GetColorDef(), TEXT("User.Tint")), true);
        Parameters.SetParameterValue(int32(64), FNiagaraVariable(FNiagaraTypeDefinition::GetIntDef(), TEXT("User.Count")), true);
    }
    return Renderer;
}

bool URogueEditorAssetUtils::ResetGeneratedNiagaraEmitters(UNiagaraSystem* System)
{
    if (!System || !System->GetPathName().StartsWith(TEXT("/Game/GameAssets/ArtDirection/Niagara/NS_")))
    {
        return false;
    }

    TSet<FGuid> Ids;
    for (const FNiagaraEmitterHandle& Handle : System->GetEmitterHandles())
    {
        Ids.Add(Handle.GetId());
    }
    System->RemoveEmitterHandlesById(Ids);
    return System->GetEmitterHandles().IsEmpty();
}

void URogueEditorAssetUtils::AddNiagaraAccentParameters(UNiagaraSystem* System)
{
    if (!System)
    {
        return;
    }

    FNiagaraUserRedirectionParameterStore& Parameters = System->GetExposedParameters();
    Parameters.SetParameterValue(FLinearColor(.45f, .8f, 1.f), FNiagaraVariable(FNiagaraTypeDefinition::GetColorDef(), TEXT("User.Tint")), true);
    Parameters.SetParameterValue(.24f, FNiagaraVariable(FNiagaraTypeDefinition::GetFloatDef(), TEXT("User.Duration")), true);
    Parameters.SetParameterValue(FVector2f(60.f, 60.f), FNiagaraVariable(FNiagaraTypeDefinition::GetVec2Def(), TEXT("User.CoreSize")), true);
    Parameters.SetParameterValue(FVector2f(120.f, 120.f), FNiagaraVariable(FNiagaraTypeDefinition::GetVec2Def(), TEXT("User.RingSize")), true);
    Parameters.SetParameterValue(FVector2f(9.f, 25.f), FNiagaraVariable(FNiagaraTypeDefinition::GetVec2Def(), TEXT("User.ShardSize")), true);
    Parameters.SetParameterValue(int32(1), FNiagaraVariable(FNiagaraTypeDefinition::GetIntDef(), TEXT("User.RingCount")), true);
    Parameters.SetParameterValue(int32(5), FNiagaraVariable(FNiagaraTypeDefinition::GetIntDef(), TEXT("User.ShardCount")), true);
}

bool URogueEditorAssetUtils::ValidateNiagaraSystem(UNiagaraSystem* System, int32 EmitterCount)
{
    if (!System || System->GetEmitterHandles().Num() != EmitterCount)
    {
        return false;
    }
    System->WaitForCompilationComplete(true, false);
    return System->IsValid() && System->IsReadyToRun();
}

bool URogueEditorAssetUtils::AddAstralBarrageSkill(UDataTable* Table, UTexture2D* Icon)
{
    if (!Table || Table->GetRowStruct() != FRogueBossSkillRow::StaticStruct() || !Icon) return false;
    const FName Key(TEXT("AstralBarrage"));
    if (Table->FindRow<FRogueBossSkillRow>(Key, TEXT("AstralBarrage authoring"), false)) return true;

    FRogueBossSkillRow Row;
    Row.DisplayName = NSLOCTEXT("BossSkill", "AstralBarrage", "星仪「十六星坠」");
    Row.Description = NSLOCTEXT("BossSkill", "AstralBarrageDescription", "光球在头顶列阵回旋，逐颗锁定玩家脚下。看到地面星纹后离开圆环，光球随后落下。");
    Row.Icon = Icon;
    Row.DisplayOrder = 140;
    Row.AbilityClass = URogueBossAstralBarrageAbility::StaticClass();
    Row.ChargeSeconds = 1.8f;
    Row.DurationSeconds = 8.6f;
    Row.PulseInterval = .36f;
    Row.RecoverySeconds = .85f;
    Row.InitialDelay = 6.f;
    Row.Cooldown = 26.f;
    Row.bKeepCastingAfterRelease = true;
    Row.Attack.Radius = 185.f;
    Row.Attack.WarningSeconds = .86f;
    Row.Attack.DamageScale = .7f;
    Table->AddRow(Key, Row);
    return SaveAsset(Table);
}
