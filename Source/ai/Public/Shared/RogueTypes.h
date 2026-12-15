#pragma once

#include "CoreMinimal.h"
#include "RogueTypes.generated.h"

UENUM(BlueprintType)
enum class ERogueUpgradeType : uint8
{
	MaxHealth         UMETA(DisplayName = "最大生命"),
	MoveSpeed         UMETA(DisplayName = "移动速度"),
	DashCooldown      UMETA(DisplayName = "冲刺冷却"),
	AttackPower       UMETA(DisplayName = "攻击力"),
	AttackSpeed       UMETA(DisplayName = "攻击速度"),
	PickupRadius      UMETA(DisplayName = "拾取范围"),
	Recovery          UMETA(DisplayName = "生命恢复"),
	AttackRange       UMETA(DisplayName = "攻击范围"),
	ProjectileSpeed   UMETA(DisplayName = "弹体速度"),
	ProjectileCount   UMETA(DisplayName = "冰符·寒弹数量"),
	Armor             UMETA(DisplayName = "伤害减免"),
	ArmorCapacity     UMETA(DisplayName = "护甲上限"),
	ExperienceGain    UMETA(DisplayName = "经验获取"),
	ScytheCount       UMETA(DisplayName = "银刃数量"),
	RocketCount       UMETA(DisplayName = "冰焰·陨星数量"),
	LaserCount        UMETA(DisplayName = "星符·流光数量"),
	HellTowerCount    UMETA(DisplayName = "月符·凝辉数量"),
	LaserRefraction   UMETA(DisplayName = "星尘折射"),
	MortarCount       UMETA(DisplayName = "冰符·霜玉数量"),
	MortarBlastRadius UMETA(DisplayName = "霜玉扩散"),
	ScytheSize        UMETA(DisplayName = "银刃巨化"),
	ScytheLifesteal   UMETA(DisplayName = "红雾吸血"),
	ProjectileBurst UMETA(DisplayName = "冰符连诵"),
	RocketBlastRadius UMETA(DisplayName = "冰焰扩散"),
	HellTowerDamageRamp UMETA(DisplayName = "月华汇聚"),
	TalismanCount UMETA(DisplayName = "灵符·归心数量"),
	TalismanPierce UMETA(DisplayName = "灵符贯阵"),
	TalismanRepeat UMETA(DisplayName = "灵符重奏"),
    FrostBladeCount UMETA(DisplayName="冰刀·霜月"),
    FrostBladeSize UMETA(DisplayName="霜刃延展"),
    FrostBladeWave UMETA(DisplayName="霜月出鞘"),
    FrostBladeWaveCount UMETA(DisplayName="霜月重叠"),
    FrostBladeWaveSize UMETA(DisplayName="霜月盈空"),
	// 在末尾追加升级类型，保持已有存档与表中枚举值的含义。
	RocketGroundSlow UMETA(DisplayName = "冰焰凝滞"),
	LaserRefractionRetention UMETA(DisplayName = "星辉续映"),
	HellTowerLifesteal UMETA(DisplayName = "月华回生"),
	MortarSplashCount UMETA(DisplayName = "霜玉飞溅")
};

UENUM(BlueprintType)
enum class ERogueEnemyType : uint8
{
	Rifleman    UMETA(DisplayName = "妖精"),
	Assault     UMETA(DisplayName = "夜雀"),
	Juggernaut  UMETA(DisplayName = "鬼"),
	Orbiter     UMETA(DisplayName = "人魂"),
	Marksman    UMETA(DisplayName = "鸦天狗"),
	Skirmisher  UMETA(DisplayName = "妖狐"),
	Cannoneer   UMETA(DisplayName = "山蜘蛛"),
	Scatterer   UMETA(DisplayName = "唐伞"),
	ShockPillar UMETA(DisplayName = "地藏"),
	Sniper      UMETA(DisplayName = "月兔"),
	Shotgunner  UMETA(DisplayName = "毒茸"),
	Repeater    UMETA(DisplayName = "血蝠"),
	Ringcaster  UMETA(DisplayName = "亡灵"),
    SkyMoth UMETA(DisplayName = "月蝶"),
    WindReaver UMETA(DisplayName = "风镰"),
    StarLantern UMETA(DisplayName = "星灯"),
    AuraHealer UMETA(DisplayName = "青叶灵（范围治疗）"),
    LinkHealer UMETA(DisplayName = "祈愿妖精（单体治疗）")
};

