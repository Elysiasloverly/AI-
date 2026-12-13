"""Rebuild the seven player spells. Run in UE's Python console with SeasonAtlas on sys.path."""
from author import dest, load, lib, u, save, edit, commit
from frost_shot import source

# In flight, +X points toward the target. Each material has its own compiled recipe.
def paint(name, recipe=None, settings='', through=False):
    path=dest+'/M_Spell_'+name
    m=load(path) or lib.duplicate_asset(dest+'/M_FrostShot',path)
    assert m and m.get_path_name().startswith(path+'.')
    graph=edit.get_material_expressions(m)
    shader,=[n for n in graph if isinstance(n,u.MaterialExpressionCustom) and n.get_editor_property('additional_outputs')]
    code=source('Brush')+source('PlayerInk')+settings+'\n'+source(recipe or name)
    if shader.get_editor_property('code') != code or m.get_editor_property('disable_depth_test') != through:
        m.modify()
        m.set_editor_property('disable_depth_test',through)
        shader.modify()
        shader.set_editor_property('code',code)
        commit(m)
    return m

def build():
    path=dest+'/NS_PlayerSpell'
    ns=load(path)
    if not ns:
        ns=lib.duplicate_asset(dest+'/NS_FrostShot',path)
        save(ns)
    assert ns and u.RogueEditorAssetUtils.validate_niagara_system(ns,1)
    assignments={}
    def add(bp,key,material,w,h):
        assignments.setdefault(bp,[]).append((key,material,u.Vector2D(w,h)))
    for suffix,art,w,h in [
        ('OrbitingBlade','Silver',504,504),('ReturningTalisman','Ofuda',562,296),
        ('RocketProjectile','Meteor',790,305),('MortarProjectile','Pearl',465,226),
        ('LaserBeam','Starlight',100,276),('HellTowerBeam','Inferno',100,252),
        ('FrostBlade/BP_RogueFrostBlade','MoonSlash',494,494),
        ('FrostBlade/BP_RogueFrostSwordWave','MoonWave',358,425)]:
        key='Projectiles/'+('' if '/' in suffix else 'BP_Rogue')+suffix
        add(key,'spell_stroke',paint(art,through=art in ('Starlight','Inferno')),w,h)
    add('Projectiles/BP_RogueMortarProjectile','landing_stroke',paint('Hoarfrost'),940,940)
    add('Effects/WeaponCast/BP_IceFlameField','field_boundary_material',paint('SpiritFire'),1,1)
    # Dedicated palettes and silhouettes. Both meteor and snow pearl use the existing glacier damage style.
    for i,kind in enumerate(['Silver','Ofuda','IceMeteor','Glacier','Star','Flame','FrostMoon']):
        for hit in ([False,True] if kind in ('Silver','Ofuda','Glacier','FrostMoon') else [False]):
            folder='WeaponImpact' if hit else 'WeaponCast'
            name=('Impact' if hit else 'Cast')+kind
            cfg='const int motif='+str(i)+'; const bool hit='+('true;' if hit else 'false;')
            size=[245,259,310,315,260,196,317][i] if not hit else 226
            m=paint(name,'SilverHit' if hit else 'SilverCast',through=True) if kind=='Silver' else paint(name,'SilkFlash' if kind in ('Ofuda','Star','Flame') else 'SpellAccent',cfg,True)
            add('Effects/'+folder+'/BP_'+name,'accent_stroke',m,size,size)
    for kind,size in [('IceMeteor',305),('Glacier',284)]:
        name='Blast'+kind
        m=paint(name,'SpellBurst','const bool comet='+('true;' if kind=='IceMeteor' else 'false;'),True)
        add('Effects/WeaponCast/BP_'+name,'accent_stroke',m,size,size)
    for path, params in assignments.items():
        bp=load('/Game/BP/'+path)
        obj=u.get_default_object(bp.generated_class())
        updates={}
        for key,mat,size in params:
            old=obj.get_editor_property(key)
            if key=='field_boundary_material':
                if old!=mat:updates[key]=mat
            elif old.get_editor_property('artwork')!=mat or old.get_editor_property('system')!=ns or old.get_editor_property('size')!=size:
                stroke=u.RogueNiagaraStroke()
                stroke.set_editor_properties(dict(artwork=mat,system=ns,size=size))
                updates[key]=stroke
        if path.endswith('/BP_BlastGlacier') and obj.get_editor_property('niagara_override'):
            updates['niagara_override']=None
        if updates:
            bp.modify()
            obj.modify()
            obj.set_editor_properties(updates)
            u.BlueprintEditorLibrary.compile_blueprint(bp)
            save(bp)
        for key,mat,size in params:
            val=u.get_default_object(bp.generated_class()).get_editor_property(key)
            assert (val if key=='field_boundary_material' else val.get_editor_property('artwork'))==mat,path
    from silver_moon import bind_relic
    bind_relic()
    u.log('SPELLART configured '+str(len(assignments))+' blueprints')
