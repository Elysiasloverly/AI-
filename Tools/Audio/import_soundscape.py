"""UE Python commandlet. Read-only by default. Set BAKA_SFX_RUN=SFXImport to create missing assets and bind them."""
import hashlib
import json
import os
import wave
from collections import defaultdict
from pathlib import Path

import unreal as ue

PROJECT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
SOURCE = PROJECT / 'SourceArt/Audio/Soundscape'
DEST = '/Game/Audio/SFX/Soundscape'
CONFIG = '/Game/Data/Audio/DA_AudioConfig'
WRITE = os.environ.get('BAKA_SFX_RUN') == 'SFXImport'
lib = ue.EditorAssetLibrary
registry = ue.AssetRegistryHelpers.get_asset_registry()


def field(obj, key):
    return obj.get_editor_property(key)


def require(ok, message):
    if not ok:
        raise RuntimeError(message)


def source_bank():
    data = json.loads((SOURCE / 'manifest.json').read_text(encoding='utf8'))
    clips = data['clips']
    require(len(clips) == len({c['sha256'] for c in clips}) == 73, 'Unexpected sound bank')
    for c in clips:
        require(c['group'] in ('Player', 'Feedback', 'Enemies', 'Boss')
                and c['name'].replace('_','').isalnum() and c['key'] != 'Scythe', c['name'])
        path = SOURCE / 'WAV' / c['group'] / (c['name'] + '.wav')
        require(hashlib.sha256(path.read_bytes()).hexdigest() == c['sha256'], str(path))
        with wave.open(str(path), 'rb') as wav:
            require(wav.getframerate() == 48000 and wav.getnchannels() == 1
                    and wav.getnframes() > 0, str(path))
        c['file'] = path.as_posix()
        c['package'] = DEST + '/' + c['group'] + '/' + c['name']
    require(len({c['package'] for c in clips}) == 73, 'Duplicate package')
    return clips


def load_bank(clips):
    tasks = []
    for c in clips:
        if not lib.does_asset_exist(c['package']):
            require(WRITE, 'Missing ' + c['package'])
            task = ue.AssetImportTask()
            task.set_editor_properties(dict(filename=c['file'], destination_path=DEST + '/' + c['group'],
                                            destination_name=c['name'], automated=True,
                                            replace_existing=False, save=True))
            tasks.append(task)
    if tasks:
        ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    sounds = defaultdict(list)
    for c in sorted(clips, key=lambda x: x['take']):
        sound = lib.load_asset(c['package'])
        require(isinstance(sound, ue.SoundWave), c['package'])
        sounds[c['key']].append(sound)
    ue.log('SFXRESULT SoundWaves loaded=73 newly imported=' + str(len(tasks)))
    return dict(sounds)


def sound_paths(items):
    return [s.get_path_name() for s in items if s]


def row_key(row, kind):
    name = field(row, kind + '_class').get_name()
    if kind == 'weapon':
        return name.removeprefix('RogueWeapon_')
    if name == 'BP_EnemyBase_C':
        return None  # Preserve inheritance from native base.
    if name == 'RogueEnemy':
        return 'Enemy_Danmaku'
    return 'Enemy_' + name.removeprefix('BP_Enemy').removesuffix('_C')


