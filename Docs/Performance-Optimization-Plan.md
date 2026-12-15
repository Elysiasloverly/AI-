# 帧率优化方案（2026-12-14）

> 前置诊断：[`Saved/Profiling/Diag`](../Saved/Profiling/Diag) 里的实测记录。
> **结论先说**：掉帧是 GPU 端，不是逻辑/GAS/AI/联机。下面按"改一行就能验证"→"改代码"→"改结构"排序。

---

## 0. 已测到的事实

| 项 | 数值 | 来源 |
|---|---|---|
| GPU 3D 引擎占用 | **99%**（compute 5%） | `Get-Counter '\GPU Engine(*)\Utilization Percentage'` |
| CPU 占用 | 12%（20 线程 ≈ 2.4 核） | 同上 + 进程 CPU 时间 |
| 1920×1080 下 | GPU 仍 99% | 同上 |
| 机器 | i5-14600KF / 32 GB / RX 6750 GRE 12 GB / 3440×1440 | WMI |
| 画质 | 所有 `sg.*` 组 = **3（Epic）** | `Saved/Config/WindowsEditor/GameUserSettings.ini` |
| `sg.ResolutionQuality` | **0 → `r.ScreenPercentage` 50** | `Engine/Config/BaseScalability.ini`（50/71/87/100/100） |

> ⚠️ 最后一条很关键：**即使按 50% 分辨率渲染，GPU 依然 99%**。
> 这说明瓶颈不太可能是"全屏后处理的像素数"，更可能是 **绘制次数 / 阴影 / 半透明 overdraw / 几何**。
> 这一点必须先验证，否则会优化错方向。

---

## 1. 第一步：不用改代码，10 分钟内取得对照数据

进游戏（**独立运行**，不要用 PIE），按 `~` 开控制台，**每次只改一项**，看 FPS 变化：

| # | 命令 | 变动的是什么 | 如果涨很多，说明 |
|---|---|---|---|
| 1 | `r.ScreenPercentage 70` | 渲染分辨率 | 像素填充（后处理/雾/半透明） |
| 2 | `r.VolumetricFog 0` | 体积雾 | 雾 |
| 3 | `r.ShadowQuality 0` | 阴影 | 动态阴影（灯笼/角色投影） |
| 4 | `r.EffectsQuality 0` | Niagara 粒子 | 弹幕/特效 |
| 5 | `r.PostProcessAAQuality 0` + 设置里关后处理 | AA / 后处理 | 全屏后处理 |
| 6 | `r.TranslucencyVolume 0`（或 `ShowFlag.Translucency 0`） | 半透明 | overdraw |

**判据**：单项让 FPS 提升 >20% 的，就是主因，后面优先动它。

> 补充：`stat unit` 看 `Frame / Game / Draw / GPU` 四列；`stat GPU` 能直接给出逐 pass 毫秒（Development 构建可用）。这两个数比 FPS 更有价值。

---

## 2. 第二步：零风险止血（不改工程）

目标：展台/自己玩能先跑顺。

1. **画质档位 3 → 2 或 1**
   游戏内 设置 → 画质，走的是 `ARogueHUD::ApplyGraphicsSettings` → `SetOverallScalabilityLevel`（`RogueHUD.Settings.cpp:312`）。
   一轮把 Shadow/PostProcess/Effects 同时降下来，是最省事的一刀。
2. **分辨率**：3440×1440 → 2560×1080；或保持窗口但 `r.ScreenPercentage 75`。
3. **画质默认值下调**：如果展台机器就是这台，把 `DA_PlayerBalance`/设置默认档改成 2，别指望玩家自己调。

预期（这类半吊子 3D 项目常见情况）：**+40%~90%**。具体等第 1 步的对照数据。

---

## 3. 第三步：代码侧优化（按 ROI 排序）

### 3.1 卡通后处理：先测再动 —— `M_BattleCel`
- 位置：`Source/ai/Private/World/RogueSceneSubsystem.Lighting.cpp:109-114` 每张战斗图挂 unbound `UPostProcessComponent`
- shader：`Tools/Presentation/BattleCel.hlsl:159-177`，对 `Stencil / Depth / CustomDepth` 多次 `SceneTextureLookup`，含 `[unroll] for(index<4)` 邻域 + 光晕二次采样
- **改法 A（低风险）**：把采样循环 4 → 2，光晕半径减半；描边宽度参数暴露成材质参数，低画质时关掉光晕分支
- **改法 B（中风险）**：后处理只在 `PPI_PostProcessInput0` 上做，砍掉 CustomDepth 依赖（改法见 3.2）
- **改法 C**：低画质档直接不挂这个 blendable（代码里按 quality level 判断），视觉损失可控
- 预期：如果它是主因，**-3~6 ms**

