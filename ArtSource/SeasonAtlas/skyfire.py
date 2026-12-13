"""Independent sprite material on the existing parameter-driven Niagara renderer."""
from author import u,src,edit,material,node,commit,load,art
def create_graph():
    m=material('M_SkyfireRite',two_sided=True,shading_model=u.MaterialShadingModel.MSM_UNLIT,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,used_with_niagara_sprites=True)
    slot=next(getattr(u.SceneTextureId,n) for n in dir(u.SceneTextureId) if n.replace('_','').lower()=='ppicustomstencil')
    pins=[('UV',node(m,'TextureCoordinate',-715,-260),''),
          ('EffectTime',node(m,'ScalarParameter',-715,-65,parameter_name='EffectTime'),''),
          ('EffectState',node(m,'VectorParameter',-715,121,parameter_name='EffectState',default_value=u.LinearColor(.4,1.,7.,0.)),'RGBA'),
          ('Tint',node(m,'VectorParameter',-715,332,parameter_name='Tint',default_value=u.LinearColor(1.,.37,.12,1.)),'RGBA'),
          ('Mask',node(m,'SceneTexture',-715,542,scene_texture_id=slot),'Color')]
    inputs=[]
    for name,_,_ in pins:
        pin=u.CustomInput()
        pin.set_editor_property('input_name',name)
        inputs.append(pin)
    out=u.CustomOutput()
    out.set_editor_properties(dict(output_name='OutColor',output_type=u.CustomMaterialOutputType.CMOT_FLOAT3))
    graph=node(m,'Custom',-289,13,inputs=inputs,additional_outputs=[out],code=(src/'SkyfireRite.hlsl').read_text(),output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)
    for name,pin,channel in pins:assert edit.connect_material_expressions(pin,channel,graph,name)
    assert edit.connect_material_property(graph,'OutColor',u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert edit.connect_material_property(graph,'',u.MaterialProperty.MP_OPACITY)
    return m

def build():
    m=load("/Game/GameAssets/SeasonAtlas/M_SkyfireRite") or create_graph()
    m.modify()
    graph,=[n for n in edit.get_material_expressions(m) if isinstance(n,u.MaterialExpressionCustom)]
    graph.modify()
    graph.set_editor_property("code",(src/"SkyfireRite.hlsl").read_text())
    commit(m)
    assert u.RogueEditorAssetUtils.validate_niagara_system(load(art+'Niagara/NS_BossMonument'),1)
    u.log('ATLAS SkyfireRite saved, renderer checked')