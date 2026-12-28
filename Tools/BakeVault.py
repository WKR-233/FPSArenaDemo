"""烘焙原地动画，游戏运行时只需生成的角色动画资源。"""
import unreal as u, json, os
key=os.getenv('ARENA_CLIP','Vault')
from pathlib import Path
for key in key.split(','):
    tracks=json.loads((Path(__file__).resolve().parents[1]/f'Saved/{key}Tracks.json').read_text())
    folder='/Game/Art/Player'
    skeleton=u.load_asset(folder+'/SK_Player').skeleton
    factory=u.AnimSequenceFactory()
    factory.set_editor_property('target_skeleton',skeleton)
    path=folder+'/A_Player'+key
    clip=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset('A_Player'+key,folder,u.AnimSequence,factory)
    ctrl=clip.get_editor_property('controller')
    ctrl.open_bracket('Retarget '+key)
    try:
        ctrl.remove_all_bone_tracks()
        ctrl.set_frame_rate(u.FrameRate(30,1))
        ctrl.set_number_of_frames(u.FrameNumber(len(tracks['Hips'])-1))
        for name,keys in tracks.items():
            ctrl.add_bone_curve(name)
            p=[u.Vector(*v) for v,q in keys]
            r=[u.Quat(q[1],q[2],q[3],q[0]) for v,q in keys]
            assert ctrl.set_bone_track_keys(name,p,r,[u.Vector(1,1,1)]*len(p)),name
    finally:
        ctrl.close_bracket()
    assert u.EditorAssetLibrary.save_loaded_asset(clip,False)
    u.log('VAULT saved '+str(clip.get_play_length()))
