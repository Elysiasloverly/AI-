"""UE 5.9, rebuild the Hanami sample only. Use build() from the editor Python console."""
from pathlib import Path
import unreal as ue
root=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
src=root/'ArtSource/HanamiStudy'
study='/Game/Map/Day/Battle_SakuraShrine_Hanami_Day'
dest='/Game/GameAssets/HanamiStudy'
levels=ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors=ue.get_editor_subsystem(ue.EditorActorSubsystem)
editor=ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
tools=ue.AssetToolsHelpers.get_asset_tools()
edit=ue.MaterialEditingLibrary
lib=ue.EditorAssetLibrary
def log(x): ue.log("HANASKY "+str(x))
def save(o):
    if not lib.save_loaded_asset(o,only_if_is_dirty=False): raise RuntimeError(o.get_path_name())
def load(name):
    return lib.load_asset(dest+'/'+name) if lib.does_asset_exist(dest+'/'+name) else None
def texture(refresh):
    name='T_HanamiCloudFields'
    tex=load(name)
    if not tex or refresh:
        job=ue.AssetImportTask()
        job.set_editor_properties(dict(filename=str(src/(name+'.tga')),destination_path=dest,destination_name=name,automated=True,replace_existing=True,save=False))
        tools.import_asset_tasks([job])
        tex=load(name)
        if not isinstance(tex,ue.Texture2D): raise RuntimeError(str(job.get_editor_property('imported_object_paths')))
        tex.set_editor_properties(dict(srgb=False,compression_settings=ue.TextureCompressionSettings.TC_BC7))
        save(tex)
    return tex

