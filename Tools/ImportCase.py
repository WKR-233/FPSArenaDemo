from pathlib import Path
import unreal as u
base=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
exec((base/'Tools/ImportArenaArt.py').read_text(encoding='utf-8-sig').split('def material(')[0])
opt=fbx(u.FBXImportType.FBXIT_STATIC_MESH)
for key in 'pefbagx':
    icon=imported(base/f'Saved/Case/{key}.png','Case','T_Case_'+key)
    icon.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
    icon.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
    icon.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    assets.save_loaded_asset(icon,False)
    if key in 'px':continue
    mesh=imported(raw/f'blaster/Models/FBX format/blaster-{key}.fbx','Weapons','SM_blaster_'+key,opt)
    mesh.set_material(0,assets.load_asset(root+'Materials/MI_blaster'))
    meshes.remove_collisions(mesh)
    assets.save_loaded_asset(mesh,False)
    u.log('CASE '+key+' '+str(mesh.get_bounding_box()))
