"""Build only the two Frost Pursuit materials and its ice cluster."""
from author import src,load,lib,art,dest,node,expr,commit,edit,u,meshpath,import_meshes

def source(n):
    return (src/(n+'.hlsl')).read_text(encoding='utf-8-sig')

def paint(name,code,mesh=False):
    path=dest+'/'+name
    m=load(path) or lib.duplicate_asset(dest+'/M_SkyfireRite',path)
    assert m and m.get_path_name()==path+'.'+name
    m.modify()
    m.set_editor_property('disable_depth_test',True)
    expressions=edit.get_material_expressions(m)
    shader,=[n for n in expressions if isinstance(n,u.MaterialExpressionCustom) and n.get_editor_property('additional_outputs')]
    shader.modify()
    shader.set_editor_property('code',code)
    params={str(n.get_editor_property('parameter_name')):n for n in expressions if isinstance(n,(u.MaterialExpressionScalarParameter,u.MaterialExpressionVectorParameter))}
    params['EffectState'].modify()
    params['EffectState'].set_editor_property('default_value',u.LinearColor(1.,0.,1.,0.) if mesh else u.LinearColor(.66,1.,33.,0.))
    if mesh:
        m.set_editor_property('used_with_niagara_mesh_particles',True)
        params['EffectTime'].modify()
        params['EffectTime'].set_editor_property('default_value',.155)
        wpo=[n for n in expressions if isinstance(n,u.MaterialExpressionCustom) and n!=shader]
        if wpo:
            offset,=wpo
            offset.modify()
            offset.set_editor_property('code',source('FrostRise'))
        else:
            inp={'XY':node(m,'TextureCoordinate',-1140,800,coordinate_index=1),
                 'HeightId':node(m,'TextureCoordinate',-1140,960,coordinate_index=2),
                 'EffectTime':params['EffectTime'],'EffectState':(params['EffectState'],'RGBA')}
            expr(m,source('FrostRise'),inp,'WORLD_POSITION_OFFSET',y=760)
    return commit(m)

def build(refresh=False):
    paint('M_FrostPursuit',source('Brush')+source('BrushInputs')+source('FrostPursuit')+source('BrushOutput'))
    mat=paint('M_FrostCrystal',source('FrostCrystal'),True)
    import_meshes(['FrostBloom'],mat,refresh)
    mesh=load(meshpath('FrostBloom'))
    sm=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    nanite=sm.get_nanite_settings(mesh)
    if nanite.get_editor_property('enabled'):
        nanite.set_editor_property('enabled',False)
        sm.set_nanite_settings(mesh,nanite,True)
    mesh.set_material(0,mat)
    assert sm.get_num_uv_channels(mesh,0)>=3
    assert lib.save_loaded_asset(mesh,only_if_is_dirty=False)
    assert u.RogueEditorAssetUtils.validate_niagara_system(load(art+'Niagara/NS_BossMonument'),1)
    assert load(art+'Niagara/NS_AuthoredMesh')
    u.log('FROST verified '+mesh.get_path_name())