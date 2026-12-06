# TestArena 美术资产来源

下表列出可玩竞技场使用的外部美术原件。下载脚本把源包、作者调色板、原始 GLB 和纹理保存在 `ThirdPartyAssets_Raw/`。UE 运行使用 `Content/Art/` 内的已导入资产。下列原件均采用 [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/)。

| 原件与作者 | 在工程中的使用 | 来源与许可 |
| --- | --- | --- |
| Space Station Kit · Kenney | `floor`、`floor-panel` 为地面与侧翼检修带。`wall`、`wall-pillar`、`wall-window-shutters`、`door-double-closed` 为围墙、百叶窗和闸门。`rail`、`skip`、`container`、`container-wide`、`container-tall` 为矮掩体和罐体。`computer-system`、`display-wall-wide`、`pipe-end-colored` 为工作站、壁挂终端和管道设施。`structure`、栏杆及管件同样用于外围架构。使用包内调色板。 | [作者下载页与 CC0 声明](https://kenney.nl/assets/space-station-kit) |
| Blaster Kit 2.1 · Kenney | `blaster-p` 同时用于第一人称与队友的第三人称步枪。`crate-wide` 为中场及侧翼军械箱。`bullet-foam-tip` 使用发光着色，供瞬时枪口、曳光与命中火花复用。使用包内调色板。 | [作者下载页与 CC0 声明](https://kenney.nl/assets/blaster-kit) |
| RobotExpressive · Tomás Laulhé（Quaternius），Don McCurdy 整理 | 敌我共用 `SK_Robot` 与原始 Idle、Running、Punch、Death 动画。导出时把刚性挂件转成对应骨骼的顶点权重。红橙与青蓝护甲区分阵营，手部保留原蒙皮。 | [Quaternius 原作](https://quaternius.com/packs/animatedrobot.html) · [three.js r180 原件及许可](https://github.com/mrdoob/three.js/tree/r180/examples/models/gltf/RobotExpressive) |
| Concrete Floor 02 · Rob Tuytel / Poly Haven | 中央通道使用 1K 漫反射、DirectX 法线及 ARM 合并贴图。R、G、B 分别驱动环境遮蔽、粗糙度、金属度，按 2 米周期采样。 | [纹理下载页](https://polyhaven.com/a/concrete_floor_02) · [CC0 声明](https://polyhaven.com/license) |
| Metal Plate 02 · Poly Haven | 近景围墙和立柱使用 1K 金属板基色、DirectX 法线及 ARM，通过世界坐标在垂直墙面平铺。 | [纹理下载页](https://polyhaven.com/a/metal_plate_02) · [CC0 声明](https://polyhaven.com/license) |

外围结构沿用下载的空间站模型。天空和薄雾由 UE 的 SkyAtmosphere、SkyLight 与 ExponentialHeightFog 生成。铭牌文字、灯光布置、材质参数和关卡布局为本次工程制作。

## 从原件重建

1. 在仓库根目录运行 `python Tools/DownloadArenaArt.py`。Kenney 的下载链接由官方免登录端点按次签发。
2. 使用 Blender 4.4 运行 `blender -b --python-exit-code 1 --python Tools/PrepareRobot.py`。
3. 使用 UE 5.6.1 的 `UnrealEditor-Cmd.exe`，先传入本项目的绝对路径，再传入 `-ExecutePythonScript=D:/FPSArenaDemo/Tools/ImportArenaArt.py -unattended -d3d11 -RenderOffscreen`。
4. 同样运行 `Tools/CreateTestArena.py` 重建关卡。该脚本会替换 `/Game/Maps/TestArena`。正常运行游戏只需现成的地图和 uasset。
