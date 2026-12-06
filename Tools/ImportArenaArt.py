"""Run using UnrealEditor-Cmd with -ExecutePythonScript and the full path to this file."""
from pathlib import Path
import unreal as u

raw = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "ThirdPartyAssets_Raw"
root = "/Game/Art/"
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
materials = u.MaterialEditingLibrary
meshes = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
u.SystemLibrary.execute_console_command(world, "Interchange.FeatureFlags.Import.FBX 0")


def imported(file, folder, name, options=None):
    path = root + folder + "/" + name
    if assets.does_asset_exist(path):
        existing = assets.load_asset(path)
        if name != "SK_Robot" or existing.skeleton:
            return existing
    task = u.AssetImportTask()
    task.filename, task.destination_path, task.destination_name = str(file), root + folder, name
    task.automated, task.save, task.replace_existing = True, True, True
    if options:
        task.factory, task.options = u.FbxFactory(), options
    tools.import_asset_tasks([task])
    result = assets.load_asset(path)
    if not result:
        raise RuntimeError(f"Import failed for {path}, returned {task.imported_object_paths}")
    return result


def fbx(kind):
    opt = u.FbxImportUI()
    opt.automated_import_should_detect_type = False
    opt.mesh_type_to_import = kind
    opt.import_as_skeletal = kind != u.FBXImportType.FBXIT_STATIC_MESH
    opt.import_materials = opt.import_textures = False
    opt.static_mesh_import_data.combine_meshes = True
    opt.static_mesh_import_data.auto_generate_collision = False
    return opt


def material(name, folder="Materials"):
    path = root + folder + "/" + name
    if assets.does_asset_exist(path):
        mat = assets.load_asset(path)
    else:
        mat = tools.create_asset(name, root + folder, u.Material, u.MaterialFactoryNew())
    return mat


def node(mat, cls, **properties):
    expr = materials.create_material_expression(mat, cls)
    for key, value in properties.items():
        expr.set_editor_property(key, value)
    return expr


def output(expr, prop, channel=""):
    assert materials.connect_material_property(expr, channel, getattr(u.MaterialProperty, "MP_" + prop)), prop


def link(src, chan, dest, pin):
    assert materials.connect_material_expressions(src, chan, dest, pin), (src, dest, pin)


def compile_mat(mat):
    materials.layout_material_expressions(mat)
    materials.recompile_material(mat)
    assets.save_loaded_asset(mat)


def instance(name, parent):
    path = root + "Materials/" + name
    mi = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        name, root + "Materials", u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    materials.set_material_instance_parent(mi, parent)
    return mi


def tex(file, name, mode="color"):
    t = imported(file, "Textures", name)
    if mode != "color":
        t.set_editor_property("srgb", False)
        t.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP if mode == "normal" else u.TextureCompressionSettings.TC_MASKS)
    assets.save_loaded_asset(t)
    return t


palette = {}
for kit in ("station", "blaster"):
    palette[kit] = tex(raw / kit / "Models/FBX format/Textures/colormap.png", "T_" + kit)
paint = material("M_CoatedMetal")
if materials.get_num_material_expressions(paint) == 0:
    color = node(paint, u.MaterialExpressionVectorParameter, parameter_name="Tint", default_value=u.LinearColor(1,1,1,1))
    atlas = node(paint, u.MaterialExpressionTextureSampleParameter2D, parameter_name="Atlas", texture=palette["station"])
    product = node(paint, u.MaterialExpressionMultiply)
    link(atlas, "RGB", product, "A")
    link(color, "", product, "B")
    output(product, "BASE_COLOR")
    output(node(paint, u.MaterialExpressionConstant, r=0.45), "METALLIC")
    output(node(paint, u.MaterialExpressionConstant, r=0.42), "ROUGHNESS")
    compile_mat(paint)
kit_materials = {}
for kit, tint in [("station",(0.54,0.62,0.73)), ("blaster",(0.55,0.78,0.82))]:
    mi = instance("MI_" + kit, paint)
    materials.set_material_instance_texture_parameter_value(mi, "Atlas", palette[kit])
    materials.set_material_instance_vector_parameter_value(mi, "Tint", u.LinearColor(*tint,1))
    assets.save_loaded_asset(mi)
    kit_materials[kit] = mi

