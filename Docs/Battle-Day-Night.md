# 白昼、黑夜与百波通关

地图集合与编辑位置见 [地图集合](Map-Collection.md)。

## 当前完整流程

| 阶段 | 选图来源 | 默认波次 | 阶段结束 |
|---|---|---|---|
| 第一次白天 | 白天池随机 | 1–20 | 清场，休整 30 秒，进入黑夜 21 波 |
| 第一次黑夜 | 黑夜池随机 | 21–40 | 清场，休整 30 秒，进入白天 41 波 |
| 第二次白天 | 白天池重新随机 | 41–60 | 清场，休整 30 秒，进入黑夜 61 波 |
| 第二次黑夜 | 黑夜池重新随机 | 61–80 | 清场，休整 30 秒，进入白天 81 波 |
| 第三次白天 | 白天池重新随机 | 81–100 | 第 100 波清完小怪后倒计时 10 秒，进入天空之境 |
| 最终决战 | `/Game/Map/Final/Battle_SkyMirror` | 100 | 击败终局 Boss 后结算 |

普通 Boss 波在本波小怪生成完毕并全部清除后才生成 Boss。第 100 波分成清怪和专属地图决战两段。终局 Boss 使用 `DT_BossSkills` 中全部启用的技能，进入决战地图时不再生成一轮小怪。

黑夜总名额及各类型限制沿用数量倍率，生成间隔沿用生成速度倍率；当前资产分别为 3 倍、2 倍。当前保存配置将每波普通怪分为 90% 近战兵和 10% 其他敌人，在各组内沿用原有进入波次、权重与类型限制。近战兵移速为本波成长值的 1.8 倍，伤害为 2 倍，其他普通怪和 Boss 不加这两个倍率。Boss 另计，攻速、弹速不额外改变；切回白天恢复基础数值，不累乘。

## 在哪里调整

打开 `/Game/Data/Core/DA_GameBalance` → `08.昼夜阶段` → `BattleStage`：

| 细节面板字段 | 成员 | 当前值 |
|---|---|---|
| 昼夜切换间隔（波） | WavesPerStage | 20 |
| 昼夜切图倒计时 | CountdownSeconds | 30 秒 |
| 黑夜普通怪数量倍率 | NightEnemyCountMultiplier | 3（当前保存值） |
| 黑夜生成速度倍率 | NightSpawnRateMultiplier | 2 |
| 黑夜近战兵占比（%） | NightMeleePercent | 90（当前保存值），可填 0–100 |
| 黑夜近战兵移速倍率 | NightMeleeMoveSpeedMultiplier | 1.8（当前保存值） |
| 黑夜近战兵伤害倍率 | NightMeleeDamageMultiplier | 2 |
| 白天、黑夜随机地图池 | DayMaps、NightMaps | 各五张 |
| 白天、黑夜备用地图 | DayMap、NightMap | 森林昼夜图 |

常规昼夜边界由阶段索引和间隔确定，间隔限制为 1–99。第 100 波单独处理最终决战，不再从常规昼夜池随机选图。

地图由服务器从对应昼夜池选择，全员进入同一张。随机池去重并过滤无效地图，全无效时使用备用图。单人和多人开局共用白天池。

## 切图保留什么

跨地图使用 seamless ServerTravel 和 `RogueStageContinue=1`。`URogueRunTravelSubsystem` 负责一次性承接同一局的波数与状态。

每名玩家的 PlayerState 显式承接等级、经验、金币、生命与属性、武器、卡牌次数、待选卡和奖励去重记录。新世界建立 ASC/Avatar 后恢复。新局、失败重开和返回菜单不继承旧局成长。休整不计入战斗用时。

每波普通怪预算、Boss 规则和各类型 MaxAlive / MaxSpawnPerWave 不变，全场同时存活上限仍已移除。

## 提示与验证入口

`WBP_NightTransition` 按下一阶段显示“暮色将至”或“曙光再临”，使用服务端截止时间，不拦截输入；商店和选卡仍在更高层级。`WBP_VictoryScreen` 仅有返回主菜单按钮。

`Rogue.Gameplay.BattleStage` 检查四个边界、30 秒截止时间、方向交替、参数范围与成长承接；`Rogue.Gameplay.WaveClear` 和 `Rogue.Gameplay.Victory` 检查清场与 100 波结算。`Rogue.Test.StageCycle` 是可手动调用的双进程四次切图入口；测试局临时将倒计时设为 1 秒，不修改正式资产。

核心代码：`Framework/RogueBattleStage.h`、`RogueGameMode.BattleStage.cpp`、`RogueBattleStage.cpp` 和 `Player/RoguePlayerState.StageTravel.cpp`。

## 近战组成如何计算

近战名单读取 `DT_EnemyArchetypes` 的“普通怪仅接触攻击”，排除飞行与治疗类型；当前为妖精、夜雀、妖狐。没有硬编码这三个名字作为固定名单。

每波近战名额 = 四舍五入（普通怪总名额 × 占比 / 100），其他名额为余数。例如一波 100 只，90 只近战、10 只其他类型；出场顺序随机穿插。每组内部仍按原波次权重抽取，首登场保证也只在其所属组内选择，不会冲掉比例。

比例和近战倍率每波开始时读取，改配置后下一波使用新值。落点或对象池获取失败不扣除名额；暂时满员的类型等待存活名额释放。如果某组没有开放类型或累计类型名额耗尽，剩余名额转给另一组，避免卡波，仍然不突破各类型限制。Boss 不计入近战/其他普通怪分组。
