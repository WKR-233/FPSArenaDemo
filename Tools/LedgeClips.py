"""在 Blender 后台用重定向后的翻越轨迹生成原地攀爬动画。"""
import json
from math import sin,cos,pi,radians
from pathlib import Path
from mathutils import Quaternion,Vector
out=Path(__file__).resolve().parents[1]/'Saved'
vault,fall=[json.loads((out/(k+'Tracks.json')).read_text()) for k in ('Vault','Fall')]

def smooth(t):
    t=max(0,min(1,t))
    return t*t*(3-2*t)

def bake(name,n):
    result={k:[] for k in vault}
    for j in range(n+1):
        t=j/n
        phase=2*pi*t
        idle=sin(phase) if name=='Hang' else 0
        side=sin(phase) if name=='Shimmy' else 0
        bob=sin(2*phase) if name=='Shimmy' else 0
        pull=smooth(t/.55)*(1-smooth((t-.6)/.4)) if name=='PullUp' else 0
        hang=1-smooth((t-.12)/.78) if name=='PullUp' else 1
        reach=smooth(t/.55) if name=='Catch' else 1
        angles={'Hips':(0,side*5,side*8),'Spine':(-8+2*idle-33*pull,-side*9,-side*14),
                'Head':(13+16*pull,side*3,side*8)}
        for prefix,d in [('L_',1),('R_',-1)]:
            knee=hang*(64+9*d+side*d*13)+pull*(70+24*d)
            angles[prefix+'Thigh']=(knee*.68+pull*15,-d*17*hang,0)
            angles[prefix+'Shin']=(-knee,0,0)
            angles[prefix+'Foot']=(knee*.38,0,0)
            angles[prefix+'Upper']=((53 if d>0 else 65)*hang-14*pull+9*side*d,0,-26*hang if d>0 else 0)
            angles[prefix+'Lower']=(10*hang+24*pull-9*side*d,0,0)
        for k,keys in result.items():
            v=Vector(vault[k][0][0])
            q=Quaternion()
            for axis,a in zip(((1,0,0),(0,1,0),(0,0,1)),angles.get(k,())):
                q=Quaternion(axis,radians(a)) @ q
            if k=='Hips':
                v=Vector((side*5,5*hang+9*pull,90.77+idle*1.4+bob*2-15*pull))
            if name=='Catch':
                q=Quaternion(fall[k][round(12*t)][1]).slerp(q,reach)
            if name=='PullUp':
                # 保留翻越时的重心转移，减小单侧扭转。
                src=vault[k][round(9+t*24)]
                q=q.slerp(Quaternion(src[1]),pull*(.6 if 'Thigh' in k or 'Shin' in k else .35))
                if k=='Hips': v.z+=(src[0][2]-v.z)*.2*pull
            if keys:q.make_compatible(Quaternion(keys[-1][1]))
            keys.append([list(v),list(q)])
    (out/(name+'Tracks.json')).write_text(json.dumps(result))
for key,n in [('Catch',12),('Hang',72),('Shimmy',24),('PullUp',24)]:bake(key,n)
