# 战斗场景与 Boss 技能

UE 5.9 的正式日夜关卡保存在 Content/Map/Day 与 Content/Map/Night。五个主题沿用原地图名、出生点和玩法碰撞。场景实例的标签是 `Baka.SeasonAtlas`，世界大纲中可按 `SeasonAtlas` 文件夹查看。花见样板关卡单独保留。

| 地图 | 布景 | 光色 |
| --- | --- | --- |
| Forest | 蜜色古树、根系、菌簇、藤蔓石拱 | 午后黄绿、夜间青绿 |
| SakuraShrine | 朱桥、花伞、樱花、浅水庭 | 日间樱粉、月夜藤紫 |
| MistyIceLake | 冰峰、晶簇、雪松、冰面裂纹 | 冰蓝日光、青紫极光 |
| MoonBamboo | 圆月门、短笺、灯绳、鸢尾 | 竹青、蓝绿月色 |
| ScarletClock | 星钟、调速器、齿轮、旗帜与玫瑰 | 黄铜暮光、紫红夜色 |

## 夜间光照

五张夜间战斗图使用同一条月亮轨迹。按每阶段 20 波计算，第 21 波月升，第 30、31 波保持原有的深夜光照，第 32 波开始月落，最后几波天边逐渐泛亮。第 61～80 波重复这个过程。正式流程仍在清场和倒计时后切换地图。天空之境使用独立光照。

`URogueSceneSubsystem` 读取复制的当前波次和阶段长度。月升、深夜、月落对应 `NightArc` 的 -1、0、1。正常跨波时在本机平滑过渡，新进入地图时对齐当前波次。云层和星光仍可自由运动。`NightArc.hlsl` 从场景主光方向推导月盘方位，供 `Nocturne.hlsl` 和 `NightPrint.hlsl` 共用。更新这三个文件后，可在 UE Python 中运行 `import author`、`author.night_sky()` 和 `for theme in author.palettes: author.grade(theme, True)`，只重建夜空和夜间调色材质。

## 调整与重建

- 场景和材质已经持久化。正常使用直接打开关卡即可。
- `generate.py` 使用 Python 标准库、`shapes.py` 和 Terrain 目录中的地表采样，生成模型与五组布局。修改基础地形后应更新对应的地表采样。
- UE 编辑器 Python 中将本目录加入 `sys.path` 后导入 `author`。调用 `author.build(['grade'])` 更新场景调色，`author.build(['light'])` 根据 Tools/Presentation/BattleCel.hlsl 更新战斗材质。
- 首次生成或主动更换布景时，调用 `author.build(['props','worlds'],['Forest'])` 会重新生成指定主题带标签的布景并保存日夜关卡。已有模型的修改还需添加 `refresh`。手动移动过的带标签实例在此操作中会重置，改动应同步到布局源文件。保留 GameAssets/HanamiStudy 的共用材质与神社网格。
- `SkyfireRite.hlsl` 只对应天焰。运行 `import skyfire` 和 `skyfire.build()` 更新专属材质。Niagara 系统 NS_BossMonument 的 User.Presentation 接受由 URogueBossMonumentLayer 分配的材质。地面法阵、金轮、火雨、光柱和冲击波分别使用模式 7、8、9、10、12。模式 11 留空。

## 战斗场景静态阴影

- 五张正式地图的日夜关卡和花见样板使用 `StaticLight` 离线生成的静态遮挡。方向光保留颜色与方向变化，关卡光源的 `Cast Shadows` 已关闭。主光的 `Baka.BakedSun` 标签让 `URogueSceneSubsystem` 绑定关卡自带的光函数实例。日照、月照各使用一张 4096×4096 深度图，黄昏为 3072×3072。三张 G16 深度图合计约 82 MiB。白天按黄昏进度混合日照与黄昏遮挡。
- 五张夜图各增加两张 3072×3072 的 G16 月升、月落投影，每图新增约 36 MiB 原始纹理数据。夜间只混合相邻两个方向，在月升、深夜、月落三个端点只采样一个方向。只重烘这两个方向时，使用 `python bake.py --exe bake.exe --moon-arc`，随后在 UE Python 中执行 `from StaticLight import install` 和 `install.build_night_arc(refresh=True)`。此操作保留关卡和白天材质实例。
- `Tools/Presentation/BattleCel.hlsl` 恢复性能测试前的地面明暗与各主题图案，叶片相位固定。角色仍接收场景阴影，移动物体不再投射逐帧变化的轮廓。地面光斑、天空和角色描边分开处理。云层、月亮、极光和天空之境的湖面反射仍然保留。
- `Baka.ShadowProxy` 和 `Baka.EnvironmentShadow` 的父子关系用于识别之前关闭了投影的源物件。烘焙时读取源模型及其世界变换。请移动父物体，保留子物体关联。更换模型、树木移位或重新生成地图后，请重新烘焙。天空之境没有参与静态遮挡的场景网格。
- 关卡实例合批仍由 `Rogue.Scenery.Instancing` 控制，默认为 1。小怪投影代理 `Rogue.EnemyShadowProxy` 默认 0。即使开发版手动创建代理，关闭投影的场景光源也不会绘制动态阴影。

### 重新烘焙

