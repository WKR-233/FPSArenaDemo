"""用项目里的 Kenney 模型正交渲染透明背景的背包图标。"""
import bpy as b
from pathlib import Path
from mathutils import Vector
root=Path(__file__).resolve().parents[1]
out=root/'Saved/Case'
out.mkdir(exist_ok=True)
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
s.render.engine='CYCLES'
s.cycles.samples=6
s.cycles.use_denoising=True
s.render.film_transparent=True
s.world=b.data.worlds.new('Studio')
s.world.color=(.53,.59,.68)
b.ops.object.camera_add()
cam=s.camera=b.context.object
cam.data.type='ORTHO'
for xyz,power in [((2,-1,3),120),((-2,0,2),160),((2,2,-1),45)]:
    b.ops.object.light_add(type='AREA',location=xyz)
    lamp=b.context.object
    lamp.data.energy=power
    lamp.data.size=2
    lamp.rotation_euler=(-lamp.location).to_track_quat('-Z','Y').to_euler()
def part(size,loc,col):
    b.ops.mesh.primitive_cube_add(size=1,location=loc)
    o=b.context.object
    o.dimensions=size
    b.ops.object.transform_apply(location=False,rotation=False,scale=True)
    m=b.data.materials.new('paint')
    m.diffuse_color=(*col,1)
    o.data.materials.append(m)
    bevel=o.modifiers.new('round','BEVEL')
    bevel.width=min(size)*.13
    bevel.segments=4
for key,ratio in zip('pefbagx',[2.5,3.5,3,1.5,2,2,1]):
    if key=='x':
        part((.3,.72,.62),(0,0,0),(.48,.018,.012))
        part((.15,.3,.12),(0,0,.32),(.032,.04,.04))
        for w,h in [(.3,.09),(.09,.3)]:part((.02,w,h),(.154,0,0),(.95,.9,.78))
        for y in [-.27,.27]:part((.32,.049,.64),(0,y,0),(.055,.06,.06))
    else:
        b.ops.wm.obj_import(filepath=str(root/f'ThirdPartyAssets_Raw/blaster/Models/OBJ format/blaster-{key}.obj'))
        for m in b.context.object.data.materials:
            for node in m.node_tree.nodes:
                if node.type=='TEX_IMAGE':node.interpolation='Closest'
    objects=[o for o in s.objects if o.type=='MESH']
    pts=[o.matrix_world@Vector(v) for o in objects for v in o.bound_box]
    lo,hi=[Vector([op(p[i] for p in pts) for i in range(3)]) for op in (min,max)]
    center=(lo+hi)*.5
    cam.location=center+Vector((3,-.15,.48))
    cam.rotation_euler=(center-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.ortho_scale=max((hi-lo).y,((hi-lo).z+.12*(hi-lo).x)*ratio)*1.04
    s.render.resolution_x=int(160*ratio)
    s.render.resolution_y=160
    s.render.resolution_percentage=100
    s.render.filepath=str(out/(key+'.png'))
    b.ops.render.render(write_still=True)
    for o in objects:b.data.objects.remove(o,do_unlink=True)
