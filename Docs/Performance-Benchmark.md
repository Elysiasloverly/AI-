# 可重复的性能测试

这套测试用于比较同一台电脑上代码修改前后的开销。测试入口仅在开发构建启用，正常游戏不会运行，也不会改地图、数据表和正式冰砖存档。

## 测试条件

- 用当前项目关联的 UE 5.9，构建 BakaEditor Win64 Development，在独立 `-game` 进程中测试。
- 1920×1080、DX12、真实离屏渲染，保留当前项目画质；关闭垂直同步与帧率上限。
- 白天空场、白天 200 敌人＋4 张归心符、黑夜 400 敌人＋20 张归心符，共三档。
- 敌人为突击、步枪和重装三类正式蓝图，固定黄金角分布，AI 和攻击照常运行。为了使前后人数、位置保持可比，存活敌人的移动组件在本测试里禁用，敌人高血量、玩家无碰撞，不会通过击杀和走位减轻负载。
- 战斗档另有其余六种武器各 3 件，基于正式武器表的内存副本，定向开火冷却设为 0.65 秒。固定的是压力场景，不是某一波的最终平衡配置。
- 原有对象池仍按项目配置预热；空场因此可以发现池中对象的后台开销。
- 每档 3 轮，每轮预热 15 秒后采集 20 秒。预热中截图，截图不进入采样窗口。
- 音频关闭。因此本测试不测混音成本，也不覆盖联机复制、实际移动寻路、完整通关及打包 Shipping 性能。

## 运行

先保存并关闭 UE 编辑器，编译一次 Development Editor，再分别使用不同标签采集：

```powershell
python .\Tools\capture_performance.py --ue "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" --label after
```

默认输出目录：`Saved/Profiling/RoguePerformance/after`。同名 CSV 已存在时工具会停止，避免覆盖旧证据。`--repeat`、`--warmup`、`--seconds` 可调整；做前后对比时必须保持一致。

也可单独执行开发控制台命令：

```text
Rogue.Perf.Capture label enemyCount talismanCount warmupSeconds captureSeconds absoluteOutputFolder
```

完成 CSV 写入后，此命令会退出当前测试进程。不要在需要保留的游戏会话里执行。

## 指标口径

`FrameTime` 是实际逐帧时间，FPS 使用 `1000 / 平均帧时间` 换算；P95/P99 越低，较慢帧越稳定。每档报告取三轮均值/分位数的中位数，并保留每轮数据，避免把最快一次当结果。

CSV 同时提供 `GameThreadTime`、`RenderThreadTime`、`GPUTime`，以及 `Exclusive/GameThread/ProjectileMovement`、`CharacterMovement` 等引擎分类。线程并行并可能含等待，不能将这些列相加。`RoguePerf` 自定义区域用于观察索敌、池取用、归心符扫掠/表现和测试驱动本身；其中也有包含关系。

必须检查 `AliveEnemies`、`Talismans`、`ActiveProjectiles`、Draw Calls 和截图，防止把少画敌人、弹幕被提前消耗或关闭渲染产生的数字当成优化。不同机器、地图视角、开发/打包配置之间的 FPS 不能直接比较。

## 直线敌方弹幕的新旧路径对照

增加了 `--paired --scenes day200 night400`，在同一个构建里交替使用组件模拟与集中更新，每档默认三对。也可通过 `--batch-mode component` 或 `--batch-mode batch` 单独采集。原理、兼容范围和测试入口见 [Enemy-Bullet-Batching.md](Enemy-Bullet-Batching.md)。

## 真实战斗采集

在独立的开发测试进程中执行，使用隔离存档和新的输出路径。该命令在采集结束后退出测试进程。

```text
Rogue.Perf.RealBattle label startWave targetLevel players warmupSeconds captureSeconds absoluteOutputFolder
```

批量脚本 `Tools/capture_real_battle.py` 使用 `--editor` 指定 UE 5.9 的 `UnrealEditor.exe`。比较两轮时记录实际存活时间、敌人数、弹体数量与波次。玩家提前死亡时先确认是否已开始采样。

## 编辑器试玩期间整屏停顿

- 在 `Saved/Logs/Baka.log` 中搜索 `RoguePIEGap`。当两次世界更新相隔至少 100 毫秒，记录地图、波次、实际时间差和间隔内的引擎帧数。进图首帧单独统计。
- `EngineFrames` 很大时，查看后台资源编译和界面节流。只有一帧时，用 Unreal Insights 检查游戏线程、渲染线程和等待事件。
- `Rogue.PIE.KeepWorldTicking` 与 `Rogue.PIE.PauseZenStatus` 默认为 1，下一次进入试玩生效。对照时一次只改变一项。
- 结算清理单独搜索 `RogueCleanup`。`TimeMs` 是对象清退耗时，整帧耗时需从性能记录中读取。
