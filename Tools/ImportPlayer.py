"""按项目的 FBX 设置把 PreparePlayer.py 的输出导入 UE 5.6。"""
from pathlib import Path
import unreal as u
base=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
helpers=(base/'Tools/ImportArenaArt.py').read_text(encoding='utf-8-sig')
exec(helpers.split('def instance(')[0])
src=base/'Saved/PlayerImport'
folder='Player'
opt=fbx(u.FBXImportType.FBXIT_SKELETAL_MESH)
opt.import_animations=False
opt.create_physics_asset=False
path=root+folder+'/SK_Player'
if assets.does_asset_exist(path):
    opt.skeleton=assets.load_asset(path).skeleton
    task=u.AssetImportTask()
    task.filename,task.destination_path,task.destination_name=str(src/'Player.fbx'),root+folder,'SK_Player'
    task.automated=task.save=task.replace_existing=task.replace_existing_settings=True
    task.factory,task.options=u.FbxFactory(),opt
    tools.import_asset_tasks([task])
    assert task.imported_object_paths
    body=assets.load_asset(path)
else:
    body=imported(src/'Player.fbx',folder,'SK_Player',opt)
assets.save_loaded_asset(body.skeleton,only_if_is_dirty=False)
slots=body.materials
for i,s in enumerate(slots):
    k=str(s.material_slot_name)
    existing=root+folder+'/M_Player_'+k
    if assets.does_asset_exist(existing):
        s.material_interface=assets.load_asset(existing)
        slots[i]=s
        continue
    mat=material('M_Player_'+k,folder)

    mat.set_editor_property('two_sided',True)
    materials.set_material_usage(mat,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    if k=='Skin':
        color=node(mat,u.MaterialExpressionConstant3Vector,constant=u.LinearColor(0.96,0.73,0.60,1))
    else:
        t=imported(src/(k+'.png'),folder,'T_Player_'+k)
        color=node(mat,u.MaterialExpressionTextureSample,texture=t)
    output(color,'BASE_COLOR')
    glow=node(mat,u.MaterialExpressionMultiply,const_b=.24)
    link(color,'',glow,'A')
    output(glow,'EMISSIVE_COLOR')
    compile_mat(mat)
    s.material_interface=mat
    slots[i]=s
body.set_editor_property('materials',slots)
assets.save_loaded_asset(body,only_if_is_dirty=False)
u.log(f'PLAYER {body.get_bounds()} {[str(s.material_slot_name) for s in slots]}')
u.log('PLAYER gun '+str(assets.load_asset('/Game/Art/Weapons/SM_blaster_p').get_bounding_box()))