armor = material("M_Armor")
if materials.get_num_material_expressions(armor) == 0:
    output(node(armor, u.MaterialExpressionVectorParameter, parameter_name="Tint", default_value=u.LinearColor(0.1,0.12,0.14,1)), "BASE_COLOR")
    output(node(armor, u.MaterialExpressionConstant, r=0.52), "METALLIC")
    output(node(armor, u.MaterialExpressionConstant, r=0.34), "ROUGHNESS")
    compile_mat(armor)
materials.set_material_usage(armor, u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
assets.save_loaded_asset(armor, only_if_is_dirty=False)
armor_mi = {}
for name, color in [("Enemy",(0.88,0.085,0.018)),("Ally",(0.015,0.58,0.83)),("Steel",(0.23,0.29,0.34)),("Carbon",(0.024,0.034,0.044))]:
    mi = instance("MI_" + name, armor)
    materials.set_material_instance_vector_parameter_value(mi, "Tint", u.LinearColor(*color,1))
    assets.save_loaded_asset(mi)
    armor_mi[name] = mi

glow = material("M_Pulse", "VFX")
if materials.get_num_material_expressions(glow) == 0:
    glow.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    output(node(glow, u.MaterialExpressionVectorParameter, parameter_name="Radiance", default_value=u.LinearColor(9,2.8,0.3,1)), "EMISSIVE_COLOR")
    compile_mat(glow)
materials.set_material_usage(glow, u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
assets.save_loaded_asset(glow, only_if_is_dirty=False)
flash = instance("MI_HitFlash", glow)
materials.set_material_instance_vector_parameter_value(flash, "Radiance", u.LinearColor(5.5,0.035,0.015,1))
assets.save_loaded_asset(flash)
concrete = material("M_Concrete")
if materials.get_num_material_expressions(concrete) == 0:
    # Planar XY coordinates tile every 2 metres independently of module scale and atlas UVs.
    position = node(concrete, u.MaterialExpressionWorldPosition)
    xy = node(concrete, u.MaterialExpressionComponentMask, r=True,g=True)
    link(position, "", xy, "")
    scale = node(concrete, u.MaterialExpressionMultiply, const_b=0.005)
    link(xy, "", scale, "A")
    for channel, mode, sampler in [("diff","color","COLOR"),("nor_dx","normal","NORMAL"),("arm","mask","MASKS")]:
        t = tex(raw / f"concrete_floor_02_{channel}_1k.jpg", "T_Concrete_" + channel, mode)
        sample = node(concrete, u.MaterialExpressionTextureSample, texture=t, sampler_type=getattr(u.MaterialSamplerType,"SAMPLERTYPE_"+sampler))
        link(scale, "", sample, "UVs")
        if channel == "arm":
            for component, prop in [("R","AMBIENT_OCCLUSION"),("G","ROUGHNESS"),("B","METALLIC")]:
                output(sample, prop, component)
        else:
            output(sample, "NORMAL" if mode == "normal" else "BASE_COLOR", "RGB")
    compile_mat(concrete)

wall = material("M_Bulkhead")
if materials.get_num_material_expressions(wall) == 0:
    position = node(wall, u.MaterialExpressionWorldPosition)
    horizontal = node(wall, u.MaterialExpressionDotProduct)
    direction = node(wall, u.MaterialExpressionConstant3Vector, constant=u.LinearColor(1,1,0,1))
    link(position, "", horizontal, "A")
    link(direction, "", horizontal, "B")
    height = node(wall, u.MaterialExpressionComponentMask, r=False,g=False,b=True,a=False)
    link(position, "", height, "")
    uv = node(wall, u.MaterialExpressionAppendVector)
    link(horizontal, "", uv, "A")
    link(height, "", uv, "B")
    scale = node(wall, u.MaterialExpressionMultiply, const_b=0.0035)
    link(uv, "", scale, "A")
    for channel,mode,sampler in [("diff","color","COLOR"),("nor_dx","normal","NORMAL"),("arm","mask","MASKS")]:
        texture = tex(raw / f"metal_plate_02_{channel}_1k.jpg", "T_Plate_" + channel, mode)
        sample = node(wall, u.MaterialExpressionTextureSample, texture=texture,
                      sampler_type=getattr(u.MaterialSamplerType,"SAMPLERTYPE_"+sampler))
        link(scale, "", sample, "UVs")
        if channel == "diff":
            finish = node(wall, u.MaterialExpressionMultiply)
            tint = node(wall, u.MaterialExpressionVectorParameter, parameter_name="SteelTint",
                        default_value=u.LinearColor(0.49,0.66,0.82,1))
            link(sample,"RGB",finish,"A")
            link(tint,"",finish,"B")
            paint_base = node(wall, u.MaterialExpressionConstant3Vector, constant=u.LinearColor(0.088,0.13,0.18,1))
            coated = node(wall, u.MaterialExpressionAdd)
            link(finish,"",coated,"A")
            link(paint_base,"",coated,"B")
            output(coated,"BASE_COLOR")
        elif channel == "arm":
            for component, prop in [("R","AMBIENT_OCCLUSION"),("G","ROUGHNESS")]:
                output(sample, prop, component)
            metal = node(wall, u.MaterialExpressionMultiply, const_b=0.42)
            link(sample,"B",metal,"A")
            output(metal,"METALLIC")
        else:
            output(sample,"NORMAL","RGB")
    compile_mat(wall)
wall_finish = instance("MI_Bulkhead",wall)
assets.save_loaded_asset(wall_finish)

static = fbx(u.FBXImportType.FBXIT_STATIC_MESH)
for kit, names in [("station", ["floor","floor-panel","wall","wall-window-shutters","wall-pillar","door-double-closed","rail","container","container-wide","container-tall","skip","structure","computer-system","pipe-end-colored","display-wall-wide"]),("blaster",["blaster-p","crate-wide","bullet-foam-tip"])]:
    for name in names:
        folder = "Weapons" if name == "blaster-p" else "VFX" if name == "bullet-foam-tip" else "Environments"
        mesh = imported(raw / kit / "Models/FBX format" / (name+".fbx"), folder, "SM_"+name.replace("-","_"), static)
        for i in range(len(mesh.static_materials)):
            finish = {"floor": concrete, "wall": wall_finish, "wall-pillar": wall_finish}.get(name,kit_materials[kit])
            mesh.set_material(i, finish)
        meshes.remove_collisions(mesh)
        if folder=="Environments":
            assert meshes.add_simple_collisions(mesh,u.ScriptCollisionShapeType.NDOP18) >= 0
            mesh.set_editor_property("lod_group","SmallProp" if name.startswith("container") else "LevelArchitecture")
        assets.save_loaded_asset(mesh)
        u.log(f"BOUNDS {name} {mesh.get_bounding_box()}")

opt = fbx(u.FBXImportType.FBXIT_SKELETAL_MESH)
opt.import_animations = False
opt.create_physics_asset = False
body = imported(raw / "Prepared/SK_Robot.fbx","Characters","SK_Robot",opt)
assert body.skeleton
assets.save_loaded_asset(body.skeleton, only_if_is_dirty=False)
slots = body.materials
for index, slot in enumerate(slots):
    src = str(slot.material_slot_name).lower()
    slot.material_interface = armor_mi["Enemy" if src == "main" else "Carbon" if src == "black" else "Steel"]
    slots[index] = slot
body.set_editor_property("materials",slots)
assets.save_loaded_asset(body)
u.log(f"ROBOT {body.get_bounds()} slots {[str(s.material_slot_name) for s in slots]}")
for name in ("Idle","Running","Punch","Death"):
    opt = fbx(u.FBXImportType.FBXIT_ANIMATION)
    opt.import_mesh = False
    opt.import_animations = True
    opt.skeleton = body.skeleton
    clip = imported(raw / f"Prepared/A_{name}.fbx","Characters","A_"+name,opt)
    assert clip.get_play_length() > 0.1
u.log("ARENA ART IMPORT COMPLETE")
