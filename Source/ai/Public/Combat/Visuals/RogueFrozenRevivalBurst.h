#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RogueFrozenRevivalBurst.generated.h"
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

/** 客户端本地碎冰收尾，不复制、不碰撞、不延长 Boss 的真实冰封时间。 */
UCLASS(Blueprintable)
class AI_API ARogueFrozenRevivalBurst : public AActor
{
    GENERATED_BODY()
public:
    ARogueFrozenRevivalBurst();
    void InitializeBurst(const FVector& Center,float Radius,float Height,bool bRevived);
    virtual void Tick(float DeltaSeconds) override;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="外观") TObjectPtr<UStaticMesh> ShardMesh;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="外观") TObjectPtr<UMaterialInterface> ShardMaterial;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="外观") TObjectPtr<UMaterialInterface> RingMaterial;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="外观",meta=(ClampMin=".2",ClampMax="2",Units="s")) float Duration=.9f;
private:
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Ring;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Shards;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Materials;
    float Age=0,Size=100,Tall=200,GroundZ=0;
    bool bAwakened=false,bInitialized=false;
};
