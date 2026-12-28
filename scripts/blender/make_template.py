#!/usr/bin/env python3
"""Creates a ready-to-edit Blender starter template for Starfall models.

Usage:
  blender --background --python scripts/blender/make_template.py -- \
      --out assets/blender/starfall_template.blend

The template includes:
  - A low-poly starter interceptor in collection 'Ship' at exact Starfall scale
  - Reference wireframe bounding cages in collection 'Reference' (ignored on export)
  - Starfall's signature metallic & emissive Principled BSDF material library
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

import bmesh
import bpy


def parse_args() -> argparse.Namespace:
    argv = sys.argv[sys.argv.index("--") + 1 :] if "--" in sys.argv else []
    p = argparse.ArgumentParser(description="Generate a Starfall-ready Blender starter template.")
    p.add_argument("--out", default="assets/blender/starfall_template.blend")
    return p.parse_args(argv)


def srgb_hex(hex_rgb: int) -> tuple[float, float, float, float]:
    def to_lin(c: int) -> float:
        s = c / 255.0
        return s / 12.92 if s <= 0.04045 else ((s + 0.055) / 1.055) ** 2.4

    return (
        to_lin((hex_rgb >> 16) & 255),
        to_lin((hex_rgb >> 8) & 255),
        to_lin(hex_rgb & 255),
        1.0,
    )


def make_mat(name: str, hex_rgb: int, shine: float = 0.0, metallic: float = 0.65) -> bpy.types.Material:
    mat = bpy.data.materials.new(name=name)
    if mat.node_tree is None:
        mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    col = srgb_hex(hex_rgb)
    bsdf.inputs["Base Color"].default_value = col
    bsdf.inputs["Metallic"].default_value = metallic
    bsdf.inputs["Roughness"].default_value = 0.28 if shine == 0.0 else 0.12
    if shine > 0.0:
        ec = bsdf.inputs.get("Emission Color") or bsdf.inputs.get("Emission")
        if ec is not None:
            ec.default_value = col
        es = bsdf.inputs.get("Emission Strength")
        if es is not None:
            es.default_value = shine
    return mat


def make_wire_cage(name: str, size: tuple[float, float, float], col: bpy.types.Collection) -> None:
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co.x *= size[0]
        v.co.y *= size[1]
        v.co.z *= size[2]
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    obj.display_type = "WIRE"
    obj.hide_render = True
    col.objects.link(obj)


def build_starter_ship(col: bpy.types.Collection, mats: dict[str, bpy.types.Material]) -> None:
    # Sleek angular twin-wing interceptor (Blender +Y = nose forward -> Starfall -Y up).
    mesh = bpy.data.meshes.new("Starfall_Ship")
    obj = bpy.data.objects.new("Starfall_Ship", mesh)
    col.objects.link(obj)

    mat_order = ["SF_Titanium", "SF_Carbon", "SF_Cobalt", "SF_AceRed", "SF_VisorAmber_Emit", "SF_NeonCyan_Emit"]
    for mname in mat_order:
        obj.data.materials.append(mats[mname])

    bm = bmesh.new()

    def add_box(center: tuple[float, float, float], half: tuple[float, float, float], mat_idx: int) -> None:
        ret = bmesh.ops.create_cube(bm, size=2.0)
        for v in ret["verts"]:
            v.co.x = v.co.x * half[0] + center[0]
            v.co.y = v.co.y * half[1] + center[1]
            v.co.z = v.co.z * half[2] + center[2]
        for f in set(f for v in ret["verts"] for f in v.link_faces):
            f.material_index = mat_idx

    def add_prism(pts_top: list[tuple[float, float, float]], thickness: float, mat_idx: int) -> None:
        top_v = [bm.verts.new(p) for p in pts_top]
        bot_v = [bm.verts.new((p[0], p[1], p[2] - thickness)) for p in pts_top]
        f_top = bm.faces.new(top_v)
        f_bot = bm.faces.new(list(reversed(bot_v)))
        f_top.material_index = mat_idx
        f_bot.material_index = mat_idx
        n = len(pts_top)
        for i in range(n):
            j = (i + 1) % n
            side = bm.faces.new([top_v[j], top_v[i], bot_v[i], bot_v[j]])
            side.material_index = mat_idx

    # Fuselage spine & armored nose
    add_box((0.0, 0.25, 0.08), (0.48, 2.20, 0.30), 0)
    add_box((0.0, -0.35, -0.05), (0.62, 1.75, 0.24), 1)
    # Glowing amber canopy & cyan nose emitter
    add_box((0.0, 0.45, 0.44), (0.28, 0.72, 0.16), 4)
    add_box((0.0, 2.38, 0.14), (0.12, 0.55, 0.08), 5)
    # Swept symmetric delta wings + crimson accent strakes + twin engine pods
    for s in (-1.0, 1.0):
        pts = [(s * 0.45, 0.65, 0.12), (s * 2.45, -1.15, -0.08), (s * 2.30, -1.85, -0.08), (s * 0.52, -1.70, 0.12)]
        add_prism(pts if s > 0 else list(reversed(pts)), 0.18, 0)
        stripe = [(s * 0.75, 0.05, 0.18), (s * 1.95, -1.05, 0.02), (s * 1.85, -1.45, 0.02), (s * 0.75, -0.85, 0.18)]
        add_prism(stripe if s > 0 else list(reversed(stripe)), 0.08, 3)
        add_box((s * 0.88, -1.85, 0.08), (0.24, 0.68, 0.22), 1)
        add_box((s * 0.88, -2.56, 0.08), (0.18, 0.12, 0.16), 5)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    bm.to_mesh(mesh)
    bm.free()


def main() -> None:
    args = parse_args()
    bpy.ops.wm.read_factory_settings(use_empty=True)

    scene = bpy.context.scene
    ship_col = bpy.data.collections.new("Ship")
    ref_col = bpy.data.collections.new("Reference")
    scene.collection.children.link(ship_col)
    scene.collection.children.link(ref_col)

    mats = {
        "SF_Titanium": make_mat("SF_Titanium", 0xDCEAFF, 0.0, 0.75),
        "SF_Carbon": make_mat("SF_Carbon", 0x1A2236, 0.0, 0.50),
        "SF_Cobalt": make_mat("SF_Cobalt", 0x2264F0, 0.0, 0.65),
        "SF_AceRed": make_mat("SF_AceRed", 0xFF3258, 0.25, 0.60),
        "SF_VisorAmber_Emit": make_mat("SF_VisorAmber_Emit", 0xFFB828, 2.4, 0.10),
        "SF_NeonCyan_Emit": make_mat("SF_NeonCyan_Emit", 0x20F4FF, 2.8, 0.10),
        "SF_PlasmaEmerald_Emit": make_mat("SF_PlasmaEmerald_Emit", 0x58FF88, 2.8, 0.10),
    }

    build_starter_ship(ship_col, mats)
    make_wire_cage("Cage_Ship_5x5", (5.0, 5.4, 2.2), ref_col)
    make_wire_cage("Cage_Enemy_6x4", (6.0, 4.5, 2.4), ref_col)
    make_wire_cage("Cage_Station_8x4", (8.0, 6.0, 3.2), ref_col)

    out_path = Path(args.out)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(out_path.resolve()))
    print(f"Created Blender template: {out_path}")


if __name__ == "__main__":
    main()