struct FRogueSpawnCadence
{
	int32 SpawnBatchSize = 1;
	float NextSpawnDelay = 0.0f;
};

USTRUCT(BlueprintType)
struct FRogueEnemyProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "敌人档案", meta = (DisplayName = "敌人类型"))
	ERogueEnemyType EnemyType = ERogueEnemyType::Rifleman;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "敌人档案", meta = (DisplayName = "生命值"))
	float Health = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "敌人档案", meta = (DisplayName = "移动速度"))
	float Speed = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "敌人档案", meta = (DisplayName = "伤害"))
	float Damage = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "敌人档案", meta = (DisplayName = "经验奖励"))
	int32 ExperienceReward = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "敌人档案", meta = (DisplayName = "是否Boss"))
	bool bIsBoss = false;
};

/** 武器使用的角色侧加成快照；服务端从 AttributeSet 抽取，变化后写入 Character。
 *  AttributeSet 本身也复制，此结构是统一武器输入接口，不证明 ASC 无法同步属性。
 *  快照无自定义 NetSerialize，不能假定各成员或它与属性集同帧原子到达。
 */
USTRUCT()
struct FRogueWeaponBonusValues
{
	GENERATED_BODY()

	UPROPERTY() float AttackPower = 0.0f;
	UPROPERTY() float AttackSpeed = 0.0f;
	UPROPERTY() float AttackRange = 0.0f;
	UPROPERTY() float ProjectileSpeed = 0.0f;
	UPROPERTY() float ProjectileCount = 0.0f;
	UPROPERTY() float ScytheCount = 0.0f;
	UPROPERTY() float RocketCount = 0.0f;
	UPROPERTY() float LaserCount = 0.0f;
	UPROPERTY() float HellTowerCount = 0.0f;
	UPROPERTY() float MortarCount = 0.0f;
	UPROPERTY() float LaserRefraction = 0.0f;
	UPROPERTY() float MortarBlastRadius = 0.0f;
	/** 额外尺寸比例：0.2 对应基础尺寸的 1.2 倍。 */
	UPROPERTY() float ScytheSize = 0.0f;

	UPROPERTY() float ProjectileBurst = 0.0f;
	UPROPERTY() float RocketBlastRadius = 0.0f;
	UPROPERTY() float HellTowerDamageRamp = 0.0f;

	UPROPERTY() float TalismanCount = 0.0f;
	UPROPERTY() float TalismanPierce = 0.0f;
	UPROPERTY() float TalismanRepeat = 0.0f;
    UPROPERTY() float FrostBladeCount=0;
    UPROPERTY() float FrostBladeSize=0;
    UPROPERTY() float FrostBladeWave=0;
    UPROPERTY() float FrostBladeWaveCount=0;
    UPROPERTY() float FrostBladeWaveSize=0;

	UPROPERTY() float RocketGroundSlow = 0.0f;
	UPROPERTY() float LaserRefractionRetention = 0.0f;
	UPROPERTY() float HellTowerLifesteal = 0.0f;
	UPROPERTY() float MortarSplashCount = 0.0f;


