# 星符·流光与月符·凝辉光束外观

星符·流光使用 `/Game/BP/Projectiles/BP_RogueLaserBeam`，月符·凝辉使用 `/Game/BP/Projectiles/BP_RogueHellTowerBeam`。两者继承 `ARogueLaserBeam`，分别保存外观配置。

星符·流光发射蓝白激光，可以折射至附近的其他目标。月符·凝辉用蓝紫色激光持续锁定敌人，照射同一目标越久，每跳伤害越高。

## 当前的 Niagara 光束

主光束由蓝图的 `SpellStroke` 调用 `NS_PlayerSpell` 绘制。月符·凝辉使用 `/Game/GameAssets/SeasonAtlas/M_Spell_Inferno`，对应着色源码在 `ArtSource/SeasonAtlas/Inferno.hlsl`。`HellTower` 和 `Inferno` 沿用内部标识，避免影响存档和蓝图引用。

下方的组件材质和网格参数用于未配置 `SpellStroke` 的回退路径。

## 在蓝图里修改回退材质

两张蓝图均开启“类默认值 → 外观 → 材质 → 使用组件材质”。直接选中组件修改材质槽，编译保存后生效；激活、切换样式和对象池复用不会覆盖这些槽位。旧的样式材质覆盖字段仅用于未开启此选项的兼容类。

| 组件 | 流光回退材质 | 凝辉回退材质 |
|---|---|---|
| BeamMesh | MI_Laser_Core | MI_Flame_Core |
| GlowMesh | MI_Laser_Glow | MI_Flame_Glow |
| StartRingMesh / EndRingMesh | MI_Laser_Endpoint | MI_Flame_Endpoint |

上述材质实例与两张主材质位于 `/Game/GameAssets/Combat/BeamFX/`。原网格和原共享材质资源保留。

修改实例参数：`Tint` 调颜色，`Energy` 调发光亮度，`Opacity` 调叠加层强弱，`FlowSpeed` 调流动速度。激光和月符·凝辉实例独立，调整其中一套不影响另一套。

在对应蓝图“外观 → 激光样式 / 凝辉样式”调整光束粗细、光晕粗细、端点圆环尺寸及开关。长度始终由射击起终点计算；这些参数不改变伤害或射程。

## 回退网格的轴向与坐标

当前 BeamMesh 使用 X 轴延伸的方块；GlowMesh 使用原有 StarterContent 圆柱，沿本地 Z 轴延伸。蓝图已开启“光晕网格沿 Z 轴延伸”，并将 GlowMesh 旋转到沿光束方向。激活时根据网格包围盒中心补偿底部原点，防止光晕偏移半束长度。

`M_BeamFlow` 的当前坐标约定为：核心 X 范围 −50..50，圆柱 Z 范围 0..100；实例 `Axis=0` 为核心，`Axis=1` 为圆柱。替换为其他尺寸、轴向或原点的网格时，也要调整材质中的坐标归一化。只换材质、颜色或粗细无需修改代码。

## 回退材质的寿命、对象池与性能

共享材质从组件 Custom Primitive Data 读取：8 为激活世界时间、9 为本次寿命、10 为外观相位。每次复用重写，回收清除寿命并隐藏，不会沿用上次动画；相位不消耗玩法随机流。

流动与淡出在材质中计算，没有增加光束 Actor Tick、运行时动态材质实例或组件。主材质使用无纹理采样的加法发光；透明层仍有像素叠加成本，场上光束很多时应避免过粗或过亮。本次没有进行性能基准测试。

可读着色代码保存在 `SourceArt/VFX/BeamFX/BeamFlow.hlsl` 和 `BeamEndpoint.hlsl`，用于查阅与维护；运行时实际使用已保存的 UE 材质资产，这两个文件不会自动热更新资产。

## 武器配置与联机

`/Game/Data/Weapons/DT_WeaponConfig` 的 HellTower 行引用独立月符·凝辉蓝图，Laser 行引用星符·流光蓝图。服务器仍负责索敌、伤害和攻击频率，客户端使用各自蓝图重放表现。凝辉分流增加可同时锁定的目标数。月华汇聚提高每跳伤害递增值。其后可解锁月华回生。每选一次，将凝辉实际伤害转化为自身生命的比例提高 1 个百分点，超出目标剩余生命的伤害不计入。

回归入口 `Rogue.Gameplay.HellTowerBeam` 覆盖实际蓝图引用、表现重放、组件槽保留、旧材质模式、对象池寿命重置、无效输入和底部原点圆柱居中。另用真实图形渲染验证主材质编译及激光、折射、月符·凝辉画面；NullRHI 测试本身不能验证着色器效果。

月符·凝辉的锁定圈由 `BP_RogueHellTowerBeam` 的“外观 / 锁定圈”指定。入口为 `BP_HellTowerLockRing`、`ARogueInfernoLockRing` 和 `ArtSource/InfernoLock/InfernoLockRing.hlsl`。
