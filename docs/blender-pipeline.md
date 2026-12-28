# Blender to Starfall 3D asset pipeline

Starfall builds its built-in models procedurally in Blood (`src/render/models.blood`) as flat-shaded triangle meshes (`Model`), shared by both the OpenGL 4.5 renderer and the terminal software renderer. The Blender pipeline lets you author or import meshes in Blender (`.blend`, `.glb`, `.gltf`, `.obj`, `.fbx`, `.stl`), preview them live in Starfall's **Asset Catalog** without recompiling, and optionally bake them straight into the single `./starfall` binary.

## Quick start

1. **Export Starfall's real in-game ship (or all built-in models) into Blender**:
   ```sh
   ./starfall --export-models /tmp/starfall_builtin
   blender --background --python scripts/blender/import_sfbm.py -- \
     --ship-bundle /tmp/starfall_builtin --out assets/blender/valkyrie_ship.blend
   blender assets/blender/valkyrie_ship.blend
   ```
   Or generate a clean starter scene with scale cages and Starfall materials via `scripts/blender/make_template.py`. Anything inside the `Reference` collection is automatically ignored on export.

2. **Export a Blender model to `.sfbm` and preview it live** (no Blood recompile needed):
   ```sh
   scripts/blender/import_model.sh assets/blender/starfall_template.blend ship --fit
   STARFALL_MODELS_DIR=assets/models ./starfall --windowed
   ```
   Press **`K`** (or click **`CATALOG`** on the title screen) to inspect the rotating 3D model live in Starfall. You can also capture an offscreen screenshot directly:
   ```sh
   scripts/blender/import_model.sh my_enemy.glb viper --fit --preview /tmp/viper.png
   ```

3. **Bake custom models into the single binary** (for both OpenGL and Terminal):
   ```sh
   python3 scripts/blender/bake_models.py
   ./blood build starfall.main --release -o ./starfall
   ```
   To revert to the built-in procedural models, clear baked overrides:
   ```sh
   python3 scripts/blender/bake_models.py --clear
   ```

## Coordinates, orientation & materials

- **Axes**: Model in Blender with **`+X` right**, **`+Y` nose forward** (up on Starfall's screen), and **`+Z` up toward the camera**. The exporter converts `(bx, by, bz) -> (bx, -by, bz)` and swaps triangle winding so outward normals stay outward in Starfall. Use `--flip-y` to rotate 180 degrees around Z if a model faces the opposite way.
- **Scale**: `1.0` Blender unit equals one playfield cell width. Pass `--fit` to center and auto-scale a mesh to the target slot's canonical width, or `--scale <factor>` for manual sizing.
- **Materials & HDR bloom**: Use **Principled BSDF** per material slot.
  - `Base Color` sets the faceted hull albedo (Starfall's fragment shader adds micro-panel seams and rim lighting automatically).
  - Setting `Emission Strength > 0.05` marks the face as emissive (`shine` up to `4.0`) using `Emission Color`, bypassing metallic seams and triggering HDR bloom (ideal for canopies, engine nozzles, weapon coils and boss cores).
- **Triangle budget**: The `.sfbm` v1 format accepts up to `16,384` vertices and `16,384` triangles per mesh; aim for `150–1,500` triangles to match Starfall's sharp faceted retro style and keep the terminal software renderer fast.

## Available model slots

Export to `<slot>.sfbm` (or pass `<slot>` to `scripts/blender/import_model.sh`):

| Category | Slot names |
| --- | --- |
| Player & upgrades | `ship`, `ship_guns_1`, `ship_guns_2`, `ship_shield_1`, `ship_shield_2`, `ship_hull_1`, `ship_hull_2`, `ship_nova_1`, `ship_nova_2`, `ship_thrust_1`, `ship_thrust_2` |
| Field pickups | `drop_gun`, `drop_shield`, `drop_bomb` |
| Enemies & stations | `scout`, `weaver`, `dart`, `gunner`, `striker`, `cruiser`, `turret`, `bulwark`, `gunship`, `viper`, `bomber`, `outpost`, `silo`, `missile`, `rock_1`, `rock_2`, `rock_3`, `rock_4`, `crystal_rock` |
| Bosses & hardpoints | `boss_warden`, `boss_hive`, `boss_dreadnought`, `boss_foundry`, `boss_manta`, `boss_architect`, `boss_turret`, `boss_shield` |

## Binary format (`.sfbm` v1)

Decoded in `src/render/sfbm.blood` (little-endian):

- **Header (12 B)**: `"SFBM"`, `version: u16 = 1`, `mat_count: u16`, `vert_count: u16`, `face_count: u16`
- **Materials (`mat_count * 6 B`)**: `r, g, b, pad: u8`, `shine_q8: u16` (`shine = shine_q8 / 256.0`)
- **Vertices (`vert_count * 6 B`)**: `x, y, z: i16` fixed-point (`coord = raw / 512.0`, range `[-64, +64)`)
- **Faces (`face_count * 8 B`)**: `i0, i1, i2, mat_idx: u16` (unit face normals computed on load)

## Next-session notes & future asset pipeline ideas

Shipped & baked so far (`13` custom watertight Blender models in `assets/blender/` → `assets/models/*.sfbm` → `src/render/custom_models.blood`):

- **Player:** `ship` (`VALKYRIE_IX_Stock`, 444 tris)
- **Enemies 1–12:** `scout` (384 tris), `weaver` (404 tris), `dart` (348 tris), `viper` (416 tris), `striker` (412 tris), `gunner` (480 tris), `cruiser` (572 tris), `bomber` (474 tris), `bulwark` (540 tris), `gunship` (512 tris), `turret` (428 tris), `outpost` (426 tris)

Follow-ups for a later asset-pipeline session:

- **Continue remaining enemy & boss slots (start at #13 `silo`):** Remodel `silo` (Rocket Silo), `missile`, `rock_1..4` / `crystal_rock`, the 6 campaign bosses (`boss_warden`, `boss_hive`, `boss_dreadnought`, `boss_foundry`, `boss_manta`, `boss_architect`) + `boss_turret`/`boss_shield`, pickups (`drop_*`), and the 10 modular `ship_*` hardpoint upgrades to the same watertight standard (`0` boundary/non-manifold edges, clean shared PBR/emissive materials, `~300–700` tris).
- **Batch multi-object export & rebake:** Add a single command to export multiple named objects/collections from shared `.blend` packs into `assets/models/*.sfbm` and re-run `scripts/blender/bake_models.py` automatically.
- **In-Blender quick export:** Add a lightweight Blender N-panel operator to export the active slot to `assets/models/` and capture a live Starfall Asset Catalog preview without leaving Blender.
- **Authoring notes:** Keep `*.blend1` ignored in `.gitignore`. When regenerating meshes via Blender Python (`bmesh`), populate `mesh.materials` before `bm.to_mesh(mesh)` (clearing materials afterward resets polygon `material_index` to `0`), convert sRGB colors to linear on Principled BSDF inputs so Blender and Starfall match, and verify baked models via offscreen Catalog captures and `tests/video_tests.blood`.

