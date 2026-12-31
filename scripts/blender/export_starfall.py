#!/usr/bin/env python3
"""Headless Blender -> Starfall (.sfbm v1) exporter.

Usage:
  blender --background my_ship.blend --python scripts/blender/export_starfall.py -- \
      --slot ship --out assets/models/ship.sfbm [--fit] [--flip-y] [--scale 1.0]

  blender --background --python scripts/blender/export_starfall.py -- \
      --import my_enemy.glb --slot viper --out assets/models/viper.sfbm --fit

Coordinate convention:
  Blender:  +X right, +Y forward (up on Starfall screen), +Z up (toward player)
  Starfall: +X right, +Y down screen (-Y forward),        +Z out of screen (toward player)
  Mapping:  (bx, by, bz) -> (bx, -by, bz), with triangle winding swapped (i0, i2, i1)
            so outward right-handed normals stay outward in Starfall.
"""

from __future__ import annotations

import argparse
import math
import os
import struct
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

SLOT_TARGET_WIDTH: dict[str, float] = {
    "ship": 5.0,
    "ship_guns_1": 5.0,
    "ship_guns_2": 5.6,
    "ship_shield_1": 4.2,
    "ship_shield_2": 5.8,
    "ship_hull_1": 4.6,
    "ship_hull_2": 6.0,
    "ship_nova_1": 3.4,
    "ship_nova_2": 4.8,
    "ship_thrust_1": 2.8,
    "ship_thrust_2": 4.6,
    "drop_gun": 2.4,
    "drop_shield": 2.4,
    "drop_bomb": 2.4,
    "scout": 5.0,
    "weaver": 5.0,
    "dart": 3.0,
    "gunner": 7.0,
    "striker": 6.0,
    "cruiser": 9.0,
    "turret": 6.0,
    "bulwark": 11.0,
    "gunship": 9.0,
    "viper": 6.0,
    "bomber": 8.0,
    "outpost": 8.0,
    "silo": 8.0,
    "missile": 2.6,
    "rock_1": 6.5,
    "rock_2": 6.5,
    "rock_3": 6.5,
    "rock_4": 6.5,
    "crystal_rock": 6.8,
    "boss_warden": 26.4,
    "boss_hive": 26.4,
    "boss_dreadnought": 26.4,
    "boss_foundry": 26.4,
    "boss_manta": 26.4,
    "boss_architect": 26.4,
    "boss_turret": 4.2,
    "boss_shield": 4.2,
}

OBJECT_SLOT_ALIASES: dict[str, str] = {
    "VALKYRIE_IX_Stock": "ship",
}

NO_FIT_SLOTS = {
    "ship_guns_1", "ship_guns_2", "ship_shield_1", "ship_shield_2",
    "ship_hull_1", "ship_hull_2", "ship_nova_1", "ship_nova_2",
    "ship_thrust_1", "ship_thrust_2",
}

IGNORE_COLLECTIONS = {"reference", "references", "guides", "guide", "cages", "cage"}


def parse_args() -> argparse.Namespace:
    argv = sys.argv
    if "--" in argv:
        argv = argv[argv.index("--") + 1 :]
    else:
        argv = []
    p = argparse.ArgumentParser(description="Export a Blender scene/mesh to Starfall .sfbm v1.")
    p.add_argument("--slot", default="", choices=[""] + sorted(SLOT_TARGET_WIDTH.keys()))
    p.add_argument("--out", default="", help="Output .sfbm file path (single-slot mode)")
    p.add_argument("--batch", action="store_true", help="Export every mesh object named after a valid slot into --out-dir")
    p.add_argument("--out-dir", default="assets/models", help="Output directory for --batch mode")
    p.add_argument("--import", dest="import_path", default="", help="Optional .glb/.gltf/.obj/.fbx/.stl file to import")
    p.add_argument("--object", default="", help="Export only a specific Blender object by name")
    p.add_argument("--collection", default="", help="Export only objects in this collection")
    p.add_argument("--scale", type=float, default=1.0, help="Uniform scale multiplier")
    p.add_argument("--fit", action="store_true", help="Center and auto-scale to target slot width")
    p.add_argument("--flip-y", action="store_true", help="Rotate 180 deg around Z (flip nose direction)")
    p.add_argument("--check-manifold", action="store_true", help="Fail if any mesh has boundary or non-manifold edges")
    p.add_argument("--max-tris", type=int, default=16384, help="Hard triangle cap (<= 16384)")
    return p.parse_args(argv)


