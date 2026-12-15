"""Baka UE 5.9. Rebuild dedicated Niagara mesh and map assets."""
import unreal as u
import json, math
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert (root/'Baka.uproject').exists()
src=root/'ArtSource/SeasonAtlas'
art='/Game/GameAssets/ArtDirection/'
dest='/Game/GameAssets/SeasonAtlas'
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
def load(path):return lib.load_asset(path) if lib.does_asset_exist(path) else None
def save(o):
    assert lib.save_loaded_asset(o,only_if_is_dirty=False),o
def material(name,**kw):
    m=load(dest+'/'+name)
    if m:assert isinstance(m,u.Material);edit.delete_all_material_expressions(m)
    else:m=tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    m.set_editor_properties(kw)
    return m
def node(m,cls,x,y,**kw):
    n=edit.create_material_expression(m,getattr(u,'MaterialExpression'+cls),x,y)
    if kw:n.set_editor_properties(kw)
    return n
def expr(m,code,inputs,prop='EMISSIVE_COLOR',kind=3,y=0):
    pins=[]
    for k in inputs:
        pin=u.CustomInput();pin.set_editor_property('input_name',k);pins.append(pin)
    n=node(m,'Custom',-335,y,inputs=pins,code=code,output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+str(kind)))
    for k,v in inputs.items():
        if isinstance(v,tuple):v,slot=v
        else:slot=''
        assert edit.connect_material_expressions(v,slot,n,k),k
    assert edit.connect_material_property(n,'',getattr(u.MaterialProperty,'MP_'+prop))
    return n
def commit(m):
    edit.recompile_material(m)
    save(m)
    return m
def meshpath(name):
    stem='SM_Season_'+name
    return dest+'/'+stem+'/StaticMeshes/'+stem
def import_meshes(names,mat,refresh=False):
    jobs=[]
    for name in sorted(set(names)):
        if not refresh and load(meshpath(name)):continue
        stem='SM_Season_'+name
        file=src/'Sculptures'/(stem+'.glb')
        assert file.exists(),file
        job=u.AssetImportTask()
        job.set_editor_properties(dict(filename=str(file),destination_path=dest,destination_name=stem,automated=True,replace_existing=True,save=False))
        jobs.append(job)
    if jobs:tools.import_asset_tasks(jobs)
    mesh_tools=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    for job in jobs:
        for obj in job.get_objects():
            if isinstance(obj,u.StaticMesh):
                if mesh_tools.get_simple_collision_count(obj)>0:mesh_tools.remove_collisions(obj)
                obj.set_material(0,mat)
                save(obj)
    for name in names:assert isinstance(load(meshpath(name)),u.StaticMesh),name
    u.log('ATLAS imported '+str(len(jobs)))

han='/Game/GameAssets/HanamiStudy/'
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
mark='Baka.SeasonAtlas'
# Horizon, foreground transmission and lunar haze for each world.
palettes={
'Forest':((.777,.818,.605),(.998,1.042,.965),(.19,.47,.505)),
'SakuraShrine':((.903,.674,.767),(1.,1.,1.),(.466,.291,.558)),
'MistyIceLake':((.657,.822,.986),(.924,1.027,1.12),(.226,.457,.668)),
'MoonBamboo':((.584,.894,.792),(.951,1.012,1.052),(.143,.504,.51)),
'ScarletClock':((.97,.599,.445),(1.099,.915,.934),(.548,.237,.434))}
def shader(name,source,code):
    m=load(dest+'/'+name) or lib.duplicate_asset(han+source,dest+'/'+name)
    assert m
    m.modify()
    nodes=[e for e in edit.get_material_expressions(m) if isinstance(e,u.MaterialExpressionCustom)]
    assert len(nodes)==1,name
    nodes[0].modify()
    nodes[0].set_editor_property('code',code)
    return commit(m)
def night_source(name):
    # The dome and the print pass must place the disc at exactly the same bearing.
    return (src/'NightArc.hlsl').read_text(encoding='utf-8')+'\n'+(src/name).read_text(encoding='utf-8')

