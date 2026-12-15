"""Rebuild only 月符·凝辉 in the UE editor. Preserve the original asset paths and save IDs."""
from author import u, root, edit, load, save, commit, dest
from spell_palette import paint
from frost_shot import source

beam = '/Game/GameAssets/Combat/BeamFX/'
lock = '/Game/GameAssets/ArtDirection/InfernoLock/Materials/'
lunar = u.LinearColor(.30, .19, 1., 1.)
colors = {'Core': (.18,.44,1.), 'Glow': (.42,.062,1.), 'Endpoint': (.42,.26,1.)}
copies = {'Red': lunar.r, 'Green': lunar.g, 'Blue': lunar.b}

def custom(m):
    return [n for n in edit.get_material_expressions(m) if isinstance(n,u.MaterialExpressionCustom)]

def update_material(path, shader, defaults, apply):
    m = load(path)
    code = (root/shader).read_text(encoding='utf8')
    changes = []
    assert custom(m), path
    for n in custom(m):
        if n.get_editor_property('code') != code:
            changes.append((n,'code',code))
    for n in edit.get_material_expressions(m):
        if isinstance(n,u.MaterialExpressionScalarParameter):
            key = str(n.get_editor_property('parameter_name'))
            if key in defaults and abs(n.get_editor_property('default_value')-defaults[key]) > .0001:
                changes.append((n,'default_value',defaults[key]))
    if changes:
        assert apply, path
        m.modify()
        for n,name,value in changes:
            n.modify()
            n.set_editor_property(name,value)
        commit(m)

def configure(apply):
    if apply:
        paint('Inferno',through=True)
        paint('CastFlame','SilkFlash','const int motif=5; const bool hit=false;',True)
    update_material(beam+'M_BeamFlow','SourceArt/VFX/BeamFX/BeamFlow.hlsl',{},apply)
    update_material(lock+'M_InfernoLockRing','ArtSource/InfernoLock/InfernoLockRing.hlsl',copies,apply)
    for role,rgb in colors.items():
        mi = load(beam+'MI_Flame_'+role)
        color = u.LinearColor(*rgb,1.)
        if edit.get_material_instance_vector_parameter_value(mi,'Tint') != color:
            assert apply, role
            mi.modify()
            assert edit.set_material_instance_vector_parameter_value(mi,'Tint',color)
            edit.update_material_instance(mi)
            save(mi)

    for path in ('Effects/WeaponLock/BP_HellTowerLockRing','Projectiles/BP_RogueHellTowerBeam'):
        bp = load('/Game/BP/'+path)
        obj = u.get_default_object(bp.generated_class())
        changes = {}
        if path.startswith('Effects'):
            if obj.get_editor_property('tint') != lunar:
                changes['tint'] = lunar
        else:
            for suffix,role in [('beam','Core'),('glow','Glow'),('ring','Endpoint')]:
                key = 'inferno_'+suffix+'_material'
                mi = load(beam+'MI_Flame_'+role)
                if obj.get_editor_property(key) != mi:
                    changes[key] = mi
            accent = obj.get_editor_property('fire_accent')
            if accent.get_editor_property('tint') != lunar:
                assert apply, path
                accent.set_editor_property('tint',lunar)
                changes['fire_accent'] = accent
            cast = u.get_default_object(accent.get_editor_property('effect_class'))
            for stroke,name,recipe in [(obj.get_editor_property('spell_stroke'),'Inferno','Inferno'),
                                       (cast.get_editor_property('accent_stroke'),'CastFlame','SilkFlash')]:
                mat = load(dest+'/M_Spell_'+name)
                assert stroke.get_editor_property('artwork') == mat, name
                assert stroke.get_editor_property('system'), name
                assert any(source(recipe).strip() in n.get_editor_property('code') for n in custom(mat)), name
        if changes:
            assert apply, (path,list(changes))
            bp.modify()
            obj.modify()
            obj.set_editor_properties(changes)
            u.BlueprintEditorLibrary.compile_blueprint(bp)
            save(bp)

def build():
    configure(True)
    verify()

def verify():
    configure(False)
    u.log('Moonbeam materials, Niagara artwork and BP settings verified')
