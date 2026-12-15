# Baka 开发文档

工程关联 UE 5.9。以下链接按开发任务分组，包含项目根目录、美术源文件与 UI 工具说明。

## 从哪里开始

- 阅读实现可从 [项目结构图](Project-Structure.md)、[代码阅读路线](Code-Reading-Guide.md) 和 [类文件索引](Class-Organization.md) 入手。
- 修改玩法先查 [维护与扩展指南](Maintenance-Extension-Guide.md)，再定位 [数据资产](Data-Configuration.md)。
- 排查卡顿先看 [性能测试](Performance-Benchmark.md)，核对战斗世界更新时间和结算耗时。

## 入门与代码导航

- [Baka！](../README.md)
- [Baka！项目结构图（当前状态）](Project-Structure.md)
- [代码阅读与学习路线](Code-Reading-Guide.md)
- [维护与扩展指南](Maintenance-Extension-Guide.md)
- [类文件组织与查找指南](Class-Organization.md)
- [运行时对象、联机与跨地图关系图](Project-Architecture.md)
- [可读性重构与兼容边界](Readable-Refactor.md)

## 蓝图、数据与平衡

- [蓝图目录说明](Blueprint-Organization.md)
- [编辑器资产目录](Content-Organization.md)
- [显示名与代码标识符对照](Content-Naming.md)
- [玩法配置资产](Data-Configuration.md)
- [DA_GameBalance 调参说明](Game-Balance-Configuration.md)
- [玩家数值配置](Player-Balance-Configuration.md)

## 玩家、联机与成长

- [局域网房间与准备大厅](Multiplayer-Lobby.md)
- [当前 Enhanced Input 配置](Enhanced-Input-Migration.md)
- [冲刺、完美闪避与 Boss 镜头反馈](Dash-And-Combat-Camera.md)
- [受伤反馈：屏幕泛红与镜头震动](Damage-Feedback.md)
- [玩家濒死、自动复活与团灭](Player-LifeCycle.md)
- [经验球蓝图](Experience-Pickup-Blueprint.md)
- [Q 键主动选卡](Manual-Upgrade-Selection.md)
- [升级树使用与配置](UpgradeTreeGuide.md)
- [武器专属卡配置](WeaponExclusiveCards.md)

## 武器与战斗

- [武器配置指南](Weapon-Configuration.md)
- [武器与升级卡命名](Weapon-Presentation.md)
- [弹体碰撞审计](Combat-Collision.md)
- [弹体模型缩放](Projectile-Blueprint-Scale.md)
- [开火与受击碎光](Combat-Accents.md)
- [冰刀·霜月](Frost-Moon-Blade.md)
- [星符·流光与月符·凝辉光束外观](Hell-Tower-Beam.md)
- [冰焰·陨星](Ice-Meteor-Weapon.md)
- [灵符·归心](Returning-Talisman-Weapon.md)
- [红雾吸血升级卡](Scythe-Lifesteal-Upgrade.md)
- [银刃巨化升级卡](Scythe-Size-Upgrade.md)
- [玩家护盾环绕模型](Player-Shield-Orbit.md)

## 敌人与刷怪

- [敌人原型表结构](Enemy-Archetype-Table.md)
- [敌人蓝图目录](Enemy-Blueprint-Folders.md)
- [敌人角色资源与重复外观替换](Enemy-Character-Assets.md)
- [Boss、飞行标记、治疗敌人与法阵伤害](Enemy-Roles-And-Visibility.md)
- [怪物出生点地面检测](Enemy-Ground-Spawning.md)
- [远程怪固定点与就近刷新](Fixed-Ranged-Spawn-Points.md)
- [敌人配饰碰撞与斜面回落](Enemy-Collision-And-Grounding.md)
- [敌人绕障与卡住恢复](Enemy-Obstacle-Movement.md)
- [敌人弹体蓝图](Enemy-Projectile-Blueprints.md)
- [敌方直线弹幕集中更新](Enemy-Bullet-Batching.md)
- [远程敌人命名与攻击方式](Enemy-Ranged-Variants.md)
- [鸦天狗：天坠弹与触地散华](Enemy-Marksman-Skyfall.md)
- [地藏：整圈弹幕](Shock-Pillar-Attack.md)
- [飞行敌人：月蝶、风镰、星灯](Flying-Enemies.md)
- [治疗敌人：DT范围、无治疗量封顶、停滞修复与绿色数字](Enemy-Healing-Fix-And-Numbers.md)
- [敌人受击闪白](Enemy-Hit-Feedback.md)

## Boss 与符卡

- [Boss 符卡](Boss-Spellcards.md)
- [Boss 技能插槽](Boss-Skill-Slots.md)
- [Boss 生命成长（2026-11-10）](Boss-Health-Growth-2026-11-10.md)
- [Boss 出生秒杀：真实 PIE 与池生命周期验证](Boss-Spawn-And-Damage-Regression.md)

## 地图、场景与光照

- [五主题昼夜地图集合](Map-Collection.md)
- [地图场景、刷怪区域与商店摆放](Map-Authoring.md)
- [白昼、黑夜与百波通关](Battle-Day-Night.md)
- [战斗三渲二光照](Battle-Cel-Lighting.md)
- [新地图玩法与碰撞修复](New-Map-Gameplay-Fix.md)
- [冰湖侧平台禁刷区](Ice-Map-Side-Island-NoSpawn.md)
- [森林昼夜氛围](Forest-Atmosphere.md)
- [玩家漂浮与神社夜景](Player-Floating-And-Night-Lighting.md)

## 界面、教程与 UI 工具

- [主菜单](Main-Menu.md)
- [Baka 的幻想乡手记](Player-Guide.md)
- [教程维护与事实核对](Tutorial-Maintenance.md)
- [界面样式、Boss 血条与平滑状态条](UI-Touhou-Theme.md)
- [HUD 状态条与敌人血条（WBP）](HUD-Vitals-And-Enemy-Bars.md)
- [底部状态栏与角色旁冲刺圆弧](Centered-Vitals-Polish.md)
- [武器与升级卡图标收藏栏](Owned-Items-HUD.md)
- [字体与界面精修](UI-Typography-And-Menu.md)
- [当前 UI 维护入口](../Tools/UI/README.md)

## 美术、特效与音频

- [Baka 插画式三渲二美术基准](Style-20261213/README.md)
- [绘本幻想乡美术说明](Art-Direction.md)
- [统一音频系统](Attack-Audio-And-Music.md)
- [游戏音效第三版（2026-10-27）](Generated-Attack-SFX.md)

## 性能、测试与打包

- [帧率优化方案（2026-12-14）](Performance-Optimization-Plan.md)
- [可重复的性能测试](Performance-Benchmark.md)
- [可靠性与维护说明 · 2026-10-22](Reliability-And-Optimization.md)
- [打包说明](Packaging.md)

## 美术源文件

- [玩家布偶 · Snowbell](../ArtSource/Player/Snowbell/README.md)
- [敌人纸质配饰源模型](../ArtSource/EnemyRoles/README.md)
- [花见水庭的天空、日照与池水](../ArtSource/HanamiStudy/HanamiSky.md)
- [战斗场景与 Boss 技能](../ArtSource/SeasonAtlas/README.md)
- [Boss 技能图标生成记录](../ArtSource/BossSkills/Generated-Icon-Prompts.md)
