"""Author only /Game/Map/Final/Battle_SkyMirror and its lake, sky and gates. Run build() in UE."""
import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
src=root/'ArtSource/SkyMirror'
package='/Game/Map/Final/Battle_SkyMirror'
dest='/Game/GameAssets/SkyMirror'
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary

def cloud_field():
    # The opening looks across the entire lake from frame one. Keep the
    # high-detail cloud data ready without pinning the other maps' texture.
    path=dest+'/T_MirrorCloudFields'
    created=not lib.does_asset_exist(path)
    if created:
        field=lib.duplicate_asset('/Game/GameAssets/HanamiStudy/T_HanamiCloudFields',path)
    else:
        field=lib.load_asset(path)
    assert isinstance(field,u.Texture2D)
    if created or not field.get_editor_property('never_stream'):
        field.set_editor_property('never_stream',True)
        assert lib.save_loaded_asset(field,only_if_is_dirty=False)
    return field

def paint(water):
    name='M_MirrorLake' if water else 'M_EveningClouds'
    path=dest+'/'+name
    if lib.does_asset_exist(path):
        mat=lib.load_asset(path)
        assert isinstance(mat,u.Material)
        edit.delete_all_material_expressions(mat)
    else:
        mat=u.AssetToolsHelpers.get_asset_tools().create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    mat.set_editor_properties(dict(two_sided=not water,shading_model=u.MaterialShadingModel.MSM_UNLIT,is_sky=not water))
    field=cloud_field()
    sampler=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    sources={}
    def add(pin,cls,**props):
        n=edit.create_material_expression(mat,cls,-850,-380+len(sources)*212)
        if props:n.set_editor_properties(props)
        sources[pin]=n
    add('Clock',u.MaterialExpressionTime)
    add('Field',u.MaterialExpressionTextureObject,texture=field,sampler_type=sampler)
    sky=(src/'Evening.hlsl').read_text(encoding='utf8')
    if water:
        add('Place',u.MaterialExpressionWorldPosition)
        add('Portraits',u.MaterialExpressionTextureObjectParameter,parameter_name='Portraits',texture=field,sampler_type=sampler)
        add('CaptureOn',u.MaterialExpressionScalarParameter,parameter_name='CaptureOn',default_value=0.)
        for i in range(5):
            key='Wake'+str(i)
            add(key,u.MaterialExpressionVectorParameter,parameter_name=key,default_value=u.LinearColor(0.,0.,0.,1.))
        code=(src/'Lake.hlsl').read_text(encoding='utf8').replace('// SKY',sky)
    else:
        code='float3 dir=normalize(-Parameters.CameraVector.xyz); float mip=0.;\n'+sky+'\nreturn max(0.,sky);'
    node=edit.create_material_expression(mat,u.MaterialExpressionCustom,-350,25)
    inputs=[]
    for pin in sources:
        c=u.CustomInput()
        c.set_editor_property('input_name',pin)
        inputs.append(c)
    node.set_editor_properties(dict(inputs=inputs,code=code,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3))
    for key,n in sources.items():assert edit.connect_material_expressions(n,'',node,key),key
    assert edit.connect_material_property(node,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(mat)
    assert lib.save_loaded_asset(mat,only_if_is_dirty=False)
    u.log('MIRROR saved '+name)
    return mat

def create():
    if lib.does_asset_exist(package):
        assert levels.load_level(package)
    else:
        assert levels.new_level(package,False)
    world=editor.get_editor_world()
    assert world.get_path_name().startswith(package+'.')
    mode=u.load_class(None,'/Game/BP/Framework/BP_RogueGameMode.BP_RogueGameMode_C')
    assert mode
    world.get_world_settings().set_editor_property('default_game_mode',mode)
    def place(kind,label,pos,rot=None):
        old=[a for a in actors.get_all_level_actors() if a.get_actor_label()==label]
        if old:
            obj,=old
            assert isinstance(obj,kind)
            return obj
        obj=actors.spawn_actor_from_class(kind,u.Vector(*pos),rot or u.Rotator())
        obj.set_actor_label(label)
        obj.set_folder_path('SkyMirror')
        return obj
    island=place(u.RogueSkyMirror,'SkyMirror_Lake',(0,0,0))
    for key,mesh,mat in [('sky','Sphere','M_EveningClouds'),('water','Plane','M_MirrorLake')]:
        part=island.get_editor_property(key)
        part.modify()
        part.set_static_mesh(lib.load_asset('/Engine/BasicShapes/'+mesh))
        part.set_material(0,lib.load_asset(dest+'/'+mat))
        assert part.get_material(0) and part.get_editor_property('static_mesh')
    bounds=place(u.RogueEnemySpawnRegion,'SkyMirror_Spawn',(0,0,900))
    bounds.set_editor_property("tags",["SkyMirror.Entry"])
    bounds.set_spawn_outline_enabled(False)
    bounds.get_spawn_bounds().set_box_extent(u.Vector(4500,4500,1250),False)
    bounds.configure_ground_height_range(True,-935.,-865.)
    for i,(x,y) in enumerate([(-620,-155),(-620,155),(-920,-155),(-920,155)]):
        place(u.PlayerStart,'MirrorStart_'+str(i+1),(x,y,120))
    light=place(u.DirectionalLight,'Mirror_Sundown',(0,0,4200),u.Rotator(pitch=-19,yaw=160,roll=0))
    sun=light.get_component_by_class(u.DirectionalLightComponent)
    sun.set_mobility(u.ComponentMobility.MOVABLE)
    sun.set_forward_shading_priority(2)
    sun.set_editor_property('intensity',4.1)
    sun.set_editor_property('light_color',u.Color(255,219,192,255))
    sun.set_editor_property('cast_shadows',False)
    fill=place(u.DirectionalLight,'Mirror_Bounce',(0,0,3200),u.Rotator(pitch=-32,yaw=24,roll=0)).get_component_by_class(u.DirectionalLightComponent)
    fill.set_mobility(u.ComponentMobility.MOVABLE)
    fill.set_atmosphere_sun_light(False)
    fill.set_editor_property('light_color',u.Color(226,221,255,255))
    fill.set_editor_property('intensity',2.55)
    fill.set_editor_property('cast_shadows',False)
    sky=place(u.SkyLight,'Mirror_Fill',(0,0,2900)).get_component_by_class(u.SkyLightComponent)
    sky.set_mobility(u.ComponentMobility.MOVABLE)
    sky.set_editor_property('intensity',.76)
    sky.set_editor_property('sky_distance_threshold',90000.)
    sky.set_editor_property('cast_shadows',False)
    volume=place(u.PostProcessVolume,'Mirror_Exposure',(0,0,-1500))
    volume.set_editor_properties(dict(unbound=True,enabled=True,priority=71.,blend_weight=1.))
    volume.set_actor_enable_collision(False)
    data=volume.get_editor_property('settings')
    for k,v in [('auto_exposure_min_brightness',1.),('auto_exposure_max_brightness',1.),('auto_exposure_bias',1.64),('vignette_intensity',.20),('bloom_intensity',.125),('bloom_threshold',1.28),('color_saturation',u.Vector4(1.,1.,1.,1.16)),('color_contrast',u.Vector4(1.,1.,1.,1.075))]:
        data.set_editor_property('override_'+k,True)
        data.set_editor_property(k,v)
    volume.set_editor_property('settings',data)
    assert levels.save_current_level()
    u.log('MIRROR saved '+package)

def build():
    paint(False)
    paint(True)
    create()
    import runpy
    runpy.run_path(str(src/'torii.py'))['build']()
