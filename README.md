# FPSArenaDemo

基于 Unreal Engine 5.6.1 的双人局域网 FPS。主机负责敌人生成、伤害判定和波次推进，双方共享团队击杀数。达到 25 次击杀后，任一玩家都可以在当前连接中重开。

## 核心代码

| 从这里读 | 主要实现 |
| --- | --- |
| [玩家角色](Source/FPSArenaDemo/FPSArenaCharacter.cpp) | 开火请求、服务端命中判定与受伤处理 |
| [局域网入口](Source/FPSArenaDemo/FPSArenaGameInstance.cpp) | 创建监听主机、按 IP 加入对局 |
| [对局规则](Source/FPSArenaDemo/FPSArenaGameMode.cpp) · [同步状态](Source/FPSArenaDemo/FPSArenaGameState.cpp) | 刷怪、计分、重生与双人原地重开 |
| [敌人控制器](Source/FPSArenaDemo/EnemyAIController.cpp) · [小队管理](Source/FPSArenaDemo/EnemySquadManager.cpp) | 敌人移动与小队战术选择 |
| [Slate 界面](Source/FPSArenaDemo/SArenaScreen.cpp) · [战斗 HUD](Source/FPSArenaDemo/ArenaScreenPaint.cpp) | 菜单交互、队友血量、敌人头顶标签与命中反馈 |

## 本地运行

在 Windows 项目根目录执行以下命令。引擎默认安装于 `E:\offic\UE_5.6`，两个脚本均支持通过 `-UnrealRoot` 指定其他位置。

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\BuildEditor.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\OpenEditor.ps1
```

运行 `TestArena` 后，主机选择 `HOST LAN`，队友在 `JOIN LAN` 输入主机的局域网 IPv4 地址。同机双窗口可用 `127.0.0.1`。

[演示视频](https://pan.quark.cn/s/010fb8f04d07?pwd=AWuY)（提取码 `AWuY`） · [Android APK](https://pan.quark.cn/s/711aa5d5a765?pwd=F1rn)（提取码 `F1rn`） · [美术资产来源与许可](Docs/AssetCredits.md)
