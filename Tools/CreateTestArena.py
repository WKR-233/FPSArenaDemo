"""Rebuild /Game/Maps/TestArena from imported assets in the full UE editor."""
import unreal as u

LEVEL = "/Game/Maps/TestArena"
world = u.EditorLoadingAndSavingUtils.new_blank_map(False)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
V = u.Vector
R = u.Rotator
cache = {}


def actor(cls, name, position, yaw=0):
    a = actors.spawn_actor_from_class(cls, V(*position), R(yaw=yaw))
    a.set_actor_label(name)
    return a


def module(kind, position, size, yaw=0, label=None):
    if kind not in cache:
        cache[kind] = u.load_asset("/Game/Art/Environments/SM_" + kind)
    mesh = cache[kind]
    box = mesh.get_bounding_box()
    extent = box.max - box.min
    scale = V(size[0]/extent.x, size[1]/extent.y, size[2]/extent.z)
    a = actor(u.StaticMeshActor, label or kind, (position[0],position[1],position[2]-box.min.z*scale.z), yaw)
    comp = a.static_mesh_component
    comp.set_static_mesh(mesh)
    comp.set_collision_profile_name("BlockAll")
    a.set_actor_scale3d(scale)
    return a


# West-east sightline through the transfer yard. The perimeter aisles stay clear.
for ix in range(10):
    for iy in range(8):
        x, y = (ix-4.5)*500, (iy-3.5)*500
        kind = "floor_panel" if iy in (0,7) else "floor"
        floor = module(kind,(x,y,-25),(500,500,25),label="Deck")
        floor.tags = ["ArenaFloor"]

# Inset inspection strips break up the concrete and mark the two service aisles.
for x in (-1720, -640, 640, 1720):
    for y in (-1310, 1310):
        module("floor_panel",(x,y,-12),(430,122,14),label="Inspection plate")

for side in (-1,1):
    for i in range(10):
        x = (i-4.5)*500
        yaw = 0 if side==1 else 180
        module("wall_pillar" if i%3==0 else "wall",(x,side*2010,-12),(500,135,470),yaw)
        if i%3==1:
            module("wall_window_shutters",(x,side*1932,180),(292,38,164),yaw)
    for i in range(8):
        y=(i-3.5)*500
        yaw = 90 if side==-1 else -90
        module("wall_pillar" if i in (1,3,4,6) else "wall",(side*2510,y,-12),(500,148,500),yaw)
    module("door_double_closed",(side*2415,0,0),(535,72,320),yaw)
    for y in (-1380,1380):
        module("structure",(side*3170,y,-60),(670,400,1020),30*side)
        module("pipe_end_colored",(side*3170,y,955),(235,235,420))
        module("structure",(side*3100,y*0.52,-40),(340,330,790))
    for x in (-1160,1160):
        module("structure",(x,side*2520,0),(720,340,690))
        module("rail",(x,side*2480,680),(660,50,120))
    for x in (-840,830):
        module("crate_wide",(x,side*740,0),(168,335,139),side*12)
        module("container",(x-155,side*920,0),(116,116,130))
    module("skip",(side*280,side*390,0),(355,178,119),side*8)
    module("container_tall",(side*420,side*462,0),(115,115,198))
    module("rail",(side*1230,side*310,0),(322,43,100),90)
    module("computer_system",(side*1730,side*1410,0),(253,105,151),side*90)
    module("container_wide",(side*1560,side*1180,0),(140,140,153))
    module("display_wall_wide",(side*2390,side*670,110),(236,72,140),yaw)
    module("pipe_end_colored",(side*2160,-side*1655,0),(162,162,269))
    module("container",(side*2000,-side*1710,0),(105,105,126))

def sign(text,pos,yaw,size):
    a=actor(u.TextRenderActor,text,pos,yaw)
    comp=a.get_component_by_class(u.TextRenderComponent)
    comp.set_text(text)
    comp.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    comp.set_world_size(size)
    comp.set_text_render_color(u.Color(230,240,255,255))
    comp.set_cast_shadow(False)

