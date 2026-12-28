"""用 UE 5.6 的 -ExecutePythonScript 更新 TestArena 障碍布局。"""
import unreal as u

def build_course(actors):
    removed=0
    old={'crate_wide','container','skip','container_tall','rail','computer_system','container_wide','pipe_end_colored'}
    for a in actors.get_all_level_actors():
        pos=a.get_actor_location()
        if 'ParkourTest' in map(str,a.tags):
            actors.destroy_actor(a)
        elif isinstance(a,u.StaticMeshActor) and abs(pos.x)<2300 and abs(pos.y)<1850:
            mesh=a.static_mesh_component.static_mesh
            if mesh and mesh.get_name().removeprefix('SM_') in old:
                actors.destroy_actor(a)
                removed+=1
    cube=u.load_asset('/Engine/BasicShapes/Cube')
    mats=[u.load_asset('/Game/Art/Materials/MI_'+k) for k in ('Steel','Ally','Carbon','Enemy')]
    assert cube and all(mats)
    def place(cls,label,xyz):
        a=actors.spawn_actor_from_class(cls,u.Vector(*xyz),u.Rotator(yaw=180))
        a.set_actor_label(label)
        a.tags=['ParkourTest']
        a.set_folder_path('Parkour')
        return a
    def block(label,x,y,depth,width,height,color=0,base=0):
        a=place(u.StaticMeshActor,label,(x+depth/2,y,base+height/2))
        c=a.static_mesh_component
        c.set_static_mesh(cube)
        c.set_material(0,mats[color])
        c.set_collision_profile_name('BlockAll')
        a.set_actor_scale3d(u.Vector(depth/100,width/100,height/100))
    # 西侧入口朝 +X。墙面和顶面用同一个 Actor，方便检测边缘。
    block('Low mount',-1430,-665,310,410,80,1)
    block('Mid mount',-675,-665,360,410,135)
    block('High catch',-1150,650,380,520,230)
    block('Lateral traverse',460,530,320,1220,225,1)
    block('Ground vault',-1230,0,48,320,90,1)
    # 助跑平台末端放窄栏，后面留空，方便测试翻越后坠落。
    for i in range(10):
        block('Drop approach %02d'%i,-1480+i*46,1440,46,380,(i+1)*20,i%2)
    block('Drop runway',-1020,1440,610,380,200,2)
    block('Drop hurdle',-458,1440,48,380,85,3,200)
    # 双向楼梯每级高 18 厘米、深 48 厘米，顶部留一段平台。
    for i in range(10):
        block('Stair up %02d'%i,-1450+i*48,-1380,48,420,(i+1)*18,i%2)
        block('Stair down %02d'%i,-620+i*48,-1380,48,420,(10-i)*18,(i+1)%2)
    block('Landing',-970,-1380,350,420,180,0)
    u.log('COURSE removed %d old obstacles'%removed)

if __name__=='__main__':
    world=u.EditorLoadingAndSavingUtils.load_map('/Game/Maps/TestArena')
    assert world
    build_course(u.get_editor_subsystem(u.EditorActorSubsystem))
    u.SystemLibrary.execute_console_command(world,'Arena.BakeNavigation')
    assert u.EditorLoadingAndSavingUtils.save_current_level()
    u.log('COURSE saved')
