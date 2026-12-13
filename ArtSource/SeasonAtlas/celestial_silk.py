"""Run in Unreal Python with ArtSource/SeasonAtlas on sys.path. Targeted rebuild only."""
from author import u, load, dest, art, material, expr, node, commit, meshpath, import_meshes, save
from frost_shot import source
from spell_palette import paint
from festival import update

def instrument(refresh=False):
    mat=material('M_Meridian',shading_model=u.MaterialShadingModel.MSM_UNLIT,
                 two_sided=True,used_with_niagara_mesh_particles=True)
    expr(mat,source('Meridian'),{'ClockT':node(mat,'Time',-680,240),'UV':node(mat,'TextureCoordinate',-680,0)})
    commit(mat)
    import_meshes(['Meridian'],mat,refresh)
    mesh=load(meshpath('Meridian'))
    sm=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    nanite=sm.get_nanite_settings(mesh)
    if nanite.get_editor_property('enabled'):
        nanite.set_editor_property('enabled',False)
        sm.set_nanite_settings(mesh,nanite,True)
    if mesh.get_material(0)!=mat:
        mesh.set_material(0,mat)
    save(mesh)
    assert u.RogueEditorAssetUtils.validate_niagara_system(load(art+'Niagara/NS_AuthoredMesh'),1)
    u.log('SILK meridian '+str(mesh.get_bounds()))

def settings():
    bp=load('/Game/UMG/Menus/Common/WBP_SettingsMenu')
    assert u.RogueWidgetBuilder.add_frame_rate_toggle(bp)
    u.BlueprintEditorLibrary.compile_blueprint(bp)
    tree=u.RogueWidgetBuilder.describe_widget_tree(bp)
    for key in ['Button_FrameRate','Text_Value6','Text_Label6','Button_Row4Plus','Button_MusicMinus']:
        assert tree.count(':'+key+'\n')==1,key
    save(bp)
    u.log('SILK Settings saved')

def build():
    ns=load(dest+'/NS_PlayerSpell')
    assert u.RogueEditorAssetUtils.validate_niagara_system(ns,1)
    for bpname,name,w,h in [('ReturningTalisman','Ofuda',562,296),('LaserBeam','Starlight',100,276),('HellTowerBeam','Inferno',100,252)]:
        mat=paint(name,through=name in ('Starlight','Inferno'))
        bp=load('/Game/BP/Projectiles/BP_Rogue'+bpname)
        obj=u.get_default_object(bp.generated_class())
        stroke=obj.get_editor_property('spell_stroke')
        assert stroke.get_editor_property('artwork')==mat and stroke.get_editor_property('system')==ns
        if stroke.get_editor_property('size')!=u.Vector2D(w,h):
            bp.modify()
            obj.modify()
            stroke.set_editor_property('size',u.Vector2D(w,h))
            obj.set_editor_property('spell_stroke',stroke)
            u.BlueprintEditorLibrary.compile_blueprint(bp)
            save(bp)
        u.log('SILK '+name+' '+str(u.get_default_object(bp.generated_class()).get_editor_property('spell_stroke').get_editor_property('size')))
    for name,i in [('CastOfuda',1),('ImpactOfuda',1),('CastStar',4),('CastFlame',5)]:
        cfg='const int motif='+str(i)+'; const bool hit='+('true;' if name.startswith('Impact') else 'false;')
        paint(name,'SilkFlash',cfg,True)
    for key in ['Core','Ribbon','Crown','Warning']:
        m=load(art+'Niagara/M_Astral'+key)
        if key=='Core' and not m.get_editor_property('enable_responsive_aa'):
            m.modify()
            m.set_editor_property('enable_responsive_aa',True)
            commit(m)
        update(m,source('Brush').rstrip('\n')+'\n'+source('Astral'))
    u.log('SILK art saved')
