#include "Combat/Projectiles/RogueOrbitingBlade.h"
#include "Combat/RogueCombatCollision.h"

#include "Combat/Visuals/RogueImpactEffect.h"
#include "Combat/Visuals/RogueNiagaraMeshVisual.h"
#include "Enemies/RogueEnemy.h"
#include "AbilitySystem/RogueAbilitySystemLibrary.h"
#include "AbilitySystem/RogueGameplayTags.h"
#include "Combat/Targeting/RogueEnemyTrackerSubsystem.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Player/RogueCharacter.h"

ARogueOrbitingBlade::ARogueOrbitingBlade()
{
	PrimaryActorTick.bCanEverTick = true;
	// 每帧 Tick。原因见 Tick() 里的说明：伤害判定现在是"贴身持续判定"，
	// 必须和武器每帧推送的位置更新同频，不能再靠 0.03s 的粗粒度间隔。
	PrimaryActorTick.TickInterval = 0.0f;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(46.f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Collision->SetGenerateOverlapEvents(true);   // Tick 里的贴身判定依赖重叠列表，必须产生重叠事件
	RootComponent = Collision;

	// 视觉组件由 BP 的 SCS 提供，C++ 不再创建或加载占位网格。
}

void ARogueOrbitingBlade::BeginPlay()
{
	Super::BeginPlay();

	// 只有命中球参与查询；刀片网格和蓝图追加的组件不参与物理碰撞。
	RogueCombatCollision::DisableNonHitCollision(this, Collision);

	TArray<UStaticMeshComponent*> MeshComponents;
	GetComponents(MeshComponents);
	for (UStaticMeshComponent* Candidate : MeshComponents)
	{
		if (Candidate != nullptr
			&& (Candidate->ComponentHasTag(TEXT("RogueVisual.Mesh"))
				|| Candidate->GetFName().ToString().StartsWith(TEXT("Mesh"))))
		{
			Mesh = Candidate;
			break;
		}
	}

	if (Mesh && MoonRelic)
	{
		Mesh->SetStaticMesh(MoonRelic);
		Mesh->SetMaterial(0, MoonRelic->GetMaterial(0));
		Mesh->SetOverlayMaterial(nullptr);
		Mesh->SetRelativeTransform(FTransform::Identity);
		Mesh->SetHiddenInGame(false);
		Mesh->SetCastShadow(false);
	}
	else
	{
		// 未指定立体外观时仍可使用蓝图原有网格和脉冲。
		SetupGlowMaterial();
	}
	BaseMeshScale = Mesh != nullptr ? Mesh->GetRelativeScale3D() : VisualConfig.MeshScale;
	BaseCollisionRadius = Collision->GetUnscaledSphereRadius();

	DeactivateToPool();
}

void ARogueOrbitingBlade::SetupGlowMaterial()
{
	if (Mesh == nullptr)
	{
		return;
	}

	// 尝试复用已缓存的 MID；仅在此初始化入口创建实例。
	// 反复创建会增加 UObject/GC 负担，但不等同于不可回收的内存泄漏。
	UMaterialInterface* CurrentOverlay = Mesh->GetOverlayMaterial();
	if (CurrentOverlay == nullptr)
	{
		return;
	}

	if (GlowMaterialInstance != nullptr && GlowMaterialInstance->Parent == CurrentOverlay)
	{
		return;
	}

	GlowMaterialInstance = UMaterialInstanceDynamic::Create(CurrentOverlay, this);
	if (GlowMaterialInstance == nullptr)
	{
		return;
	}

	Mesh->SetOverlayMaterial(GlowMaterialInstance);

	// 解析材质参数，缺失时跳过后续无效写入并使用下面的限次诊断。
	TArray<FMaterialParameterInfo> ScalarParams;
	TArray<FGuid> ScalarParamIds;
	GlowMaterialInstance->GetAllScalarParameterInfo(ScalarParams, ScalarParamIds);

	bHasGlowPulseParameter = false;
	for (const FMaterialParameterInfo& ParamInfo : ScalarParams)
	{
		if (ParamInfo.Name == VisualConfig.GlowPulseParameterName)
		{
			bHasGlowPulseParameter = true;
			break;
		}
	}

	if (!bHasGlowPulseParameter)
	{
		// 函数静态开关在此进程/模块生命周期内共享，不按刀片、World 或对局重置。
		static bool bWarnedAboutMissingGlowPulse = false;
		if (!bWarnedAboutMissingGlowPulse)
		{
			bWarnedAboutMissingGlowPulse = true;
			UE_LOG(LogTemp, Warning,
				TEXT("[RogueOrbitingBlade] 发光材质 %s 里没有标量参数 '%s'，刀片不会脉冲。")
				TEXT("请在材质里加一个同名 Scalar Parameter，或把 VisualConfig.GlowPulseParameterName 改成材质里已有的参数名。"),
				*GetNameSafe(CurrentOverlay), *VisualConfig.GlowPulseParameterName.ToString());
		}
	}

	UpdateGlowPulse(false);
}

void ARogueOrbitingBlade::UpdateGlowPulse(bool bHighLoad)
{
	if (GlowMaterialInstance == nullptr || !bHasGlowPulseParameter)
	{
		return;
	}

	float PulseValue = VisualConfig.GlowPulseHighLoadValue;
	if (!bHighLoad)
	{
		const float PulseAlpha = 0.5f + 0.5f * FMath::Sin(
			GetWorld()->GetTimeSeconds() * VisualConfig.PulseSpeed
			+ static_cast<float>(BladeIndex) * VisualConfig.PulsePhaseOffsetPerBlade);
		PulseValue = FMath::Lerp(VisualConfig.GlowPulseMin, VisualConfig.GlowPulseMax, PulseAlpha);
	}

	GlowMaterialInstance->SetScalarParameterValue(VisualConfig.GlowPulseParameterName, PulseValue);
}

void ARogueOrbitingBlade::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bPoolAvailable)
	{
		return;
	}

	UpdateCooldowns(DeltaSeconds);

	const ARogueCharacter* OwnerCharacter = Cast<ARogueCharacter>(OwnerActor.Get());
	if (!OwnerActor.IsValid() || (OwnerCharacter != nullptr && !OwnerCharacter->IsAlive()))
	{
		DeactivateToPool();
		return;
	}

	// ConfigureBlade 推送位置后读取当前缓存的重叠状态。
	// 角色与刀片 Tick 没有显式前置关系，此处不保证已经收到同帧的新位置。
	ApplyContactDamage();

	URogueEnemyTrackerSubsystem* Tracker = GetWorld() ? GetWorld()->GetSubsystem<URogueEnemyTrackerSubsystem>() : nullptr;
	const bool bCullCombatEffects = Tracker != nullptr && Tracker->ShouldCullCombatEffects();
	if (bCullCombatEffects)
	{
		// 高负载：发光固定在低值，跳过 sin 与参数插值（原来是把外层网格缩放冻结）
		if (!bVisualsSimplified)
		{
			bVisualsSimplified = true;
			UpdateGlowPulse(true);
		}
		return;
	}

	bVisualsSimplified = false;
	UpdateGlowPulse(false);
}

