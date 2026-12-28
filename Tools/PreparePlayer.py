"""用 Blender 的 --disable-autoexec 参数打开原工程，不要覆盖原文件。"""
import bpy as b
from mathutils import Vector as V
from pathlib import Path
from collections import defaultdict
out=Path(__file__).resolve().parents[1]/'Saved/PlayerImport'
out.mkdir(exist_ok=True)
for key in ['Body','FaceAcc','Head']:
    img=b.data.images['T_JadeTowelGloss_'+key+'_CL.png']
    (out/(key+'.png')).write_bytes(img.packed_file.data)

# 为游戏单独建立绑定姿势，关节保留原蒙皮权重。
src=b.data.objects['_Armature'].data.bones
points={'Root':V((0,0,.114)), 'Hips':V((0,0,1.09)), 'Spine':V((0,0,1.30)), 'Head':src['head'].head_local.copy()}
parents=dict(Hips='Root',Spine='Hips',Head='Spine')
transforms={}
for side,s in [('R_',-1),('L_',1)]:
    hip,knee,foot,shoulder,elbow,wrist=[src[side+k].head_local.copy() for k in ('ThighBend','Shin','Foot','ShldrBend','ForearmBend','Hand')]
    # 用两段式 IK 让双手握住握把和护木，肘部朝外下方。
    grip=V((-.15,-.265,1.425) if s<0 else (-.125,-.407,1.45))
    axis=grip-shoulder
    a,c,d=(elbow-shoulder).length,(wrist-elbow).length,axis.length
    axis.normalize()
    pole=V((s*.55,0,-1))
    along=(a*a-c*c+d*d)/(2*d)
    joint=shoulder+axis*along+(pole-axis*pole.dot(axis)).normalized()*max(0,a*a-along**2)**.5
    for name,pivot,start,end in [('Upper',shoulder,elbow-shoulder,joint-shoulder),('Lower',joint,wrist-elbow,grip-joint),('Hand',grip,wrist-elbow,V((0,-1,.05)))]:
        transforms[side+name]=(pivot,start.rotation_difference(end),dict(Upper=shoulder,Lower=elbow,Hand=wrist)[name])
    for name,loc,par in [('Thigh',hip,'Hips'),('Shin',knee,side+'Thigh'),('Foot',foot,side+'Shin'),('Upper',shoulder,'Spine'),('Lower',joint,side+'Upper'),('Hand',grip,side+'Lower'),('Tail',V((.16*s,.07,1.86)),'Spine')]:
        points[side+name]=loc
        parents[side+name]=par

def map_group(n,pos):
    if n.startswith('dyn_ponytail'): return ('L_' if pos.x>0 else 'R_')+'Tail'
    if n[:2] in ('L_','R_'):
        for tag,key in [('Thigh','Thigh'),('Shin','Shin'),('Foot','Foot'),('Toe','Foot'),('Heel','Foot'),('Shldr','Upper'),('Forearm','Lower'),('Hand','Hand'),('Carpal','Hand'),('Thumb','Hand'),('Ring','Hand'),('Index','Hand'),('Pinky','Hand'),('Mid','Hand')]:
            if tag in n: return n[:2]+key
    if pos.z>1.70:return 'Head'
    return 'Spine' if pos.z>1.30 else 'Hips'

verts=[]; faces=[]; uv=[]; slots=[]; weights=[]
for name in ['Body','Face','Headset_01','Hair_01','Boots','Shirt','Tie','Skirt','Strap','Shorts','Sleeves']:
    o=b.data.objects[name]
    mesh=o.data
    index={}
    for poly in mesh.polygons:
        mat=mesh.materials[poly.material_index].name
        if mat=='Outline':continue
        z=poly.center.z
        # 移除衣物遮住的身体表面，保留肩、手、颈和大腿。
        if name=='Body' and (z<.84 or (.97<z<1.54 and abs(poly.center.x)<.153) or (.21<abs(poly.center.x)<.455 and z<1.48)):continue
        slot=('Head' if mat=='Head_R' or name=='Face' else 'Skin') if name in ('Body','Face') else ('FaceAcc' if name in ('Headset_01','Hair_01') else 'Body')
        face=[]
        for vi in poly.vertices:
            if vi not in index:
                v=mesh.vertices[vi]; p=o.matrix_world@v.co
                if name=='Body' and .78<p.z<.93:
                    # 把靴口内侧的小腿略微收窄，避免穿模。
                    center=V((.12 if p.x>0 else -.12,0,p.z))
                    p=p.lerp(center,min(.26,max(0,(.93-p.z)*3.4)))
                w=defaultdict(float)
                for g in v.groups:
                    n=o.vertex_groups[g.group].name
                    if n in src and src[n].use_deform:w[map_group(n,p)]+=g.weight
                if name in ('Face','Headset_01'):w={'Head':1}
                if name in ('Skirt','Strap') or (name=='Shirt' and p.z<1.18):
                    f=max(0,min(.86,(1.16-p.z)*4))
                    l=max(0,min(1,.5+6*p.x))
                    w={'Hips':1-f,'L_Thigh':l*f,'R_Thigh':(1-l)*f}
                if not sum(w.values()):w={map_group('',p):1}
                w={k:x/sum(w.values()) for k,x in w.items() if x>0}
                q=V((0,0,0))
                for k,x in w.items():
                    if k in transforms:
                        base,r,old=transforms[k]
                        q+=(base+r@(p-old))*x
                    else:q+=p*x
                index[vi]=len(verts);verts.append(q.copy());weights.append(w)
            face.append(index[vi])
        faces.append(face);slots.append(slot)
        uv.extend(tuple(mesh.uv_layers.active.data[i].uv) for i in poly.loop_indices)

b.ops.wm.read_factory_settings(use_empty=True)
sc=b.context.scene
sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
cm=lambda v:(v-V((0,0,.114)))*93
data=b.data.armatures.new('PlayerRig')
rig=b.data.objects.new('Armature',data)
sc.collection.objects.link(rig);b.context.view_layer.objects.active=rig
rig.select_set(True);b.ops.object.mode_set(mode='EDIT')
for k,v in points.items():
    bone=data.edit_bones.new(k);bone.head=cm(v);bone.tail=bone.head+V((0,3,0))
    if k in parents:bone.parent=data.edit_bones[parents[k]]
b.ops.object.mode_set(mode='OBJECT')
geo=b.data.meshes.new('Player')
geo.from_pydata([cm(v) for v in verts],[],faces)
geo.uv_layers.new().data.foreach_set('uv',[x for pair in uv for x in pair])
keys=['Body','Head','FaceAcc','Skin']
for k in keys:geo.materials.append(b.data.materials.new(k))
for poly,k in zip(geo.polygons,slots):poly.material_index=keys.index(k);poly.use_smooth=True
obj=b.data.objects.new('Player',geo);sc.collection.objects.link(obj)
obj.parent=rig;obj.modifiers.new('Skin','ARMATURE').object=rig
groups={k:obj.vertex_groups.new(name=k) for k in points}
for i,w in enumerate(weights):
    for k,x in w.items():groups[k].add([i],x,'REPLACE')
obj.select_set(True)
b.ops.export_scene.fbx(filepath=str(out/'Player.fbx'),use_selection=True,add_leaf_bones=False,bake_anim=False,apply_scale_options='FBX_SCALE_UNITS')
print('PLAYER',len(verts),len(faces))
