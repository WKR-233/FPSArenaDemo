# Behavior Tree / Blackboard 配置建议

代码中的 `AEnemyAIController` 已经可以不依赖行为树直接运行战术移动逻辑。若要在 UE 编辑器中补充可视化行为树，建议按以下方式配置。

## Blackboard Keys

| Key | Type | 来源 |
| --- | --- | --- |
| `TargetActor` | Object/Actor | `EnemyAIController::UpdateBlackboard` |
| `MoveLocation` | Vector | `EnemyAIController::UpdateBlackboard` |
| `TacticAction` | Enum/Byte | `EnemyAIController::UpdateBlackboard` |
| `DecisionScore` | Float | `EnemyAIController::UpdateBlackboard` |

## 行为树结构

推荐结构：

1. Selector
2. Sequence: `TargetActor IsSet`
3. Task: Move To `MoveLocation`
4. Task: Blueprint Attack 或等待 C++ `TryAttack`

如果只做课程演示，可以保留 C++ Tick 驱动，不创建行为树资源；答辩时说明代码已预留 Blackboard 输出接口。

## 地图要求

- 添加 `NavMeshBoundsVolume` 覆盖竞技场。
- 按 P 键确认绿色导航区域可见。
- 放置若干空 Actor，Tag 设置为 `EnemySpawn`。
- Project Settings 中确认默认 GameMode 是 `FPSArenaGameMode`。
