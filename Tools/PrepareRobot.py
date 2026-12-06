"""Bake RobotExpressive to a centimetre rig with one root and unit bone scales."""
from pathlib import Path
import bpy
from mathutils import Matrix, Vector

raw = Path(__file__).resolve().parents[1] / "ThirdPartyAssets_Raw"
out = raw / "Prepared"
out.mkdir(exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
bpy.ops.import_scene.gltf(filepath=str(raw / "Robot.glb"))
source = next(o for o in scene.objects if o.type == "ARMATURE")
meshes = [o for o in source.children if o.type == "MESH"]
clips = {name:bpy.data.actions[name] for name in ("Idle","Running","Punch","Death")}
for track in source.animation_data.nla_tracks:
    track.mute = True

# The GLB stores its armature scaled by 100. Bake its evaluated world pose,
# including its rigid bone-parented shell, before encoding UE's centimetres.
scene.unit_settings.system = "METRIC"
scene.unit_settings.scale_length = 0.01
cm = 46.0

def select_clip(action):
    source.animation_data.action = action
    for slot in action.slots:
        if slot.target_id_type == "OBJECT" and "RobotArmature" in slot.identifier:
            source.animation_data.action_slot = slot
            break
    scene.frame_set(int(action.frame_range[0]))

def pose_matrices():
    result = {}
    for bone in source.pose.bones:
        world = source.matrix_world @ bone.matrix
        result[bone.name] = Matrix.LocRotScale(world.translation*cm, world.to_quaternion(), Vector((1,1,1)))
    return result

select_clip(clips["Idle"])
bind = pose_matrices()
data = bpy.data.armatures.new("ArenaRig")
rig = bpy.data.objects.new("ArenaRig",data)
scene.collection.objects.link(rig)
bpy.context.view_layer.objects.active = rig
rig.select_set(True)
bpy.ops.object.mode_set(mode="EDIT")
for src in source.data.bones:
    dst = data.edit_bones.new(src.name)
    dst.head = bind[src.name].translation
    dst.tail = dst.head + bind[src.name].to_quaternion() @ Vector((0,3,0))
    dst.align_roll(bind[src.name].to_quaternion() @ Vector((0,0,1)))
    if src.parent:
        dst.parent = data.edit_bones[src.parent.name]
bpy.ops.object.mode_set(mode="OBJECT")

depsgraph=bpy.context.evaluated_depsgraph_get()
parts=[]
for src in meshes:
    evaluated=src.evaluated_get(depsgraph)
    geo=bpy.data.meshes.new_from_object(evaluated, preserve_all_data_layers=True, depsgraph=depsgraph)
    geo.transform(Matrix.Scale(cm,4) @ evaluated.matrix_world)
    part=bpy.data.objects.new("Shell_"+src.name,geo)
    scene.collection.objects.link(part)
    # Evaluated hand meshes retain finger weights. Rigid plates each follow one joint.
    if src.parent_type=="BONE":
        group=part.vertex_groups.new(name=src.parent_bone)
        group.add(list(range(len(geo.vertices))),1,"REPLACE")
    else:
        for group in src.vertex_groups:
            part.vertex_groups.new(name=group.name)
    parts.append(part)
bpy.ops.object.select_all(action="DESELECT")
for part in parts:
    part.select_set(True)
bpy.context.view_layer.objects.active=parts[0]
bpy.ops.object.join()
body=bpy.context.object
body.name="RobotShell"
body.parent=rig
body.modifiers.new("Skin","ARMATURE").object=rig
rig.select_set(True)
settings=dict(use_selection=True,object_types={"ARMATURE","MESH"},add_leaf_bones=False,
              bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,apply_scale_options="FBX_SCALE_UNITS")
bpy.ops.export_scene.fbx(filepath=str(out/"SK_Robot.fbx"),bake_anim=False,**settings)
rig.animation_data_create()
for name,src_action in clips.items():
    select_clip(src_action)
    action=bpy.data.actions.new("Arena_"+name)
    rig.animation_data.action=action
    scene.frame_start,scene.frame_end=map(int,src_action.frame_range)
    previous={}
    for frame in range(scene.frame_start,scene.frame_end+1):
        scene.frame_set(frame)
        current=pose_matrices()
        for bone in rig.pose.bones:
            parent=bone.parent
            local=current[bone.name]
            rest=bone.bone.matrix_local
            if parent:
                local=current[parent.name].inverted() @ local
                rest=parent.bone.matrix_local.inverted() @ rest
            basis=rest.inverted() @ local
            bone.location=basis.translation
            rotation=basis.to_quaternion()
            if bone.name in previous:
                rotation.make_compatible(previous[bone.name])
            previous[bone.name]=rotation.copy()
            bone.rotation_quaternion=rotation
            bone.keyframe_insert(data_path="location",frame=frame)
            bone.keyframe_insert(data_path="rotation_quaternion",frame=frame)
    scene.frame_set(scene.frame_start)
    bpy.ops.export_scene.fbx(filepath=str(out/("A_"+name+".fbx")),bake_anim=True,bake_anim_simplify_factor=0,**settings)
