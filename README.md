# FPSArenaDemo

这是一个使用 Unreal Engine 5.6.1 构建的多人射击课程 Demo，基于 First Person 模板，以 C++ 实现双人局域网联机、战术 AI 和波次战斗。

工业竞技场使用 Kenney 的 CC0 模型替换场景道具和步枪，使用 Quaternius 的动画机甲呈现敌我角色，并使用 Poly Haven 贴图表现地面与金属墙面。作者、许可和资产重建步骤见 [美术资产说明](Docs/AssetCredits.md)。

四个纯英文界面使用 C++ Slate 实现。主菜单可输入局域网主机 IP，战斗 HUD 显示自身和队友血量，胜利界面列出双方战绩。任一玩家点击 `PLAY AGAIN` 即可在原连接内同步重开第 1 波。

## 项目功能

- 支持主菜单、暂停菜单，菜单可以用鼠标或触屏点击。
- 支持局域网 Listen Server 多人联机。
- 玩家可以移动、转视角、射击、受伤、死亡和重生。
- 多人模式下可以看到队友的青蓝色动画机甲和步枪。
- 敌人由服务器生成和控制，支持追击、攻击、死亡和计分。
- 敌人头顶显示血条和 AI 状态，方便演示战术 AI 行为。
- 支持波次刷怪，击败当前波次后进入下一波。
- 支持胜利结算，团队达到目标击杀数后显示胜利结果。
- 支持 Android APK 运行，手机端可以触控移动、转向和射击。

## 操作方式

### PC

- `WASD`：移动
- 鼠标移动：转动视角
- 鼠标左键：射击
- `Esc`：暂停或返回游戏。按住左 `Alt` 可释放鼠标，点击右上角 `PAUSE`。
- `M`：打开主菜单

### Android

- 左半屏拖动：移动
- 右半屏拖动：转动视角
- 右半屏点击：射击

## AI 设计说明

敌人 AI 不是简单追最近的玩家，而是根据玩家距离、血量、是否可见、附近敌人数量和自身血量进行评分选择行为。

当前敌人行为包括：

- `CHASE`：追击玩家
- `FLANK`：侧翼包抄
- `HOLD`：保持距离
- `FOCUS`：集火低血量玩家
- `RETREAT`：低血量撤退

本项目没有在 UE 中训练 PPO，而是参考强化学习中的状态、动作和奖励设计思想，把它迁移成游戏内的战术评分 AI，用于课程展示。

## 构建与运行

默认 UE 路径为 `E:\offic\UE_5.6`。在 PowerShell 中执行：

```powershell
Set-Location D:\FPSArenaDemo
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\BuildEditor.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\OpenEditor.ps1
```

如果 UE 安装路径不同，可以指定路径：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\BuildEditor.ps1 -UnrealRoot "D:\Epic Games\UE_5.6"
```

## 测试说明

单人测试时，打开 `/Game/Maps/TestArena`，在 Play 菜单设置 `Play Standalone` 和一个玩家。在主菜单按 `1` 或点击 `Start Game`。

- 确认主菜单可以开始游戏。
- 确认玩家可以移动、转向、射击。
- 确认敌人可以追击、攻击、死亡。
- 确认击杀后分数、波次和胜利结算正常显示。

双人 PIE 测试时，选择 `New Editor Window (PIE)`。

- PIE 设置 `Number of Players = 2`。
- Net Mode 选择 `Play As Listen Server`。
- 任意一个玩家开始游戏后，另一个玩家的主菜单也会自动关闭。
- 两个窗口中敌人位置、血量、AI 状态、击杀数和胜利结果应保持一致。
- 两台 PC 使用各自的 Standalone Game 实例时，主机选 `HOST LAN`。另一台在 `JOIN LAN` 下输入主机局域网 IPv4，按回车或点击 `JOIN`。默认值 `127.0.0.1` 用于本机连接。

结算时，任一玩家点击 `PLAY AGAIN` 或按 `1` 即可在同一连接内重新开始。运行 `Tools/TestArenaUI.ps1` 可复验单人和双人界面流程，并刷新 [四张实机截图](Docs/Screenshots/UI)。

[竞技场实机](Docs/Screenshots/01_TransferYard.png) · [队友与敌人](Docs/Screenshots/02_Contact.png) · [客户端视角](Docs/Screenshots/03_Wingman.png)

Android 测试：

- APK 可以正常安装并进入主菜单。
- 触屏菜单可以点击。
- 左半屏移动、右半屏转向和点击射击可以正常使用。

## 提交资料

- GitHub 仓库：https://github.com/WKR-233/FPSArenaDemo
- [最新演示视频（夸克网盘）](https://pan.quark.cn/s/010fb8f04d07?pwd=AWuY)，提取码 `AWuY`
- [Android APK（夸克网盘）](https://pan.quark.cn/s/711aa5d5a765?pwd=F1rn)，提取码 `F1rn`

## 主要目录

- `Source/`：C++ 源码
- `Config/`：项目配置
- `Content/`：地图和资源
- `Tools/`：构建和打开编辑器脚本
- `Docs/`：补充说明文档

## 说明

由于 APK 和演示视频体积较大，没有直接提交到 GitHub 仓库，而是放在网盘中。GitHub 仓库只保留工程源码、配置、地图资源和说明文件。