	/** 对武器加成做近似相等比较；用于跳过角色侧快照赋值，不等同于网络系统逐字段脏检测。 */
	bool Equals(const FRogueWeaponBonusValues& Other) const
	{
		return FMath::IsNearlyEqual(AttackPower, Other.AttackPower)
			&& FMath::IsNearlyEqual(AttackSpeed, Other.AttackSpeed)
			&& FMath::IsNearlyEqual(AttackRange, Other.AttackRange)
			&& FMath::IsNearlyEqual(ProjectileSpeed, Other.ProjectileSpeed)
			&& FMath::IsNearlyEqual(ProjectileCount, Other.ProjectileCount)
			&& FMath::IsNearlyEqual(ScytheCount, Other.ScytheCount)
			&& FMath::IsNearlyEqual(RocketCount, Other.RocketCount)
			&& FMath::IsNearlyEqual(LaserCount, Other.LaserCount)
			&& FMath::IsNearlyEqual(HellTowerCount, Other.HellTowerCount)
			&& FMath::IsNearlyEqual(MortarCount, Other.MortarCount)
			&& FMath::IsNearlyEqual(LaserRefraction, Other.LaserRefraction)
			&& FMath::IsNearlyEqual(MortarBlastRadius, Other.MortarBlastRadius)
			&& FMath::IsNearlyEqual(ScytheSize, Other.ScytheSize)
			&& FMath::IsNearlyEqual(ProjectileBurst, Other.ProjectileBurst)
			&& FMath::IsNearlyEqual(RocketBlastRadius, Other.RocketBlastRadius)
			&& FMath::IsNearlyEqual(HellTowerDamageRamp, Other.HellTowerDamageRamp)
			&& FMath::IsNearlyEqual(TalismanCount, Other.TalismanCount)
			&& FMath::IsNearlyEqual(TalismanPierce, Other.TalismanPierce)
			&& FMath::IsNearlyEqual(TalismanRepeat, Other.TalismanRepeat)
            && FMath::IsNearlyEqual(FrostBladeCount,Other.FrostBladeCount)
            && FMath::IsNearlyEqual(FrostBladeSize,Other.FrostBladeSize)
            && FMath::IsNearlyEqual(FrostBladeWave,Other.FrostBladeWave)
            && FMath::IsNearlyEqual(FrostBladeWaveCount,Other.FrostBladeWaveCount)
            && FMath::IsNearlyEqual(FrostBladeWaveSize,Other.FrostBladeWaveSize)
			&& FMath::IsNearlyEqual(RocketGroundSlow, Other.RocketGroundSlow)
			&& FMath::IsNearlyEqual(LaserRefractionRetention, Other.LaserRefractionRetention)
			&& FMath::IsNearlyEqual(HellTowerLifesteal, Other.HellTowerLifesteal)
			&& FMath::IsNearlyEqual(MortarSplashCount, Other.MortarSplashCount);
	}
};

class UPackageMap;

USTRUCT()
struct FRogueUpgradeOption
{
	GENERATED_BODY()

	/** 仅待选卡使用：同一轮共享编号，新开/重建一轮必须换号。 */
	UPROPERTY()
	FGuid SelectionId;

	UPROPERTY()
	ERogueUpgradeType Type = ERogueUpgradeType::MaxHealth;

	UPROPERTY()
	FString Title;

	UPROPERTY()
	FString Description;

	UPROPERTY()
	float Magnitude = 0.0f;

	/** 首次获得的目标值；-1 = 使用代码默认（目前仅吸血收割使用）。 */
	UPROPERTY()
	float FirstMagnitude = -1.0f;

	/** 该升级允许的最大值；-1 = 使用代码默认。 */
	UPROPERTY()
	float MaxMagnitude = -1.0f;

	// 编号与卡牌内容原子复制，防止新编号与旧文字短暂组合成可点击的报价。
	bool NetSerialize(FArchive& Ar, UPackageMap*, bool& bOutSuccess)
	{
		uint8 Value = static_cast<uint8>(Type);
		Ar << SelectionId << Value << Title << Description << Magnitude << FirstMagnitude << MaxMagnitude;
		if (Ar.IsLoading()) Type = static_cast<ERogueUpgradeType>(Value);
		bOutSuccess = !Ar.IsError();
		return true;
	}
};

template<> struct TStructOpsTypeTraits<FRogueUpgradeOption> : TStructOpsTypeTraitsBase2<FRogueUpgradeOption>
{
	enum { WithNetSerializer = true };
};

