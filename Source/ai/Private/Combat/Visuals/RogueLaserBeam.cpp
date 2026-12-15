#include "Combat/Visuals/RogueLaserBeam.h"
#include "Combat/Visuals/RogueNiagaraMeshVisual.h"
#include "Combat/RogueCombatCollision.h"

#include "Combat/Visuals/RogueImpactEffect.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ARogueLaserBeam::ARogueLaserBeam()
{
	PrimaryActorTick.bCanEverTick = false;
	PlayerVisualStyle.BeamThickness = 0.10f;
	PlayerVisualStyle.GlowThickness = 0.18f;
	PlayerVisualStyle.GlowLengthScaleMultiplier = 1.02f;
	PlayerVisualStyle.StartRingSize = 0.22f;
	PlayerVisualStyle.StartRingDepth = 0.10f;
	PlayerVisualStyle.EndRingSize = 0.30f;
	PlayerVisualStyle.EndRingDepth = 0.12f;
	PlayerVisualStyle.ImpactEffectScale = FVector(0.22f, 0.22f, 0.22f);
	PlayerVisualStyle.ImpactEffectLifetime = 0.12f;
	PlayerVisualStyle.bShowStartAndEndRings = true;

	InfernoVisualStyle.BeamThickness = 0.14f;
	InfernoVisualStyle.GlowThickness = 0.24f;
	InfernoVisualStyle.GlowLengthScaleMultiplier = 1.04f;
	InfernoVisualStyle.StartRingSize = 0.18f;
	InfernoVisualStyle.StartRingDepth = 0.10f;
	InfernoVisualStyle.EndRingSize = 0.24f;
	InfernoVisualStyle.EndRingDepth = 0.12f;
	InfernoVisualStyle.ImpactEffectScale = FVector(0.18f, 0.18f, 0.18f);
	InfernoVisualStyle.ImpactEffectLifetime = 0.12f;
	InfernoVisualStyle.bShowStartAndEndRings = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	BeamMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeamMesh"));
	BeamMesh->SetupAttachment(SceneRoot);
	BeamMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeamMesh->SetCastShadow(false);

	GlowMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GlowMesh"));
	GlowMesh->SetupAttachment(SceneRoot);
	GlowMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GlowMesh->SetCastShadow(false);

	StartRingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StartRingMesh"));
	StartRingMesh->SetupAttachment(SceneRoot);
	StartRingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StartRingMesh->SetCastShadow(false);
	StartRingMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));

	EndRingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EndRingMesh"));
	EndRingMesh->SetupAttachment(SceneRoot);
	EndRingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EndRingMesh->SetCastShadow(false);
	EndRingMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BeamMeshAsset(TEXT("/Game/GameAssets/StarterContent/Shapes/Shape_Cube.Shape_Cube"));
	if (BeamMeshAsset.Succeeded())
	{
		BeamMesh->SetStaticMesh(BeamMeshAsset.Object);
		GlowMesh->SetStaticMesh(BeamMeshAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> RingMeshAsset(TEXT("/Game/GameAssets/StarterContent/Shapes/Shape_Torus.Shape_Torus"));
	if (RingMeshAsset.Succeeded())
	{
		StartRingMesh->SetStaticMesh(RingMeshAsset.Object);
		EndRingMesh->SetStaticMesh(RingMeshAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BeamMaterial(TEXT("/Game/GameAssets/Realistic_Starter_VFX_Pack_Vol2/Materials/M_Glow_C_Inst.M_Glow_C_Inst"));
	if (BeamMaterial.Succeeded())
	{
		PlayerBeamMaterial = BeamMaterial.Object;
		BeamMesh->SetMaterial(0, PlayerBeamMaterial);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowMaterial(TEXT("/Game/GameAssets/Vefects/Stylized_Galaxy_Shader/Galaxy/Materials/MI_VFX_Lush_Galaxy_Shader_01_Inverted.MI_VFX_Lush_Galaxy_Shader_01_Inverted"));
	if (GlowMaterial.Succeeded())
	{
		PlayerGlowMaterial = GlowMaterial.Object;
		GlowMesh->SetMaterial(0, PlayerGlowMaterial);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RingMaterial(TEXT("/Game/GameAssets/HologramShader/Materials/HologramShader/MI/MI_Hologram_10.MI_Hologram_10"));
	if (RingMaterial.Succeeded())
	{
		PlayerRingMaterial = RingMaterial.Object;
		StartRingMesh->SetMaterial(0, PlayerRingMaterial);
		EndRingMesh->SetMaterial(0, PlayerRingMaterial);
	}

	// The sustained lunar beam keeps the original asset IDs for existing Blueprints.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> InfernoBeamMaterialAsset(TEXT("/Game/GameAssets/Combat/BeamFX/MI_Flame_Core.MI_Flame_Core"));
	if (InfernoBeamMaterialAsset.Succeeded())
	{
		InfernoBeamMaterial = InfernoBeamMaterialAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> InfernoGlowMaterialAsset(TEXT("/Game/GameAssets/Combat/BeamFX/MI_Flame_Glow.MI_Flame_Glow"));
	if (InfernoGlowMaterialAsset.Succeeded())
	{
		InfernoGlowMaterial = InfernoGlowMaterialAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> InfernoRingMaterialAsset(TEXT("/Game/GameAssets/Combat/BeamFX/MI_Flame_Endpoint.MI_Flame_Endpoint"));
	if (InfernoRingMaterialAsset.Succeeded())
	{
		InfernoRingMaterial = InfernoRingMaterialAsset.Object;
	}
}

void ARogueLaserBeam::BeginPlay()
{
	Super::BeginPlay();

	// 光束是纯表现 Actor，不参与物理或碰撞。
	RogueCombatCollision::DisableNonHitCollision(this, nullptr);
	DeactivateToPool();
}

void ARogueLaserBeam::InitializeBeam(const FVector& StartLocation, const FVector& EndLocation, bool bUseInfernoStyle, bool bSpawnImpactEffect, float BeamLifetime)
{
	ActivatePooledBeam(GetOwner(), StartLocation, EndLocation, bUseInfernoStyle, bSpawnImpactEffect, BeamLifetime);
}

void ARogueLaserBeam::ActivatePooledBeam(AActor* InOwner, const FVector& StartLocation, const FVector& EndLocation, bool bUseInfernoStyle, bool bSpawnImpactEffect, float BeamLifetime)
{
	SetOwner(InOwner);
	SetActorHiddenInGame(false);
	bPoolAvailable = false;

	const FVector BeamVector = EndLocation - StartLocation;
	const float Length = BeamVector.Size();
	if (StartLocation.ContainsNaN() || EndLocation.ContainsNaN() || !FMath::IsFinite(Length) || Length <= KINDA_SMALL_NUMBER)
	{
		DeactivateToPool();
		return;
	}

	const FVector Direction = BeamVector / Length;
	const FVector MidPoint = StartLocation + BeamVector * 0.5f;
	const FRogueLaserBeamVisualStyle& VisualStyle = bUseInfernoStyle ? InfernoVisualStyle : PlayerVisualStyle;
	const float BeamLengthScale = FMath::Max(MinimumBeamLengthScale, Length / FMath::Max(1.0f, BeamLengthDivisor));

	SetActorLocation(MidPoint);
	SetActorRotation(Direction.Rotation());

	// 使用组件材质时，激活、切换样式和对象池复用均保留蓝图材质槽。
	// 兼容旧材质配置模式；空值也须写回以清理上次激活的覆盖。
	if (!bUseBlueprintComponentMaterials)
	{
		BeamMesh->SetMaterial(0, bUseInfernoStyle ? InfernoBeamMaterial.Get() : PlayerBeamMaterial.Get());
		GlowMesh->SetMaterial(0, bUseInfernoStyle ? InfernoGlowMaterial.Get() : PlayerGlowMaterial.Get());
		UMaterialInterface* RingMaterial = bUseInfernoStyle ? InfernoRingMaterial.Get() : PlayerRingMaterial.Get();
		StartRingMesh->SetMaterial(0, RingMaterial);
		EndRingMesh->SetMaterial(0, RingMaterial);
	}

	StartRingMesh->SetVisibility(VisualStyle.bShowStartAndEndRings);
	EndRingMesh->SetVisibility(VisualStyle.bShowStartAndEndRings);

	BeamMesh->SetRelativeScale3D(FVector(BeamLengthScale, VisualStyle.BeamThickness, VisualStyle.BeamThickness));
	const float GlowLength = BeamLengthScale * VisualStyle.GlowLengthScaleMultiplier;
	GlowMesh->SetRelativeScale3D(bGlowMeshUsesZAxis
		? FVector(VisualStyle.GlowThickness, VisualStyle.GlowThickness, GlowLength)
		: FVector(GlowLength, VisualStyle.GlowThickness, VisualStyle.GlowThickness));
	if (bGlowMeshUsesZAxis && GlowMesh->GetStaticMesh())
	{
		// StarterContent 圆柱的原点在底面。按实际网格中心补偿，避免光晕只覆盖半束。
		const FVector Center = GlowMesh->GetStaticMesh()->GetBounds().Origin * GlowMesh->GetRelativeScale3D();
		GlowMesh->SetRelativeLocation(-GlowMesh->GetRelativeRotation().RotateVector(Center));
	}
	StartRingMesh->SetRelativeLocation(FVector(-Length * 0.5f, 0.0f, 0.0f));
	StartRingMesh->SetRelativeScale3D(FVector(VisualStyle.StartRingSize, VisualStyle.StartRingSize, VisualStyle.StartRingDepth));
	EndRingMesh->SetRelativeLocation(FVector(Length * 0.5f, 0.0f, 0.0f));
	EndRingMesh->SetRelativeScale3D(FVector(VisualStyle.EndRingSize, VisualStyle.EndRingSize, VisualStyle.EndRingDepth));

	if (UWorld* World = GetWorld())
	{
		const float MinimumLifetime = FMath::IsFinite(MinimumBeamLifetime) ? FMath::Max(.005f, MinimumBeamLifetime) : .03f;
		const float SafeLifetime = FMath::IsFinite(BeamLifetime) ? FMath::Max(MinimumLifetime, BeamLifetime) : FMath::Max(MinimumLifetime, .1f);
		++VisualActivationSerial;
		const float Phase = FMath::Fmod(static_cast<float>(GetUniqueID() % 1024) * .618034f + VisualActivationSerial * .371f, 1.f) * UE_TWO_PI;
		// Shared materials read activation time/lifetime/phase from CPD 8..10.
		// Reset on every pool use; no material instances, actor tick, or gameplay random stream required.
		for (UStaticMeshComponent* Mesh : {BeamMesh.Get(), GlowMesh.Get(), StartRingMesh.Get(), EndRingMesh.Get()})
		{
			Mesh->SetCustomPrimitiveDataVector3(8, FVector(World->GetTimeSeconds(), SafeLifetime, Phase));
		}
        if (SpellStroke.IsConfigured())
        {
            const double Width = SpellStroke.Size.Y;
            SpellStroke.Draw(*SceneRoot, MidPoint, FRogueNiagaraStroke::AlongView(*SceneRoot, Direction),
                FVector2D(Length + Width, Width), FLinearColor(Length, SafeLifetime, Width, Phase), false, true);
        }
		World->GetTimerManager().ClearTimer(ReturnToPoolTimerHandle);
		World->GetTimerManager().SetTimer(ReturnToPoolTimerHandle, this, &ARogueLaserBeam::DeactivateToPool, SafeLifetime, false);
	}

    for (UStaticMeshComponent* Mesh : {BeamMesh.Get(), GlowMesh.Get(), StartRingMesh.Get(), EndRingMesh.Get()})
    {
        if (SpellStroke.IsConfigured()) Mesh->SetRenderInMainPass(false);
        else URogueNiagaraMeshVisual::Sync(Mesh);
    }

	if (bSpawnImpactEffect && !SpellStroke.IsConfigured())
	{
		ARogueImpactEffect::SpawnImpactEffect(GetWorld(), EndLocation, Direction.Rotation(), ERogueImpactVisualStyle::Laser, VisualStyle.ImpactEffectScale, VisualStyle.ImpactEffectLifetime, this);
	}
}

void ARogueLaserBeam::DeactivateToPool()
{
    SpellStroke.Hide();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReturnToPoolTimerHandle);
	}

	for (UStaticMeshComponent* Mesh : {BeamMesh.Get(), GlowMesh.Get(), StartRingMesh.Get(), EndRingMesh.Get()})
	{
		Mesh->SetCustomPrimitiveDataFloat(9, 0.f);
	}
	bPoolAvailable = true;
	SetActorHiddenInGame(true);
	SetOwner(nullptr);
	StartRingMesh->SetVisibility(false);
	EndRingMesh->SetVisibility(false);
    for (UStaticMeshComponent* Mesh : {BeamMesh.Get(), GlowMesh.Get(), StartRingMesh.Get(), EndRingMesh.Get()})
    {
        if (SpellStroke.IsConfigured()) Mesh->SetRenderInMainPass(false);
        else URogueNiagaraMeshVisual::Sync(Mesh);
    }
}
