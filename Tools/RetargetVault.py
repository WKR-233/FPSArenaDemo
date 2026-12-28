import os
clip_name=os.getenv('ARENA_CLIP','Vault')
"""在 Blender 后台按 UE 组件空间重定向，再转到父骨骼空间。"""
import json
from pathlib import Path
from mathutils import Vector, Quaternion
out=Path(__file__).resolve().parents[1]/'Saved'
ref,dst,frames=json.loads((out/f'{clip_name}Poses.json').read_text())
mapping={'Hips':'pelvis','Spine':'spine_05','Head':'head'}
parents={'Hips':'Root','Spine':'Hips','Head':'Spine'}
child={}
for side in 'LR':
    for parent,chain,src in [('Spine',['Upper','Lower','Hand'],['upperarm','lowerarm','hand']),
                             ('Hips',['Thigh','Shin','Foot'],['thigh','calf','foot'])]:
        for key,source in zip(chain,src):
            name=side+'_'+key
            mapping[name]=source+'_'+side.lower()
            parents[name]=parent
            if parent.startswith(side+'_'): child[parent]=name
            parent=name
def pos(data,name): return Vector(data[name][0])
def rot(data,name): return Quaternion(data[name][1]).normalized()
tracks={name:[] for name in mapping}
for frame in frames:
    world={'Root':Quaternion()}
    for name,source in mapping.items():
        parent=parents[name]
        q=rot(frame,source) @ rot(ref,source).inverted() @ rot(dst,name)
        if clip_name in ('Equip','Reload') and name.endswith('_Hand'):
            # 角色绑定时已经持枪，手腕只取相对持枪姿势的旋转。
            q=rot(frame,source) @ rot(frames[-1],source).inverted() @ rot(dst,name)
        if name in child:
            # 按源骨骼的肢体方向校正持枪姿势。
            direction=pos(dst,child[name])-pos(dst,name)
            goal=pos(frame,mapping[child[name]])-pos(frame,source)
            q=(q@direction).rotation_difference(goal) @ q
        world[name]=q
        local=(world[parent].inverted() @ q).normalized()
        if tracks[name]: local.make_compatible(Quaternion(tracks[name][-1][1]))
        offset=rot(dst,parent).inverted() @ (pos(dst,name)-pos(dst,parent))
        if name=='Hips':
            # 保留身体下压，水平位移交给 CharacterMovement。
            offset.z *= (pos(frame,'pelvis').z-pos(frame,'root').z)/pos(ref,'pelvis').z
        tracks[name].append([list(offset),list(local)])
(out/f'{clip_name}Tracks.json').write_text(json.dumps(tracks))
