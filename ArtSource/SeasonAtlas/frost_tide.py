"""FrostBlade's ranged crescent only. Run frost_tide.build() from UE Python."""
from author import art, dest, load, lib, u, edit, material, meshpath, import_meshes, node, expr, save, commit
from frost_shot import source
from spell_palette import paint

def build(refresh=False):
    wake=paint('MoonWave')
    mat=material('M_TideGlass',shading_model=u.MaterialShadingModel.MSM_UNLIT,
                 two_sided=True,used_with_niagara_mesh_particles=True,used_with_nanite=True)
    clock=node(mat,'Time',-1010,200)
    drift=node(mat,'VectorParameter',-1010,340,parameter_name='Drift',default_value=u.LinearColor(1.,0.,1.,0.))
    pins={'ClockT':clock,'Drift':(drift,'RGBA')}
    expr(mat,source('TideGlass'),dict(pins,UV=node(mat,'TextureCoordinate',-1010,-60),
         SliceXY=node(mat,'TextureCoordinate',-1010,-250,coordinate_index=1)))
    expr(mat,source('TideFlow'),dict(pins,Offset=node(mat,'TextureCoordinate',-1010,660,coordinate_index=1),
         Key=node(mat,'TextureCoordinate',-1010,850,coordinate_index=2)),'WORLD_POSITION_OFFSET',y=540)
    commit(mat)
    import_meshes(['FrostTide'],mat,refresh)
    mesh=load(meshpath('FrostTide'))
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
    bp=load('/Game/BP/Projectiles/FrostBlade/BP_RogueFrostSwordWave')
    obj=u.get_default_object(bp.generated_class())
    stroke=obj.get_editor_property('spell_stroke')
    assert stroke.get_editor_property('artwork')==wake
    assert stroke.get_editor_property('system')==load(dest+'/NS_PlayerSpell')
    if obj.get_editor_property('ice_crest')!=mesh:
        bp.modify()
        obj.modify()
        obj.set_editor_property('ice_crest',mesh)
        u.BlueprintEditorLibrary.compile_blueprint(bp)
        save(bp)
    assert u.get_default_object(bp.generated_class()).get_editor_property('ice_crest')==mesh
    u.log('TIDE verified '+mesh.get_path_name()+' '+str(mesh.get_bounds()))
