# 战斗三渲二光照

在 UE 5.9 中进入战斗并点击播放查看。光照由 `URogueSceneSubsystem` 在本地战斗世界开始时挂载，编辑地图时和主菜单沿用原来的环境。专用服务器跳过渲染。

## 昼夜与预览

日图读取 `DA_GameBalance.BattleStage.WavesPerStage` 和 `ARogueGameState::GetCurrentWave()`。每段最后四分之一的波次向上取整，按波逐渐加深暮色。默认第 16 至 20 波进入黄昏，第 21 波切入夜图。下一次进入日图重新开始。只有一波的白天保持日光。

在编辑器播放或开发版的控制台里切换光照。只影响本机，预览结束后恢复自动模式。

| 命令 | 结果 |
| --- | --- |
| `Rogue.BattleLight -1` | 随地图和同步波次自动变化 |
| `Rogue.BattleLight 0` | 日光 |
| `Rogue.BattleLight 1` | 月光 |
| `Rogue.BattleLight 2` | 黄昏 |

预览命令只调整主光和画面风格。夜图独有的灯笼等场景物件仍需打开相应地图查看。

## 维护

- `Source/ai/Private/World/RogueSceneSubsystem.Lighting.cpp` 管理战斗世界的主光、后处理和地图投影。程序化树影、窗格与云影以关卡内玩家出生点的平均位置为基准。每位玩家看到同一组投影，角色移动时穿过亮区和阴影。新增主题默认使用神社树影。
- `r.CustomDepth=3` 启用自定义深度和模板缓冲。玩家外观使用 101，敌人与首领使用 102。新增独立外观组件时需检查其模板值。技能、血条和焦点平面不应使用这些编号。
- 后处理材质使用桌面延迟渲染的场景深度、法线和基础色。修改 `Tools/Presentation/BattleCel.hlsl` 或输入参数后，在编辑器的 Python 控制台执行下方命令。生成器会重建并保存 `/Game/GameAssets/Lighting/M_BattleCel` 的节点图，手动编辑的节点会被覆盖。运行游戏直接加载已保存的材质，不需要 Python。

```python
import runpy, unreal
from pathlib import Path
runpy.run_path(str(Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())) / "Tools/Presentation/build_battle_cel.py"))
```

自动化测试 `Rogue.World.BattleLight.WaveTiming` 检查波次边界、回到日图和地图投影选择。调整材质后还应在日图与夜图检查受光、遮挡、技能预警以及多人切图。
