# 绘本幻想乡美术说明

## 当前美术基准 · 2026-12-13

以本轮特效调整前的 UE 5.9 实机画面为准。场景、人物、技能与界面的延续规则见 [美术基准与 12 张实机留档](Style-20261213/README.md)。同类效果优先延续冰刀第二版的分层、留白和运动方向。

## 飞行斩波的默认风格 · 2026-12-13

后续同类刀波、远程剑气和弧形能量波，优先参照玩家认可的**冰刀·霜月第二版**。下图右侧为基准。先沿用轮廓、明暗和动势，再按技能换配色与纹样。雪花只属于冰系。

![左侧为旧版，右侧为认可的冰晶刀波](FrostTide-Reference.jpg)

- 前缘用一道明亮、两端收尖的月牙交代方向。立体切面以深浅分区表现折光，留出暗部，避免辉光吞掉轮廓。
- 中层用不等长的晶面、薄雾和少量细金线。空隙中出现主题纹样，碎片沿飞行反方向拖曳、翻滚、消散。缩回战斗镜头仍能看清角色与敌方预警。
- 单发可保留完整纹样。双发减去重复的中心符印，扇形齐射将实体细节集中在中央，外侧使用较轻的半透明弧。用白天、夜晚、近景和同屏战斗实测。
- 实现参考 `BP_RogueFrostSwordWave`、`RogueFrostSwordWave.cpp`、`ArtSource/SeasonAtlas/frost_tide.py`、`tide_geometry.py`、`TideGlass.hlsl`、`TideFlow.hlsl` 和 `MoonWave.hlsl`。渲染跟随现有判定、玩家升级与池复用，不扩大实际伤害范围。

## 制作入口

| 内容 | 修改入口 |
|---|---|
| 场景和光照 | [战斗光照](Battle-Cel-Lighting.md)、[花见水庭](../ArtSource/HanamiStudy/HanamiSky.md)、[场景与技能源文件](../ArtSource/SeasonAtlas/README.md) |
| 玩家与敌人 | [布偶模型](../ArtSource/Player/Snowbell/README.md)、[敌人配饰](../ArtSource/EnemyRoles/README.md)、[护盾](Player-Shield-Orbit.md) |
| 场景细节与转场 | `ThemeDetails`、`DA_ArtPresentation`、`WBP_BattlePresentation` |
| 拾取和标记 | `BP_ExperiencePickup`、`BP_EnemyBossMarker`、`WBP_ShopLabel` |
| 消散与击杀反馈 | `BP_EnemyDefeat`、`NS_EnemyDissolve`、`WBP_KillFeedback` |
| 施法、命中与碎光 | [战斗碎光](Combat-Accents.md)、`NS_AccentCast`、`NS_AccentHit`、`NS_AccentBurst` |
| 武器特效 | [冰刀](Frost-Moon-Blade.md)、[冰焰·陨星](Ice-Meteor-Weapon.md)、[流光和凝辉](Hell-Tower-Beam.md) |
| 战斗 HUD | [状态栏与冲刺提示](Centered-Vitals-Polish.md)、[界面主题](UI-Touhou-Theme.md) |

在正常战斗镜头检查亮度、轮廓和透明度。大型高亮圆圈优先留给攻击预警。修改场景美术时保留游戏模式、碰撞、出生点、商店与空气墙配置。
