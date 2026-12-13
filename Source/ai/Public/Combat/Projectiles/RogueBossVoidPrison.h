#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Enemies/Data/RogueBossVoidPrisonSettings.h"
#include "RogueBossVoidPrison.generated.h"
class ARogueEnemy;
class ARogueCharacter;
class UBoxComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class URogueBossMonumentLayer;

USTRUCT()
struct FRogueBossVoidPrisonLayout
{
    GENERATED_BODY()
    UPROPERTY() FVector Center=FVector::ZeroVector;
    UPROPERTY() TArray<FVector> WallEnds;
    UPROPERTY() float Radius=1400;
    UPROPERTY() float Thickness=70;
    UPROPERTY() float CollisionHeight=1500;
    UPROPERTY() float WarningSeconds=1.5f;
    UPROPERTY() float StartedAt=0;
    UPROPERTY() uint32 Generation=0;
    UPROPERTY() bool bInitialized=false;
};

/** 三面独立墙横穿外轮廓，围住中央三角区。生命周期跟 Boss 本次出生，不跟施法动画。 */
UCLASS(Blueprintable)
class AI_API ARogueBossVoidPrison : public AActor
{
    GENERATED_BODY()
public:
    ARogueBossVoidPrison();
    bool InitializePrison(ARogueEnemy* Boss,const FRogueBossVoidPrisonSettings& Settings,float WarningSeconds);
    UFUNCTION(BlueprintPure,Category="Boss技能|虚空墙") bool ContainsPoint(const FVector& Point,float Margin=0) const;
    UFUNCTION(BlueprintPure,Category="Boss技能|虚空墙") bool IsFormed() const { return bFormed; }
    UFUNCTION(BlueprintPure,Category="Boss技能|虚空墙") FVector GetPrisonCenter() const { return Layout.Center; }
    const TArray<FVector>& GetWallEnds() const { return Layout.WallEnds; }
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

    static constexpr ECollisionChannel CollisionChannel=ECC_GameTraceChannel3;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="外观") TObjectPtr<UStaticMesh> WallMesh;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="外观") TObjectPtr<UMaterialInterface> WallMaterial;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="外观") TObjectPtr<UMaterialInterface> FloorMaterial;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="外观",meta=(DisplayName="可见光幕高度",ClampMin="20",Units="cm")) float VisualHeight=1500;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="外观",meta=(DisplayName="地面光带宽度",ClampMin="10",Units="cm")) float FloorWidth=85;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="外观",meta=(DisplayName="镜头视窗半径",ClampMin="80",Units="cm")) float CameraFadeRadius=240;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="外观",meta=(DisplayName="视窗内墙体透明度",ClampMin="0",ClampMax=".4")) float OccludedOpacity=.06f;
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UPROPERTY(ReplicatedUsing=OnRep_Layout) FRogueBossVoidPrisonLayout Layout;
    UPROPERTY(Transient) TArray<TObjectPtr<UBoxComponent>> Barriers;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Visuals;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> CurtainMaterial;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> LineMaterial;
    UPROPERTY(Transient) TArray<TObjectPtr<URogueBossMonumentLayer>> WallSigils;
    UPROPERTY(Transient) TArray<TObjectPtr<URogueBossMonumentLayer>> CornerSpires;
    UPROPERTY(Transient) TObjectPtr<URogueBossMonumentLayer> CenterSeal;
    UFUNCTION() void OnRep_Layout();
    FGuid SourceCycle;
    float NextContainmentCheck=0;
    float NextVisualCull=0.f;
    bool bBuilt=false,bFormed=false,bRetired=false;
    struct FPull { TWeakObjectPtr<ARogueCharacter> Player; FVector Target; uint16 RootMotionID=uint16(INDEX_NONE); };
    TArray<FPull> Pulls;
    float ServerTime() const;
    bool SourceStillValid() const;
    bool PlanWalls(ARogueEnemy* Boss,const FRogueBossVoidPrisonSettings& Settings);
    void BuildWalls();
    void UpdateVisibleWallSegments(float Age);
    bool StartPulls();
    bool FindLanding(ARogueCharacter* Player,int32 Slot,FVector& Location) const;
    void FinishPulls(bool bComplete);
    void SetFormed(bool bEnable);
    void Retire();
};