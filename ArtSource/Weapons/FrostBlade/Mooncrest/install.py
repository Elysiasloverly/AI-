"""UE 5.9. Run this file in the Python console after generating the GLB.
Only the existing FrostBlade Blueprint component is rebound. No changes to combat data.
"""
import sys
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
sys.path.insert(0,str(root/'ArtSource/SeasonAtlas'))
from author import load, edit, node, save, commit, expr, tools
sm = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
bp_path = '/Game/BP/Projectiles/FrostBlade/BP_RogueFrostBlade'
home = root/'ArtSource/Weapons/FrostBlade/Mooncrest'
folder = '/Game/GameAssets/Weapons/FrostBlade/Mooncrest'
name = 'SM_FrostMoon_Mooncrest'
def import_glb():
    task=u.AssetImportTask()
    task.set_editor_properties(dict(filename=str(home/(name+'.glb')),destination_path=folder,
         destination_name=name,automated=True,replace_existing=True,save=False))
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    meshes=[asset for asset in task.get_objects() if isinstance(asset,u.StaticMesh)]
    assert len(meshes)==1,task.get_objects()
    return meshes[0]

mesh_path = folder+'/'+name+'/StaticMeshes/'+name


def paint(tag):
    veil = tag=='Veil'
    title = 'M_FrostMoon_'+tag
    m = load(folder+'/'+title)
    if m:
        m.modify()
        edit.delete_all_material_expressions(m)
    else:
        m=tools.create_asset(title,folder,u.Material,u.MaterialFactoryNew())
    m.set_editor_properties(dict(two_sided=True,shading_model=u.MaterialShadingModel.MSM_UNLIT,
        blend_mode=u.BlendMode.BLEND_TRANSLUCENT if veil else u.BlendMode.BLEND_OPAQUE))
    uv = node(m,'TextureCoordinate',-1050,-450)
    xy = node(m,'TextureCoordinate',-1050,-270,coordinate_index=1)
    clock = node(m,'Time',-1050,-90)
    light = node(m,'ScalarParameter',-1050,75,parameter_name='InSlash',use_custom_primitive_data=True,primitive_data_index=1)
    pins = dict(UV=uv,XY=xy,ClockT=clock,Swing=light)
    code = (home/(tag+'.hlsl')).read_text(encoding='utf8')
    if veil:
        out=u.CustomOutput()
        out.set_editor_properties(dict(output_name='Alpha',output_type=u.CustomMaterialOutputType.CMOT_FLOAT1))
        inputs=[]
        for key in pins:
            p=u.CustomInput()
            p.set_editor_property('input_name',key)
            inputs.append(p)
        shader=node(m,'Custom',-450,0,inputs=inputs,code=code,additional_outputs=[out],
                    output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
        for key,n in pins.items():
            assert edit.connect_material_expressions(n,'',shader,key)
        assert edit.connect_material_property(shader,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
        assert edit.connect_material_property(shader,'Alpha',u.MaterialProperty.MP_OPACITY)
        # A small secondary movement in world space. Shared vertices follow the same phase.
        expr(m,'''float k=ClockT*2.15+XY.x*11.+3.*XY.y;
            float f=(UV.x>7.5)?1.3:sin(saturate(UV.y)*3.14159);
            return float3(cos(k)*1.12,sin(k*1.24)*1.28,sin(k)*1.45)*f;''',
            dict(UV=uv,XY=xy,ClockT=clock),'WORLD_POSITION_OFFSET',y=390)
    else:
        pins['ZInfo']=node(m,'TextureCoordinate',-1050,300,coordinate_index=2)
        pins['N']=node(m,'PixelNormalWS',-1050,490)
        expr(m,code,pins)
    return commit(m)


def verify():
    mesh=load(mesh_path)
    assert mesh and sm.get_num_uv_channels(mesh,0)>=3
    assert sm.get_simple_collision_count(mesh)==0
    assert abs(mesh.get_bounds().origin.x+mesh.get_bounds().box_extent.x-190)<.1
    comp=u.get_default_object(load(bp_path).generated_class()).get_editor_property('mesh')
    assert comp.get_editor_property('static_mesh') == mesh
    for index,tag in enumerate(('Mooncrest','Veil')):
        mat=load(folder+'/M_FrostMoon_'+tag)
        assert comp.get_material(index)==mat and mesh.get_material(index)==mat
        assert any(isinstance(g,u.MaterialExpressionCustom)
                   and g.get_editor_property('code').strip()==(home/(tag+'.hlsl')).read_text(encoding='utf8').strip()
                   for g in edit.get_material_expressions(mat))
    u.log('Mooncrest verified '+mesh.get_path_name())


def build(refresh=True):
    mats=[paint(t) for t in ('Mooncrest','Veil')]
    mesh=import_glb() if refresh else load(mesh_path)
    assert mesh.get_path_name().split('.')[0]==mesh_path
    assert [str(s.get_editor_property('material_slot_name')) for s in mesh.get_editor_property('static_materials')]==['Mooncrest','Veil']
    mesh.modify()
    if sm.get_simple_collision_count(mesh)>0:
        sm.remove_collisions(mesh)
    config=sm.get_nanite_settings(mesh)
    if config.get_editor_property('enabled'):
        config.set_editor_property('enabled',False)
        sm.set_nanite_settings(mesh,config,True)
    for i,mat in enumerate(mats):
        mesh.set_material(i,mat)
    save(mesh)
    bp=load(bp_path)
    obj=u.get_default_object(bp.generated_class())
    comp=obj.get_editor_property('mesh')
    assert not comp.get_editor_property('override_materials')
    if comp.get_editor_property('static_mesh')!=mesh:
        bp.modify()
        obj.modify()
        comp.modify()
        comp.set_editor_property('static_mesh',mesh)
        u.BlueprintEditorLibrary.compile_blueprint(bp)
        save(bp)
    verify()


if __name__=='__main__':
    build()
