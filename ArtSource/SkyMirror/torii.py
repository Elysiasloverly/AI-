"""Install just the two torii meshes, their shared paint and the Sky Mirror ring."""
from math import radians,cos,sin
from pathlib import Path
import unreal as u

lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
base=Path(__file__).resolve().parent
level='/Game/Map/Final/Battle_SkyMirror'
dest='/Game/GameAssets/SkyMirror'
tag='SkyMirror.Torii'

# Bearing, distance in centimetres, overall scale, twist and vertical scale.
# Bring the nearer side gates forward and vary the skyline behind the large gate.
ring=[
    (0,17100,.279,-4,.94),(23,21600,.389,3,1.06),(47,16800,.263,-8,.86),
    (72,19200,.350,10,1.10),(98,17000,.324,-6,1.06),(124,20400,.352,6,.94),
    (150,22200,.378,-3,1.01),(180,27900,.423,0,.97),(209,20300,.337,3,1.02),
    (237,19400,.379,5,.98),(261,17900,.326,-8,1.13),(287,20100,.347,3,1.05),
    (312,16400,.251,-7,.96),(335,19300,.338,7,.93)]
def layout():
    yield 'TideTorii','MirrorGate_Central',(540,0,0),-12,(1.,1.,1.)
    for i,(a,r,s,twist,h) in enumerate(ring):
        yield 'ReefTorii',f'MirrorGate_Ring_{i+1:02d}',(r*cos(radians(a)),r*sin(radians(a)),0),a+twist,(s,s,s*h)

def save(asset):
    assert lib.save_loaded_asset(asset,only_if_is_dirty=False),asset.get_path_name()

def paint():
    name='M_TideTorii'
    key=dest+'/'+name
    if lib.does_asset_exist(key):
        mat=lib.load_asset(key)
        assert isinstance(mat,u.Material)
        edit.delete_all_material_expressions(mat)
    else:
        mat=tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    mat.set_editor_properties(dict(two_sided=True,shading_model=u.MaterialShadingModel.MSM_UNLIT))
    pins={'UV':u.MaterialExpressionTextureCoordinate,'Place':u.MaterialExpressionWorldPosition,
          'Eye':u.MaterialExpressionCameraPositionWS,'Face':u.MaterialExpressionPixelNormalWS}
    inputs=[]
    for key in pins:
        p=u.CustomInput()
        p.set_editor_property('input_name',key)
        inputs.append(p)
    node=edit.create_material_expression(mat,u.MaterialExpressionCustom,-320,40)
    node.set_editor_properties(dict(code=(base/'Torii.hlsl').read_text(encoding='utf-8'),
                                   inputs=inputs,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3))
    for i,(key,kind) in enumerate(pins.items()):
        pin=edit.create_material_expression(mat,kind,-730,i*185-240)
        assert edit.connect_material_expressions(pin,'',node,key)
    assert edit.connect_material_property(node,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(mat)
    save(mat)
    return mat

def mesh(name,mat,refresh):
    stem='SM_Season_'+name
    path=dest+'/'+stem+'/StaticMeshes/'+stem
    if refresh or not lib.does_asset_exist(path):
        job=u.AssetImportTask()
        job.set_editor_properties(dict(filename=str(base/(stem+'.glb')),destination_path=dest,
                                       automated=True,replace_existing=refresh,save=False))
        tools.import_asset_tasks([job])
        for obj in job.get_objects():
            if isinstance(obj,u.StaticMesh):
                assert obj.get_path_name().split('.')[0]==path,obj
                editor_mesh=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
                if editor_mesh.get_simple_collision_count(obj)>0:editor_mesh.remove_collisions(obj)
                obj.set_material(0,mat)
                save(obj)
    assert lib.does_asset_exist(path),path
    sm=lib.load_asset(path)
    assert isinstance(sm,u.StaticMesh)
    # Keep the full rope and paper strips even in the distant opening shot.
    # These two small meshes do not need Nanite's streamed clusters.
    editor_mesh=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    settings=editor_mesh.get_nanite_settings(sm)
    if settings.get_editor_property('enabled'):
        settings.set_editor_property('enabled',False)
        editor_mesh.set_nanite_settings(sm,settings,True)
        save(sm)
    assert not editor_mesh.get_nanite_settings(sm).get_editor_property('enabled')
    return sm

def existing():
    return sorted((a.get_name(),a.get_actor_location().to_tuple(),a.get_actor_rotation().to_tuple(),
                   a.get_actor_scale3d().to_tuple(),a.get_actor_enable_collision())
                  for a in actors.get_all_level_actors() if not a.actor_has_tag(tag))

def build(refresh=False):
    assert __debug__ and levels.load_level(level)
    assert editor.get_editor_world().get_path_name().startswith(level+'.')
    snapshot=existing()
    mat=paint()
    meshes={k:mesh(k,mat,refresh) for k in ('TideTorii','ReefTorii')}
    gates={a.get_actor_label():a for a in actors.get_all_level_actors() if a.actor_has_tag(tag)}
    for name,label,pos,yaw,scale in layout():
        rot=u.Rotator(pitch=0,yaw=yaw,roll=0)
        a=gates.get(label)
        if a is None:
            a=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(*pos),rot)
            a.set_actor_label(label)
            a.set_folder_path('SkyMirror/Torii')
            a.set_editor_property('tags',[tag])
        assert isinstance(a,u.StaticMeshActor)
        a.modify()
        a.set_actor_enable_collision(False)
        a.set_actor_location_and_rotation(u.Vector(*pos),rot,False,True)
        a.set_actor_scale3d(u.Vector(*scale))
        part=a.get_component_by_class(u.StaticMeshComponent)
        part.modify()
        part.set_static_mesh(meshes[name])
        part.set_material(0,mat)
        part.set_mobility(u.ComponentMobility.STATIC)
        part.set_collision_profile_name('NoCollision')
        part.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        part.set_editor_property('generate_overlap_events',False)
        part.set_cast_shadow(False)
        part.set_editor_property('can_ever_affect_navigation',False)
        part.set_editor_property('receives_decals',False)
    assert snapshot==existing()
    assert levels.save_current_level()
    assert levels.load_level(level) and snapshot==existing()
    gates=[a for a in actors.get_all_level_actors() if a.actor_has_tag(tag)]
    assert len(gates)==len(ring)+1
    for a in gates:
        part=a.get_component_by_class(u.StaticMeshComponent)
        assert not a.get_actor_enable_collision() and not part.get_editor_property('cast_shadow')
        assert part.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
        assert part.get_material(0)==mat
        assert abs(a.get_actor_bounds(False)[0].z-a.get_actor_bounds(False)[1].z)<1.
    u.log('MIRROR verified '+str(len(gates))+' torii on the lake; original actors unchanged')
