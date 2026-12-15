"""Turn exported static casters into world-space triangles for bake.py.

Run with NumPy outside UE after export_scene.py. Both scripts share the
BAKA_SHADOW_WORK override and otherwise use Saved/StaticLight/geo.
The TRI format is headerless little-endian float32 [triangle, vertex, XYZ].
Units are centimetres, Z points up, and top faces have a positive cross Z.
"""
import collections
import json
import os
from pathlib import Path
import struct

import numpy as np


PROJECT = Path(__file__).resolve().parents[3]
WORK = Path(os.environ.get("BAKA_SHADOW_WORK") or PROJECT / "Saved/StaticLight").resolve()
GEO = WORK / "geo"
THEMES = ("SakuraShrine", "Forest", "MistyIceLake", "MoonBamboo", "ScarletClock", "SakuraShrine_Hanami")


def read_json(name):
    return json.loads((GEO / f"{name}.json").read_text(encoding="utf8"))


def source_path(name):
    # UE can export the Nanite fallback. Prefer the artist's original triangles
    # when the project contains the matching full-detail input.
    if name.startswith("SM_Hanami_"):
        original = PROJECT / "ArtSource/HanamiStudy/HanamiGeo" / name
    elif name.startswith("SM_Season_"):
        original = PROJECT / "ArtSource/SeasonAtlas/Sculptures" / name
    else:
        original = None
    if original and original.is_file():
        return original
    return GEO / "source" / name


def mesh_triangles(name, bounds):
    """Load the flat, non-quantized, single-mesh GLBs used in Baka."""
    data = source_path(name).read_bytes()
    magic, version, size, length, kind = struct.unpack_from("<4sIII4s", data)
    if (magic, version, size, kind) != (b"glTF", 2, len(data), b"JSON"):
        raise ValueError(f"Invalid GLB header in {name}")
    doc = json.loads(data[20:20+length])
    if (len(doc["meshes"]) != 1 or len(doc["nodes"]) != 1 or doc["nodes"][0].get("mesh") != 0
            or {"rotation", "scale", "translation", "matrix"}.intersection(doc["nodes"][0])):
        raise ValueError(f"Expected one local mesh with identity transform in {name}")
    binary = 28 + length

    def accessor(index):
        attr = doc["accessors"][index]
        view = doc["bufferViews"][attr["bufferView"]]
        if "byteStride" in view or view["buffer"] != 0 or "sparse" in attr:
            raise ValueError(f"Expected a packed, embedded buffer in {name}")
        dtype = {5121: "<u1", 5123: "<u2", 5125: "<u4", 5126: "<f4"}[attr["componentType"]]
        width = {"SCALAR": 1, "VEC3": 3}[attr["type"]]
        offset = binary + view.get("byteOffset", 0) + attr.get("byteOffset", 0)
        return np.frombuffer(data, dtype, count=width*attr["count"], offset=offset)

    parts = []
    for primitive in doc["meshes"][0]["primitives"]:
        if primitive.get("mode", 4) != 4:
            raise ValueError(f"Expected triangles in {name}")
        xyz = accessor(primitive["attributes"]["POSITION"]).reshape(-1, 3)
        indices = accessor(primitive["indices"]).reshape(-1, 3)
        # glTF is Y up in metres. Swapping Y and Z also reverses winding.
        parts.append((xyz[:, [0, 2, 1]] * 100.0)[indices[:, [0, 2, 1]]])
    triangles = np.concatenate(parts)
    low, high = np.asarray(bounds)
    if (not np.isfinite(triangles).all() or np.any(triangles.min(axis=(0, 1)) < low - .1)
            or np.any(triangles.max(axis=(0, 1)) > high + .1)):
        raise ValueError(f"Geometry exceeds the original mesh bounds in {name}")
    return triangles


def rotation(quaternion):
    x, y, z, w = quaternion
    if not np.isclose(np.linalg.norm(quaternion), 1.0):
        raise ValueError("Expected a unit quaternion")
    return np.array([
        [1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)],
        [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)],
        [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]], dtype=np.float64)


def world_vertices(local, pose):
    if len(pose) != 10 or not np.isfinite(pose).all():
        raise ValueError("Expected XYZ translation, XYZW quaternion, and XYZ scale")
    offset = np.array(pose[:3], dtype="<f8")
    scale = pose[7:]
    linear = (rotation(pose[3:7]) * scale).T
    faces = local[:, ::-1] if np.prod(scale) < 0 else local
    vertices = faces.reshape(-1, 3)
    for start in range(0, len(vertices), 150000):
        yield (vertices[start:start+150000] @ linear + offset).astype("<f4")


def write_scene(scene, meshes):
    name = scene["map"]
    groups = collections.defaultdict(list)
    for caster in scene["casters"]:
        groups[caster["file"]].append(caster["pose"])
    if not groups:
        raise ValueError(f"No static casters for {name}")
    files = {}
    low = np.full(3, np.inf)
    high = -low
    count = 0
    temp = GEO / f"{name}.tmp"
    output = GEO / f"{name}.tri"
    with temp.open("wb") as target:
        for filename, poses in groups.items():
            local = mesh_triangles(filename, meshes[filename]["bounds"])
            files[filename] = dict(start=count, instances=len(poses), triangles_per_instance=len(local))
            for pose in poses:
                for vertices in world_vertices(local, pose):
                    low = np.minimum(low, vertices.min(axis=0))
                    high = np.maximum(high, vertices.max(axis=0))
                    target.write(vertices.tobytes())
                count += len(local)
    if temp.stat().st_size != count * 36:
        raise IOError(f"Incomplete triangle stream for {name}")
    temp.replace(output)
    print(name, count, low.round(3), high.round(3), flush=True)
    return dict(file=output.name, triangles=count, low=low.tolist(), high=high.tolist(),
                instances=len(scene["casters"]), sources=files)


def signature(scene):
    if scene.get("issues"):
        raise ValueError(f"Export failed for {scene['map']}")
    return sorted((item["file"], item["pose"]) for item in scene["casters"])


def main():
    meshes = {entry["file"]: entry for entry in read_json("sources").values()}
    manifest = dict(format="little-endian float32 [N,3,3], UE XYZ world cm, world up +Z, no header",
                    maps={}, matches={})
    maps = manifest["maps"]
    for name in THEMES:
        day = read_json(name)
        layout = signature(day)
        maps[name] = write_scene(day, meshes)
        if name.endswith("_Hanami"):
            continue
        key = name + "_Night"
        night = read_json(key)
        same = signature(night) == layout
        manifest["matches"][name] = same
        maps[key] = maps[name] if same else write_scene(night, meshes)
    if signature(read_json("SkyMirror")):
        raise ValueError("SkyMirror now has static casters. Review its dedicated reflection path.")
    maps["SkyMirror"] = dict(triangles=0, file=None, instances=0)
    (GEO / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf8")


if __name__ == "__main__":
    main()