def linear_to_srgb_u8(val: float) -> int:
    c = max(0.0, min(1.0, float(val)))
    if c <= 0.0031308:
        s = 12.92 * c
    else:
        s = 1.055 * (c ** (1.0 / 2.4)) - 0.055
    return max(0, min(255, int(round(s * 255.0))))


def extract_material(mat: bpy.types.Material | None) -> tuple[int, int, int, int]:
    """Returns (r_u8, g_u8, b_u8, shine_q8) matching Starfall's mesh.frag material model."""
    if mat is None:
        return (210, 224, 245, 0)
    r, g, b = 0.82, 0.88, 0.96
    shine = 0.0
    if mat.node_tree is not None:
        bsdf = next((n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), None)
        emit = next((n for n in mat.node_tree.nodes if n.type == "EMISSION"), None)
        if bsdf is not None:
            bc = bsdf.inputs.get("Base Color")
            if bc is not None:
                col = bc.default_value
                r, g, b = col[0], col[1], col[2]
            es = bsdf.inputs.get("Emission Strength")
            ec = bsdf.inputs.get("Emission Color") or bsdf.inputs.get("Emission")
            if es is not None and float(es.default_value) > 0.05:
                shine = min(float(es.default_value), 4.0)
                if ec is not None:
                    ecol = ec.default_value
                    # If emission color is non-black, use it as the emissive ink just like Starfall Skin.
                    if max(ecol[0], ecol[1], ecol[2]) > 0.02:
                        r, g, b = ecol[0], ecol[1], ecol[2]
        elif emit is not None:
            ec = emit.inputs.get("Color")
            es = emit.inputs.get("Strength")
            if ec is not None:
                r, g, b = ec.default_value[0], ec.default_value[1], ec.default_value[2]
            if es is not None:
                shine = min(max(float(es.default_value), 0.2), 4.0)
    else:
        col = mat.diffuse_color
        r, g, b = col[0], col[1], col[2]
    return (
        linear_to_srgb_u8(r),
        linear_to_srgb_u8(g),
        linear_to_srgb_u8(b),
        max(0, min(65535, int(round(shine * 256.0)))),
    )


def in_ignored_collection(obj: bpy.types.Object) -> bool:
    for col in obj.users_collection:
        if col.name.strip().lower() in IGNORE_COLLECTIONS:
            return True
    return False


def clear_scene() -> None:
    bpy.ops.wm.read_factory_settings(use_empty=True)


def import_external(path: str) -> None:
    clear_scene()
    ext = Path(path).suffix.lower()
    if ext in {".glb", ".gltf"}:
        bpy.ops.import_scene.gltf(filepath=path)
    elif ext == ".obj":
        bpy.ops.wm.obj_import(filepath=path)
    elif ext == ".fbx":
        bpy.ops.import_scene.fbx(filepath=path)
    elif ext == ".stl":
        bpy.ops.wm.stl_import(filepath=path)
    else:
        raise ValueError(f"Unsupported import format: {ext} (use .blend, .glb, .gltf, .obj, .fbx, or .stl)")


def collect_objects(args: argparse.Namespace) -> list[bpy.types.Object]:
    if args.object:
        obj = bpy.data.objects.get(args.object)
        if obj is None or obj.type != "MESH":
            raise ValueError(f"Mesh object '{args.object}' not found in scene")
        return [obj]
    if args.collection:
        col = bpy.data.collections.get(args.collection)
        if col is None:
            raise ValueError(f"Collection '{args.collection}' not found in scene")
        objs = [o for o in col.all_objects if o.type == "MESH" and not o.hide_render]
        if not objs:
            raise ValueError(f"Collection '{args.collection}' contains no renderable mesh objects")
        return objs
    objs = [
        o
        for o in bpy.context.scene.objects
        if o.type == "MESH" and not o.hide_render and not o.hide_viewport and not in_ignored_collection(o)
    ]
    if not objs:
        raise ValueError("No exportable mesh objects found (check hidden flags or Reference collection)")
    return objs


