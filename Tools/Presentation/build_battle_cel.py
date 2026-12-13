"""Run in the UE Python editor to rebuild only M_BattleCel from BattleCel.hlsl."""
from pathlib import Path
import unreal as ue

editor = ue.MaterialEditingLibrary
folder = '/Game/GameAssets/Lighting'
name = 'M_BattleCel'
path = folder + '/' + name
shader_path = Path(__file__).resolve().with_name('BattleCel.hlsl')


def enum_item(cls, name):
    for field in dir(cls):
        if field.replace('_', '').lower() == name.lower():
            return getattr(cls, field)
    raise ValueError((name, dir(cls)))


def create_material():
    shader = shader_path.read_text(encoding='utf-8-sig')
    library = ue.EditorAssetLibrary
    if library.does_asset_exist(path):
        mat = library.load_asset(path)
        if not isinstance(mat, ue.Material) or mat.get_editor_property('material_domain') != ue.MaterialDomain.MD_POST_PROCESS:
            raise RuntimeError('Unexpected asset at ' + path)
        editor.delete_all_material_expressions(mat)
    else:
        mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
    assert mat
    mat.set_editor_property('material_domain', ue.MaterialDomain.MD_POST_PROCESS)
    nodes = []
    for pin, kind in [('Beauty', 'PostProcessInput0'), ('DepthData', 'SceneDepth'),
                      ('Normals', 'WorldNormal'), ('Tags', 'CustomStencil'),
                      ('MarkedDepth', 'CustomDepth'), ('Albedo', 'BaseColor')]:
        node = editor.create_material_expression(mat, ue.MaterialExpressionSceneTexture, -785, len(nodes)*185)
        node.set_editor_property('scene_texture_id', enum_item(ue.SceneTextureId, 'PPI' + kind))
        nodes.append((pin, node, 'Color'))
    for pin, default in [('Night', 0.), ('Dusk', 0.), ('Strength', 1.), ('Projection', 0.)]:
        node = editor.create_material_expression(mat, ue.MaterialExpressionScalarParameter, -460, (len(nodes)-6)*185)
        node.set_editor_properties(dict(parameter_name=pin, default_value=default))
        nodes.append((pin, node, ''))
    center = editor.create_material_expression(mat, ue.MaterialExpressionVectorParameter, -460, 775)
    center.set_editor_properties(dict(parameter_name='Anchor', default_value=ue.LinearColor(0,0,0,1)))
    nodes.append(('Anchor', center, 'RGB'))
    key = editor.create_material_expression(mat, ue.MaterialExpressionVectorParameter, -460, 965)
    key.set_editor_properties(dict(parameter_name='SunDir', default_value=ue.LinearColor(.72,-.36,.60,1)))
    nodes.append(('SunDir', key, 'RGB'))
    world = editor.create_material_expression(mat, ue.MaterialExpressionWorldPosition, -460, 1155)
    nodes.append(('Place', world, ''))
    code = editor.create_material_expression(mat, ue.MaterialExpressionCustom, -175, 235)
    inputs = []
    for key, node, channel in nodes:
        entry = ue.CustomInput()
        entry.set_editor_property('input_name', key)
        inputs.append(entry)
    code.set_editor_properties(dict(code=shader, inputs=inputs, output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3))
    for key, node, channel in nodes:
        ok = editor.connect_material_expressions(node, channel, code, key)
        if not ok:
            ok = editor.connect_material_expressions(node, '', code, key)
        assert ok, key
    assert editor.connect_material_property(code, '', ue.MaterialProperty.MP_EMISSIVE_COLOR)
    editor.recompile_material(mat)
    if not library.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError('Could not save ' + path)
    ue.log('BATTLE_CEL: saved ' + mat.get_path_name() + ' ' + str(mat.get_editor_property('blendable_location')))


create_material()
