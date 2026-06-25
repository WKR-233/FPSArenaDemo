import unreal

LEVEL_PATH = "/Game/Maps/TestArena"

def log(msg):
    unreal.log("[CreateTestArena] " + msg)

# 新建关卡
unreal.EditorLevelLibrary.new_level(LEVEL_PATH)
world = unreal.EditorLevelLibrary.get_editor_world()

# 加载基础 Cube 网格
cube_mesh = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube.Cube")
if cube_mesh is None:
    raise RuntimeError("无法加载 /Engine/BasicShapes/Cube.Cube")

# 创建地面 Cube
floor = unreal.EditorLevelLibrary.spawn_actor_from_class(
    unreal.StaticMeshActor,
    unreal.Vector(0, 0, 0),
    unreal.Rotator(0, 0, 0)
)
floor.set_actor_label("ArenaFloor")
floor.set_actor_scale3d(unreal.Vector(20, 20, 0.2))

mesh_comp = floor.static_mesh_component
mesh_comp.set_static_mesh(cube_mesh)
mesh_comp.set_collision_profile_name("BlockAll")

# 尝试启用可影响导航
try:
    mesh_comp.set_editor_property("can_ever_affect_navigation", True)
except Exception:
    pass

# 创建 NavMeshBoundsVolume
nav_volume = unreal.EditorLevelLibrary.spawn_actor_from_class(
    unreal.NavMeshBoundsVolume,
    unreal.Vector(0, 0, 100),
    unreal.Rotator(0, 0, 0)
)
nav_volume.set_actor_label("ArenaNavMeshBounds")
nav_volume.set_actor_scale3d(unreal.Vector(30, 30, 5))

# 创建 PlayerStart
player_start = unreal.EditorLevelLibrary.spawn_actor_from_class(
    unreal.PlayerStart,
    unreal.Vector(0, -600, 120),
    unreal.Rotator(0, 0, 0)
)
player_start.set_actor_label("ArenaPlayerStart")

# 创建几个敌人出生点：用普通 Empty Actor，Tag 为 EnemySpawn
spawn_locations = [
    unreal.Vector(600, 600, 120),
    unreal.Vector(-600, 600, 120),
    unreal.Vector(600, -600, 120),
    unreal.Vector(-600, -600, 120),
]

for index, loc in enumerate(spawn_locations):
    actor = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.Actor,
        loc,
        unreal.Rotator(0, 0, 0)
    )
    actor.set_actor_label(f"EnemySpawn_{index + 1}")
    actor.tags = [unreal.Name("EnemySpawn")]

# 保存关卡
unreal.EditorLoadingAndSavingUtils.save_current_level()

# 尝试执行导航重建命令
try:
    unreal.SystemLibrary.execute_console_command(world, "RebuildNavigation")
except Exception as exc:
    log("RebuildNavigation 控制台命令执行失败，可在编辑器里手动执行。")
    log(str(exc))

unreal.EditorLevelLibrary.editor_invalidate_viewports()
log("TestArena 创建完成：Cube 地面、NavMeshBoundsVolume、PlayerStart、EnemySpawn 已生成。")