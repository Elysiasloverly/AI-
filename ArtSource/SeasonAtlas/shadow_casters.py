"""UE editor pass. Keep the original static meshes for color, use opaque children for shadows."""
from pathlib import Path
from collections import Counter
import unreal as u

here = Path(__file__).resolve().parent
root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
if not __debug__ or here != root/'ArtSource/SeasonAtlas' or not (root/'Baka.uproject').exists():
    raise RuntimeError('Run from the Baka project with UE Python assertions enabled.')
lib = u.EditorAssetLibrary
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
tag = 'Baka.ShadowProxy'
dest = '/Game/GameAssets/SeasonAtlas/Shadow'
models = {
    'SakuraShrine': ('FloweringCherry','AzaleaBorder'),
    'Forest': ('GoldenBough',),
    'MistyIceLake': ('PrismShoal',),
    'MoonBamboo': ('WishGrove',),
    'ScarletClock': ('Escapement',),
}

def mesh_path(name):
    return asset_path('SM_Shadow_'+name)

def asset_path(stem):
    return dest+'/'+stem+'/StaticMeshes/'+stem

def import_proxies(refresh=False):
    names = sorted({k for group in models.values() for k in group})
    import_glbs([here/'Proxies'/('SM_Shadow_'+name+'.glb') for name in names],refresh)

def import_glbs(files,refresh=False):
    material = u.load_asset('/Engine/BasicShapes/BasicShapeMaterial')
    assert material
    jobs = []
    for file in files:
        if not refresh and lib.does_asset_exist(asset_path(file.stem)):
            continue
        assert file.exists(),file
        job = u.AssetImportTask()
        job.set_editor_properties(dict(filename=str(file),destination_path=dest,destination_name=file.stem,
                                      automated=True,replace_existing=True,save=False))
        jobs.append(job)
    if jobs:
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(jobs)
    meshes = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    for job in jobs:
        for obj in job.get_objects():
            if isinstance(obj,u.StaticMesh):
                assert obj.get_path_name().startswith(dest+'/')
                if meshes.get_simple_collision_count(obj)>0:
                    meshes.remove_collisions(obj)
                obj.set_material(0,material)
                assert lib.save_loaded_asset(obj,only_if_is_dirty=False)
                u.log('CASTER imported '+obj.get_path_name()+' bounds='+str(obj.get_bounding_box()))
    for file in files:
        assert isinstance(lib.load_asset(asset_path(file.stem)),u.StaticMesh),file

def comp(a):
    return a.get_component_by_class(u.StaticMeshComponent)

def source_key(a,theme):
    if not (a.actor_has_tag('Baka.SeasonAtlas') or a.actor_has_tag('Baka.Hanami.Prototype')):
        return None
    c = comp(a)
    if not c:
        return None
    mesh = c.get_editor_property('static_mesh')
    if not mesh:
        return None
    prefix = 'SM_Hanami_' if theme=='SakuraShrine' else 'SM_Season_'
    name = mesh.get_name()
    if name.startswith(prefix) and name[len(prefix):] in models.get(theme,()):
        return name[len(prefix):]
    return None

sector_tag = 'Baka.EnvironmentShadow'
environment = {'SakuraShrine':'Map01','MistyIceLake':'Map02','MoonBamboo':'Map03','ScarletClock':'Map04'}

def attach_shadow(parent,mesh,marker,label):
    a = actors.spawn_actor_from_object(mesh,parent.get_actor_location(),parent.get_actor_rotation())
    assert a
    a.set_actor_scale3d(parent.get_actor_scale3d())
    a.set_actor_label(label)
    a.set_editor_property('tags',[marker])
    a.set_actor_enable_collision(False)
    c = comp(a)
    c.set_collision_profile_name('NoCollision')
    c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    c.set_editor_property('generate_overlap_events',False)
    c.set_cast_shadow(True)
    c.set_cast_hidden_shadow(True)
    c.set_hidden_in_game(True)
    c.set_render_in_main_pass(False)
    c.set_render_in_depth_pass(False)
    c.set_editor_property('visible_in_ray_tracing',False)
    c.set_editor_property('affect_distance_field_lighting',False)
    c.set_editor_property('affect_dynamic_indirect_lighting',False)
    rule = u.AttachmentRule.KEEP_WORLD
    a.attach_to_actor(parent,'None',rule,rule,rule,False)
    assert a.get_attach_parent_actor()==parent
    return a

def check_shadow(a,p):
    c = comp(a)
    assert not comp(p).get_editor_property('cast_shadow')
    assert c.get_editor_property('cast_shadow') and c.get_editor_property('cast_hidden_shadow')
    assert c.get_editor_property('hidden_in_game')
    assert not c.get_editor_property('render_in_main_pass') and not c.get_editor_property('render_in_depth_pass')
    assert not a.get_actor_enable_collision() and c.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
    for prop in ('relative_location','relative_rotation','relative_scale3d'):
        expected = 1.0 if prop=='relative_scale3d' else 0.0
        assert all(abs(x-expected)<.001 for x in c.get_editor_property(prop).to_tuple()),prop

def sector_files(theme):
    return [here/'Sectors'/('SM_Sector_'+environment[theme]+'_'+t+'.glb') for t in 'ABCDEFGHI']

