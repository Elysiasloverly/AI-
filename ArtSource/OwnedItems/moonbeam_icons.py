"""Run build() in the UE editor to update only the three Moonbeam icon instances."""
from pathlib import Path
import struct
import unreal as u

SOURCE = Path(__file__).resolve().with_name('T_MoonbeamIcons.png')
ART = '/Game/GameAssets/ArtDirection'
THEME = ART + '/Completion/DA_ArtPresentation'
TEXTURES = ART + '/OwnedItems/Textures'
MATERIALS = ART + '/OwnedItems/Materials'
MASTER = MATERIALS + '/M_MoonbeamIcons'
SLOTS = (
    ('weapon_icons', 'HellTowerCount', ART + '/Completion/Materials/MI_Icon_04'),
    ('card_icons', 'HellTowerCount', MATERIALS + '/MI_Card_HellTowerCount'),
    ('card_icons', 'HellTowerDamageRamp', MATERIALS + '/MI_Card_HellTowerDamageRamp'),
)
lib = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()


def instances():
    theme = lib.load_asset(THEME)
    for field, upgrade, path in SLOTS:
        # Python exposes ERogueUpgradeType in uppercase snake case.
        icons = theme.get_editor_property(field)
        matches = [icon for key, icon in icons.items()
                   if upgrade.lower() in str(key).replace('_', '').lower()]
        if len(matches) != 1 or matches[0] != lib.load_asset(path):
            raise ValueError(f'Check the current icon binding for {field}.{upgrade}: {matches}')
        yield matches[0]


def save(asset):
    if not lib.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError('Could not save ' + asset.get_path_name())


def import_texture():
    with SOURCE.open('rb') as f:
        header = f.read(26)
    if header[:8] != b'\x89PNG\r\n\x1a\n' or header[16:] != struct.pack('>IIBB', 2172, 724, 8, 6):
        raise ValueError('Expected the three-cell RGBA Moonbeam sprite sheet')
    task = u.AssetImportTask()
    task.set_editor_properties(dict(filename=str(SOURCE), destination_path=TEXTURES,
                                    automated=True, replace_existing=True, save=False))
    tools.import_asset_tasks([task])
    tex = lib.load_asset(TEXTURES + '/' + SOURCE.stem)
    assert isinstance(tex, u.Texture2D) and tex in task.get_objects()
    tex.modify()
    # Three 256px cells with filtered mips for tiny HUD slots.
    tex.set_editor_properties(dict(
        srgb=True, lod_group=u.TextureGroup.TEXTUREGROUP_UI,
        compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,
        address_x=u.TextureAddress.TA_CLAMP, address_y=u.TextureAddress.TA_CLAMP,
        never_stream=True, mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
        filter=u.TextureFilter.TF_TRILINEAR,
        power_of_two_mode=u.TexturePowerOfTwoSetting.RESIZE_TO_SPECIFIC_RESOLUTION,
        resize_during_build_x=768, resize_during_build_y=256))
    save(tex)
    return tex


def make_material(tex):
    if lib.does_asset_exist(MASTER):
        mat = lib.load_asset(MASTER)
        assert isinstance(mat, u.Material)
        edit.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset('M_MoonbeamIcons', MATERIALS, u.Material, u.MaterialFactoryNew())
    mat.set_editor_properties(dict(material_domain=u.MaterialDomain.MD_UI,
                                   blend_mode=u.BlendMode.BLEND_TRANSLUCENT))

    def node(kind, x, y, **props):
        expression = edit.create_material_expression(mat, kind, x, y)
        if props:
            expression.set_editor_properties(props)
        return expression

    uv = node(u.MaterialExpressionTextureCoordinate, -900, 0)
    column = node(u.MaterialExpressionScalarParameter, -900, 200, parameter_name='Column')
    pins = []
    for key in ('UV', 'Column'):
        pin = u.CustomInput()
        pin.set_editor_property('input_name', key)
        pins.append(pin)
    crop = node(u.MaterialExpressionCustom, -540, 0, inputs=pins,
                code='return float2((UV.x + Column) / 3.0, UV.y);',
                output_type=u.CustomMaterialOutputType.CMOT_FLOAT2)
    sample = node(u.MaterialExpressionTextureSample, -300, 0, texture=tex)
    assert edit.connect_material_expressions(uv, '', crop, 'UV')
    assert edit.connect_material_expressions(column, '', crop, 'Column')
    assert edit.connect_material_expressions(crop, '', sample, '')
    assert edit.connect_material_property(sample, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert edit.connect_material_property(sample, 'A', u.MaterialProperty.MP_OPACITY)
    edit.recompile_material(mat)
    save(mat)
    return mat


def verify():
    tex = lib.load_asset(TEXTURES + '/' + SOURCE.stem)
    master = lib.load_asset(MASTER)
    assert tex and master and tex in edit.get_used_textures(master)
    assert master.get_editor_property('material_domain') == u.MaterialDomain.MD_UI
    for index, inst in enumerate(instances()):
        assert inst.get_editor_property('parent') == master, inst
        assert edit.get_material_instance_scalar_parameter_value(inst, 'Column') == index, inst
        u.log(f'MOON_ICON {index} {inst.get_name()}')
    u.log('MOON_ICON PASS three separate UI bindings')
    return True


def build():
    if not __debug__:
        raise RuntimeError('Run in the UE editor with assertions enabled')
    icons = list(instances())
    master = make_material(import_texture())
    for index, inst in enumerate(icons):
        inst.modify()
        edit.set_material_instance_parent(inst, master)
        edit.clear_all_material_instance_parameters(inst)
        assert edit.set_material_instance_scalar_parameter_value(inst, 'Column', float(index))
        edit.update_material_instance(inst)
    verify()
    for inst in icons:
        save(inst)
    return True
