"""Add the horizon to existing levels without replacing hand placed art or touching gameplay."""
from author import u, load, meshpath, actors, levels, editor, import_meshes, material, node, expr, commit, dest, palettes
tag='Baka.Horizon'
def frame_sky(actor,theme,scale,x,y):
    # Preserve the lake bed top at -610 cm as the distant silhouettes come down.
    height={'Forest':.54,'SakuraShrine':.39,'MistyIceLake':.40,
            'MoonBamboo':.49,'ScarletClock':.42}[theme]
    actor.set_actor_scale3d(u.Vector(scale,scale,scale*height))
    actor.set_actor_location(u.Vector(x,y,-610.*scale*(1.-height)),False,True)

def install(path,theme,mat):
    assert levels.load_level(path),path
    def invariant():
        return sorted((a.get_name(),a.get_actor_enable_collision(),a.get_actor_location().to_tuple()) for a in actors.get_all_level_actors() if not a.actor_has_tag(tag))
    before=invariant()
    old=[a for a in actors.get_all_level_actors() if a.actor_has_tag(tag)]
    assert len(old)<=1
    source,=[a for a in actors.get_all_level_actors() if a.get_actor_label() in ('Combined_Environment','ForestV3_Refined_Environment')]
    origin,extent=source.get_actor_bounds(False)
    scale=extent.x/17460.
    mesh=load(meshpath('Horizon'+theme))
    a=old[0] if old else actors.spawn_actor_from_object(mesh,u.Vector(origin.x,origin.y,0))
    a.modify()
    comp=a.get_component_by_class(u.StaticMeshComponent)
    comp.modify()
    comp.set_static_mesh(mesh)
    a.set_actor_label('Horizon_'+theme)
    a.set_folder_path('SeasonAtlas/Horizon')
    a.set_editor_property('tags',[tag])
    a.set_actor_enable_collision(False)
    comp.set_collision_profile_name('NoCollision')
    comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    comp.set_editor_property('generate_overlap_events',False)
    comp.set_cast_shadow(False)
    comp.set_material(0,mat)
    frame_sky(a,theme,scale,origin.x,origin.y)
    assert before==invariant()
    assert editor.get_editor_world().get_path_name().startswith(path+'.')
    assert levels.save_current_level()
    assert levels.load_level(path)
    placed,=[a for a in actors.get_all_level_actors() if a.actor_has_tag(tag)]
    assert not placed.get_actor_enable_collision() and invariant()==before
    assert placed.get_component_by_class(u.StaticMeshComponent).get_editor_property('static_mesh').get_name()==mesh.get_name()
    u.log('HORIZON verified '+path+' scale='+str(scale))
def landscape_material():
    mat=load(dest+'/M_FarLandscape')
    if not mat:
        mat=material('M_FarLandscape',two_sided=True,used_with_nanite=True)
        uv=node(mat,'TextureCoordinate',-810,-110)
        expr(mat,"""float u=floor(UV.x+.5);
float3 c=float3(floor(u/32.)/31.,fmod(u,32.)/31.,saturate(UV.y-2.*floor((UV.y+.3)/2.)));
return pow(max(c,.001),2.2);""",dict(UV=uv),'BASE_COLOR')
        expr(mat,"return floor((UV.y+.3)*.5)>.5 ? float3(2.2,.77,.18):float3(.009,.008,.014);",dict(UV=uv),y=200)
        commit(mat)
    else:
        # Auto-detected flags are not persisted by simply loading a map.
        mat.modify()
        mat.set_editor_property('used_with_nanite', True)
        commit(mat)
    assert mat.get_editor_property('used_with_nanite')
    u.log('HORIZON Nanite enabled')
    return mat
def build(refresh=False):
    mat=landscape_material()
    import_meshes(['Horizon'+t for t in palettes],mat,refresh)
    for name in palettes:
        for time in ('Day','Night'):
            install('/Game/Map/'+time+'/Battle_'+name+'_'+time,name,mat)
    install('/Game/Map/Day/Battle_SakuraShrine_Hanami_Day','SakuraShrine',mat)
    for k,name in enumerate(('SakuraShrine','MistyIceLake','MoonBamboo','ScarletClock'),1):
        install('/Game/FourMaps/Map0%d/L_Map0%d'%(k,k),name,mat)