void ARogueOrbitingBlade::ActivatePooledBlade(AActor* InOwnerActor)
{
	ApplySizeMultiplier(1.0f);
	OwnerActor = InOwnerActor;
	SetOwner(InOwnerActor);
	SetActorHiddenInGame(false);
	if (MoonRelic) { URogueNiagaraMeshVisual::Sync(Mesh); }
	SetActorTickEnabled(true);
	SetActorEnableCollision(true);
	bPoolAvailable = false;
	bVisualsSimplified = false;
	HitCooldowns.Reset();

	if (Collision != nullptr)
	{
		Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Collision->ClearMoveIgnoreActors();
		if (InOwnerActor != nullptr)
		{
			Collision->IgnoreActorWhenMoving(InOwnerActor, true);
		}
	}
}

void ARogueOrbitingBlade::DeactivateToPool()
{
	SpellStroke.Hide();
	bPoolAvailable = true;
	bVisualsSimplified = false;
	HitCooldowns.Reset();
	OwnerActor.Reset();
	SetOwner(nullptr);
	SetActorHiddenInGame(true);
	if (MoonRelic) { URogueNiagaraMeshVisual::Sync(Mesh); }
	SetActorTickEnabled(false);
	SetActorEnableCollision(false);

	if (Collision != nullptr)
	{
		Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Collision->ClearMoveIgnoreActors();
	}
	ApplySizeMultiplier(1.0f);
}