def night_sky():
    return shader('M_Nocturne','M_HanamiCloudscape',night_source('Nocturne.hlsl'))

def grade(theme,night):
    mist,grade,moon=palettes[theme]
    if night:
        code=night_source('NightPrint.hlsl').replace('SKY_TINT','float3'+str(moon)).replace('GROUND_TINT','float3'+str(grade)).replace('AURORA',str(theme=='MistyIceLake').lower())
    else:
        if theme=='SakuraShrine':return load(han+'M_HanamiAirlight')
        code=(src.parent/'HanamiStudy/HanamiAirlight.hlsl').read_text(encoding='utf-8-sig')
        code=code.replace('float3(.903,.674,.767)','float3'+str(mist)).replace('c+=safe*day*bounce*(.36+.66*distanceFade);',
            'c=lerp(c,c*float3'+str(grade)+',safe*(.9-.56*evening));')
        code=code.replace('return saturate(c);','return saturate(c*lerp(1.,float3'+str(grade)+',.8));',1)
    return shader('M_'+theme+('Moon' if night else 'Air'),'M_HanamiAirlight',code)
def layout(theme):
    return json.loads((src/(theme+'.json')).read_text())
def paint(theme):
    if theme not in ('MistyIceLake','Forest'):return load(han+'M_HanamiPigment')
    height=497 if theme=='MistyIceLake' else 96
    path=dest+'/M_'+theme+'Pigment'
    m=load(path)
    if m:return m
    m=lib.duplicate_asset(han+'M_HanamiPigment',path)
    for n in edit.get_material_expressions(m):
        if isinstance(n,u.MaterialExpressionCustom) and 'Eye.z-273.' in n.get_editor_property('code'):
            n.modify()
            n.set_editor_property('code',n.get_editor_property('code').replace('Eye.z-273.','Eye.z-%d.'%(height+99)).replace('216.,287.','%d.,%d.'%(height+48,height+110)))
    return commit(m)
