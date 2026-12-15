"""UE 5.9. Rebuild the title plate and editable main-menu widget only."""
from pathlib import Path
import unreal as u
base = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
home = base / "ArtSource/MenuStory/Dawn"
folder = "/Game/GameAssets/ArtDirection/MenuStory"
assets = u.EditorAssetLibrary
utils = u.RogueEditorAssetUtils
edit = u.MaterialEditingLibrary

def texture(stem, ink=False):
    task = u.AssetImportTask()
    task.set_editor_properties(dict(filename=str(home / (stem + '.png')), destination_path=folder+'/Textures',
        destination_name=stem, automated=True, replace_existing=True, save=False))
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex, = (x for x in task.get_objects() if isinstance(x,u.Texture2D))
    assert tex.get_path_name().split('.')[0] == folder+'/Textures/'+stem, tex
    assert (tex.blueprint_get_size_x(),tex.blueprint_get_size_y()) == ((1536,768) if ink else (1920,1080))
    tex.set_editor_properties(dict(srgb=True, never_stream=True, max_texture_size=2048,
        lod_group=u.TextureGroup.TEXTUREGROUP_UI, compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,
        mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS, address_x=u.TextureAddress.TA_CLAMP,
        address_y=u.TextureAddress.TA_CLAMP,filter=u.TextureFilter.TF_BILINEAR))
    return tex

def backdrop(plate):
    m = assets.load_asset(folder+'/Materials/M_MenuStoryBackdrop')
    assert m
    m.modify()
    edit.delete_all_material_expressions(m)
    def node(cls,x,y,**props):
        exp = edit.create_material_expression(m,getattr(u,'MaterialExpression'+cls),x,y)
        if props: exp.set_editor_properties(props)
        return exp
    def custom(x,y,code,names,components=3):
        inputs=[]
        for name in names:
            entry=u.CustomInput()
            entry.set_editor_property('input_name',name)
            inputs.append(entry)
        return node('Custom',x,y,code=code,inputs=inputs,output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+str(components)))
    clock=node('Time',-1400,0)
    uv=custom(-1100,0,(home/'Ripple.hlsl').read_text(encoding='utf8'),['ClockS'],2)
    paint=node('TextureSample',-770,0,texture=plate)
    color=custom(-320,0,'return Ink * float3(.858,.813,.772);', ['Ink'])
    for f,t,slot in [(clock,uv,'ClockS'),(uv,paint,'UVs'),(paint,color,'Ink')]:
        assert edit.connect_material_expressions(f,'',t,slot),slot
    assert edit.connect_material_property(color,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    u.RogueUIPolishBuilder.configure_menu_backdrop(m)
    edit.recompile_material(m)
    return m

def apply(save=False):
    plate=texture('T_DawnLake')
    marks=texture('T_DawnInk',True)
    mat=backdrop(plate)
    menu=assets.load_asset('/Game/UMG/Menus/MainMenu/WBP_MainMenu')
    body=assets.load_asset('/Game/UMG/Fonts/F_BakaUI')
    title=assets.load_asset('/Game/UMG/Fonts/F_BakaDisplay')
    logo=assets.load_asset('/Game/GameAssets/UI/Branding/T_BakaLogo')
    assert u.RogueUIPolishBuilder.build_main_menu(menu,body,title,logo)
    assert utils.validate_blueprint(menu)
    if save:
        for asset in (plate,marks,mat,menu):
            assert utils.save_asset(asset),asset
    u.log("PaperDawn: "+("saved" if save else "transient preview"))
if __name__ == '__main__':
    apply(True)