void ARogueOrbitingBlade::ConfigureBlade(AActor* InOwnerActor, int32 InBladeIndex, int32 InBladeCount, float InOrbitRadius, float InRotationSpeed, float InDamage, float InSharedOrbitAngle, float InSizeMultiplier, float InHitRadius, float InHitCooldown)
{
    const float NewRadius=FMath::Max(1.f,InHitRadius);
    if (!FMath::IsNearlyEqual(BaseCollisionRadius,NewRadius)) { BaseCollisionRadius=NewRadius; SizeMultiplier=-1.f; }
    HitCooldown=FMath::Max(.01f,InHitCooldown);
	OwnerActor = InOwnerActor;
	BladeIndex = InBladeIndex;
	BladeCount = FMath::Max(1, InBladeCount);
	OrbitRadius = InOrbitRadius;
	RotationSpeed = InRotationSpeed;
	Damage = InDamage;
	SharedOrbitAngle = InSharedOrbitAngle;
	ApplySizeMultiplier(InSizeMultiplier);

	if (OwnerActor.IsValid())
	{
		Collision->IgnoreActorWhenMoving(OwnerActor.Get(), true);
	}

	UpdateTransform();
}


void ARogueOrbitingBlade::ApplySizeMultiplier(float InSizeMultiplier)
{
	const float NewMultiplier = FMath::IsFinite(InSizeMultiplier) ? FMath::Max(1.0f, InSizeMultiplier) : 1.0f;
	if (FMath::IsNearlyEqual(SizeMultiplier, NewMultiplier)) { return; }
	SizeMultiplier = NewMultiplier;
	if (Mesh != nullptr)
	{
		Mesh->SetRelativeScale3D(BaseMeshScale * SizeMultiplier);
	}
	// 显式扩大实际查询球；只放大网格不会改变持续接触伤害覆盖面。
	// 尺寸改变时更新重叠列表，下一次伤害 Tick 即可读到新进入范围的敌人。
	Collision->SetSphereRadius(BaseCollisionRadius * SizeMultiplier, !bPoolAvailable);
}