def quantize_i16(val: float) -> int:
    q = int(round(val * 512.0))
    if q < -32768 or q > 32767:
        raise ValueError(f"Coordinate {val:.3f} exceeds SFBM range [-64, +64); pass --fit or --scale")
    return q


def export_objects_to_sfbm(
    objs: list[bpy.types.Object],
    slot: str,
    out_file: Path,
    *,
    scale_arg: float = 1.0,
    fit: bool = False,
    flip_y: bool = False,
    check_manifold: bool = False,
    max_tris: int = 16384,
) -> None:
    if fit and slot in NO_FIT_SLOTS:
        raise ValueError(f"Refusing --fit on attachment slot '{slot}': ship_* upgrades must stay in ship-local frame")

    depsgraph = bpy.context.evaluated_depsgraph_get()
    raw_tris: list[tuple[Vector, Vector, Vector, tuple[int, int, int, int]]] = []
    boundary_edges = 0
    nonmanifold_edges = 0
    for obj in objs:
        eval_obj = obj.evaluated_get(depsgraph)
        mesh = eval_obj.to_mesh()
        try:
            bm = bmesh.new()
            bm.from_mesh(mesh)
            bmesh.ops.triangulate(bm, faces=bm.faces[:])
            boundary_edges += sum(1 for e in bm.edges if e.is_boundary)
            nonmanifold_edges += sum(1 for e in bm.edges if not e.is_manifold)
            bm.to_mesh(mesh)
            bm.free()

            mesh.calc_loop_triangles()
            mat_world: Matrix = eval_obj.matrix_world
            slots = [extract_material(s.material) for s in eval_obj.material_slots]
            if not slots:
                slots = [extract_material(None)]

            for tri in mesh.loop_triangles:
                p0 = mat_world @ mesh.vertices[tri.vertices[0]].co
                p1 = mat_world @ mesh.vertices[tri.vertices[1]].co
                p2 = mat_world @ mesh.vertices[tri.vertices[2]].co
                mat = slots[tri.material_index] if tri.material_index < len(slots) else slots[0]
                raw_tris.append((p0.copy(), p1.copy(), p2.copy(), mat))
        finally:
            eval_obj.to_mesh_clear()

    if check_manifold and (boundary_edges > 0 or nonmanifold_edges > 0):
        raise ValueError(
            f"Slot '{slot}' is not watertight: boundary_edges={boundary_edges}, nonmanifold_edges={nonmanifold_edges}"
        )

    if not raw_tris:
        raise ValueError(f"Selected meshes for '{slot}' produced 0 triangles")

    # Compute Blender-space bounds for optional centering & fitting.
    xs = [v.x for t in raw_tris for v in t[:3]]
    ys = [v.y for t in raw_tris for v in t[:3]]
    zs = [v.z for t in raw_tris for v in t[:3]]
    cx, cy, cz = 0.5 * (min(xs) + max(xs)), 0.5 * (min(ys) + max(ys)), 0.5 * (min(zs) + max(zs))
    span_x = max(xs) - min(xs)
    span_y = max(ys) - min(ys)
    scale = scale_arg
    offset = Vector((0.0, 0.0, 0.0))
    if fit:
        offset = Vector((cx, cy, cz))
        dominant = max(span_x, span_y, 1e-5)
        scale *= SLOT_TARGET_WIDTH[slot] / dominant

    mat_table: list[tuple[int, int, int, int]] = []
    mat_index: dict[tuple[int, int, int, int], int] = {}
    vert_table: list[tuple[int, int, int]] = []
    vert_index: dict[tuple[int, int, int], int] = {}
    faces: list[tuple[int, int, int, int]] = []

    def convert_pt(p: Vector) -> tuple[int, int, int]:
        v = (p - offset) * scale
        if flip_y:
            sx, sy, sz = -v.x, v.y, v.z
        else:
            sx, sy, sz = v.x, -v.y, v.z
        return (quantize_i16(sx), quantize_i16(sy), quantize_i16(sz))

    def get_vert(q: tuple[int, int, int]) -> int:
        idx = vert_index.get(q)
        if idx is None:
            idx = len(vert_table)
            vert_index[q] = idx
            vert_table.append(q)
        return idx

    def get_mat(m: tuple[int, int, int, int]) -> int:
        idx = mat_index.get(m)
        if idx is None:
            idx = len(mat_table)
            mat_index[m] = idx
            mat_table.append(m)
        return idx

    for p0, p1, p2, mat in raw_tris:
        q0, q1, q2 = convert_pt(p0), convert_pt(p1), convert_pt(p2)
        if q0 == q1 or q1 == q2 or q2 == q0:
            continue
        i0, i1, i2 = get_vert(q0), get_vert(q1), get_vert(q2)
        # Mapping (bx, by, bz) -> (bx, -by, bz) reflects one axis (det = -1), so swap winding
        # (i0, i2, i1) to preserve outward right-handed normals in Starfall!
        faces.append((i0, i2, i1, get_mat(mat)))

    if len(mat_table) > 256:
        raise ValueError(f"Too many unique materials ({len(mat_table)} > 256)")
    if len(vert_table) > 16384:
        raise ValueError(f"Too many unique vertices ({len(vert_table)} > 16384); decimate mesh first")
    if len(faces) > min(max_tris, 16384):
        raise ValueError(f"Too many triangles ({len(faces)} > {min(max_tris, 16384)}); decimate mesh first")
    if not faces:
        raise ValueError("All triangles collapsed after quantization")

    out_file.parent.mkdir(parents=True, exist_ok=True)
    buf = bytearray()
    buf += struct.pack("<4sHHHH", b"SFBM", 1, len(mat_table), len(vert_table), len(faces))
    for r, g, b, shine_q8 in mat_table:
        buf += struct.pack("<BBBBH", r, g, b, 0, shine_q8)
    for qx, qy, qz in vert_table:
        buf += struct.pack("<hhh", qx, qy, qz)
    for i0, i1, i2, mid in faces:
        buf += struct.pack("<HHHH", i0, i1, i2, mid)
    out_file.write_bytes(buf)

    sxs = [v[0] / 512.0 for v in vert_table]
    sys_ = [v[1] / 512.0 for v in vert_table]
    szs = [v[2] / 512.0 for v in vert_table]
    print(
        f"Exported {out_file} ({len(buf)} bytes): slot={slot}, "
        f"mats={len(mat_table)}, verts={len(vert_table)}, tris={len(faces)}, "
        f"bnd={boundary_edges}, nonman={nonmanifold_edges}, "
        f"size=({max(sxs)-min(sxs):.2f} x {max(sys_)-min(sys_):.2f} x {max(szs)-min(szs):.2f})"
    )
    if len(faces) > 2500:
        print(f"Warning: {len(faces)} triangles is heavy for software Terminal rendering (recommended <= 2500).")