sign("TRANSFER   /   07",(2415,0,420),180,64)
sign("WEST   /   ARRIVALS",(-2415,0,420),0,57)
for side in (-1,1):
    sign("SERVICE    //    "+("A" if side==-1 else "B"), (0,side*1920,300),-side*90,50)

for y in (-180,180):
    actor(u.PlayerStart,"West entry",(-2020,y,99))
for i,(x,y) in enumerate([(1900,0),(1760,930),(1760,-930),(1040,1550),(1040,-1550)]):
    a=actor(u.TargetPoint,f"East reinforcement {i+1}",(x,y,99),180)
    a.tags=["EnemySpawn"]
nav=actor(u.NavMeshBoundsVolume,"Yard navigation",(0,0,160))
_, extent=nav.get_actor_bounds(False)
if min(extent.x,extent.y,extent.z)<1:
    raise RuntimeError(f"Navigation volume has no brush {extent}")
nav.set_actor_scale3d(V(2550/extent.x,2050/extent.y,480/extent.z))

sun=actor(u.DirectionalLight,"Late shift sun",(0,0,1300))
sun.set_actor_rotation(R(pitch=-49,yaw=32),False)
sun.light_component.set_mobility(u.ComponentMobility.MOVABLE)
sun.light_component.set_intensity(6.8)
sun.light_component.set_light_color(u.LinearColor(1,0.85,0.71,1))
actor(u.SkyAtmosphere,"Atmosphere",(0,0,0))
sky=actor(u.SkyLight,"Open yard skylight",(0,0,550)).light_component
sky.set_mobility(u.ComponentMobility.MOVABLE)
sky.set_intensity(1.6)
sky.set_editor_property("lower_hemisphere_is_black",False)
sky.recapture_sky()
fog=actor(u.ExponentialHeightFog,"Industrial haze",(0,0,-100)).get_component_by_class(u.ExponentialHeightFogComponent)
fog.set_fog_density(0.013)
fog.set_start_distance(2000)
for x,y,c in [(-1940,0,(0.23,0.65,1)),(500,640,(1,0.32,0.09)),(1700,-800,(1,0.42,0.12))]:
    light=actor(u.PointLight,"Service lamp",(x,y,205)).light_component
    light.set_mobility(u.ComponentMobility.MOVABLE)
    light.set_intensity(32)
    light.set_attenuation_radius(560)
    light.set_light_color(u.LinearColor(*c,1))
    light.set_cast_shadows(False)
pp=actor(u.PostProcessVolume,"Yard exposure",(0,0,0))
pp.set_editor_property("unbound", True)
settings=pp.get_editor_property("settings")
for key,value in [("auto_exposure_min_brightness",1.6),("auto_exposure_max_brightness",1.6),
                  ("auto_exposure_bias",0.0),("bloom_intensity",0.22),("vignette_intensity",0.15)]:
    settings.set_editor_property("override_"+key,True)
    settings.set_editor_property(key,value)
pp.set_editor_property("settings",settings)
u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(V(-2240,-1270,610), R(pitch=-13,yaw=26))
if not u.EditorLoadingAndSavingUtils.save_map(world,LEVEL):
    raise RuntimeError("Could not save TestArena")
# Opening the saved map initializes the editor navigation system for its real world.
world = u.EditorLoadingAndSavingUtils.load_map(LEVEL)
u.SystemLibrary.execute_console_command(world,"Arena.BakeNavigation")
for point in actors.get_all_level_actors():
    if isinstance(point, u.PlayerStart) or "EnemySpawn" in map(str, point.tags):
        pos = point.get_actor_location()
        hit = u.NavigationSystemV1.project_point_to_navigation(world,pos,None,None,V(48,48,180))
        assert hit and (pos-hit).length2d() < 50, point.get_actor_label()
assert u.EditorLoadingAndSavingUtils.save_current_level()
u.log("ARENA MAP SAVED")
