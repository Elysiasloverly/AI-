"""Read original shadow casters from the authored Baka maps in UE Python.

Run in a dedicated Unreal Editor process with the py command. Exporting loads
each map and never saves it. Add -BakaShadowBatch for an unattended process
that exits after the export. BAKA_SHADOW_WORK overrides Saved/StaticLight.

Export before any runtime instancing or shadow suppression. The authored maps
must still have their ordinary CastShadow flags. If shadow_casters.py has
disabled one of those flags, leave its Baka.ShadowProxy or Baka.EnvironmentShadow
children attached and tagged. These links identify the full-detail source actor.
A detached or deleted proxy cannot recover a disabled caster flag.
"""
import collections
import json
import os
from pathlib import Path
import traceback

import unreal as ue


PROJECT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
WORK = Path(os.environ.get("BAKA_SHADOW_WORK") or PROJECT / "Saved/StaticLight").resolve()
GEO = WORK / "geo"
THEMES = ("SakuraShrine", "Forest", "MistyIceLake", "MoonBamboo", "ScarletClock")
PROXY_TAGS = ("Baka.ShadowProxy", "Baka.EnvironmentShadow")


def xyz(vector):
    return [float(vector.x), float(vector.y), float(vector.z)]


def pose(location, rotation, scale):
    """Pack cm translation, world quaternion XYZW, then scale."""
    return [*xyz(location), *xyz(rotation), float(rotation.w), *xyz(scale)]


def transform_pose(transform):
    return pose(transform.translation, transform.rotation, transform.scale3d)


def is_root(component, actor):
    if isinstance(actor, ue.StaticMeshActor):
        return component == actor.get_component_by_class(ue.StaticMeshComponent)
    return component == actor.root_component


def component_poses(component, actor):
    if isinstance(component, ue.InstancedStaticMeshComponent):
        for i in range(component.get_instance_count()):
            yield transform_pose(component.get_instance_transform(i, world_space=True))
    elif is_root(component, actor):
        yield pose(actor.get_actor_location(), actor.get_actor_rotation().quaternion(),
                   actor.get_actor_scale3d())
    elif hasattr(component, "get_world_transform"):
        yield transform_pose(component.get_world_transform())
    elif hasattr(component, "get_component_transform"):
        yield transform_pose(component.get_component_transform())
    else:
        yield pose(component.get_world_location(), component.get_world_rotation().quaternion(),
                   component.get_world_scale())


def optional_flag(obj, name):
    # The availability of editor-only flags varies across UE component types.
    try:
        return bool(obj.get_editor_property(name))
    except Exception:
        return False


def exclude_reason(component, actor, mesh, replaced):
    if not (replaced or component.get_editor_property("cast_shadow")):
        return "notCasting"
    if component.get_editor_property("mobility") != ue.ComponentMobility.STATIC:
        return "dynamic"
    name = mesh.get_name()
    if name.startswith(("SM_Shadow_", "SM_Sector_")) or "SkySphere" in name or "Sky_Backdrop" in name:
        return "special"
    if optional_flag(actor, "is_editor_only_actor") or optional_flag(component, "is_editor_only"):
        return "editor"
    hidden = (not component.is_visible() or component.get_editor_property("hidden_in_game")
              or optional_flag(actor, "hidden"))
    if hidden and not replaced and not component.get_editor_property("cast_hidden_shadow"):
        return "hidden"
    return None


def export_mesh(mesh, options, sources):
    """Reuse a mesh within this run, exporting fresh geometry on the next run."""
    path = mesh.get_path_name()
    if path in sources:
        return sources[path]["file"]
    name = mesh.get_name() + ".glb"
    if any(info["file"] == name for info in sources.values()):
        name = f"{len(sources)}_{name}"
    output = GEO / "source" / name
    report = ue.GLTFExporter.export_to_gltf(mesh, str(output), options, set())
    if report.get_editor_property("errors") or not output.is_file() or output.stat().st_size < 400:
        raise RuntimeError(f"Failed to export {path}. {report}")
    box = mesh.get_bounding_box()
    sources[path] = dict(file=name, bounds=[xyz(box.min), xyz(box.max)])
    return name


def collect(name, path, options, sources):
    levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
    if not levels.load_level(path):
        raise RuntimeError(f"Could not open {path}")
    actors = ue.get_editor_subsystem(ue.EditorActorSubsystem).get_all_level_actors()
    proxies = set()
    originals = set()
    for actor in actors:
        if any(actor.actor_has_tag(tag) for tag in PROXY_TAGS):
            parent = actor.get_attach_parent_actor()
            if not parent:
                raise RuntimeError(f"Detached shadow proxy {actor.get_path_name()}")
            proxies.add(actor.get_path_name())
            originals.add(parent.get_path_name())

    casters = []
    skipped = collections.Counter()
    recovered = set()
    for actor in actors:
        key = actor.get_path_name()
        if key in proxies:
            skipped["proxychild"] += 1
            continue
        for component in actor.get_components_by_class(ue.StaticMeshComponent):
            mesh = component.get_editor_property("static_mesh")
            if not mesh:
                continue
            replaced = key in originals and is_root(component, actor)
            reason = exclude_reason(component, actor, mesh, replaced)
            if reason:
                skipped[reason] += 1
                continue
            for transform in component_poses(component, actor):
                casters.append(dict(file=export_mesh(mesh, options, sources),
                                    actor=actor.get_actor_label(), pose=transform,
                                    replaced=replaced, cast=component.get_editor_property("cast_shadow")))
                if replaced:
                    recovered.add(key)
    if recovered != originals:
        raise RuntimeError(f"Missing shadow source actors in {path} {sorted(originals - recovered)}")
    ue.log(f"DEPTHGEO {name} {len(casters)} static casters, {len(recovered)} proxy parents")
    return dict(map=name, path=path, casters=casters, skipped=dict(skipped), issues=[])


def level_paths():
    for theme in THEMES:
        yield theme, f"/Game/Map/Day/Battle_{theme}_Day"
        yield theme + "_Night", f"/Game/Map/Night/Battle_{theme}_Night"
    yield "SakuraShrine_Hanami", "/Game/Map/Day/Battle_SakuraShrine_Hanami_Day"
    yield "SkyMirror", "/Game/Map/Final/Battle_SkyMirror"


def main():
    if not (PROJECT / "Baka.uproject").is_file():
        raise RuntimeError("Run in the Baka project.")
    (GEO / "source").mkdir(parents=True, exist_ok=True)
    options = ue.GLTFExportOptions()
    options.set_editor_properties(dict(
        export_uniform_scale=.01, export_vertex_colors=False,
        texture_image_format=ue.GLTFTextureImageFormat.NONE,
        bake_material_inputs=ue.GLTFMaterialBakeMode.DISABLED,
        default_level_of_detail=0, export_source_model=False, use_mesh_quantization=False))
    sources = {}
    for name, path in level_paths():
        scene = collect(name, path, options, sources)
        (GEO / f"{name}.json").write_text(json.dumps(scene, ensure_ascii=False, indent=1), encoding="utf8")
        ue.SystemLibrary.collect_garbage()
    (GEO / "sources.json").write_text(json.dumps(sources, ensure_ascii=False, indent=1), encoding="utf8")
    ue.log(f"DEPTHGEO complete. Exported {len(sources)} meshes to {GEO}")


if __name__ == "__main__":
    try:
        main()
    except Exception:
        ue.log_error(traceback.format_exc())
        raise
    finally:
        if "-bakashadowbatch" in ue.SystemLibrary.get_command_line().lower().split():
            ue.SystemLibrary.quit_editor()
