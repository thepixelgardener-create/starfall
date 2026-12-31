#!/usr/bin/env python3
"""Batch-exports every Blender source file in assets/blender/*.blend into assets/models/*.sfbm
with watertightness verification, then bakes them into src/render/custom_models.blood.

Usage:
  python3 scripts/blender/batch_export.py [--blend-dir assets/blender] [--out-dir assets/models] [--no-bake]
"""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path


def find_blender() -> str:
    env = os.environ.get("BLENDER", "").strip()
    if env:
        return env
    found = shutil.which("blender")
    if found:
        return found
    local = Path.home() / ".local" / "bin" / "blender"
    if local.is_file():
        return str(local)
    raise SystemExit("Error: blender not found on PATH (set BLENDER=/path/to/blender)")


def main() -> None:
    p = argparse.ArgumentParser(description="Batch-export assets/blender/*.blend -> .sfbm and bake custom_models.blood")
    p.add_argument("--blend-dir", default="assets/blender", help="Directory containing .blend files")
    p.add_argument("--out-dir", default="assets/models", help="Target directory for .sfbm outputs")
    p.add_argument("--no-bake", action="store_true", help="Skip baking into src/render/custom_models.blood")
    p.add_argument("--allow-open", action="store_true", help="Allow non-manifold/open meshes (skip --check-manifold)")
    p.add_argument("files", nargs="*", help="Optional subset of .blend files to export")
    args = p.parse_args()

    blender = find_blender()
    if args.files:
        blends = [Path(f) for f in args.files]
    else:
        blends = sorted(Path(args.blend_dir).glob("*.blend"))
    if not blends:
        raise SystemExit(f"No .blend files found in {args.blend_dir}")

    export_script = Path("scripts/blender/export_starfall.py").resolve()
    out_dir = Path(args.out_dir).resolve()
    out_dir.mkdir(parents=True, exist_ok=True)

    # Export all files inside a single Blender invocation for speed.
    driver = """
import importlib.util, sys
from pathlib import Path
import bpy

argv = sys.argv[sys.argv.index("--") + 1:]
export_py = Path(argv[0])
out_dir = Path(argv[1])
check_manifold = argv[2] == "1"
blends = [Path(p) for p in argv[3:]]

spec = importlib.util.spec_from_file_location("export_starfall", export_py)
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)

total = 0
for blend in blends:
    bpy.ops.wm.open_mainfile(filepath=str(blend.resolve()))
    matched = []
    for obj in sorted(bpy.context.scene.objects, key=lambda o: o.name):
        if obj.type != "MESH" or mod.in_ignored_collection(obj):
            continue
        slot = mod.OBJECT_SLOT_ALIASES.get(obj.name, obj.name)
        if slot in mod.SLOT_TARGET_WIDTH:
            matched.append((obj, slot))
    if not matched:
        raise SystemExit(f"{blend}: found 0 mesh objects matching Starfall model slots")
    for obj, slot in matched:
        mod.export_objects_to_sfbm(
            [obj],
            slot,
            out_dir / f"{slot}.sfbm",
            check_manifold=check_manifold,
        )
        total += 1
print(f"Batch-exported {total} model slot(s) from {len(blends)} .blend file(s).")
"""

    cmd = [
        blender,
        "--background",
        "--python-exit-code",
        "1",
        "--python-expr",
        driver,
        "--",
        str(export_script),
        str(out_dir),
        "0" if args.allow_open else "1",
        *[str(b) for b in blends],
    ]
    subprocess.run(cmd, check=True)

    if not args.no_bake:
        subprocess.run([sys.executable, "scripts/blender/bake_models.py", "--dir", str(out_dir)], check=True)


if __name__ == "__main__":
    main()