### 3.2 Custom Depth 的真实成本
- `r.CustomDepth=3` 只让 `SetRenderCustomDepth(true)` 的网格进 custom pass，而 `MarkBattleMeshes` 只标玩家/敌人（`Lighting.cpp:172`）
- 所以**实际成本不高**（几十个网格 + 两张全屏 32bit 缓冲）
- ⚠️ 上一版诊断里"全场景多一遍深度"的说法是错的，这里更正
- 要省的话：只在需要描边的相机下开 `r.CustomDepth=1`，或改用材质内置描边

### 3.3 体积雾
- `Config/DefaultEngine.ini:163-164`：`GridSizeZ=64`、`GridPixelSize=16`
- 64 层是偏高的。**改 32**，或按地图关掉（项目本身已有 `MI_Mist_*` / `Art_EdgeMist_*` 薄雾片做氛围）
- 预期：**-1~3 ms**；夜图差异最明显

### 3.4 半透明 overdraw（最可能是隐形大头）
- 弹幕：`RogueEnemyBulletSubsystem` 合批，但每颗弹仍是半透明面片；一波 40+ 敌人 × 齐射，同屏上千片不奇怪
- 薄雾：`Art_EdgeMist_*` 每图 3 片，**全屏级面积的半透明**
- 改法：
  1. 薄雾片改 `TranslucencySortPolicy`、缩小覆盖面积、降到 2 片
  2. 弹体在低画质档换不带辉光的材质，或缩小尺寸
  3. 用 `r.TranslucencyLightingVolumeDim` 降光照体积（前置条件是透明光照开启）
- 预期：**-2~8 ms**（这条最吃经验，建议先统计同屏弹体数）

### 3.5 敌人堆叠（同时是玩法问题）
- 实机截图里 **37 只怪叠在玩家脚下**：重叠精灵 + 37 个血条 UMG
- 改法：敌人之间加最小间距/RVO 避让；血条只画最近的 N 个（或屏外剔除）
- 收益不确定但顺手，**顺带修掉"围成一坨"的手感问题**

### 3.6 UMG 血条数量
- 每只敌人一个 `WBP_EnemyHealthBar`；40 只 = 40 个 widget，每帧 SetPosition/SetPercent
- 改法：加距离/遮挡剔除与数量上限（`RogueHUD` 已有整体刷新节流，但 widget 数量没上限）

### 3.7 终局图 `Battle_SkyMirror`
- `RogueSkyMirror.cpp:168` 每帧一次 `CaptureScene()`（768×432，关后处理/雾/阴影）
- 只影响第 100 波那张图；可改**隔帧**或**只在有角色移动时**捕获
- 预期：仅该图 **-1~2 ms**

---

## 4. 怎么验证（别靠体感）

1. 固定场景：`Battle_Forest_Day`，第 10 波，固定站位
2. 每个改动前后各跑 3 次，记 `stat unit` 的 `GPU` 与 `Frame` 两列
3. 画质回归：改完截一张同机位图，和 [Expo/Screenshots](../Expo/Screenshots) 里的对照
4. 记录写回本文件"§5 实测记录"

---

## 5. 实测记录（待填）

| 日期 | 改动 | Frame(ms) | GPU(ms) | FPS | 备注 |
|---|---|---|---|---|---|
| | 基线（Epic 3440×1440） | | | | |
| | | | | | |

---

## 6. 建议的执行顺序

1. **今天**：跑 §1 的 6 条对照，把主因钉死（10 分钟）
2. **今天**：按 §2 止血，确认可玩性（10 分钟）
3. **下一步**：按实测主因挑 1~2 项做（§3.3 雾 / §3.4 半透明 / §3.1 后处理），每项独立提交
4. **展前**：把画质默认档定成实测最稳的一档

> 原则：**一次只改一项，改完立刻测**。这个项目渲染层改动集中在最近 3 个提交里（`6e9aab8` 重做特效、`1c8db6e`/`60cfae3` 优化场景），回退成本低，必要时可以拿 `6e9aab8^` 做对照基线。

---

# 附：零画质损失路线（不动任何画面设置）

> 目标：**帧率涨，截图前后对比看不出差别**。
> 不能用：降分辨率、降 ScreenPercentage、关雾、降阴影质量、关粒子、后处理半分辨率。
> 能用：看不见的不画、一样的画更少的提交、一样的画少算几遍、等效更便宜的表达。

## A. 看不见的不画（最稳，零观感风险）

