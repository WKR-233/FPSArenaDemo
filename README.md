# 基于 UE5 的第三人称射击游戏

用 Unreal Engine 5.6.1 和 C++ 做的越肩射击游戏。可以单人闯关，也可以和队友在局域网里合作。两人共享击杀数，合计消灭 25 名敌人就算获胜。

![越肩射击](Docs/Screenshots/Combat.png)

| 攀爬高台 | 网格背包 |
| :---: | :---: |
| ![角色攀上高台](Docs/Screenshots/Parkour.png) | ![背包里的武器、弹药和医疗包](Docs/Screenshots/Inventory.png) |

## 怎么玩

在 `TestArena` 里选 `START GAME` 开始。第一波有 3 名敌人，之后每波多 1 名，最多 6 名。清完一波有 4 秒空当，可以捡补给、换弹或换个位置。阵亡后 3 秒重生。

想单独练跑酷，选 `PARKOUR TEST`。这个模式不刷敌人。正对障碍按空格，角色会根据高度和宽度翻过去、攀上平台或挂在边缘。挂住后可以左右移动，再按空格爬上去，按左 Ctrl 松手。

## 武器和背包

六把枪各用一种弹药，伤害、射速、弹匣容量和后坐力各不相同。切枪会保留余弹并中断换弹。右下角的 `19 / 120` 表示弹匣里有 19 发，背包里还剩 120 发备弹。

敌人死亡后可能掉落弹药或医疗包。背包有 13 × 8 格，同类弹药自动堆叠，每格最多装 3 个弹匣的量。没有空格时，能整盒并入现有弹堆的仍可拾取。医疗包最多带 5 个，每个恢复 40 点生命。

## 键鼠操作

| 按键 | 操作 |
| --- | --- |
| WASD / 鼠标 | 移动 / 转动视角 |
| 左键 / 右键 | 按住连射 / 按住瞄准 |
| 1–6 / R | 切枪 / 换弹，换弹时可移动 |
| 空格 / 左 Ctrl | 跳跃或攀爬 / 按住下蹲，悬挂时松手 |
| E | 短按捡起 2 米内最近的一件，长按半秒收集 4 米内无遮挡的物品 |
| B | 打开或关闭背包 |
| 背包内 | 拖动摆放，按 R 或右键旋转，双击装备武器或使用医疗包 |
| Esc / M | 暂停菜单 / 主菜单 |

## 局域网联机

主机选 `HOST LAN`。队友在 `JOIN LAN` 下输入主机的局域网 IPv4 地址，点 `JOIN`。同一台电脑开两个窗口测试时，地址填 `127.0.0.1`。获胜后任一玩家都可以选 `PLAY AGAIN`，不用重新连接。

## 技术栈

| 模块 | 实现 |
| --- | --- |
| [射击](Source/TPSArenaDemo/TPSArenaCharacter.cpp) | 肩视镜头确定瞄准点，服务器再检查枪口和目标之间的遮挡，避免隔墙命中。 |
| [跑酷](Source/TPSArenaDemo/ArenaTraversal.cpp) | 扩展 UE 的 CharacterMovement，用射线检测墙面和平台边缘，在 PhysCustom 里处理翻越、悬挂和横移。 |
| [角色动画](Source/TPSArenaDemo/ArenaPlayerAnim.cpp) | 用 Blender 和 Python 重定向骨骼动画。运行时分开混合上下半身动作，用 IK 调整攀爬时的手脚位置和上下楼时的落脚点。 |
| [敌人 AI](Source/TPSArenaDemo/EnemySquadManager.cpp) | 按距离、血量和视野选择目标，结合附近队友数量决定追击、包抄或撤退。移动使用 Recast 导航网格。 |
| [背包](Source/TPSArenaDemo/ArenaCase.h)与 [HUD](Source/TPSArenaDemo/ArenaScreenPaint.cpp) | 用 Slate 绘制界面。背包布局保存在本地，物品数量和装备状态由服务器同步。 |
| [联机](Source/TPSArenaDemo/TPSArenaGameInstance.cpp)与[对局规则](Source/TPSArenaDemo/TPSArenaGameMode.cpp) | 局域网采用监听服务器。客户端通过 RPC 发起操作，主机判定伤害、拾取和换弹，并通过属性复制同步对局状态。 |

## 本地运行

Windows 下需要 UE 5.6 和 Visual Studio 2022 的 C++ 游戏开发工具。引擎装在 `E:\offic\UE_5.6` 时，双击 `SetupProject.cmd` 即可编译并打开编辑器。装在其他位置时，在项目根目录打开 PowerShell，把下面的路径换成自己的引擎目录。

```powershell
$ue = 'D:\Epic Games\UE_5.6'
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\BuildEditor.ps1 -UnrealRoot $ue
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\OpenEditor.ps1 -UnrealRoot $ue
```

打开 `Content/Maps/TestArena.umap`，点击运行。

## 相关资料

[演示视频](https://pan.quark.cn/s/010fb8f04d07?pwd=AWuY)（提取码 `AWuY`）　[Android APK](https://pan.quark.cn/s/711aa5d5a765?pwd=F1rn)（提取码 `F1rn`）　[美术资产来源与许可](Docs/AssetCredits.md)
