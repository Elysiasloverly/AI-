"""Run silver_moon.build() in the editor. Only touch the Silver assets."""
from author import load, lib, dest, node, expr, material, commit, u, meshpath, import_meshes, save, art
from frost_shot import source

def bind_relic(refresh=False):
    mat=material('M_SilverJewel',shading_model=u.MaterialShadingModel.MSM_UNLIT,
                 two_sided=True,used_with_niagara_mesh_particles=True)
    clock=node(mat,'Time',-890,180)
    expr(mat,source('SilverJewel'),{'UV':node(mat,'TextureCoordinate',-890,0),'ClockT':clock})
    expr(mat,'''float id=HeightId.y, s=UV.y;
    return float3(0.,0.,step(.5,id)*s*(6.*sin(8.*s-ClockT*7.+id)+2.*sin(17.*s-ClockT*9.)));''',
         {'UV':node(mat,'TextureCoordinate',-920,380),'ClockT':clock,
          'HeightId':node(mat,'TextureCoordinate',-920,620,coordinate_index=2)},'WORLD_POSITION_OFFSET',y=460)
    commit(mat)
    import_meshes(['SilverMoon'],mat,refresh)
    mesh=load(meshpath('SilverMoon'))
    sm=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    nanite=sm.get_nanite_settings(mesh)
    if nanite.get_editor_property('enabled'):
        nanite.set_editor_property('enabled',False)
        sm.set_nanite_settings(mesh,nanite,True)
    if mesh.get_material(0)!=mat:
        mesh.set_material(0,mat)
        save(mesh)
    assert sm.get_num_uv_channels(mesh,0)>=3
    assert u.RogueEditorAssetUtils.validate_niagara_system(load(art+'Niagara/NS_AuthoredMesh'),1)
    bp=load('/Game/BP/Projectiles/BP_RogueOrbitingBlade')
    obj=u.get_default_object(bp.generated_class())
    stroke=obj.get_editor_property('spell_stroke')
    assert stroke.get_editor_property('artwork')==load(dest+'/M_Spell_Silver')
    assert stroke.get_editor_property('system')==load(dest+'/NS_PlayerSpell')
    size=u.Vector2D(504,504)
    if obj.get_editor_property('moon_relic')!=mesh or stroke.get_editor_property('size')!=size:
        bp.modify()
        obj.modify()
        stroke.set_editor_property('size',size)
        obj.set_editor_properties(dict(moon_relic=mesh,spell_stroke=stroke))
        u.BlueprintEditorLibrary.compile_blueprint(bp)
        save(bp)
    assert u.get_default_object(bp.generated_class()).get_editor_property('moon_relic')==mesh
    u.log('SILVER verified '+mesh.get_path_name()+' '+str(mesh.get_bounds()))

def build(refresh=False):
    from spell_palette import paint
    paint('Silver')
    for part,recipe in [('Cast','SilverCast'),('Impact','SilverHit')]:
        mat=paint(part+'Silver',recipe,through=True)
        bp=load('/Game/BP/Effects/Weapon'+part+'/BP_'+part+'Silver')
        assert u.get_default_object(bp.generated_class()).get_editor_property('accent_stroke').get_editor_property('artwork')==mat
    bind_relic(refresh)
