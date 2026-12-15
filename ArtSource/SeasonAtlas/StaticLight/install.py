"""Bake integration for Baka's deferred renderer, run from UE Editor Python."""
from pathlib import Path
import os
import struct
import unreal as u
ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
BASE=Path(__file__).resolve().parent
SOURCE=Path(os.environ.get('BAKA_SHADOW_WORK',ROOT/'Saved/StaticLight'))/'maps'
DEST='/Game/GameAssets/Lighting/StaticSun'
THEMES=('SakuraShrine','Forest','MistyIceLake','MoonBamboo','ScarletClock','SakuraShrine_Hanami')
BASE_DEPTHS={'Solar':'Day','Lunar':'Night','Sunset':'Dusk'}
ARC_DEPTHS={'Moonrise':'Moonrise','Moonset':'Moonset'}
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)

def save(obj):
    if not lib.save_loaded_asset(obj,only_if_is_dirty=False):
        raise RuntimeError('Could not save '+obj.get_path_name())

def depth(name,side,refresh=False):
    asset=DEST+'/'+name
    if refresh or not lib.does_asset_exist(asset):
        path=SOURCE/(name+'.png')
        if not path.is_file():raise FileNotFoundError(path)
        with path.open('rb') as data:
            header=data.read(26)
        if (header[:8]!=b'\x89PNG\r\n\x1a\n' or
                header[16:26]!=struct.pack('>IIBB',side,side,16,0)):
            raise ValueError(f'Expected {side}x{side} single-channel 16-bit depth in {path}')
        job=u.AssetImportTask()
        job.set_editor_properties(dict(filename=str(path),destination_path=DEST,automated=True,
                                      replace_existing=refresh,save=False))
        tools.import_asset_tasks([job])
    tex=lib.load_asset(asset)
    assert isinstance(tex,u.Texture2D),asset
    tex.modify()
    tex.set_editor_properties(dict(srgb=False,never_stream=True,
        address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP,
        compression_settings=u.TextureCompressionSettings.TC_GRAYSCALE,
        mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS))
    save(tex)
    u.log('BAKE_SIZE '+name+' '+str((tex.blueprint_get_size_x(),tex.blueprint_get_size_y())))
    return tex

