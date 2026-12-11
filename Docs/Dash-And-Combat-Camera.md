# 冲刺、完美闪避与 Boss 镜头反馈

更新：2026-11-10。

## 冲刺手感

GAS 仍负责冷却与冲刺状态，`URogueAbilityTask_Dash` 向 CharacterMovement 注册 `FRogueDashRootMotionSource`，不再清空速度后逐帧推 Actor 坐标。移动组件负责碰撞、滑墙和移动来源的保存与复制。

速度包络使用短促起步、主体推进和柔和收势。按归一距离积分计算每帧位移，空地上的理论距离仍为 `DashSpeed × DashDuration`；30、60、144 帧检查均得到配置的 360 厘米测试距离。结束速度限制在正常移速内，继续按住移动即可接回走路；取消或濒死会移除本任务自己的移动来源。

打开 `/Game/Data/Player/DA_PlayerBalance` → **基础属性 → 机动**：

| 字段 | 用途 |
|---|---|
| 冲刺速度 / 持续时间 | 仍为 GAS 属性基值，控制距离和时长 |
| 冲刺起步占比 | 默认 0.12，总时长中平滑加速的比例 |
| 冲刺收势占比 | 默认 0.40，总时长中平滑减速的比例 |
| 冲刺冷却时间 / 最小冷却 | 原有冷却规则 |

身体前倾和收势在玩家蓝图的 `PlayerVisualMotion` 中调整；没有更改原模型缩放、碰撞尺寸和漂浮组件。起落比例不增加额外冲刺距离。

## 完美闪避

默认在冲刺开始后的前 0.10 游戏秒内，真实敌方攻击进入公共伤害入口并被冲刺无敌拦截时触发。仅靠近敌人不触发；环境、自伤、复活无敌、暂停保护和窗口外的普通冲刺不发放奖励。

- 每次冲刺最多触发一次，同一帧多颗弹幕不会重复返还。
- 默认返还该次冲刺**总冷却的 50%**，不是剩余时间的 50%。前移原冷却 GE 的起点，保留总时长，因此圆弧直接推进；返还超过剩余时长时清除冷却。
- 服务端判定并发放奖励。默认全场短暂降到 0.25 倍速度，按真实时间持续 0.30 秒，再柔和恢复。多个玩家同时触发时共享同一恢复记录，不叠乘减速。
- 暗屏只作用于触发玩家自己的镜头，持续约 0.45 真实秒；拖影由各端在当地播放，不复制额外碰撞或伤害实体。
- 拖影最多同时保留 4 组，每组约 0.20 真实秒，逐渐淡去。副本关闭碰撞、阴影和导航，并使用非 Nanite 回退绘制半透明材质，不改变原模型的 Nanite 设置。

玩法配置在 `DA_PlayerBalance → 07 完美闪避`：启用、判定窗口、冷却返还比例、慢动作倍率和真实时长。画面配置在 `BP_RogueCharacter → PerfectDodgeFeedback`：拖影材质、暗屏程度和表现时长。默认材质为 `/Game/GameAssets/Combat/Player/M_PerfectDodgeAfterimage`，保留 `Opacity` 标量供渐隐使用。

实现入口：`Player/RoguePerfectDodgeComponent`、`AbilitySystem/RogueAbilitySystemLibrary`、`Combat/Visuals/RogueCombatFocusSubsystem` 和 `RogueBattleCameraModifier`。

## Boss 技能震动

Boss 技能共用 `URogueBossSkillAbility` 时间线基类，具体攻击共用 `URogueBossAttackAbility` 和 `ARogueBossAttackActor`。公共逻辑传递镜头配置，不由每个子类重复播放/停止震动。

打开 `/Game/Data/Enemies/DT_BossSkills`，选择一行，在 **06 镜头表现**中勾选 **启用持续震动** 并设置 **震动强度**。默认启用：

| 技能行 | 技能 | 强度 |
|---|---|---|
| RollingSuns | 焰符·三轮烈日 | 0.65 |
| ScarletRain | 天火·赤星遍野 | 0.55 |
| JudgmentRay | 灼光·天裁 | 0.70 |

从蓄力开始渐入，施法期间维持；释放结束后，已发出的火球仍独立维持，直到最后一颗消失。天降火球落地后不再把地面余火计作飞行火球，激光则跟随光束结束。取消、回池、死亡、结算和实体销毁均清理各自来源。

多个 Boss、多个火球取当前最高强度，不叠加放大。镜头使用连续低幅波形和平滑进出，不改控制器旋转、玩家朝向或攻击命中。

## 定向验证入口

- `Rogue.Gameplay.Dash`：不同帧率距离、撞墙后移动、取消清理。
- `Rogue.Gameplay.PerfectDodge`：真实敌方伤害、50% 总冷却返还、防重复、窗口、其他保护、慢动作恢复与实际蓝图拖影。
- `Rogue.Gameplay.BossSkills.CameraFeedback`：共用蓄力和取消、独立火球结束后的清理。
- `Rogue.UI.DashHUD`：原 GAS 冷却和无敌、圆弧状态。

双人 PIE 预览另外检查加入者触发后的冷却进度复制、房主/客户端慢动作同步和恢复。测试使用临时世界和独立进度槽，不写入玩家解锁存档。