| 项 | 现状 | 做法 | 位置 |
|---|---|---|---|
| 屏幕外敌人不跑动画 | 40 只怪每帧全量更新骨骼 | `VisibilityBasedAnimTickOption = OnlyTickPoseWhenRendered` | 敌人蓝图类默认值 / `ARogueEnemy` 构造 |
| 屏幕外血条 | 每个存活敌人一个 `WBP_EnemyHealthBar`，20Hz 刷新，**不判断是否在屏内** | 加视口矩形/遮挡判断，屏外直接 `Collapsed` | `RogueHUD.CombatFeedback.cpp:302` `UpdateEnemyHealthBarWidgets` |
| 场景装饰距离剔除 | **已做**：`RogueSceneDetail` 用 ISM + `SetCullDistances(6500,9000)` | 把同样的 `SetCullDistances` 推广到地图里导入的单独 `StaticMeshActor`（花草/碎石/远处建筑件） | `RogueSceneDetail.cpp:9` 是现成范例 |
| 小物件投影 | 大部分特效已 `SetCastShadow(false)`，但场景静态件仍投影 | 给"不足 1 米、且在地面贴图里"的装饰件关投影 —— 视觉几乎不可辨 | 地图资产 / ISM 组件 |

> 这一类的收益完全取决于"屏幕外有多少东西"。俯视角视野窄、敌人从四面八方来，**屏外数量通常很多**，所以这条通常是白拿的大头。

## B. 一样的画面，更少的提交（draw call）

| 项 | 现状 | 做法 |
|---|---|---|
| 敌人由多组件拼成 | 每只敌人 = 身体 + 扫帚/配饰 + 特效挂点，40 只 ⇒ 上百次 draw | 合并同材质的子网格；或把静态配饰烘进主网格 |
| 导入场景是独立 StaticMeshActor | `FourMaps/` 里四张导入场景（单个环境网格 97–109 MB），地图里大量独立物件 | 选中 → Merge Actors / 转 ISM（**几何不变、材质不变，观感零变化**） |
| 材质实例碎片 | 同基材质开出大量 MI | 合并成少量实例 + 参数化，减少 PSO 切换 |

> 判据：控制台 `stat RHI` 看 `DrawPrimitive calls`。俯视角一屏几百到一千是正常，破两千就值得合批。

## C. 一样的画面，少算几遍

| 项 | 现状 | 做法 | 观感影响 |
|---|---|---|---|
| 天空镜面反射 | `ARogueSkyMirror::Tick` **每帧** `CaptureScene()`（768×432） | 角色不动、Boss 不动时跳过捕获；或 3 帧一次 | 静止时**完全一致**；运动时最多 1 帧延迟，肉眼不可辨 |
| 动态阴影 casters | 全动态光照（`r.AllowStaticLighting=False`），CSM 每帧重画所有投影物 | 把"永远不动"的物件排除出动态阴影，用贴花补回接触阴影 | 需要逐图核对，属于"接近无损"而非严格无损 |
| 半透明 overdraw | 每图 3 片 `Art_EdgeMist_*` 薄雾 + 每敌人一块接触阴影面片 | 薄雾片收到画面边缘（本来设计就是边缘薄雾）；接触阴影改贴花/实例化 | 边缘薄雾这样反而更贴合设计意图 |

## D. 等效更便宜的表达

| 项 | 现状 | 做法 |
|---|---|---|
| 敌人脚下接触阴影 | 每敌人一块半透明面片 | 改 `Decal`（延迟贴花）或 ISM 合批；数量 40 时收益明显 |
| 飘字 | Canvas + UMG 两套 | 统一走 Canvas 缓存（项目已有 Canvas 飘字路径） |

## E. 明确属于"有画质损失"的，不进这条路线

降 `r.ScreenPercentage` / 关体积雾 / 降 `r.ShadowQuality` / 关 `r.EffectsQuality` / 后处理半分辨率 / 降 LOD 偏置。
这些是 §2、§3 的"必要时"手段，和本附录分开记，别混着做——否则出了问题分不清是谁的锅。

## F. 怎么在不改画质的前提下先定位

1. **`ProfileGPU`**：游戏里按 `~` 输入，一次性把逐 pass 耗时写进 log（**不改任何设置**，抓一帧）。log 里搜 `GPU Profile`。
2. **`stat RHI`**：看 `DrawPrimitive calls`、`RT transitions`、`PSO sets`。
3. **`stat GPU`**：实时看各 pass 毫秒。
4. 三项都拿不到再考虑 Unreal Insights 抓 3 秒。

> 顺序建议：先看 `stat RHI` 的 draw call，再看 `ProfileGPU` 的 pass 排名。
> **draw call 高 → 走 B；某个 pass 特别高 → 对着它走 C；两者都不高但帧率仍低 → 大概率是半透明 overdraw，走 C/D。**