def material():
    name='M_BakedSun'
    key=DEST+'/'+name
    empty_key=DEST+'/T_SunDepth_Empty'
    empty=lib.load_asset(empty_key) if lib.does_asset_exist(empty_key) else depth('T_SunDepth_Empty',8)
    assert isinstance(empty,u.Texture2D),empty_key
    cloud=lib.load_asset('/Game/GameAssets/HanamiStudy/T_HanamiCloudFields')
    assert cloud
    if lib.does_asset_exist(key):
        mat=lib.load_asset(key)
        assert isinstance(mat,u.Material)
        edit.delete_all_material_expressions(mat)
    else:
        mat=tools.create_asset(name,DEST,u.Material,u.MaterialFactoryNew())
    mat.set_editor_property('material_domain',u.MaterialDomain.MD_LIGHT_FUNCTION)
    nodes={}
    def pin(name,kind,**kw):
        obj=edit.create_material_expression(mat,kind,-640,225*len(nodes))
        if kw:obj.set_editor_properties(kw)
        nodes[name]=obj
    pin('Place',u.MaterialExpressionWorldPosition)
    pin('Field',u.MaterialExpressionTextureObject,texture=cloud,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    for name in (*BASE_DEPTHS,*ARC_DEPTHS):
        pin(name,u.MaterialExpressionTextureObjectParameter,parameter_name=name,texture=empty,
            sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE)
    for name in ('Moonlight','Twilight','NightArc'):
        pin(name,u.MaterialExpressionScalarParameter,parameter_name=name,default_value=0.)
    node=edit.create_material_expression(mat,u.MaterialExpressionCustom,-220,110)
    args=[]
    for name in nodes:
        arg=u.CustomInput()
        arg.set_editor_property('input_name',name)
        args.append(arg)
    node.set_editor_properties(dict(inputs=args,code=(BASE/'StaticSun.hlsl').read_text(encoding='utf-8'),
                                   output_type=u.CustomMaterialOutputType.CMOT_FLOAT1))
    for name,item in nodes.items():assert edit.connect_material_expressions(item,'',node,name)
    assert edit.connect_material_property(node,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(mat)
    save(mat)
    return mat

def check_depths(inst,theme,night):
    assert isinstance(inst,u.MaterialInstanceConstant)
    pins=BASE_DEPTHS | ARC_DEPTHS if night else BASE_DEPTHS
    for pin,time in pins.items():
        tex=edit.get_material_instance_texture_parameter_value(inst,pin)
        assert tex and tex.get_name()=='T_SunDepth_'+theme+'_'+time,(theme,pin)

def arc_textures(theme,refresh):
    return {pin:depth('T_SunDepth_'+theme+'_'+time,3072,refresh) for pin,time in ARC_DEPTHS.items()}

def save_variant(inst,theme,night,maps):
    for pin,texture in maps.items():
        assert edit.set_material_instance_texture_parameter_value(inst,pin,texture)
    assert edit.set_material_instance_scalar_parameter_value(inst,'Moonlight',float(night))
    edit.update_material_instance(inst)
    check_depths(inst,theme,night)
    save(inst)
    u.log('BAKE_VARIANT '+inst.get_path_name())

def variants(theme,master,refresh=False):
    maps={pin:depth('T_SunDepth_'+theme+'_'+time,3072 if time=='Dusk' else 4096,refresh)
          for pin,time in BASE_DEPTHS.items()}
    for period in (('Day',) if theme.endswith('_Hanami') else ('Day','Night')):
        name='MI_Static_'+theme+'_'+period
        key=DEST+'/'+name
        inst=(lib.load_asset(key) if lib.does_asset_exist(key)
              else tools.create_asset(name,DEST,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew()))
        edit.set_material_instance_parent(inst,master)
        night=period=='Night'
        save_variant(inst,theme,night,maps | arc_textures(theme,refresh) if night else maps)

def build_night_arc(refresh=False):
    """After bake.py --moon-arc, upgrade an installed bake without saving levels or day instances."""
    if not __debug__ or not (ROOT/'Baka.uproject').is_file():
        raise RuntimeError('Run in Baka with Python assertions enabled')
    master=lib.load_asset(DEST+'/M_BakedSun')
    assert isinstance(master,u.Material) and lib.does_asset_exist(DEST+'/T_SunDepth_Empty')
    nights={}
    for theme in THEMES:
        if theme.endswith('_Hanami'):continue
        inst=lib.load_asset(DEST+'/MI_Static_'+theme+'_Night')
        check_depths(inst,theme,False)
        assert inst.get_editor_property('parent')==master,theme
        nights[theme]=(inst,arc_textures(theme,refresh))
    material()
    for theme,(inst,maps) in nights.items():
        save_variant(inst,theme,True,maps)


def signature():
    return sorted((a.get_name(),a.get_actor_enable_collision(),a.get_actor_location().to_tuple(),
                   a.get_actor_rotation().to_tuple(),a.get_actor_scale3d().to_tuple())
                  for a in actors.get_all_level_actors() if not a.actor_has_tag('Baka.Horizon'))

def get_lights():
    return [c for a in actors.get_all_level_actors() for c in a.get_components_by_class(u.LightComponentBase)]

def bind(theme,period):
    assert theme in THEMES and period in ('Day','Night')
    key=DEST+'/MI_Static_'+theme+'_'+period
    assert lib.does_asset_exist(key),key
    lf=lib.load_asset(key)
    check_depths(lf,theme,period=='Night')
    lights=get_lights()
    sun,=[c for c in lights if isinstance(c,u.DirectionalLightComponent)]
    for c in lights:
        if c.get_editor_property('cast_shadows'):
            c.modify()
            c.set_editor_property('cast_shadows',False)
    sun.modify()
    tags=list(sun.get_editor_property('component_tags'))
    if 'Baka.BakedSun' not in [str(t) for t in tags]:tags.append('Baka.BakedSun')
    sun.set_editor_property('component_tags',tags)
    sun.set_editor_property('light_function_material',lf)
    backdrop,=[a for a in actors.get_all_level_actors() if a.actor_has_tag('Baka.Horizon')]
    assert not backdrop.get_actor_enable_collision()
    backdrop.modify()
    scale=backdrop.get_actor_scale3d()
    loc=backdrop.get_actor_location()
    from horizon import frame_sky
    frame_sky(backdrop,theme.removesuffix('_Hanami'),scale.x,loc.x,loc.y)

def install(theme,period):
    path='/Game/Map/'+period+'/Battle_'+theme+'_'+period
    assert levels.load_level(path)
    assert editor.get_editor_world().get_path_name().startswith(path+'.')
    initial=signature()
    bind(theme,period)
    assert initial==signature() and levels.save_current_level()
    assert levels.load_level(path)
    assert initial==signature()
    lights=get_lights()
    assert not any(c.get_editor_property('cast_shadows') for c in lights)
    sun,=[c for c in lights if isinstance(c,u.DirectionalLightComponent)]
    assert sun.get_editor_property('light_function_material').get_name()=='MI_Static_'+theme+'_'+period
    assert 'Baka.BakedSun' in map(str,sun.get_editor_property('component_tags'))
    dome,=[a.get_component_by_class(u.StaticMeshComponent) for a in actors.get_all_level_actors()
           if a.get_actor_label() in ('SM_SkySphere','Sky_Backdrop_NoCollision')]
    u.log('BAKE_VERIFIED '+path+' sky='+dome.get_material(0).get_name()+' shadow lights=0')

def build(themes=THEMES,refresh=False):
    if not __debug__ or not (ROOT/'Baka.uproject').is_file():
        raise RuntimeError('Run in Baka with Python assertions enabled')
    master=material()
    for name in themes:
        variants(name,master,refresh)
    for name in themes:
        install(name,'Day')
        if not name.endswith('_Hanami'):install(name,'Night')