/** 一次开火的表现载荷，不传伤害值。
 *  拥有者可在本机产生开火反馈，服务器独立判定伤害并向其他相关客户端发送表现。
 *  两端的时机/目标未由该结构强制统一，不能据此保证完整预测确认或弹道严格一致。
 */
class AActor;
class UPackageMap;

/** Optional lock identity, embedded in the existing cosmetic batch. Ordinary fire costs one presence bit. */
USTRUCT()
struct AI_API FRogueBeamLockCosmetic
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<AActor> Target=nullptr;
    UPROPERTY() uint32 Generation=0;
    UPROPERTY() float LockedSeconds=0;
    bool NetSerialize(FArchive& Ar,UPackageMap* Map,bool& bOutSuccess);
};
template<> struct TStructOpsTypeTraits<FRogueBeamLockCosmetic>:TStructOpsTypeTraitsBase2<FRogueBeamLockCosmetic>
{enum{WithNetSerializer=true};};

USTRUCT(BlueprintType)
struct FRogueWeaponCosmeticFire
{
	GENERATED_BODY()

	/** 弹体/光束起点（环绕刀片这类只用它当生成点） */
	UPROPERTY(BlueprintReadWrite)
	FVector_NetQuantize Start = FVector::ZeroVector;

	/** 光束终点；迫击炮用**起终点**解抛物线（见 ActivatePooledMortar）。弹体/刀片类不使用 */
	UPROPERTY(BlueprintReadWrite)
	FVector_NetQuantize End = FVector::ZeroVector;

	/** 弹体飞行方向（刀片/光束类不使用） */
	UPROPERTY(BlueprintReadWrite)
	FVector_NetQuantizeNormal Direction = FVector::ForwardVector;

	/** 客户端表现弹体的速度输入；网络延迟与各端模拟仍可能造成位置差异。 */
	UPROPERTY(BlueprintReadWrite)
	float Speed = 0.0f;

	/** 武器自用的附加数值，各武器自己解释：
	 *  · 火箭 / 迫击炮 —— 爆炸半径（客户端据此算爆炸特效缩放与落点指示圈大小）
	 *  · 光束 —— 光束存活时间 */
	UPROPERTY(BlueprintReadWrite)
	float Param = 0.0f;

    /** 相对蓝图原始尺寸的外观倍率；服务器计算后同步，避免客户端升级快照尚未到达时大小不一致。 */
    UPROPERTY(BlueprintReadWrite)
    float ProjectileVisualScale = 1.f;

	/** 风格位：大弹体 / 炼狱光束 这类"看起来不一样"的开关 */
	UPROPERTY(BlueprintReadWrite)
	bool bAlternateStyle = false;

	/** 本轮齐射仅标记一条：音效由服务器确认后各端播放，折射/同轮其他弹体不叠播。 */
	UPROPERTY(BlueprintReadWrite)
	bool bPlayAttackSound = false;
    /** 同轮仅播一次开火闪光；与音效启用、音量和素材独立。 */
    UPROPERTY(BlueprintReadWrite) bool bPlayFireAccent=false;
    UPROPERTY() FRogueBeamLockCosmetic Lock;

	/** 主霜玉开火时的飞溅颗数，避免飞行期间选卡或快照迟到改变落点表现。 */
	UPROPERTY() int32 MortarSplashCount = 0;
};

/** 表现批次中的一条武器索引与开火载荷。
 *  按角色在刷新时合并发送，减少逐发 RPC 调用；一帧内仍可能有多个条目。
 *  实际消息率、带宽与延迟取决于帧率、人数、条目和网络条件，需通过当前构建测量。
 */
USTRUCT()
struct FRogueWeaponCosmeticBatchEntry
{
	GENERATED_BODY()

	/** 角色 Weapons 数组下标；要求各端配置与生成顺序一致。接收端检查范围，不按武器类核对。 */
	UPROPERTY()
	int32 WeaponIndex = INDEX_NONE;

	UPROPERTY()
	FRogueWeaponCosmeticFire Fire;
};
