"""Build the four UI materials from the original 2x2 sheet in UE's Python editor."""
from pathlib import Path
import unreal as u

SOURCE = Path(__file__).resolve().with_name('T_ElementalCards.png')
ROOT = '/Game/GameAssets/ArtDirection/OwnedItems/'
THEME = '/Game/GameAssets/ArtDirection/Completion/DA_ArtPresentation'
COLUMNS = ('RocketGroundSlow', 'LaserRefractionRetention', 'HellTowerLifesteal', 'MortarSplashCount')
lib = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()


def save(obj):
    if not lib.save_loaded_asset(obj, only_if_is_dirty=False):
        raise RuntimeError(obj.get_path_name())


def material(name, kind, factory):
    path = ROOT + 'Materials/' + name
    if lib.does_asset_exist(path):
        return lib.load_asset(path)
    return tools.create_asset(name, ROOT + 'Materials', kind, factory())


def build():
    task = u.AssetImportTask()
    task.set_editor_properties(dict(filename=str(SOURCE), destination_path=ROOT + 'Textures',
                                    automated=True, replace_existing=True, save=False))
    tools.import_asset_tasks([task])
    tex = lib.load_asset(ROOT + 'Textures/' + SOURCE.stem)
    assert isinstance(tex, u.Texture2D)
    tex.modify()
    tex.set_editor_properties(dict(
        srgb=True, lod_group=u.TextureGroup.TEXTUREGROUP_UI,
        compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,
        address_x=u.TextureAddress.TA_CLAMP, address_y=u.TextureAddress.TA_CLAMP,
        never_stream=True, mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
        filter=u.TextureFilter.TF_TRILINEAR,
        power_of_two_mode=u.TexturePowerOfTwoSetting.RESIZE_TO_SPECIFIC_RESOLUTION,
        resize_during_build_x=512, resize_during_build_y=512))
    save(tex)
    master = material('M_ElementalCards', u.Material, u.MaterialFactoryNew)
    edit.delete_all_material_expressions(master)
    master.set_editor_properties(dict(material_domain=u.MaterialDomain.MD_UI,
                                      blend_mode=u.BlendMode.BLEND_TRANSLUCENT))

    def expr(kind, x, y, **params):
        node = edit.create_material_expression(master, kind, x, y)
        if params:
            node.set_editor_properties(params)
        return node

    uv = expr(u.MaterialExpressionTextureCoordinate, -900, 0, u_tiling=.5, v_tiling=.5)
    offset = expr(u.MaterialExpressionVectorParameter, -900, 240, parameter_name='Offset')
    xy = expr(u.MaterialExpressionComponentMask, -620, 240, r=True, g=True, b=False, a=False)
    add = expr(u.MaterialExpressionAdd, -440, 0)
    sample = expr(u.MaterialExpressionTextureSample, -215, 0, texture=tex)
    assert edit.connect_material_expressions(offset, '', xy, '')
    assert edit.connect_material_expressions(uv, '', add, 'A')
    assert edit.connect_material_expressions(xy, '', add, 'B')
    assert edit.connect_material_expressions(add, '', sample, '')
    assert edit.connect_material_property(sample, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert edit.connect_material_property(sample, 'A', u.MaterialProperty.MP_OPACITY)
    edit.recompile_material(master)
    save(master)
    theme = lib.load_asset(THEME)
    icons = dict(theme.get_editor_property('card_icons'))
    keys = {str(node.get_editor_property('node_id')): node.get_editor_property('upgrade_type')
            for node in lib.load_asset('/Game/Data/Progression/DA_UpgradeTree').get_editor_property('nodes')}
    for index, name in enumerate(COLUMNS):
        inst = material('MI_Card_' + name, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew)
        inst.modify()
        edit.set_material_instance_parent(inst, master)
        value = u.LinearColor(.5 * (index % 2), .5 * (index // 2), 0, 1)
        assert edit.set_material_instance_vector_parameter_value(inst, 'Offset', value)
        edit.update_material_instance(inst)
        assert edit.get_material_instance_vector_parameter_value(inst, 'Offset') == value
        save(inst)
        icons[keys['Card.' + name]] = inst
    theme.set_editor_property('card_icons', icons)
    save(theme)
    u.log('ELEMENTAL_ICONS_OK ' + str(len(icons)))

