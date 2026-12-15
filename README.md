# Baka！

## 演示

[求职项目展示｜Baka！](https://www.bilibili.com/video/BV1qmWM61ETm/)

## 项目简介

项目对外名 **Baka！**（原 AI）；内部 C++ 模块仍叫 `ai`，避免蓝图/资产重定向。

基于 **Unreal Engine 5.9** 开发的俯视角 Rogue-like 动作生存游戏，支持联机合作、濒死等待、自动复活与团灭结算。

> 运行时单 C++ 模块 `ai` + 编辑器工具模块 `aiEditor` · 玩法动作与数值由 **GameplayAbilitySystem（GAS）** 驱动 · 服务端权威 · 源码按玩法职责组织

## 开发文档

[开发文档目录](Docs/README.md) 按系统列出维护资料。第一次看源码可从 [项目结构图](Docs/Project-Structure.md) 和 [阅读路线](Docs/Code-Reading-Guide.md) 开始。修改玩法前可查 [维护与扩展指南](Docs/Maintenance-Extension-Guide.md)。

---

## 技术栈

**UE 5.9** · C++ · **GameplayAbilitySystem**（ASC / AttributeSet / GameplayEffect / GameplayAbility / GameplayCue / AbilityTask / Infinite GE Stacking / Periodic GE） · GameplayTag · **Enhanced Input** · 网络复制与预测 · DataAsset / DataTable · WorldSubsystem · Slate / UMG

---

## 技术亮点

### 1. 联机合作：GAS 原生复制与预测

- **玩家 ASC 挂 PlayerState**：角色作为 Avatar，通过接管和复制回调刷新 ActorInfo。同 Pawn 复活保留当前能力与属性；更换 Pawn 或重新连接仍需处理绑定、授予与数据恢复。
- **按需选择 GE 复制模式**：玩家 `Mixed`，敌人 `Minimal`。模式控制活动 GE 明细的接收范围，属性是否复制另由 AttributeSet 的复制声明与宿主路径决定。
- **武器开火 = LocalPredicted + 服务端权威**：本人客户端提前产生操作反馈，服务器随后确认，伤害只在服务端结算，队友通过合批多播看到表现
- **濒死默认 10 秒（`DA_PlayerBalance.Revival` 可配）→ 回出生点复活 → 默认 1.5 秒无敌**：角色的 `LifeState` 原子复制生命阶段和服务器复活截止时刻；每名濒死玩家由一个服务端定时器驱动复活，不依赖角色 Tick 或 GE 到期。濒死期间取消全部碰撞、退出怪物索敌并显示 `WBP_ResurrectionScreen`；全员濒死则取消复活并显示 `WBP_DeathScreen`。详见 [玩家生命周期](Docs/Player-LifeCycle.md)

### 2. 高密度战斗

复用战斗对象，集中更新符合条件的[敌方直线弹幕](Docs/Enemy-Bullet-Batching.md)，用空间索引缩小索敌范围。

### 3. 工程实践：可自检、有踩坑记录

- **五阶段无头自检**（`Rogue.SelfTest.WeaponUpgradeChain`）：验证"升级 → GAS 加成属性 → 武器生效值"跨 4 层的完整链路，双进程逐行对齐服务端与客户端的数值
- **探针机制**：接触攻击 / 地藏弹幕 / 死亡复活 / 200 敌人压测——因为**"没实现"与"没机会触发"在计数上完全一样**（这条教训踩过两次）
- **全项目唯一伤害入口**：`RogueAbilitySystem::ApplyDamageToTarget` → 元属性 `Damage` → 减伤链 → 死亡判定
- 开发构建的采样方法见 [性能测试](Docs/Performance-Benchmark.md)。

---

## 架构总览

`Public/` 与 `Private/` 按职责对应，WorldSubsystem 放在负责的业务目录：

| 目录 | 职责 |
|---|---|
| **Framework** | GameMode / GameState、整局流程、波次与平衡规则、运行配置 |
| **AbilitySystem** | ASC、AttributeSet、AbilitySet、标签；Abilities / Tasks / GameplayEffects / Cues |
| **Combat** | Weapons / Projectiles / Visuals / Pooling / Targeting；对象池与空间查询 |
| **Progression** | Meta 永久升级树与个人存档、Upgrades 局内抽卡、Shop 商店经济 |
| **Networking** | 局域网搜索 / IP 加入、房间大厅、准备与房主开局、连接故障恢复 |
| **Player** | 角色、PlayerState（**ASC 挂载点**）、控制器、视觉组件、玩家查询 |
| **Enemies** | 统一敌人运行时、Data 原型与数据表、Spawning 刷怪调度 |
| **World** | 竞技场、商店终端、经验球与场景优化 |
| **UI** | HUD、Widgets 下的 UMG 基类、多人页面与升级树节点及共享视图数据 |
| **Shared** | 多个玩法域共用的枚举、复制载荷与结构体 |
| **Debug** | 自检开关、升级链路和敌人压测探针 |

`ARogueCharacter` 与 `ARogueGameMode` 的函数实现已按职责拆到多个 `.cpp`；类声明、反射名、蓝图接口与运行时对象关系保留。查找具体类和新增文件的约定见 [类文件组织说明](Docs/Class-Organization.md)。

**职责划分**：GameMode 协调局内流程，并保留奖励归属、快照推送与商店操作等逻辑；规则计算和运行时系统按职责拆分。战斗伤害与客户端表现分别执行，部分表现参数仍由武器和角色共同组装。

---

## GAS 架构

网络对象归属、GAS 属性和数据流见 [项目结构图](Docs/Project-Structure.md)。

**数值只有一个真相源**：`URogueAttributeSet`（基础属性、伤害元属性与武器加成）。角色上的 `MaxHealth` / `MoveSpeed` 等是不可编辑的只读缓存。

**主要玩法动作由 GameplayAbility 驱动**：

| 玩法动作 | 能力 | 持续/一次性 | 联机策略 | 谁决定"什么时候" |
|---|---|---|---|---|
| 冲刺 | `URogueGameplayAbility_Dash` | 一次性 | LocalPredicted | 玩家输入 |
| 武器自动开火 | `URogueWeaponAbility` 系列 | 持续（逐帧心跳任务） | LocalPredicted | 能力与冷却 GE；银刃持续轨道保留表现 Tick |
| 敌人接触 / 远程攻击 | `URogueEnemyAttackAbility` 两子类 | 一次性 | ServerOnly | AI 决策（接触看距离、远程只看冷却 + 节流） |
| 地藏整圈弹幕 | `URogueEnemyRangedAttackAbility` | 一次性齐射 | ServerOnly | AI 冷却决策，一条多播同步整圈 |

**其余 GAS 构件**：

- **GameplayEffect**：伤害、33 种升级、死亡 / 刚受伤 / 三种冷却 / 复活无敌；濒死 GE 为 Infinite，承载由 `LifeState` 同步的标签与表现，复活时机由服务端定时器决定
- **Periodic GE**：生命与护甲的自然回复 —— `Period`（0.25s 周期）+ `AttributeBased` 修饰器量级（每次结算重读属性，升级自动生效）+ `TargetTagRequirements` 组件的 `OngoingTagRequirements`（`State.Dead` / `State.RecentlyDamaged` 期间自动暂停，条件消失后自动恢复）
- **Infinite GE Stacking**：每种升级对应一个 GE 子类，固定目标属性；`AggregateByTarget` 按目标叠层，`SetByCaller(Data.Magnitude)` 提供单次数值，层数上限为 0（不限）。最大生命 / 护甲上限变化后的补量由角色属性变化委托处理
- **AbilitySet**：玩家默认技能与敌人攻击支持 `URogueAbilitySet` 数据驱动授予，缺少配置时保留原有回退路径。武器能力由各武器的 `GetFireAbilityClass()` 提供，在角色侧幂等授予；能力授予与基础属性 / 常驻 GE 初始化分别管理
- **GameplayCue**：打击特效（`Static`，原生类运行时注册，不依赖 ini 路径）+ 濒死全息环（**`Actor`** 型，挂在 `URogueDownedEffect` 上，进入濒死时授予，复活或团灭时随 GE 移除）
- **AbilityTask**：2 个（冲刺位移、武器开火心跳）
- **GameplayTag**：全部原生声明（C++ 声明，与 ini 无关）
- **GAS 原生输入路径**：冲刺能力授予时带 `InputID`，输入侧调 `AbilityLocalInputPressed`，由 GAS 自己按 ID 找技能并激活

**继续使用项目自身系统的部分**：

对象池、刷怪与波次、奖励归属、敌人移动与索敌、商店与抽卡规则、数据资产定义。它们与 GAS 协作；是否需要进一步迁移应结合职责与测量结果判断。

---

## 核心玩法系统

### 战斗

- **8 种武器族**：冰符·寒弹、银刃、冰焰·陨星、星符·流光、月符·凝辉、冰符·霜玉、灵符·归心、冰刀·霜月
- 武器的局内加成与上限见 [武器配置](Docs/Weapon-Configuration.md) 和 [玩家数值](Docs/Player-Balance-Configuration.md)。
- [专属卡](Docs/WeaponExclusiveCards.md) 由永久解锁和本局武器持有情况共同筛选。

### 敌人

- **统一运行时类 + 原型模式**：所有敌人共用 `ARogueEnemy`，差异由原型组合 + 数据表配置驱动，无蓝图子类爆炸
- **18种敌人**：13种地面攻击者、月蝶/风镰/星灯3种低空攻击者，以及青叶灵/祈愿妖精2种治疗者；Boss视觉提示、治疗效果与固定敌人法阵伤害见配置文档
- **6 种基础移动模型**，射击还包括飞行交织、折返风刃、星阵合围与天坠弹；地藏使用整圈弹幕

### 成长

- 升级先累计次数，按 Q 主动打开选卡；Q / Esc 收起并保留原卡，确认才消费一次。商店与选卡正常承伤。
- 商店经济（同类型购买永久翻倍、手动刷新价格翻倍、自动补货）
- 波次动态刷怪与 Boss 战奖励

### 濒死与复活

- `Alive → Downed`：停止移动与战斗，取消角色全部碰撞和重叠，怪物只索敌仍存活的玩家；本人显示 `WBP_ResurrectionScreen`
- 队友仍存活时，服务端等待配置的时长（默认 10 秒），在原角色上恢复碰撞、移动和生命，并移回出生位置；收到 `Alive` 后隐藏等待界面
- 全员同时处于濒死状态：整局结束，所有参与者进入 `Eliminated`，取消所有复活定时器；各玩家只显示 `WBP_DeathScreen`，直到重开

---

## 性能优化

- **战斗对象池** 地图内复用敌人、弹体、环绕武器、命中特效和经验球。结算时跳过停用对象，保留 Boss 及联机复制对象的销毁通知。
- **空间哈希索敌**：为自动索敌、范围攻击和 HUD 提供候选查询；遍历格子数由原点、半径与格尺寸决定，还要检查格内候选并维护/重建索引，密集分布可能退化
- **高负载特效裁剪**：按存活敌人数自动降级表现（判据唯一：`URogueEnemyTrackerSubsystem::ShouldCullCombatEffects()`）
- **复制调度**：敌人按距离设置 5 / 15 / 30 的复制候选频率；武器表现按角色合批发送不可靠 RPC。实际消息率和流量受帧率、人数、相关性与网络条件影响

---

## 快速开始

无头自检（验证跨端数值一致性，需要两份进程）：

```bash
# 服务端
UnrealEditor.exe Baka.uproject /Game/Map/Night/Battle_Forest_Night?listen -game -nullrhi -log \
  -ExecCmds="Rogue.SelfTest.WeaponUpgradeChain 1"

# 性能压测（200 敌人）
UnrealEditor.exe Baka.uproject <map> -game -nullrhi -log \
  -ExecCmds="Rogue.SelfTest.WeaponUpgradeChain 1,Rogue.SelfTest.EnemyStress 200"
```

压测探针在升级链路自检入口内运行，必须同时开启 `WeaponUpgradeChain`。攻击能力对照组在相同命令中追加 `,Rogue.SelfTest.DisableEnemyAttackAbilities 1`；跨端数值验证还需启动客户端连接服务端。

---

## 常用入口

- [联机大厅](Docs/Multiplayer-Lobby.md) 与 [玩家濒死和复活](Docs/Player-LifeCycle.md)
- [升级树](Docs/UpgradeTreeGuide.md) 与 [局内选卡](Docs/Manual-Upgrade-Selection.md)
- [Boss 符卡](Docs/Boss-Spellcards.md) 与 [昼夜切图和最终战](Docs/Battle-Day-Night.md)
- [美术基准](Docs/Art-Direction.md) 与 [战斗光照](Docs/Battle-Cel-Lighting.md)
- [玩家指南](Docs/Player-Guide.md) 与 [教程维护](Docs/Tutorial-Maintenance.md)
- [打包说明](Docs/Packaging.md) 与 [全部开发文档](Docs/README.md)