1. 默认中间目录为项目下的 `Saved/StaticLight`，也可用 `BAKA_SHADOW_WORK` 指定一处使用相同路径的工作目录。以下 UE 操作会切换地图，请先保存编辑中的关卡。在 UE 编辑器 Python 中运行 `ArtSource/SeasonAtlas/StaticLight/export_scene.py`，会将静态几何和摆位导出到 `geo`。
2. 在 `StaticLight` 源码目录使用装有 NumPy 的外部 Python 运行 `python world.py`。使用 Visual Studio 开发者命令提示符执行 `cl /std:c++17 /O2 /EHsc bake.cpp`，然后执行 `python bake.py --exe bake.exe`。输出到工作目录下的 `maps`。16 位高度图保存到材质之前应保持线性、原始尺寸和位深。
3. 在 UE Python 中将 `ArtSource/SeasonAtlas` 加入 `sys.path`，执行 `from StaticLight import install` 和 `install.build(refresh=True)`。这一步创建或更新光函数、贴图和实例，保存并重读关卡。若只改了 `StaticSun.hlsl`，可单独调用 `install.material()`。若只改了战斗调色，运行 `Tools/Presentation/build_battle_cel.py`。
4. 运行 `Rogue.World.BattleLight.StaticShadows` 验证十张正式关卡的灯光、光函数和标签。在游戏里用 `Rogue.BattleLight 0`、`1`、`2` 分别检查白天、夜间和黄昏，`-1` 恢复自动切换。检查树下、门洞、角色脚下和天空边界，确认暖光与冷影分明。

## 实机复查

开发版进入战斗后执行 `Rogue.Test.BossSkill SkyfirePillar`，结束演示执行 `Rogue.Test.BossSkill stop`。技能配置来自 DT_BossSkills 内的 SkyfirePillar。预览默认伤害为零。回归测试为 `Rogue.World.BattleLight.WaveTiming` 和 `Rogue.Gameplay.BossSkills.ArenaAdditions.SkyfireWarningDamageAndCleanup`。

## 地图外围

每张战斗图各有一个 `Baka.Horizon` 标记的静态网格，存放在 `SeasonAtlas/Horizon`。它包含水面下的连续底面、两层山脊和外围植被或尖塔。它不参与碰撞、不投射阴影。十张正式地图、花见样板和四张 FourMaps 源地图按各自的原场景宽度放置。主菜单没有战斗场地。

修改模型时先运行 `relief.py` 生成五个 GLB。在 UE 编辑器 Python 中将本目录加入搜索路径，再执行 `import horizon` 和 `horizon.build(refresh=True)`。只需放置已有模型时使用 `horizon.build()`。该操作会逐张保存关卡并重读，核对其余 Actor 的名称、位置和碰撞开关。

## Boss 技能

在战斗开发版执行 `Rogue.Test.BossSkill` 加下表行名即可预览。材质更新后执行 `import festival` 和 `festival.build()`。追足冰棘使用独立的 `frost_pursuit.build()`。先前的焚界之柱和三重贯界仍分别使用 `skyfire.build()` 和 `crossfire.build()`。

| 技能表行 | 表现 | 材质源 |
| --- | --- | --- |
| Octagram、EndlessRing | 旋转风轮、交叠珠链 | Prayer 19–20 |
| RollingSuns、JudgmentRay、FlameCrescents | 烈日、射线、弯月 | Solar 21–25 |
| ScarletRain | 陨星与地裂 | Impact 26–27 |
| FrostPursuit | 脚下预警、冰裂与施法雪纹，立体晶簇与碎片 | FrostPursuit 33–35、FrostCrystal、FrostRise |
| LastBloom、DiamondReversal、FrozenRevival | 莲华、金印与冰棺 | Bloom 30–32 |
| SkyfirePillar、Crossfire | 火柱与三条弹道 | SkyfireRite 7–12、Crossfire 13–15 |
| VoidPrison | 月蚀、棱塔、收束及三面墙体 | VoidSeal 16–18 与 BossSkills/Shaders/VoidPrison.hlsl |
| AstralBarrage | 星体、星盘、尾迹和预警 | Astral |

`Brush.hlsl` 提供基本笔触，`BrushInputs.hlsl` 和 `BrushOutput.hlsl` 处理 NS_BossMonument 的输入、人物遮挡和场景深度。星仪使用独立的 Niagara 系统和同一组笔触。超过 16 颗时会分层展示，数量由 DT_BossSkills 的 AstralOrbCount 决定。碰撞、预警时间和服务器结算沿用原逻辑。

回归测试可以在自动化面板中筛选 `Rogue.Gameplay.BossSkills`、`Rogue.World.BattleLight` 和 `Rogue.World.MapCollection`。

### 追足冰棘

- 在开发版战斗关卡执行 `Rogue.Test.BossSkill FrostPursuit`。先站定看预警，再绕行查看连续落点。默认预览伤害为零。
- 预警边界与判定圆共用 Attack.Radius。计时沿用服务端的技能起点和 Attack.WarningSeconds。破地后的冰裂、晶体尖端与飞溅碎片只参与渲染。
- NS_BossMonument 绘制预警、霜裂和雪纹。NS_AuthoredMesh 渲染 SM_Season_FrostBloom。UV0 存放切面信息，UV1 存放局部平面坐标，UV2 存放高度和每个晶体的序号。FrostRise 用这些坐标控制生长、倾斜和碎片抛物线。
- 只改材质时，在 UE 编辑器 Python 中执行 `import frost_pursuit` 和 `frost_pursuit.build()`。如需重建模型，先用 Python 运行 `frost_geometry.py` 生成 GLB，然后执行 `frost_pursuit.build(refresh=True)`。
