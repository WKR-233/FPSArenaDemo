"""读取 UE 5.6 的动画姿势。使用 VaultOver 时加上 -EnablePlugins=MoverExamples。"""
import unreal as u, json, os
key=os.getenv('ARENA_CLIP','Vault')
from pathlib import Path
out=Path(__file__).resolve().parents[1]/'Saved'
anim=u.load_asset('/Game/Characters/Mannequins/Anims/Rifle/MM_Rifle_'+key if key in ('Equip','Reload') else
                  '/MoverExamples/Characters/Mannequins/Animations/Manny/'+{'Vault':'VaultOver','Fall':'MM_Fall_Loop'}[key])
mesh=u.load_asset('/Game/Art/Player/SK_Player')
lib=u.AnimPoseExtensions
s=u.AnimPoseSpaces.WORLD
def read(pose, names):
    data={}
    for name in names:
        t=lib.get_bone_pose(pose,name,s)
        v,q=t.translation,t.rotation
        data[name]=[[v.x,v.y,v.z],[q.w,q.x,q.y,q.z]]
    return data
source=['root','pelvis','spine_03','spine_05','head']+[k+'_'+i for i in 'lr' for k in ['upperarm','lowerarm','hand','thigh','calf','foot']]
target=['Root','Hips','Spine','Head']+[i+'_'+k for i in 'LR' for k in ['Upper','Lower','Hand','Thigh','Shin','Foot']]
ref=read(lib.get_reference_pose(anim.get_editor_property('skeleton')),source)
dst=read(lib.get_reference_pose(mesh.skeleton),target)
n=round(anim.get_play_length()*30)
opts=u.AnimPoseEvaluationOptions()
frames=[read(lib.get_anim_pose_at_time(anim,j*anim.get_play_length()/n,opts),source) for j in range(n+1)]
(out/f'{key}Poses.json').write_text(json.dumps([ref,dst,frames]))
u.log('VAULT '+str(n))
u.log('VAULT '+str([k for k in dir(anim.get_editor_property('controller')) if 'bone' in k or 'frame' in k]))

