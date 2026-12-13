"""Compile the Niagara brush artwork without changing any systems, emitters or row settings."""
from author import u,src,edit,commit,load,lib,art,dest
def read(file):
    return (src/(file+'.hlsl')).read_text(encoding='utf-8-sig')
def update(m,code,count=1):
    assert m
    nodes=[n for n in edit.get_material_expressions(m) if isinstance(n,u.MaterialExpressionCustom)]
    assert len(nodes)==count,(m,len(nodes))
    if all(n.get_editor_property('code')==code for n in nodes):return
    m.modify()
    for n in nodes:
        n.modify()
        n.set_editor_property('code',code)
    commit(m)
    u.log('FESTIVAL '+m.get_path_name())
def build():
    helpers=read('Brush')
    common=helpers+read('BrushInputs')
    for key,i in [('VoidSeal',16),('Prayer',19),('Solar',21),('Impact',26),('Bloom',30)]:
        path=dest+'/M_'+key
        m=load(path) or lib.duplicate_asset(dest+'/M_SkyfireRite',path)
        assert m and m.get_path_name()==path+'.M_'+key
        m.modify()
        m.set_editor_property('disable_depth_test',True)
        for n in edit.get_material_expressions(m):
            if isinstance(n,u.MaterialExpressionVectorParameter) and str(n.get_editor_property('parameter_name'))=='EffectState':
                n.modify()
                n.set_editor_property('default_value',u.LinearColor(1.,1.,float(i),0.))
        update(m,common+read(key)+read('BrushOutput'))
    update(load(art+'BossSkills/Materials/M_BossFX_VoidPrison'),(src.parent/'BossSkills/Shaders/VoidPrison.hlsl').read_text(encoding='utf-8-sig'),2)
    for key in ('Core','Ribbon','Crown','Warning'):
        update(load(art+'Niagara/M_Astral'+key),helpers+read('Astral'))
    assert u.RogueEditorAssetUtils.validate_niagara_system(load(art+'Niagara/NS_BossMonument'),1)
    u.log('FESTIVAL ready')