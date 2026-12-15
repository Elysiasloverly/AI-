# 花见水庭的天空、日照与池水

在 UE 5.9 中打开 `/Game/Map/Day/Battle_SakuraShrine_Hanami_Day`，点击运行即可查看。资源都已保存到 `/Game/GameAssets/HanamiStudy`。无需在游戏中加载外部文件。

## 关卡中的分工

- `Sky_Backdrop_NoCollision` 使用 `M_HanamiCloudscape`。天空球根据世界视线采样云层，低云、云丝和高空薄云分别漂移。可见日轮的仰角经过压缩，适配角色俯视镜头。地面主光方向仍由游戏按波次控制。
- `Sun_Day` 通过 `MI_Static_SakuraShrine_Hanami_Day` 读取静态遮挡，云影采样与天上的云共享纹理，位置固定。重新构建天空会保留烘焙结果。移动场景物件后按 `../SeasonAtlas/README.md` 的静态阴影步骤重新烘焙。
- `Hanami_Airlight` 是本图专用的后处理体积。它在战斗滤镜之后校正天空色调，按深度增加空气透视。角色与红色预警保留原来的主要颜色。
- `M_HanamiMirrorWater` 只赋给锦鲤池。它按视线与波纹法线采样天空云层，保留水底的锦鲤和池岸。它不会镜像周围的角色或建筑。
- `Rogue.BattleLight 2` 可在开发环境预览黄昏，`Rogue.BattleLight -1` 回到随波次变化的光照。以运行时的色彩为准。

## 维护源文件

1. `cloud_bank.cpp` 计算一份 4096 × 1024 的线性数据贴图。红、绿、蓝、透明通道分别记录覆盖率、散射亮度、扰动、薄云。只有调整云的形态时才需重新生成。在此目录用支持 OpenMP 的 C++17 编译器编译并运行，输出覆盖 `T_HanamiCloudFields.tga`。
2. `HanamiSky.hlsl`、`HanamiSun.hlsl`、`HanamiAirlight.hlsl` 和 `HanamiReflection.hlsl` 分别对应天空、主光、空气透视和水面。调整日轮角度或风速时，请同步检查各处的角度和相位。
3. 重建前先保存编辑器中的工作。下面的 UE Python 命令会加载样板、重建其专属材质并保存关卡。如果重新生成了云层数据，使用 `refresh=True` 重新导入贴图。

```python
import runpy, unreal
from pathlib import Path
folder = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())) / "ArtSource/HanamiStudy"
runpy.run_path(str(folder / "build_sky.py"))["build"](refresh=False)
```

仅重建天空时无需重新生成庭院。若要重新布置庭院，`generate_garden.py` 生成模型与布局，`build_garden.py` 的 `build()` 会替换带有 `Baka.Hanami.Prototype` 标签的陈设。重建庭院后再运行上面的天空命令。
