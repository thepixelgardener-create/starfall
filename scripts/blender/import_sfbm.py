#!/usr/bin/env python3
"""Imports Starfall .sfbm v1 binary mesh(es) into a styled Blender scene (.blend).

Usage:
  # Load the VALKYRIE-IX ship + all 10 modular upgrade parts into a ready-to-edit .blend:
  blender --background --python scripts/blender/import_sfbm.py -- \
      --ship-bundle assets/models/builtin --out assets/blender/valkyrie_ship.blend

  # Or load any single .sfbm file:
  blender --background --python scripts/blender/import_sfbm.py -- \
      --input assets/models/builtin/boss_manta.sfbm --out assets/blender/boss_manta.blend
"""

from __future__ import annotations

import argparse
import math
import struct
import sys
from pathlib import Path

import bpy
from mathutils import Euler, Vector

UPGRADE_SLOTS = [
    "ship_guns_1",
    "ship_guns_2",
    "ship_shield_1",
    "ship_shield_2",
    "ship_hull_1",
    "ship_hull_2",
    "ship_nova_1",
    "ship_nova_2",
    "ship_thrust_1",
    "ship_thrust_2",
]


def parse_args() -> argparse.Namespace:
    argv = sys.argv[sys.argv.index("--") + 1 :] if "--" in sys.argv else []
    p = argparse.ArgumentParser(description="Import Starfall .sfbm mesh(es) into Blender.")
    p.add_argument("--input", default="", help="Single .sfbm file to import")
    p.add_argument("--ship-bundle", default="", help="Directory of exported .sfbm files to load VALKYRIE-IX + all 10 upgrades")
    p.add_argument("--out", required=True, help="Output .blend path")
    return p.parse_args(argv)


def srgb_u8_to_lin(c: int) -> float:
    s = c / 255.0
    return s / 12.92 if s <= 0.04045 else ((s + 0.055) / 1.055) ** 2.4


def make_material(prefix: str, idx: int, r: int, g: int, b: int, shine: float) -> bpy.types.Material:
    name = f"{prefix}_Mat_{idx:02d}_{r:02X}{g:02X}{b:02X}"
    mat = bpy.data.materials.new(name=name)
    if mat.node_tree is None:
        mat.use_nodes = True
    bsdf = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    col = (srgb_u8_to_lin(r), srgb_u8_to_lin(g), srgb_u8_to_lin(b), 1.0)
    bsdf.inputs["Base Color"].default_value = col
    bsdf.inputs["Metallic"].default_value = 0.72 if shine <= 0.05 else 0.15
    bsdf.inputs["Roughness"].default_value = 0.28 if shine <= 0.05 else 0.10
    mat.diffuse_color = col
    if shine > 0.05:
        ec = bsdf.inputs.get("Emission Color") or bsdf.inputs.get("Emission")
        if ec is not None:
            ec.default_value = col
        es = bsdf.inputs.get("Emission Strength")
        if es is not None:
            es.default_value = shine
    return mat


def load_sfbm_object(path: Path, name: str, collection: bpy.types.Collection) -> bpy.types.Object:
    data = path.read_bytes()
    if len(data) < 12:
        raise ValueError(f"{path}: truncated SFBM")
    magic, ver, mat_count, vert_count, face_count = struct.unpack_from("<4sHHHH", data, 0)
    if magic != b"SFBM" or ver != 1:
        raise ValueError(f"{path}: invalid SFBM header")
    offset = 12
    mats: list[bpy.types.Material] = []
    for i in range(mat_count):
        r, g, b, _pad, shine_q8 = struct.unpack_from("<BBBBH", data, offset)
        offset += 6
        mats.append(make_material(name, i, r, g, b, shine_q8 / 256.0))

    # Reverse Starfall (sx, sy, sz) -> Blender (sx, -sy, sz) so nose points +Y forward, +Z up!
    verts: list[tuple[float, float, float]] = []
    for _ in range(vert_count):
        qx, qy, qz = struct.unpack_from("<hhh", data, offset)
        offset += 6
        verts.append((qx / 512.0, -qy / 512.0, qz / 512.0))

    faces: list[tuple[int, int, int]] = []
    face_mats: list[int] = []
    for _ in range(face_count):
        i0, i1, i2, mid = struct.unpack_from("<HHHH", data, offset)
        offset += 8
        # Swap winding (i0, i2, i1) to match the Y reflection so outward normals stay outward in Blender!
        faces.append((i0, i2, i1))
        face_mats.append(mid)

    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    for m in mats:
        mesh.materials.append(m)
    for poly, mid in zip(mesh.polygons, face_mats):
        poly.material_index = mid
        poly.use_smooth = False
    mesh.update()

    obj = bpy.data.objects.new(name, mesh)
    collection.objects.link(obj)
    return obj


