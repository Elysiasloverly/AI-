# 打包说明

主菜单为 `/Game/Map/MainMenu`。常规昼夜地图与最终决战地图由 `Config/DefaultGame.ini` 中的 `MapsToCook` 统一列出。

## 常用命令（Windows / Shipping / 精简包）

```bat
"C:\Program Files\Epic Games\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun ^
  -project="F:\AI_WorkSpeace\baka\Baka.uproject" ^
  -noP4 -platform=Win64 -clientconfig=Shipping ^
  -build -cook -stage -pak -iostore -compressed ^
  -nodebuginfo -noprereqs ^
  -archive -archivedirectory="F:\AI_WorkSpeace\baka\Packaged\Baka_Demo_Win64" ^
  -unattended -utf8output

```

下方的地图清单说明适用于完整战斗流程。命令未覆盖 `MapsToCook`，避免只带入旧版两张战斗地图。

- `-nodebuginfo` 用于排除调试符号。
- `-noprereqs`：不带安装前置组件；

- `-iostore -compressed`：IoStore + Oodle 压缩。

## 核对打包清单

检查 `Config/DefaultGame.ini` 的 `[/Script/UnrealEd.ProjectPackagingSettings]`。

- `MapsToCook` 应包含主菜单、五组昼夜图和最终决战图，共 12 张。仅保存在 Content 目录中的测试图不会自动成为正式关卡。
- `DirectoriesToAlwaysCook` 覆盖输入、音频、核心配置、玩家与永久成长、光照，以及菜单和 HUD。新增按路径加载的资源时核对其引用关系和 Cook 目录。
- 用正式入口验证主菜单、大厅、战斗 HUD 与选卡，检查普通昼夜切换及第 100 波专属地图加载。

## Shipping 日志

Shipping 包不写日志文件（`-log -abslog=` 也不产生文件），所以打包后的运行问题优先靠  
**资产是否进包** + 编辑器内复现来判断。需要看日志时用 Development 配置打包。

## 验证包 vs 正式发布包

新构建输出到 `Packaged/Baka_Demo_Win64`，是**精简验证包**（旧验证包仍叫 `Packaged/AI_Demo_Win64`），用于快速验证玩法与体积；  
对外发布还应补上这些：

| 项     | 验证包（当前）               | 正式发布包                                                           |
| ----- | --------------------- | --------------------------------------------------------------- |
| 编译配置  | Shipping              | Shipping + `-distribution`（开启发行期检查、关闭开发期旁路）                     |
| 调试符号  | `-nodebuginfo`，无 pdb  | 游戏目录不含 pdb，但**单独归档 pdb** 用于崩溃定位                                 |
| 崩溃报告  | 无 `CrashReportClient` | 加 `-crashreporter`，便于收集崩溃转储                                     |
| 运行库前置 | `-noprereqs`          | 加 `-prereqs`（VC++/DX 安装器，干净机器可直接跑）                              |
| 版本信息 | 读取 `Config/DefaultGame.ini` 的 `ProjectVersion` | 发布前核对版本、公司、描述和图标 |
| 签名    | 未签名                   | 代码签名（可选，减少 SmartScreen 拦截）                                      |
| 分发形式  | 绿色文件夹                 | 绿色 zip 或安装器（Inno Setup / NSIS）                                  |
| 地图范围 | 主菜单、昼夜池与天空之境 | 逐张核对 Cook 清单及实际切图 |

正式包命令示例（在验证包参数基础上替换）：

```bat
BuildCookRun ... -clientconfig=Shipping ^
  -distribution -prereqs -crashreporter ^
  -nodebuginfo ^
  -archive -archivedirectory="...\Packaged\Release"
```

生成后把 `Binaries/Win64/*.pdb` 单独拷到版本目录存档，游戏目录里不要带。

## 分发给别人：解压即玩

Shipping 包默认依赖系统安装的 VC++ 运行库，干净机器会报缺 DLL。做法是把运行库  
**应用本地化**（放在 exe 同目录，Windows 会优先加载，无需安装）：

```bat
:: 1) 复制 VC++ 运行库到 exe 同目录（路径按本机 VS 版本调整）
copy "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Redist\MSVC\14.51.36231\x64\Microsoft.VC145.CRT\*.dll" ^
     "Packaged\Baka_Demo_Win64\Baka\Binaries\Win64\"

:: 2) 打包 zip（store 模式，pak 已压缩，再压没有收益且更慢）
tar --options "zip:compression=store" -a -c -f "Packaged\Baka_Demo_Windows.zip" ^
    -C "Packaged" "Baka_Demo_Win64"
```

> 每次重新打包后需要重做第 1 步（复制运行库），再压缩。  
> 包里已自带 XAudio2、DirectML、Aftermath、EOS SDK 等引擎侧 DLL，无需额外安装。
