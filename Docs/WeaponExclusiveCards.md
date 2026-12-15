# 武器专属卡配置

默认节点中，冰符连诵初始开放，费用为 0。其他节点的解锁费用和条件读取 `DA_UpgradeTree`。永久解锁只提供入池资格，在本局拥有对应武器后，选择卡片才会获得加成。

| 武器 | 卡片 / 升级类型 | 当前前置节点 | 每次选择的加成 |
| --- | --- | --- | --- |
| 寒弹 | 冰符连诵 / ProjectileBurst | Card.ProjectileCount | 每轮额外连射一次完整弹幕 |
| 冰焰·陨星 | 冰焰扩散 / RocketBlastRadius | Card.RocketCount | 爆炸半径 +90 厘米 |
| 冰焰·陨星 | 冰焰凝滞 / RocketGroundSlow | Card.RocketBlastRadius | 地面蓝焰减速 +5 个百分点，默认 25%，上限 80% |
| 星符·流光 | 星尘折射 / LaserRefraction | Card.LaserCount | 每束流光多折射 1 次 |
| 星符·流光 | 星辉续映 / LaserRefractionRetention | Card.LaserRefraction | 每段保留上一段的伤害比例 +5 个百分点，默认 50%，上限 100% |
| 月符·凝辉 | 月华汇聚 / HellTowerDamageRamp | Card.HellTowerCount | 每跳伤害递增值 +0.1 |
| 月符·凝辉 | 月华回生 / HellTowerLifesteal | Card.HellTowerDamageRamp | 凝辉造成实际伤害时回复使用者生命，首次 1%，之后每次 +1 个百分点 |
| 冰符·霜玉 | 霜玉扩散 / MortarBlastRadius | Card.MortarCount | 爆炸半径 +100 厘米 |
| 冰符·霜玉 | 霜玉飞溅 / MortarSplashCount | Card.MortarBlastRadius | 每枚主霜玉落地时多弹出 1 枚小霜玉 |

寒弹原本单发，选 1、2、3 次冰符连诵后分别是双连发、三连发、四连发。数量卡增加每次连射的弹数：数量为 2 且三连发时，每轮共发出 6 个寒弹。连射结束后等待正常武器冷却，期间不会重叠启动下一轮。目标死亡或回池时重新索敌，玩家濒死、无可用目标或武器销毁时取消剩余连射。

月符·凝辉的月华汇聚改变持续锁定时的伤害增长，不直接增加基础伤害。例如原本基础伤害 D、每跳递增 R，选择一次后前几跳为 D、D+(R+0.1)、D+2×(R+0.1)。

## 结算与入池

1. 冰焰凝滞提升每次新发射陨星留下的蓝焰减速。多个区域重叠时取最强值。
2. 星辉续映还要求本局实际折射次数大于零。每段以**上一段减伤前的伤害**乘保留率，再单独结算目标防御。主光束 100 时，默认三段为 50、25、12.5。选一次后为 55、30.25、16.6375。没有下个目标，或本段伤害不大于 `LaserRefractionMinDamage`（默认 1）时结束。
3. 月华回生将同次更新中所有凝辉光束的实际伤害合计后回血，不计溢出，不复活倒地玩家，不超过生命上限。
4. 霜玉飞溅的颗数随主球发射时确定。N 枚小球沿入射方向起算，以 360° / N 等角散开，飞行 0.5 秒，落点距中心等于主球爆炸半径。每颗仅爆炸一次，基础伤害和爆炸半径均为主球的一半，沿用爆炸距离衰减。单机 PIE 可用 `Rogue.Test.PlayerArt Mortar 6` 预览 6 枚，预览结束后重启 PIE。
5. 升级选择与商店会过滤达到实际效果上限或玩家配置上限的卡。专属卡的升级树节点每个花费 5 冰砖，解锁不会直接赠送本局加成。

## 在编辑器中调整

- `/Game/Data/Progression/DA_UpgradeTree`：配置节点名称、永久解锁说明、费用和前置节点。专属卡节点 ID 为 `Card.` 加表中的升级类型。WBP 沿前置关系生成后续节点，不能跨前置购买。
- `/Game/Data/Upgrades/DT_UpgradeDefinitions`：按升级类型配置局内卡片的标题、说明和 `Magnitude`。修改加成数值时同步修改说明文字；升级卡和商店共用该表。
- `/Game/Data/Upgrades/DA_UpgradeDefinitions`：继续引用上面的共享数据表。
- `/Game/Data/Upgrades/DA_UpgradeRules`：配置各专属卡的武器来源。永久解锁和本局持有武器两项条件都会过滤卡池。
- `/Game/Data/Weapons/DT_WeaponConfig` 的 `Projectile` 行：`ProjectileBurstInterval` 控制两次连射间隔，默认 0.12 秒；`MaxProjectileBurstCount` 包括第一发，默认 -1 不限制。冰焰·陨星基础半径及月符·凝辉基础递增仍由对应原有武器行配置。
- `/Game/Data/Player/DA_PlayerBalance` 可调整武器加成上限，默认 -1 沿用武器自身限制。新一局从零专属加成开始，由局内选卡增加。

永久解锁沿用每个玩家的本地存档与开局快照；新卡的 GAS 属性会复制到客户端。节点继续使用 `WBP_UpgradeTreeNode` 样式，保留每页最多四列与翻页逻辑。