def setup_studio(scene: bpy.types.Scene, ref_col: bpy.types.Collection) -> None:
    # Deep space backdrop so emissive cyan/amber details pop immediately when opened in Blender.
    world = bpy.data.worlds.new("Starfall_Space")
    scene.world = world
    if world.node_tree is None:
        world.use_nodes = True
    bg = next((n for n in world.node_tree.nodes if n.type == "BACKGROUND"), None)
    if bg is not None:
        bg.inputs["Color"].default_value = (0.012, 0.022, 0.055, 1.0)
        bg.inputs["Strength"].default_value = 0.85

    def add_light(name: str, kind: str, loc: tuple[float, float, float], rot_deg: tuple[float, float, float],
                  energy: float, color: tuple[float, float, float]) -> None:
        ldata = bpy.data.lights.new(name=name, type=kind)
        ldata.energy = energy
        ldata.color = color
        lobj = bpy.data.objects.new(name=name, object_data=ldata)
        lobj.location = loc
        lobj.rotation_euler = Euler(tuple(math.radians(a) for a in rot_deg), "XYZ")
        ref_col.objects.link(lobj)

    add_light("Key_Sun", "SUN", (0.0, 0.0, 10.0), (35.0, -25.0, 20.0), 3.6, (1.0, 0.94, 0.88))
    add_light("Rim_Cyan", "AREA", (-6.0, 4.0, 3.5), (65.0, 0.0, -125.0), 220.0, (0.25, 0.85, 1.0))
    add_light("Rim_Magenta", "AREA", (6.0, -3.5, 2.5), (70.0, 0.0, 55.0), 160.0, (1.0, 0.30, 0.65))

    cam_data = bpy.data.cameras.new("Starfall_Camera")
    cam_data.lens = 45.0
    cam = bpy.data.objects.new("Starfall_Camera", cam_data)
    cam.location = (5.2, -6.2, 6.2)
    direction = Vector((0.0, 0.1, 0.1)) - cam.location
    cam.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    ref_col.objects.link(cam)
    scene.camera = cam


def main() -> None:
    args = parse_args()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene

    ship_col = bpy.data.collections.new("Ship")
    ref_col = bpy.data.collections.new("Reference")
    scene.collection.children.link(ship_col)
    scene.collection.children.link(ref_col)

    if args.ship_bundle:
        bundle = Path(args.ship_bundle)
        ship_obj = load_sfbm_object(bundle / "ship.sfbm", "VALKYRIE_IX_Stock", ship_col)
        upg_col = bpy.data.collections.new("Upgrades")
        scene.collection.children.link(upg_col)
        for slot in UPGRADE_SLOTS:
            p = bundle / f"{slot}.sfbm"
            if p.is_file():
                obj = load_sfbm_object(p, slot, upg_col)
                obj.parent = ship_obj
                # Start with upgrades hidden in viewport so you see Stock MK.I cleanly; toggle any in Outliner!
                obj.hide_viewport = True
                obj.hide_render = True
        print(f"Loaded VALKYRIE-IX stock ship + {len(upg_col.objects)} modular upgrade layers.")
    elif args.input:
        inp = Path(args.input)
        load_sfbm_object(inp, inp.stem, ship_col)
        print(f"Loaded {inp}")
    else:
        raise SystemExit("Provide either --input <file.sfbm> or --ship-bundle <dir>")

    setup_studio(scene, ref_col)
    for scr in bpy.data.screens:
        for area in scr.areas:
            if area.type == "VIEW_3D":
                for sp in area.spaces:
                    if sp.type == "VIEW_3D":
                        sp.shading.type = "MATERIAL"

    out_path = Path(args.out)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(out_path.resolve()))
    print(f"Saved Blender scene: {out_path}")


if __name__ == "__main__":
    main()
