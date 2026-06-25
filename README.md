# FPSArenaDemo

UE5 First Person 多人射击课程 Demo。项目基于 C++ 实现局域网 Listen Server 多人联机、服务器权威射击判定、波次刷怪、敌人战术 AI、HUD 反馈、胜利结算，以及 Android APK 触控操作支持。

## 当前功能

- 主菜单和暂停菜单：进入游戏先显示主菜单，支持键盘数字键和鼠标/触屏点击。游戏中可按 `Esc` 暂停，也可点击 HUD 上的 `Pause`。
- 多人联机：支持局域网 Listen Server。任意一名玩家点击开始后，服务器同步比赛开始状态，其他玩家的主菜单会自动关闭并进入同一局。
- 玩家角色：第一人称移动、视角旋转、射击、生命值、死亡与重生；多人联机时其他玩家会显示蓝绿色第三人称简易模型，方便判断队友位置。
- 服务器权威战斗：客户端请求开火，服务器根据当前玩家视角进行命中检测、伤害结算、击杀计分和胜利判定。
- 敌人系统：服务器生成敌人，敌人复制移动、血量、死亡结果和 AI 状态。
- 敌人 HUD：敌人头顶持续显示血条和 AI 状态文字，使用屏幕 HUD 投影绘制，不受场景背光影响。
- 命中反馈：准星、命中标记、击杀文字、受伤红屏、左下角玩家血条、波次信息、团队击杀数和胜利结算 HUD。
- 波次刷怪：清完当前波次后自动进入下一波，敌人数量逐步增加。
- 运行时竞技场：GameMode 开局生成更大的地面和 NavMeshBoundsVolume，减少手动摆关卡依赖。
- Android 操作：左半屏拖动移动，右半屏拖动转视角，右半屏点击射击；同时启用 UE 默认移动端虚拟摇杆映射。

## 操作方式

### PC

- `WASD`：移动
- 鼠标移动：转动视角
- 鼠标左键：射击
- `Esc`：暂停/返回游戏
- `M`：打开主菜单
- 菜单中可用鼠标点击，也可按数字键选择

### Android

- 左半屏拖动：移动人物
- 右半屏拖动：转动视角
- 右半屏点击：射击
- 点击菜单按钮：开始游戏、暂停、返回游戏等

## 核心类

| 类 | 作用 |
| --- | --- |
| `AFPSArenaCharacter` | 玩家角色，负责移动、射击、生命值、死亡、重生、玩家模型和命中反馈。 |
| `AFPSArenaPlayerController` | 玩家控制器，负责主菜单/暂停菜单输入、鼠标点击、触屏控制、联机开始状态同步。 |
| `AFPSArenaPlayerState` | 复制玩家分数、击杀数和死亡数。 |
| `AEnemyCharacter` | 敌人角色，负责血量、攻击、死亡、受击反馈、头顶状态文字。 |
| `AEnemyAIController` | 敌人控制器，执行服务器 AI 决策、移动、追击和攻击。 |
| `AEnemySquadManager` | 战术评分系统，负责目标选择、包抄点、撤退点、低血量集火等 AI 决策。 |
| `AFPSArenaGameMode` | 服务器规则、波次刷怪、玩家重生、胜利判定、运行时竞技场生成。 |
| `AFPSArenaGameState` | 复制比赛开始状态、波次、团队击杀数、目标击杀数和胜利结果。 |
| `AFPSArenaHUD` | 绘制准星、命中反馈、菜单、血条、敌人头顶 HUD、波次和胜利结算。 |

## 战斗数值

- 玩家生命值：`100`
- 敌人单次攻击伤害：`20`
- 玩家可承受敌人约 `5` 次攻击
- 敌人生命值：`70`
- 玩家每枪对敌人造成敌人最大生命值的 `1/2` 伤害，即当前为 `35`
- 当前普通敌人通常 `2` 枪击杀

## 战术 AI 与 PPO 思想迁移

本项目不在 UE 主工程中训练 PPO，避免训练环境、模型部署和 APK 打包复杂度过高。AI 设计借鉴 PPO 实验中的状态、动作和奖励思想，并迁移为游戏内可解释的战术评分系统。

| PPO 概念 | 本 Demo 中的对应设计 |
| --- | --- |
| 状态空间 | 敌人与玩家距离、玩家血量、玩家分数、是否可见、目标附近敌人数量、自身血量。 |
| 动作空间 | 追击、包抄、保持距离、集火低血量玩家、低血量撤退。 |
| 奖励思想 | 接近合理作战距离、看见目标、攻击低血量或高威胁玩家加分；扎堆、无视野、低血量硬冲扣分。 |

演示重点：多个敌人不会全部挤向同一路径，而是会出现正面追击、侧翼包抄、集火低血量玩家、低血量撤退等差异化行为。敌人头顶的 AI 状态文字用于答辩展示决策过程。