void ARogueOrbitingBlade::ApplyContactDamage()
{
	if (Collision == nullptr || Damage <= 0.0f)
	{
		return;
	}

	// 读取组件缓存的重叠对象，避免在此额外发起球形范围查询。
	// 移动/启停碰撞仍会维护重叠并可能发生物理查询；结果受更新与 Tick 时序影响。
	TArray<AActor*> OverlappingActors;
	Collision->GetOverlappingActors(OverlappingActors, ARogueEnemy::StaticClass());

	for (AActor* OtherActor : OverlappingActors)
	{
		ARogueEnemy* Enemy = Cast<ARogueEnemy>(OtherActor);
		if (!IsValid(Enemy) || Enemy->IsDead() || Enemy->IsAvailableInPool())
		{
			continue;
		}

		// 冷却表是"每把刀片 × 每个敌人"各一份，所以多把刀片贴同一个敌人时
		// 每把都独立提交伤害请求；实际总伤害还受接触时长、轨道与权威结算条件影响。
		if (HitCooldowns.Contains(Enemy))
		{
			continue;
		}

		HitCooldowns.Add(Enemy, HitCooldown);
        if(HitVisualStyle==ERogueWeaponImpactStyle::Default)
            ARogueImpactEffect::SpawnImpactEffect(GetWorld(), Enemy->GetActorLocation() + FVector(0.0f, 0.0f, 45.0f), GetActorRotation(), ERogueImpactVisualStyle::Spark, VisualConfig.ImpactEffectScale, VisualConfig.ImpactEffectLifetime, this);
		// 环绕刀片是近身伤害，Tag 用 Damage.Source.Melee
		float DamageDealt = 0.0f;
		const bool bDamageApplied = RogueAbilitySystem::ApplyDamageToTarget(
			OwnerActor.Get(), Enemy, Damage, RogueGameplayTags::Damage_Source_Melee, &DamageDealt,uint8(HitVisualStyle));

		// 吸血按实际扣除的护甲 + 生命计算；多把刀片各结算各的。
		if (bDamageApplied && DamageDealt > 0.0f)
		{
			if (ARogueCharacter* OwnerCharacter = Cast<ARogueCharacter>(OwnerActor.Get()))
			{
				OwnerCharacter->ApplyScytheLifesteal(DamageDealt);
			}
		}
	}
}

void ARogueOrbitingBlade::UpdateCooldowns(float DeltaSeconds)
{
	TArray<TObjectPtr<AActor>> KeysToRemove;
	for (TPair<TObjectPtr<AActor>, float>& Pair : HitCooldowns)
	{
		Pair.Value -= DeltaSeconds;
		if (Pair.Value <= 0.0f || !IsValid(Pair.Key))
		{
			KeysToRemove.Add(Pair.Key);
		}
	}

	for (AActor* Actor : KeysToRemove)
	{
		HitCooldowns.Remove(Actor);
	}
}

void ARogueOrbitingBlade::UpdateTransform()
{
	if (!OwnerActor.IsValid())
	{
		return;
	}

	const float SlotOffset = BladeCount > 0 ? (360.0f / static_cast<float>(BladeCount)) * static_cast<float>(BladeIndex) : 0.0f;
	const float TotalAngle = SharedOrbitAngle + SlotOffset;
	const FVector OrbitOffset = FVector(FMath::Cos(FMath::DegreesToRadians(TotalAngle)), FMath::Sin(FMath::DegreesToRadians(TotalAngle)), 0.0f) * OrbitRadius;
	const FVector OwnerLocation = OwnerActor->GetActorLocation() + FVector(0.0f, 0.0f, 60.0f);

	SetActorLocation(OwnerLocation + OrbitOffset);
	SetActorRotation((OwnerLocation - GetActorLocation()).Rotation());
	if (GetNetMode() == NM_DedicatedServer) { return; }

	// 本地 +X 朝向玩家。只让饰件略微侧倾，命中球和尾迹保持在轨道平面上。
	const bool bReverse = RotationSpeed < 0.f;
	if (Mesh && MoonRelic)
	{
		const float Phase = FMath::DegreesToRadians(TotalAngle);
		Mesh->SetRelativeRotation(FRotator(9.f * FMath::Cos(2.f * Phase), 0.f,
			(bReverse ? 180.f : 0.f) + 6.f * FMath::Sin(Phase)));
	}
	if (FMath::IsNearlyZero(RotationSpeed))
	{
		SpellStroke.Hide();
		return;
	}
	if (SpellStroke.IsConfigured())
	{
		const double Span = SizeMultiplier * SpellStroke.Size.X;
		const FVector Origin = GetActorLocation() + GetActorForwardVector() * (Span * .23)
			- FVector::UpVector * (11.0 * SizeMultiplier);
		const float SignedSlot = (bReverse ? -1.f : 1.f) * (1.f + BladeIndex);
		SpellStroke.Draw(*GetRootComponent(), Origin, GetActorRotation(), FVector2D(Span),
			FLinearColor(OrbitRadius, Span, SignedSlot, BladeCount));
	}
}
