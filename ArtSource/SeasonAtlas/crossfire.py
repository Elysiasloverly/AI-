"""Build only M_Crossfire for the CrossfireOrb branch of NS_BossMonument."""
from author import u,src,edit,commit,load,lib,art,dest

def build():
    path=dest+'/M_Crossfire'
    # The cloned graph shares the pin layout. Only the new asset is modified.
    m=load(path) or lib.duplicate_asset(dest+'/M_SkyfireRite',path)
    assert m and m.get_path_name()==path+'.M_Crossfire'
    m.modify()
    m.set_editor_property('disable_depth_test',True)
    graph,=[n for n in edit.get_material_expressions(m) if isinstance(n,u.MaterialExpressionCustom)]
    graph.modify()
    graph.set_editor_property('code',(src/'Crossfire.hlsl').read_text(encoding='utf-8-sig'))
    for n in edit.get_material_expressions(m):
        if isinstance(n,u.MaterialExpressionVectorParameter) and str(n.get_editor_property('parameter_name'))=='EffectState':
            n.modify()
            n.set_editor_property('default_value',u.LinearColor(1.,1.,15.,0.))
    commit(m)
    assert u.RogueEditorAssetUtils.validate_niagara_system(load(art+'Niagara/NS_BossMonument'),1)
    u.log('CROSSFIRE saved and checked '+m.get_path_name())