def material(name,field,is_sky):
    mat=load(name)
    if mat:
        assert isinstance(mat,ue.Material)
        edit.delete_all_material_expressions(mat)
    else: mat=tools.create_asset(name,dest,ue.Material,ue.MaterialFactoryNew())
    if is_sky:
        mat.set_editor_properties(dict(two_sided=True,shading_model=ue.MaterialShadingModel.MSM_UNLIT,is_sky=True))
    else:
        mat.set_editor_property('material_domain',ue.MaterialDomain.MD_LIGHT_FUNCTION)
    def add(cls,y,**kw):
        e=edit.create_material_expression(mat,cls,-745,y)
        if kw:e.set_editor_properties(kw)
        return e
    sam=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    pins={'Clock':add(ue.MaterialExpressionTime,-330),'Field':add(ue.MaterialExpressionTextureObject,-160,texture=field,sampler_type=sam)}
    if is_sky:
        for i,(pin,value) in enumerate([('SunAzimuth',24.),('SunElevation',13.5),('SunSize',1.),('SkyEnergy',1.),('WindSpeed',1.)]):
            pins[pin]=add(ue.MaterialExpressionScalarParameter,135+185*i,parameter_name=pin,default_value=value)
    else: pins['Place']=add(ue.MaterialExpressionWorldPosition,160)
    node=edit.create_material_expression(mat,ue.MaterialExpressionCustom,-330,25)
    inputs=[]
    for pin in pins:
        k=ue.CustomInput()
        k.set_editor_property('input_name',pin)
        inputs.append(k)
    code=(src/('HanamiSky.hlsl' if is_sky else 'HanamiSun.hlsl')).read_text(encoding='utf-8-sig')
    node.set_editor_properties(dict(inputs=inputs,code=code,output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3 if is_sky else ue.CustomMaterialOutputType.CMOT_FLOAT1))
    for key,n in pins.items():assert edit.connect_material_expressions(n,'',node,key),key
    assert edit.connect_material_property(node,'',ue.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(mat)
    save(mat)
    return mat

def late_light():
    name='M_HanamiAirlight'
    mat=load(name)
    if mat:
        assert isinstance(mat,ue.Material)
        edit.delete_all_material_expressions(mat)
    else: mat=tools.create_asset(name,dest,ue.Material,ue.MaterialFactoryNew())
    mat.set_editor_properties(dict(material_domain=ue.MaterialDomain.MD_POST_PROCESS,blendable_priority=75))
    def enum(name):
        return next(getattr(ue.SceneTextureId,v) for v in dir(ue.SceneTextureId) if v.replace('_','').lower()==('ppi'+name).lower())
    nodes=[]
    for key,scene in [('Beauty','PostProcessInput0'),('DepthData','SceneDepth'),('Mark','CustomStencil')]:
        n=edit.create_material_expression(mat,ue.MaterialExpressionSceneTexture,-730,len(nodes)*186)
        n.set_editor_property('scene_texture_id',enum(scene))
        nodes.append((key,n,'Color'))
    for key,cls in [('Place',ue.MaterialExpressionWorldPosition),('Eye',ue.MaterialExpressionCameraPositionWS)]:
        nodes.append((key,edit.create_material_expression(mat,cls,-730,len(nodes)*186),''))
    node=edit.create_material_expression(mat,ue.MaterialExpressionCustom,-300,25)
    inputs=[]
    for pin,_,_ in nodes:
        k=ue.CustomInput()
        k.set_editor_property('input_name',pin)
        inputs.append(k)
    code=(src/'HanamiAirlight.hlsl').read_text(encoding='utf-8-sig')
    node.set_editor_properties(dict(inputs=inputs,code=code,output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3))
    for key,n,ch in nodes:assert edit.connect_material_expressions(n,ch,node,key),key
    assert edit.connect_material_property(node,'',ue.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(mat)
    save(mat)
    return mat

def air_volume(mat):
    previous=[a for a in actors.get_all_level_actors() if a.actor_has_tag('Baka.Hanami.Air')]
    assert len(previous)<=1
    pp=previous[0] if previous else actors.spawn_actor_from_class(ue.PostProcessVolume,ue.Vector(120,4568,275))
    pp.set_actor_label('Hanami_Airlight')
    pp.set_folder_path('Hanami/Sky')
    pp.set_editor_properties(dict(tags=['Baka.Hanami.Air'],unbound=True,enabled=True,priority=75.,blend_weight=1.))
    pp.set_actor_enable_collision(False)
    pp.add_or_update_blendable(mat,1.)

def sample():
    if not editor.get_editor_world().get_path_name().startswith(study+'.'):raise RuntimeError('Wrong level')
    all_actors=actors.get_all_level_actors()
    assert len([a for a in all_actors if a.actor_has_tag('Baka.Hanami.Prototype')])>=600
    def one(label,kind):
        a,=[a for a in all_actors if a.get_actor_label()==label]
        return a.get_component_by_class(kind)
    return one('Sky_Backdrop_NoCollision',ue.StaticMeshComponent),one('Sun_Day',ue.DirectionalLightComponent),one('ExponentialHeightFog',ue.ExponentialHeightFogComponent)

def build(refresh=False):
    if not __debug__ or not (root/'Baka.uproject').exists():raise RuntimeError('Open the Baka project with assertions enabled')
    if not levels.load_level(study):raise RuntimeError(study)
    dome,sun,fog=sample()
    log([(v,str(fog.get_editor_property(v))) for v in ['fog_density','fog_inscattering_luminance','start_distance','fog_cutoff_distance','fog_max_opacity','enable_volumetric_fog']])
    log([str(sun.get_world_rotation()),str(sun.get_editor_property('intensity')),str(dome.get_material(0))])
    field=texture(refresh)
    sky=material('M_HanamiCloudscape',field,True)
    mask=material('M_HanamiSunbreaks',field,False)
    import runpy
    water=runpy.run_path(str(src/'build_garden.py'))['paint'](field)
    pools=[a for a in actors.get_all_level_actors() if a.actor_has_tag('Baka.Hanami.Prototype') and a.get_actor_label().startswith('Hanami_MirrorPool_')]
    assert pools
    for a in pools:
        comp=a.get_component_by_class(ue.StaticMeshComponent)
        comp.modify()
        comp.set_material(0,water)
    log('Reflections on '+str(len(pools))+' pools')
    air_volume(late_light())
    pigment=load('M_HanamiPigment')
    for mat in (water,pigment):
        mat.set_editor_property('used_with_nanite',True)
        edit.recompile_material(mat)
        save(mat)
    dome.modify()
    dome.set_material(0,sky)
    dome.set_cast_shadow(False)
    sun.modify()
    sun.set_editor_property('atmosphere_sun_light',True)
    # A baked map already folds the cloud mask into its own light function.
    if 'Baka.BakedSun' in map(str,sun.get_editor_property('component_tags')):
        mask=sun.get_editor_property('light_function_material')
        assert mask and mask.get_name()=='MI_Static_SakuraShrine_Hanami_Day'
    else:
        sun.set_editor_property('light_function_material',mask)
    fog.modify()
    fog.set_editor_properties(dict(fog_density=.012,start_distance=1350.,fog_cutoff_distance=90000.,fog_max_opacity=.86,
         fog_inscattering_luminance=ue.LinearColor(.605,.359,.545,1.),directional_inscattering_luminance=ue.LinearColor(.34,.146,.062,1.)))
    assert editor.get_editor_world().get_path_name().startswith(study+'.')
    assert levels.save_current_level()
    assert levels.load_level(study)
    dome,sun,fog=sample()
    assert dome.get_material(0).get_name()==sky.get_name()
    assert sun.get_editor_property('light_function_material').get_name()==mask.get_name()
    assert all(a.get_component_by_class(ue.StaticMeshComponent).get_material(0).get_name()==water.get_name() for a in actors.get_all_level_actors() if a.actor_has_tag('Baka.Hanami.Prototype') and a.get_actor_label().startswith('Hanami_MirrorPool_'))
    log('Reloaded sky, sunlight and fog for '+study)
