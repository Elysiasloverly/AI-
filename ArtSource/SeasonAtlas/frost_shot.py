"""Rebuild the three dedicated player Frost Shot passes in the UE editor."""
from author import src,load,lib,art,dest,node,commit,edit,u,save

def source(name):
    return (src/(name+'.hlsl')).read_text(encoding='utf-8-sig')+'\n'

def paint(name, dims):
    path=dest+'/M_'+name
    m=load(path) or lib.duplicate_asset(dest+'/M_SkyfireRite',path)
    assert m and m.get_name()=='M_'+name
    m.modify()
    m.set_editor_property('disable_depth_test',name=='FrostBreak')
    graph=edit.get_material_expressions(m)
    shader,=[n for n in graph if isinstance(n,u.MaterialExpressionCustom) and n.get_editor_property('additional_outputs')]
    shader.modify()
    params={str(n.get_editor_property('parameter_name')):n for n in graph
            if isinstance(n,(u.MaterialExpressionScalarParameter,u.MaterialExpressionVectorParameter))}
    params['EffectState'].modify()
    params['EffectState'].set_editor_property('default_value',u.LinearColor(1800.,.24,*dims))
    params['EffectTime'].modify()
    params['EffectTime'].set_editor_property('default_value',0.)
    if not any(isinstance(n,u.MaterialExpressionTime) for n in graph):
        clock=node(m,'Time',-1570,280)
        delta=node(m,'Subtract',-850,365)
        assert edit.connect_material_expressions(clock,'',delta,'A')
        assert edit.connect_material_expressions(params['EffectTime'],'',delta,'B')
        assert edit.connect_material_expressions(delta,'',shader,'EffectTime')
    shader.set_editor_property('code',source('Brush')+source('FrostStroke')+source(name))
    return commit(m)

def build():
    path=dest+'/NS_FrostShot'
    ns=load(path)
    if not ns:
        ns=lib.duplicate_asset(art+'Niagara/NS_BossMonument',path)
    ns.modify()
    u.RogueEditorAssetUtils.add_niagara_accent_parameters(ns)
    save(ns)
    assert ns and u.RogueEditorAssetUtils.validate_niagara_system(ns,1)
    configs=[
        ('Projectiles/BP_RogueProjectile','flight_stroke','FrostShot',(536.,180.)),
        ('Effects/WeaponCast/BP_CastFrost','accent_stroke','FrostCast',(258.,258.)),
        ('Effects/WeaponImpact/BP_ImpactFrost','accent_stroke','FrostBreak',(366.,366.))]
    for bpname,key,name,size in configs:
        mat=paint(name,size)
        bp=load('/Game/BP/'+bpname)
        default=u.get_default_object(bp.generated_class())
        stroke=default.get_editor_property(key)
        dims=u.Vector2D(*size)
        if (stroke.get_editor_property('system')!=ns or stroke.get_editor_property('artwork')!=mat
                or stroke.get_editor_property('size')!=dims):
            bp.modify()
            default.modify()
            stroke=u.RogueNiagaraStroke()
            stroke.set_editor_properties(dict(system=ns,artwork=mat,size=dims))
            default.set_editor_property(key,stroke)
            u.BlueprintEditorLibrary.compile_blueprint(bp)
            save(bp)
            default=u.get_default_object(bp.generated_class())
        assert default.get_editor_property(key).get_editor_property('artwork')==mat
        u.log('FROSTSHOT '+bpname+' / '+str(default.get_editor_property(key)))
