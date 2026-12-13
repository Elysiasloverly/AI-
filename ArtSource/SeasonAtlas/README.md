# 战斗场景与 Boss 技能

UE 5.9 的正式日夜关卡保存在 Content/Map/Day 与 Content/Map/Night。五个主题沿用原地图名、出生点和玩法碰撞。场景实例的标签是 `Baka.SeasonAtlas`，世界大纲中可按 `SeasonAtlas` 文件夹查看。花见样板关卡单独保留。

| 地图 | 布景 | 光色 |
| --- | --- | --- |
| Forest | 蜜色古树、根系、菌簇、藤蔓石拱 | 午后黄绿、夜间青绿 |
| SakuraShrine | 朱桥、花伞、樱花、浅水庭 | 日间樱粉、月夜藤紫 |
| MistyIceLake | 冰峰、晶簇、雪松、冰面裂纹 | 冰蓝日光、青紫极光 |
| MoonBamboo | 圆月门、短笺、灯绳、鸢尾 | 竹青、蓝绿月色 |
| ScarletClock | 星钟、调速器、齿轮、旗帜与玫瑰 | 黄铜暮光、紫红夜色 |

## 调整与重建

- 场景和材质已经持久化。正常使用直接打开关卡即可。
- `generate.py` 使用 Python 标准库、`shapes.py` 和 Terrain 目录中的地表采样，生成模型与五组布局。修改基础地形后应更新对应的地表采样。
- UE 编辑器 Python 中将本目录加入 `sys.path` 后导入 `author`。调用 `author.build(['grade'])` 更新场景调色，`author.build(['light'])` 根据 Tools/Presentation/BattleCel.hlsl 更新战斗材质。
- 首次生成或主动更换布景时，调用 `author.build(['props','worlds'],['Forest'])` 会重新生成指定主题带标签的布景并保存日夜关卡。已有模型的修改还需添加 `refresh`。手动移动过的带标签实例在此操作中会重置，改动应同步到布局源文件。保留 GameAssets/HanamiStudy 的共用材质与神社网格。
- `SkyfireRite.hlsl` 只对应天焰。运行 `import skyfire` 和 `skyfire.build()` 更新专属材质。Niagara 系统 NS_BossMonument 的 User.Presentation 接受由 URogueBossMonumentLayer 分配的材质。地面法阵、金轮、火雨、光柱和冲击波分别使用模式 7、8、9、10、12。模式 11 留空。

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