def find_environment(theme):
    level = actors.get_all_level_actors()
    light, = [a.get_component_by_class(u.DirectionalLightComponent) for a in level if isinstance(a,u.DirectionalLight)]
    mesh = 'SM_'+environment[theme]+'_Environment'
    parent, = [a for a in level if isinstance(a,u.StaticMeshActor) and comp(a).get_editor_property('static_mesh')
               and comp(a).get_editor_property('static_mesh').get_name()==mesh]
    children = [a for a in level if a.actor_has_tag(sector_tag)]
    return light,parent,children

def check_sectors(theme):
    if theme not in environment:
        return
    light,parent,children = find_environment(theme)
    assert light.get_editor_property('dynamic_shadow_cascades')==3
    expected = {asset_path(f.stem) for f in sector_files(theme)}
    assert len(children)==len(expected)
    for a in children:
        assert a.get_attach_parent_actor()==parent
        check_shadow(a,parent)
        expected.remove(comp(a).get_editor_property('static_mesh').get_path_name().split('.')[0])
    assert not expected

def place_sectors(theme):
    if theme not in environment:
        return
    light,parent,children = find_environment(theme)
    assert comp(parent).get_editor_property('mobility')==u.ComponentMobility.STATIC
    if not children:
        files = sector_files(theme)
        import_glbs(files)
        for f in files:
            a = attach_shadow(parent,lib.load_asset(asset_path(f.stem)),sector_tag,f.stem)
            a.set_folder_path('SeasonAtlas/ShadowSectors')
        comp(parent).modify()
        comp(parent).set_cast_shadow(False)
    if light.get_editor_property('dynamic_shadow_cascades')!=3:
        light.modify()
        light.set_editor_property('dynamic_shadow_cascades',3)
    check_sectors(theme)

def detach():
    """Remove only managed children, giving their parents back regular shadow casting."""
    children = [a for a in actors.get_all_level_actors() if a.actor_has_tag(tag)]
    for a in children:
        parent = a.get_attach_parent_actor()
        if parent:
            comp(parent).modify()
            comp(parent).set_cast_shadow(True)
    if children:
        assert actors.destroy_actors(children)

def place(theme):
    if not models.get(theme):
        return Counter()
    place_sectors(theme)
    assets = {key:lib.load_asset(mesh_path(key)) for key in models[theme]}
    assert all(assets.values()),'Import the opaque casters first'
    sources = [(a,source_key(a,theme)) for a in actors.get_all_level_actors()]
    found = Counter()
    for parent,key in sources:
        if not key or not comp(parent).get_editor_property('cast_shadow'):
            continue
        original = comp(parent)
        assert original.get_editor_property('mobility') == u.ComponentMobility.STATIC
        attach_shadow(parent,assets[key],tag,'Shadow_'+parent.get_actor_label())
        original.modify()
        original.set_cast_shadow(False)
        found[key]+=1
    return found

def check(theme):
    check_sectors(theme)
    placed = [a for a in actors.get_all_level_actors() if a.actor_has_tag(tag)]
    counts = Counter()
    parents = set()
    for a in placed:
        p = a.get_attach_parent_actor()
        assert p and p.get_name() not in parents
        parents.add(p.get_name())
        key = source_key(p,theme)
        c = comp(a)
        assert key and c.get_editor_property('static_mesh').get_path_name().split('.')[0]==mesh_path(key)
        check_shadow(a,p)
        counts[key]+=1
    return counts

def install(path,theme):
    assert levels.load_level(path),path
    assert editor.get_editor_world().get_path_name().startswith(path+'.')
    def unchanged():
        return sorted((a.get_name(),a.get_actor_enable_collision(),a.get_actor_location().to_tuple(),
                       a.get_actor_scale3d().to_tuple(),a.get_actor_rotation().to_tuple())
                      for a in actors.get_all_level_actors() if not a.actor_has_tag(tag) and not a.actor_has_tag(sector_tag))
    verify = unchanged()
    detach()
    expected = place(theme)
    assert expected and check(theme)==expected and unchanged()==verify
    assert editor.get_editor_world().get_path_name().startswith(path+'.')
    assert levels.save_current_level()
    assert levels.load_level(path)
    assert check(theme)==expected and unchanged()==verify
    u.log('CASTER verified '+path+' '+str(expected))

def build(refresh=False):
    import_proxies(refresh)
    for theme in models:
        for period in ('Day','Night'):
            install('/Game/Map/'+period+'/Battle_'+theme+'_'+period,theme)
    install('/Game/Map/Day/Battle_SakuraShrine_Hanami_Day','SakuraShrine')

def upgrade_environments():
    """Apply sectors and 3 cascades without regenerating the authored props or collision."""
    paths = [(theme,'/Game/Map/'+period+'/Battle_'+theme+'_'+period)
             for theme in environment for period in ('Day','Night')]
    paths.append(('SakuraShrine','/Game/Map/Day/Battle_SakuraShrine_Hanami_Day'))
    for theme,path in paths:
        assert levels.load_level(path)
        assert editor.get_editor_world().get_path_name().startswith(path+'.')
        def snapshot():
            return sorted((a.get_name(),a.get_actor_enable_collision(),a.get_actor_location().to_tuple(),
                           a.get_actor_scale3d().to_tuple(),a.get_actor_rotation().to_tuple())
                          for a in actors.get_all_level_actors() if not a.actor_has_tag(sector_tag))
        initial = snapshot()
        place_sectors(theme)
        expected = check(theme)
        assert snapshot()==initial
        assert expected and levels.save_current_level()
        assert levels.load_level(path)
        assert check(theme)==expected and snapshot()==initial
        u.log('CASTER sectors verified '+path)
