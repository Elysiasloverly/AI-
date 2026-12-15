"""Baka editor. Run after model.py. Only the two existing plush components are rebound."""
from pathlib import Path
import unreal as u
import sys
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
home=root/'ArtSource/Player/Snowbell'
sys.path.insert(0,str(root/'ArtSource/SeasonAtlas'))
from author import node,expr,tools,edit,load,save
sm=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
lib=u.EditorAssetLibrary
folder='/Game/GameAssets/Player/Snowbell'
meshpath=folder+'/SM_Blue_Bow_Fairy_Snowbell/StaticMeshes/SM_Blue_Bow_Fairy_Snowbell'
oldpath='/Game/GameAssets/CharacterAssetse/Bow_Fairy/06_Blue_Bow_Fairy_UEFixed'
roles={'/Game/BP/Player/BP_RogueCharacter':'Sphere_GEN_VARIABLE','/Game/BP/MainMenu/MainMenu_Baka':'StaticMesh1_GEN_VARIABLE'}
get=lambda o,p:o.get_editor_property(p)
log=lambda s:u.log('IceDoll '+str(s))

def import_glb(stem):
    t=u.AssetImportTask()
    t.set_editor_properties(dict(filename=str(home/(stem+'.glb')),destination_path='/Game/GameAssets/Player/Snowbell',destination_name=stem,automated=True,replace_existing=True,save=False))
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    m,=[x for x in t.get_objects() if isinstance(x,u.StaticMesh)]
    log(str(m.get_path_name()))
    log([str(m.get_bounding_box()),sm.get_number_verts(m,0),sm.get_num_uv_channels(m,0),sm.get_simple_collision_count(m)])
    return m

def fabric():
    name='M_Snowbell'
    m=load(folder+'/'+name)
    if m:
        m.modify()
        edit.delete_all_material_expressions(m)
    else:m=tools.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    m.set_editor_properties(dict(two_sided=True,shading_model=u.MaterialShadingModel.MSM_DEFAULT_LIT,blend_mode=u.BlendMode.BLEND_OPAQUE))
    coords={key:node(m,'TextureCoordinate',-1300,-780+i*160,coordinate_index=i) for i,key in enumerate(('St','XY','ZT','Detail'))}
    pins=dict(**coords,N=node(m,'PixelNormalWS',-1300,-93),
        ClockT=node(m,'Time',-1300,255),Blink=node(m,'ScalarParameter',-1300,458,parameter_name='BlinkValue',use_custom_primitive_data=True,primitive_data_index=24),
        Driver=node(m,'ScalarParameter',-1300,658,parameter_name='BlinkDriver',use_custom_primitive_data=True,primitive_data_index=25))
    inputs=[]
    for key in pins:
        pin=u.CustomInput()
        pin.set_editor_property('input_name',key)
        inputs.append(pin)
    extra=u.CustomOutput()
    extra.set_editor_properties(dict(output_name='FillColor',output_type=u.CustomMaterialOutputType.CMOT_FLOAT3))
    ns=node(m,'Custom',-594,-540,inputs=inputs,code=(home/'Plush.hlsl').read_text(encoding='utf8'),additional_outputs=[extra],output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
    for key,n in pins.items():assert edit.connect_material_expressions(n,'',ns,key),key
    assert edit.connect_material_property(ns,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert edit.connect_material_property(ns,'FillColor',u.MaterialProperty.MP_BASE_COLOR)
    for prop,f,y in [('SPECULAR',.04,0),('ROUGHNESS',.94,155)]:
        assert edit.connect_material_property(node(m,'Constant',-420,y,r=f),'',getattr(u.MaterialProperty,'MP_'+prop))
    expr(m,(home/'Wings.hlsl').read_text(encoding='utf8'),{k:pins[k] for k in ('XY','ZT','ClockT')},'WORLD_POSITION_OFFSET',y=451)
    edit.recompile_material(m)
    return m

def components():
    system=u.get_engine_subsystem(u.SubobjectDataSubsystem)
    f=u.SubobjectDataBlueprintFunctionLibrary
    out=[]
    for path,name in roles.items():
        b=u.load_asset(path)
        found=[]
        for h in system.k2_gather_subobject_data_for_blueprint(b):
            c=f.get_object_for_blueprint(f.get_data(h),b)
            if isinstance(c,u.StaticMeshComponent) and c.get_name()==name:
                assert get(c,'static_mesh').get_path_name().split('.')[0] in (oldpath,meshpath)
                found.append((b,c))
        assert len(found)==1,(path,len(found))
        out+=found
    return out
def build(persist=False):
    roles_before=components()
    m=fabric()
    mesh=import_glb('SM_Blue_Bow_Fairy_Snowbell')
    other=import_glb('SM_Blue_Bow_Fairy_Snowbell_Far')
    for model in [mesh,other]:
        model.modify()
        settings=sm.get_nanite_settings(model)
        settings.set_editor_property('enabled',False)
        sm.set_nanite_settings(model,settings,True)
        if sm.get_simple_collision_count(model)>0:sm.remove_collisions(model)
        opts=sm.get_lod_build_settings(model,0)
        opts.set_editor_properties(dict(use_full_precision_u_vs=True,remove_degenerates=True,generate_lightmap_u_vs=False,recompute_normals=False))
        sm.set_lod_build_settings(model,0,opts)
        model.set_material(0,m)
    assert sm.set_lod_from_static_mesh(mesh,1,other,0,True)==1
    assert sm.set_lod_screen_sizes(mesh,[1.,.31])
    assert mesh.get_path_name().split('.')[0]==meshpath
    assert len(get(mesh,'static_materials'))==1
    log(('LODs',list(sm.get_lod_screen_sizes(mesh)),[sm.get_number_verts(mesh,i) for i in (0,1)]))
    assert 38000 < sm.get_number_verts(mesh,0) < 46000 and 14200 < sm.get_number_verts(mesh,1) < 18500
    if persist:
        save(m)
        save(mesh)
    for b,c in roles_before:
        log((b.get_name(),c.get_name()))
        if get(c,'static_mesh')==mesh and not get(c,'override_materials'):continue
        b.modify()
        c.modify()
        c.set_editor_property('override_materials',[])
        c.set_editor_property('static_mesh',mesh)
        if b.get_name()=='MainMenu_Baka':
            # Keep the tip of the bow clear of the chapter label at the top of the float.
            c.set_editor_property('relative_location',u.Vector(13.,-4.,0.))
            c.set_editor_property('relative_scale3d',u.Vector(.953,.953,.953))
        assert u.BlueprintEditorLibrary.compile_blueprint(b)
        if persist:save(b)
    verify()
    log('saved' if persist else 'preview')
def verify():
    mesh=load(meshpath)
    assert mesh is not None
    assert sm.get_lod_count(mesh)==2 and not get(sm.get_nanite_settings(mesh),'enabled')
    assert sm.get_simple_collision_count(mesh)==0
    assert mesh.get_material(0)==load(folder+'/M_Snowbell')
    assert 38000 < sm.get_number_verts(mesh,0) < 46000 and 14200 < sm.get_number_verts(mesh,1) < 18500
    for b,c in components():
        assert get(c,'static_mesh')==mesh and c.get_material(0)==mesh.get_material(0)
        assert not get(c,'override_materials')
        if b.get_name()=='BP_RogueCharacter':assert get(c,'overlay_material') is not None
        log(('verified',b.get_name(),c.get_name(),mesh.get_name(),c.get_material(0).get_name()))
if __name__=='__main__':build(True)
