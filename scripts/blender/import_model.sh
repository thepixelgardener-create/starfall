#!/usr/bin/env bash
set -euo pipefail

# One-command Blender -> Starfall importer:
#   scripts/blender/import_model.sh <file.blend|glb|gltf|obj|fbx|stl> <slot> [options]
#
# Options:
#   --fit             Center & scale to the target slot's canonical Starfall width
#   --flip-y          Rotate 180 deg around Z (if nose points toward -Y in Blender)
#   --scale S         Apply uniform scale multiplier
#   --object NAME     Export a single Blender object by name
#   --collection NAME Export a single Blender collection by name
#   --out-dir DIR     Target .sfbm directory (default: assets/models)
#   --bake            Bake assets/models/*.sfbm into src/render/custom_models.blood
#   --preview PNG     Render an offscreen Starfall Asset Catalog screenshot to PNG

if [ $# -lt 2 ]; then
    echo "Usage: $0 <model.blend|glb|obj> <slot> [--fit] [--flip-y] [--scale S] [--object NAME] [--collection NAME] [--out-dir DIR] [--bake] [--preview PNG]" >&2
    exit 2
fi

INPUT="$1"
SLOT="$2"
shift 2

OUT_DIR="assets/models"
DO_BAKE=0
PREVIEW_PNG=""
EXPORT_ARGS=()

while [ $# -gt 0 ]; do
    case "$1" in
        --out-dir) OUT_DIR="$2"; shift 2 ;;
        --bake) DO_BAKE=1; shift ;;
        --preview) PREVIEW_PNG="$2"; shift 2 ;;
        *) EXPORT_ARGS+=("$1"); shift ;;
    esac
done

BLENDER="${BLENDER:-}"
if [ -z "$BLENDER" ]; then
    if command -v blender >/dev/null 2>&1; then
        BLENDER="$(command -v blender)"
    elif [ -x "$HOME/.local/bin/blender" ]; then
        BLENDER="$HOME/.local/bin/blender"
    else
        echo "Error: blender not found on PATH (set BLENDER=/path/to/blender)" >&2
        exit 1
    fi
fi

mkdir -p "$OUT_DIR"
OUT_SFBM="$OUT_DIR/${SLOT}.sfbm"

case "${INPUT##*.}" in
    blend|BLEND)
        "$BLENDER" --background "$INPUT" --python-exit-code 1 \
            --python scripts/blender/export_starfall.py -- \
            --slot "$SLOT" --out "$OUT_SFBM" "${EXPORT_ARGS[@]}"
        ;;
    *)
        "$BLENDER" --background --python-exit-code 1 \
            --python scripts/blender/export_starfall.py -- \
            --import "$INPUT" --slot "$SLOT" --out "$OUT_SFBM" "${EXPORT_ARGS[@]}"
        ;;
esac

if [ "$DO_BAKE" -eq 1 ]; then
    python3 scripts/blender/bake_models.py --dir "$OUT_DIR"
fi

if [ -n "$PREVIEW_PNG" ]; then
    if [ ! -x ./starfall ]; then
        ./blood build starfall.main --release -o ./starfall
    fi
    TAB=0
    ITEM=0
    case "$SLOT" in
        ship) TAB=0; ITEM=0 ;;
        ship_guns_1) TAB=0; ITEM=1 ;;
        ship_guns_2) TAB=0; ITEM=2 ;;
        ship_shield_1) TAB=0; ITEM=4 ;;
        ship_shield_2) TAB=0; ITEM=5 ;;
        ship_hull_1) TAB=0; ITEM=6 ;;
        ship_hull_2) TAB=0; ITEM=7 ;;
        ship_nova_1) TAB=0; ITEM=8 ;;
        ship_nova_2) TAB=0; ITEM=9 ;;
        ship_thrust_1) TAB=0; ITEM=10 ;;
        ship_thrust_2) TAB=0; ITEM=11 ;;
        drop_gun) TAB=0; ITEM=13 ;;
        drop_shield|drop_bomb) TAB=0; ITEM=14 ;;
        scout) TAB=1; ITEM=0 ;;
        weaver) TAB=1; ITEM=1 ;;
        dart) TAB=1; ITEM=2 ;;
        viper) TAB=1; ITEM=3 ;;
        striker) TAB=1; ITEM=4 ;;
        gunner) TAB=1; ITEM=5 ;;
        cruiser) TAB=1; ITEM=6 ;;
        bomber) TAB=1; ITEM=7 ;;
        bulwark) TAB=1; ITEM=8 ;;
        gunship) TAB=1; ITEM=9 ;;
        turret) TAB=1; ITEM=10 ;;
        outpost) TAB=1; ITEM=11 ;;
        silo) TAB=1; ITEM=12 ;;
        missile) TAB=1; ITEM=13 ;;
        rock_*|crystal_rock) TAB=1; ITEM=14 ;;
        boss_warden) TAB=1; ITEM=15 ;;
        boss_hive) TAB=1; ITEM=16 ;;
        boss_dreadnought) TAB=1; ITEM=17 ;;
        boss_foundry) TAB=1; ITEM=18 ;;
        boss_manta) TAB=1; ITEM=19 ;;
        boss_architect) TAB=1; ITEM=20 ;;
        boss_turret) TAB=1; ITEM=21 ;;
        boss_shield) TAB=1; ITEM=22 ;;
    esac
    SDL_VIDEO_DRIVER=offscreen STARFALL_MUTE=1 STARFALL_MODELS_DIR="$OUT_DIR" \
        STARFALL_SIZE=1280x720 STARFALL_STYLE=1 STARFALL_SCREEN=catalog \
        STARFALL_CAT_TAB="$TAB" STARFALL_CAT_ITEM="$ITEM" \
        STARFALL_STEP=0 STARFALL_FRAMES=10 STARFALL_CAPTURE="$PREVIEW_PNG" \
        ./starfall --benchmark
    echo "Rendered preview: $PREVIEW_PNG"
fi