def bind(cfg, sounds, events):
    cfg.modify()
    for kind, prop in [('weapon', 'weapons'), ('enemy', 'enemies')]:
        rows = list(field(cfg, prop))
        for row in rows:
            key = row_key(row, kind)
            if key is None:
                continue
            attack = field(row, 'attack_audio')
            silent = key == 'Scythe'
            attack.set_editor_property('enabled', not silent)
            attack.set_editor_property('sounds', [] if silent else sounds[key])
            if kind == 'enemy' and key != 'Enemy_Danmaku':
                attack.set_editor_property('volume_multiplier', 0.21)
            row.set_editor_property('attack_audio', attack)
        cfg.set_editor_property(prop, rows)
    buttons = field(cfg, 'buttons')
    buttons.set_editor_property('hover_sound', sounds['UIHover'][0])
    buttons.set_editor_property('click_sound', sounds['UIConfirm'][0])
    cfg.set_editor_property('buttons', buttons)
    cfg.set_editor_property('defeat_sound', sounds['SpiritDefeat'][0])
    cfg.set_editor_property('boss_defeat_sound', sounds['BossSealResolve'][0])
    mapping = dict(field(cfg, 'event_sounds'))
    mapping.update({ue.Name(k): sounds[k][0] for k in events})
    cfg.set_editor_property('event_sounds', mapping)


def verify(cfg, sounds, events):
    assignments = {}
    for kind, prop in [('weapon', 'weapons'), ('enemy', 'enemies')]:
        for row in field(cfg, prop):
            key = row_key(row, kind)
            settings = field(row, 'attack_audio')
            enabled = field(settings, 'enabled')
            slots = field(settings, 'sounds')
            if key is None:
                require(enabled and not sound_paths(slots), 'Enemy base must inherit')
                continue
            if key == 'Scythe':
                require(not enabled and len(slots) == 0, 'Silver blade must have zero slots and be disabled')
            else:
                require(enabled and sound_paths(slots) == sound_paths(sounds[key]), 'Bad binding ' + key)
            assignments[key] = sound_paths(slots)
    buttons = field(cfg, 'buttons')
    direct = {'UIHover': field(buttons, 'hover_sound'), 'UIConfirm': field(buttons, 'click_sound'),
              'SpiritDefeat': field(cfg, 'defeat_sound'), 'BossSealResolve': field(cfg, 'boss_defeat_sound')}
    bindings = {str(k): v for k,v in field(cfg, 'event_sounds').items()}
    for key in events:
        direct[key] = bindings[key]
    for key, sound in direct.items():
        require(sound_paths([sound]) == sound_paths(sounds[key]), 'Bad event ' + key)
        assignments[key] = sound_paths([sound])
    require('Scythe' in assignments and 'Scythe' not in bindings and len(events) == 21
            and len(set(s for group in assignments.values() for s in group)) == 73, 'Bank coverage')
    return assignments


def music(cfg):
    return {key: str(field(cfg, key)).split('{')[-1] for key in ['menu','day','night','boss','results']}


def main():
    registry.search_all_assets(True)
    cfg = lib.load_asset(CONFIG)
    require(cfg is not None, 'Missing ' + CONFIG)
    existing_music = music(cfg)
    clips = source_bank()
    sounds = load_bank(clips)
    events = sorted({c['key'] for c in clips if c['group'] in ('Feedback', 'Boss')} -
                    {'UIHover', 'UIConfirm', 'SpiritDefeat', 'BossSealResolve'})
    if WRITE:
        bind(cfg, sounds, events)
    assignments = verify(cfg, sounds, events)
    require(music(cfg) == existing_music, 'BGM changed')
    if WRITE:
        require(lib.save_loaded_asset(cfg, only_if_is_dirty=False), 'Could not save ' + CONFIG)
    else:
        deps = registry.get_dependencies(CONFIG, ue.AssetRegistryDependencyOptions(
            include_hard_package_references=True, include_soft_package_references=False))
        missing = {c['package'] for c in clips} - {str(dep) for dep in deps}
        require(not missing, 'Missing saved dependencies ' + str(sorted(missing)[:3]))
    report = {'music': music(cfg), 'bindings': assignments, 'events': events, 'write': WRITE}
    if os.environ.get('BAKA_SFX_REPORT'):
        Path(os.environ['BAKA_SFX_REPORT']).write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf8')
    ue.log('SFXRESULT 73 verified. 21 cues. Silver Blade disabled, zero slots. Write=' + str(WRITE))


if __name__ == '__main__':
    main()