def level(theme,night,air,sky):
    import shadow_casters
    time='Night' if night else 'Day'
    path='/Game/Map/'+time+'/Battle_'+theme+'_'+time
    assert levels.load_level(path)
    assert editor.get_editor_world().get_path_name().startswith(path+'.')
    shadow_casters.detach()
    old=[a for a in actors.get_all_level_actors() if a.actor_has_tag(mark)]
    if old:assert actors.destroy_actors(old)
    original=actors.get_all_level_actors()
    def starts():
        return sorted([(a.get_actor_label(),*[round(t,2) for t in a.get_actor_location().to_tuple()]) for a in actors.get_all_level_actors() if isinstance(a,u.PlayerStart)])
    spawn=starts()
    assert spawn
    dome,=[a.get_component_by_class(u.StaticMeshComponent) for a in original if a.get_actor_label() in ('SM_SkySphere','Sky_Backdrop_NoCollision')]
    sun,=[a.get_component_by_class(u.DirectionalLightComponent) for a in original if isinstance(a,u.DirectionalLight)]
    fog,=[a.get_component_by_class(u.ExponentialHeightFogComponent) for a in original if isinstance(a,u.ExponentialHeightFog)]
    dome.modify()
    dome.set_material(0,sky)
    dome.set_cast_shadow(False)
    sun.modify()
    sun.set_editor_property('atmosphere_sun_light',True)
    if 'Baka.BakedSun' in map(str,sun.get_editor_property('component_tags')):
        # Preserve the existing bake until the updated layout is exported again.
        mask=sun.get_editor_property('light_function_material')
        assert mask and mask.get_name()=='MI_Static_'+theme+'_'+time
        u.log('Rebake StaticLight after a layout change in '+path)
    else:
        sun.set_editor_property('light_function_material',load(han+'M_HanamiSunbreaks'))
    fog.modify()
    color=palettes[theme][2 if night else 0]
    fog.set_editor_properties(dict(fog_density=.013 if night else .010,start_distance=1375.,fog_cutoff_distance=90000.,fog_max_opacity=.84,
        fog_inscattering_luminance=u.LinearColor(*[x*x*(.48 if night else .8) for x in color],1.),
        directional_inscattering_luminance=u.LinearColor(.055,.111,.24,1.) if night else u.LinearColor(.34,.146,.062,1.)))
    pp=actors.spawn_actor_from_class(u.PostProcessVolume,u.Vector(0,0,425))
    pp.set_actor_label('Atlas_'+theme+'_Air')
    pp.set_folder_path('SeasonAtlas/Sky')
    pp.set_editor_properties(dict(tags=[mark],unbound=True,enabled=True,priority=75.,blend_weight=1.))
    pp.set_actor_enable_collision(False)
    pp.add_or_update_blendable(air,1.)
    plan=layout(theme)
    cache={}
    pigment=paint(theme)
    water=load(han+'M_HanamiMirrorWater')
    assert water and pigment
    for i,(model,x,y,z,yaw,sc) in enumerate(plan):
        if model not in cache:
            stem='SM_Hanami_'+model
            sm=load(han+stem+'/StaticMeshes/'+stem if theme=='SakuraShrine' else meshpath(model))
            assert isinstance(sm,u.StaticMesh),model
            cache[model]=sm
        a=actors.spawn_actor_from_object(cache[model],u.Vector(x,y,z),u.Rotator(roll=0,pitch=0,yaw=yaw))
        a.set_actor_label('Atlas_'+model+'_%03d'%i)
        a.set_editor_property('tags',[mark])
        a.set_folder_path('SeasonAtlas/'+model)
        a.set_actor_enable_collision(False)
        comp=a.get_component_by_class(u.StaticMeshComponent)
        comp.set_collision_profile_name('NoCollision')
        comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        comp.set_editor_property('generate_overlap_events',False)
        floating=model in ('DriftingPetals','Swallows','Powder','Embers','Fireflies')
        detail=model in ('Poppies','Roses','AsterBank','Iris','SakuraScatter','PetalPaving','Fissures','Amanita','SteppingStones')
        if floating or detail:comp.set_editor_property('ld_max_draw_distance',5700. if floating else 6550.)
        if floating or detail or model in ('SunDial','Waves','Brass','Rime','InlaidCrest','MirrorPool'):comp.set_cast_shadow(False)
        comp.set_material(0,water if model=='MirrorPool' else pigment)
        a.set_actor_scale3d(u.Vector(*([sc]*3 if isinstance(sc,(float,int)) else sc)))
    casters=shadow_casters.place(theme)
    assert editor.get_editor_world().get_path_name().startswith(path+'.')
    assert levels.save_current_level()
    assert levels.load_level(path)
    assert shadow_casters.check(theme)==casters
    check=[a for a in actors.get_all_level_actors() if a.actor_has_tag(mark)]
    assert starts()==spawn,(starts(),spawn)
    u.log("ATLAS checked "+str(spawn))
    assert len(check)==len(plan)+1 and all(not a.get_actor_enable_collision() for a in check)
    u.log('ATLAS VERIFIED '+path+' props='+str(len(plan))+' starts='+str(len(spawn)))
def build(actions=('light','props','worlds'),themes=None):
    assert __debug__ and root==Path('F:/AI_WorkSpeace/baka')
    if themes==None:themes=list(palettes)
    if 'light' in actions:
        import runpy
        runpy.run_path(str(root/'Tools/Presentation/build_battle_cel.py'))
    if 'props' in actions:
        models=set(v[0] for theme in themes if theme!='SakuraShrine' for v in layout(theme))
        import_meshes(models,load(han+'M_HanamiPigment'),'refresh' in actions)
    if 'worlds' in actions or 'grade' in actions:
        if 'worlds' in actions:
            import shadow_casters
            shadow_casters.import_proxies()
        moon_sky=night_sky()
        for night in (False,True):
            sky=moon_sky if night else load(han+'M_HanamiCloudscape')
            for theme in themes:
                air=grade(theme,night)
                if 'worlds' in actions:level(theme,night,air,sky)
