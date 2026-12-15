"""UE 5.9 editor authoring pass, isolated Hanami level only."""
import unreal as ue
import json
from pathlib import Path
project=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
sources=project/'ArtSource/HanamiStudy/HanamiGeo'
assert (project/'Baka.uproject').exists() and (sources/'layout.json').exists()
levels=ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors=ue.get_editor_subsystem(ue.EditorActorSubsystem)
editor=ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
edit=ue.MaterialEditingLibrary
assets=ue.EditorAssetLibrary
tools=ue.AssetToolsHelpers.get_asset_tools()
base='/Game/Map/Day/Battle_SakuraShrine_Day'
study='/Game/Map/Day/Battle_SakuraShrine_Hanami_Day'
dest='/Game/GameAssets/HanamiStudy'
def log(s):
    ue.log('HANAMI '+str(s))
def paint(clouds=None):
    name='M_HanamiMirrorWater' if clouds else 'M_HanamiPigment'
    path=dest+'/'+name
    if assets.does_asset_exist(path):
        m=assets.load_asset(path)
        edit.delete_all_material_expressions(m)
    else:m=tools.create_asset(name,dest,ue.Material,ue.MaterialFactoryNew())
    assert m
    m.set_editor_property('two_sided',True)
    m.set_editor_property('blend_mode',ue.BlendMode.BLEND_MASKED)
    m.set_editor_property('opacity_mask_clip_value',.5)
    def node(cls,x,y,**kw):
        o=edit.create_material_expression(m,cls,x,y)
        if kw:o.set_editor_properties(kw)
        return o
    uv=node(ue.MaterialExpressionTextureCoordinate,-1010,-290)
    world=node(ue.MaterialExpressionWorldPosition,-1000,0)
    world.set_editor_property('world_position_shader_offset',ue.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    time=node(ue.MaterialExpressionTime,-1010,240)
    def custom(code,pins,out,prop,y):
        inputs=[]
        for pin in pins:
            k=ue.CustomInput()
            k.set_editor_property('input_name',pin);inputs.append(k)
        o=node(ue.MaterialExpressionCustom,-460,y,code=code,inputs=inputs,output_type=out)
        for key,pin in pins.items():assert edit.connect_material_expressions(pin,'',o,key)
        assert edit.connect_material_property(o,'',prop)
    code="""float u=floor(UV.x+.5);
float3 tint=float3(floor(u/32.)/31.,fmod(u,32.)/31.,saturate(UV.y-2.*floor((UV.y+.3)/2.)));
float tag=floor((UV.y+.3)*.5);
float3 pigment=pow(max(tint,.001),2.2);"""
    custom(code+"""
float2 p=Pos.xy;
float tooth=sin(p.y*.92+sin(p.x*.71))*sin(p.x*.32+p.y*.76);
pigment*=.97+tooth*.035;
if(tag==2.){
    float h=sin(p.x*.022+p.y*.007+Clock*.69+sin(p.y*.036));
    float g=sin(p.y*.087+Clock*1.04+sin(p.x*.024+h));
    float w=sin(p.x*.043-p.y*.028+Clock*.89);
    pigment*=.86+.15*h+.13*w;
    pigment+=float3(.29,.46,.48)*smoothstep(.89,.99,g)*smoothstep(.54,.95,w);
}
return pigment;""",dict(UV=uv,Pos=world,Clock=time),ue.CustomMaterialOutputType.CMOT_FLOAT3,ue.MaterialProperty.MP_BASE_COLOR,-320)
    surface=code
    pins=dict(UV=uv)
    if clouds:
        field=node(ue.MaterialExpressionTextureObject,-1290,490,texture=clouds,sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        pins.update(dict(Field=field,Clock=time,Pos=world))
        surface+=(sources.parent/'HanamiReflection.hlsl').read_text(encoding='utf8')
    custom(surface+"""
return pigment*(tag==1.?2.35:(tag==2.?.37:(tag>=3.?1.12:.252)));""",pins,ue.CustomMaterialOutputType.CMOT_FLOAT3,ue.MaterialProperty.MP_EMISSIVE_COLOR,-60)
    # Individual petal triangles translate together, using a data channel in their UV.
    custom("""float tag=floor((UV.y+.3)*.5);
if(tag!=4.)return 0.;
float phase=Pos.z*.009+Pos.x*.0012+Pos.y*.002;
float t=Clock*.72+phase;
return float3(70.*sin(t*.8)+31.*sin(1.4*t),84.*cos(t*.83),28.*sin(1.45*t));""",dict(UV=uv,Pos=world,Clock=time),ue.CustomMaterialOutputType.CMOT_FLOAT3,ue.MaterialProperty.MP_WORLD_POSITION_OFFSET,370)
    eye=node(ue.MaterialExpressionCameraPositionWS,-1000,517)
    depth=node(ue.MaterialExpressionPixelDepth,-1000,677)
    # Fade high foreground structures in a small aperture around the player.
    custom("""float2 q=(GetViewportUV(Parameters)-.5)*float2(1.77,1.);
float focus=max(0.,Eye.z-273.)/max(.10,-ResolvedView.ViewForward.z);
float foreground=1.-smoothstep(focus-85.,focus+25.,Depth);
float t=foreground*smoothstep(216.,287.,Pos.z)*(1.-smoothstep(.069,.155,length(q)));
float h=frac(52.982*frac(dot(floor(Parameters.SvPosition.xy),float2(.06711056,.00583715))));
return step(t,h);""",dict(Pos=world,Eye=eye,Depth=depth),ue.CustomMaterialOutputType.CMOT_FLOAT1,ue.MaterialProperty.MP_OPACITY_MASK,150)
    rough=node(ue.MaterialExpressionConstant,-475,240,r=.8)
    assert edit.connect_material_property(rough,'',ue.MaterialProperty.MP_ROUGHNESS)
    edit.recompile_material(m)
    assert assets.save_loaded_asset(m,only_if_is_dirty=False)
    return m
def modelpath(stem):return dest+'/'+stem+'/StaticMeshes/'+stem
def build(refresh_all=False):
    """Run manually from the UE Python console after saving any open work.
    This replaces tagged props and regenerates the material in the study only.
    Pass refresh_all=True after regenerating the GLBs with generate_garden.py.
    """
    if not __debug__:
        raise RuntimeError('UE Python assertions must be enabled.')
    import sys
    path=str(project/'ArtSource/SeasonAtlas')
    if path not in sys.path:sys.path.insert(0,path)
    import shadow_casters
    shadow_casters.import_proxies()
    plan=json.loads((sources/'layout.json').read_text())
    previous=project/'Content/Map/Day/Battle_SakuraShrine_Hanami_Day.umap'
    if previous.exists():
        assert levels.load_level(study)
        if not editor.get_editor_world().get_path_name().startswith(study+'.'):
            raise RuntimeError('Sample level is not active.')
        shadow_casters.detach()
        tagged=[a for a in actors.get_all_level_actors() if a.actor_has_tag('Baka.Hanami.Prototype')]
        if tagged:actors.destroy_actors(tagged)
        else:raise RuntimeError('No Hanami tags found. Refusing to edit this level.')
    else:
        assert levels.new_level_from_template(study,base)
        assert editor.get_editor_world().get_path_name().startswith(study+'.')
        # The live shrine template now has its own set of trees and shadow children.
        shadow_casters.detach()
        inherited=[a for a in actors.get_all_level_actors() if a.actor_has_tag('Baka.SeasonAtlas')]
        if inherited:assert actors.destroy_actors(inherited)
    w=editor.get_editor_world()
    log(w.get_path_name())
    assert w.get_path_name().startswith(study+'.')
    assert len([a for a in actors.get_all_level_actors() if isinstance(a,ue.PlayerStart)])>=4
    # Only sample-map player starts move, retaining rotation, four slots and original height.
    for actor in actors.get_all_level_actors():
        if isinstance(actor,ue.PlayerStart):
            loc=actor.get_actor_location()
            if loc.y<3700:
                actor.modify()
                actor.set_actor_location(ue.Vector(loc.x,loc.y+1500,loc.z),False,True)
    m=paint()
    water_path=dest+'/M_HanamiMirrorWater'
    water=assets.load_asset(water_path) if assets.does_asset_exist(water_path) else m
    jobs=[]
    for model in sorted(set(p[0] for p in plan)):
        stem='SM_Hanami_'+model
        src=sources/(stem+'.glb')
        if assets.does_asset_exist(modelpath(stem)) and not refresh_all:continue
        job=ue.AssetImportTask()
        job.set_editor_properties(dict(filename=str(src),destination_path=dest,destination_name=stem,automated=True,replace_existing=True,save=False))
        jobs.append(job)
    if jobs:tools.import_asset_tasks(jobs)
    for job in jobs:
        log(str(job.get_editor_property('imported_object_paths')))
        for obj in job.get_objects():
            if isinstance(obj,ue.StaticMesh):
                obj.set_material(0,m)
                assert assets.save_loaded_asset(obj,only_if_is_dirty=False)
                log(str((obj.get_path_name(),str(obj.get_bounds().box_extent))))
    lib={}
    mesh_tools=ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    for i,(model,x,y,z,yaw,sc) in enumerate(plan):
        if model not in lib:
            sm=assets.load_asset(modelpath('SM_Hanami_'+model))
            assert isinstance(sm,ue.StaticMesh),model
            if mesh_tools.get_simple_collision_count(sm)>0:
                mesh_tools.remove_collisions(sm)
                assert assets.save_loaded_asset(sm,only_if_is_dirty=False)
            lib[model]=sm
        sm=lib[model]
        actor=actors.spawn_actor_from_object(sm,ue.Vector(x,y,z),ue.Rotator(roll=0,pitch=0,yaw=yaw))
        assert actor,model
        actor.set_actor_label('Hanami_'+model+'_%03d'%i)
        actor.set_folder_path('Hanami/'+model)
        actor.set_editor_property('tags',['Baka.Hanami.Prototype'])
        comp=actor.get_component_by_class(ue.StaticMeshComponent)
        actor.set_actor_enable_collision(False)
        comp.set_collision_profile_name('NoCollision')
        comp.set_collision_enabled(ue.CollisionEnabled.NO_COLLISION)
        comp.set_editor_property('generate_overlap_events',False)
        distances={'SakuraScatter':4400,'DriftingPetals':5600,'AsterBank':6800,'PetalPaving':6200,'SteppingStones':7200}
        if model in distances:comp.set_editor_property('ld_max_draw_distance',float(distances[model]))
        if model in ('SakuraScatter','DriftingPetals','PetalPaving','InlaidCrest','MirrorPool'):
            comp.set_cast_shadow(False)
        comp.set_material(0,water if model=='MirrorPool' else m)
        assert not actor.get_actor_enable_collision() and comp.get_collision_enabled()==ue.CollisionEnabled.NO_COLLISION
        actor.set_actor_scale3d(ue.Vector(*([sc]*3 if isinstance(sc,(int,float)) else sc)))
    casters=shadow_casters.place('SakuraShrine')
    assert w.get_path_name().startswith(study+'.')
    assert levels.save_current_level()
    log('SAVED '+str(len(plan)))
    # Read back the world from disk so the camera test uses the serialized actor settings.
    del actor,comp,w,lib
    assert levels.load_level(study)
    assert shadow_casters.check('SakuraShrine')==casters
    actual=[a for a in actors.get_all_level_actors() if a.actor_has_tag('Baka.Hanami.Prototype')]
    assert len(actual)==len(plan) and all(not a.get_actor_enable_collision() for a in actual)
    log('VERIFIED '+str(len(actual)))