def export_sfbm(args: argparse.Namespace) -> None:
    if args.import_path:
        import_external(args.import_path)

    if args.batch:
        out_dir = Path(args.out_dir)
        exported = 0
        for obj in sorted(bpy.context.scene.objects, key=lambda o: o.name):
            if obj.type != "MESH" or in_ignored_collection(obj):
                continue
            slot = OBJECT_SLOT_ALIASES.get(obj.name, obj.name)
            if slot not in SLOT_TARGET_WIDTH:
                continue
            export_objects_to_sfbm(
                [obj],
                slot,
                out_dir / f"{slot}.sfbm",
                scale_arg=args.scale,
                fit=args.fit and slot not in NO_FIT_SLOTS,
                flip_y=args.flip_y,
                check_manifold=args.check_manifold,
                max_tris=args.max_tris,
            )
            exported += 1
        if exported == 0:
            raise ValueError("Batch export found 0 mesh objects matching Starfall model slots")
        return

    if not args.slot or not args.out:
        raise ValueError("Provide --slot and --out (or use --batch --out-dir DIR)")
    objs = collect_objects(args)
    export_objects_to_sfbm(
        objs,
        args.slot,
        Path(args.out),
        scale_arg=args.scale,
        fit=args.fit,
        flip_y=args.flip_y,
        check_manifold=args.check_manifold,
        max_tris=args.max_tris,
    )


if __name__ == "__main__":
    export_sfbm(parse_args())