> 说明：当前版本以 C++ `AEnemySquadManager` 战术评分和 `AEnemyAIController` 执行为主，保留了 Behavior Tree/Blackboard 接入点。若课程要求必须展示行为树资源，可在 UE 编辑器中补充简单 BT/BB 资源，并让 `AEnemyAIController::BehaviorTreeAsset` 指向该资源。

## 构建与运行

默认 UE 路径为 `E:\offic\UE_5.3`。如果 UE 安装路径不同，运行脚本时传入 `-UnrealRoot`。

```powershell
Set-Location D:\FPSArenaDemo
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\BuildEditor.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\OpenEditor.ps1
```

如果 UE 不在默认路径：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\BuildEditor.ps1 -UnrealRoot "D:\Epic Games\UE_5.3"
```

如果外部构建提示 Live Coding 正在运行，请关闭 Unreal Editor 和游戏窗口后重新构建，或在编辑器中按 `Ctrl + Alt + F11` 使用 Live Coding 编译。

## 编辑器测试清单

1. 关闭 Unreal Editor 后执行完整编译。
2. 打开工程和 `/Game/Maps/TestArena`。
3. 点击 Play，确认开局显示主菜单。
4. 点击 `Start Game` 或按 `1`，确认菜单关闭并开始刷怪。
5. 检查玩家移动、视角旋转、左键射击、命中标记和击杀提示。
6. 检查敌人头顶血条和 AI 状态文字是否持续可见。
7. 检查敌人能追击、包抄、靠近后攻击玩家。
8. 清完一波后确认下一波出现。
9. 达到目标团队击杀数后确认胜利结算 HUD 显示。

## 多人联机测试

PIE 推荐设置：

- `Number of Players`: 2
- `Net Mode`: Play As Listen Server

需要检查：

- Host 和 Client 开局都显示主菜单。
- 任意一个窗口点击 `Start Game` 后，另一窗口主菜单也会自动关闭并进入游戏。
- 双方都能看到队友第三人称模型。
- Host 和 Client 看到一致的敌人位置、血量、AI 状态和波次。
- 客户端射击由服务器判定，不能本地伪造击杀或分数。
- 团队击杀数、胜利状态、玩家死亡和重生在双方同步。

局域网测试：

- Host 使用菜单中的 `Host LAN Game`
- Client 使用菜单中的 Join，或在代码中将 `JoinByIp` 的 IP 改为主机局域网 IP，例如 `192.168.1.10`

## Android APK 测试

重新打包 APK 后建议在真机上检查：

1. APK 能安装并进入主菜单。
2. 菜单按钮可以触屏点击。
3. 左半屏拖动能移动人物。
4. 右半屏拖动能转动视角。
5. 右半屏点击能发射子弹。
6. 敌人血条、AI 状态、玩家血量和波次 HUD 在手机屏幕上可读。
7. 单人模式能完成至少一波战斗。

若 APK 体积较大，建议上传到 GitHub Release 或网盘，并在提交说明中提供下载链接。

## 提交资料链接

当前本地提交资料：

- Android APK：`D:\FPSArenaDemo\Android_ASTC\FPSArenaDemo-arm64.apk`
- 演示视频：`D:\咩播\视频演示.mp4`

由于 APK 和视频体积较大，不建议直接提交到 Git 仓库。建议上传到 GitHub Release、网盘或学校提交平台，然后将下面链接替换为正式链接：

- GitHub 仓库：https://github.com/WKR-233/FPSArenaDemo
- Android APK 与演示视频下载链接：https://pan.quark.cn/s/711aa5d5a765?pwd=F1rn
- 提取码：`F1rn`

## 仍可继续优化

- 使用真实敌人/玩家模型、动画和音效替代当前基础几何体。
- 给 `AFPSArenaHUD::KillSound` 挂接实际击杀音效资源。
- 用 UMG Widget 替换当前 Canvas HUD 菜单，支持输入 IP、按钮悬停和更好的移动端布局。
- 补充正式 Behavior Tree/Blackboard 资源，用于课堂展示“行为树稳定执行 + C++ 战术评分辅助决策”的结构。
- 增加伤害数字、敌人死亡特效、玩家受击方向提示。
- 对 Android 横屏 UI 做进一步适配，避免不同分辨率下按钮过小。

## 提交清单

- GitHub 仓库包含：`Source/`、`Config/`、`Content/`、`Tools/`、`FPSArenaDemo.uproject`、`README.md`。
- 不提交：`Binaries/`、`Intermediate/`、`Saved/`、`DerivedDataCache/`、`.localappdata/`、本地打包输出目录。
- APK 放在 GitHub Release 或网盘，并在 README 或提交说明中提供链接。
- 演示视频展示：主菜单、单人战斗、波次刷怪、敌人战术状态、击杀计分、胜利结算、双人同步、Android 触控操作。
