# PolygonWestern scenery

Selected assets from the user's `PolygonWestern` Unity project now furnish DeathWard's seeded rooms. `western.glb` embeds the original **2048 × 2048 PolygonWestern_Texture_01_A.png** atlas, mesh UVs, Unity material assignments, color tints and glass alpha. The embedded image's decoded pixels match the source PNG exactly. Normal builds need neither Unity nor Blender.

The library includes 29 source assets: a crate, barrel, sacks, woodpile, lantern, coffin, cart, fence, saloon, jail, church, railway station, water tower, well, straight track, sand ground, two rocks, two cacti, three cliff pieces (wall, cap and pillar), two dry grass patches, two sticks, a cow skull and a small bone pile. A rectangular floor tile samples the original sand mesh's atlas coordinates. A solid sandstone box samples the original cliff atlas in six strata; its six closed faces exactly fill an obstacle collider. Together these produce 31 catalog entries and 36 mesh/material sections sharing one embedded atlas. Sticks are laid flat during conversion for ground debris; source FBXs and textures are preserved.

## Distant homesteads

Run `python3 scripts/export_canyon_homestead.py` from the project root with NumPy and Pillow to rebuild `assets/western/homestead.mesh`. The exporter reads the cabin and barn from `assets/frontier/town.glb`. It uses their first placements in `assets/frontier/town.scene` to retain the attached doors and windows. Yard props and vegetation come from `assets/western/western.glb`.

The same command builds `assets/western/overlook.mesh` for the extra vista scenes. The Frontier quarry wall and third portal use their shared demo placement. The wall swatches are warmed to match the canyon sandstone. The boards, headframe, shed with glass, timber pile, crate, dead tree, reeds and two desert trees use the existing Frontier meshes. Package these meshes beside `windmill.mesh`. The optional bird uses the existing animated `assets/animals/eagle.glb` separately.

The distant scenery batch stores positions on a millimetre grid and one flat colour per triangle sampled at its UV centroid. Window glass is opaque at this distance. The source packs and the hub scene remain unchanged.

### Wind pump and yard activity

Run `blender --background --factory-startup --python-exit-code 1 --python scripts/export_vista_windmill.py` from the repository root with Blender 4.5. The exporter reads `source/Models/SM_Bld_Windmill_01.fbx` and the existing Western A atlas. The original Unity prefab lives under `source/Prefabs/Buildings`. The two stationary components include the tail and pump rod. The separate disc is the FBX component named `SM_Bld_WindmillTop_01`. The resulting `windmill.mesh` stores the 1,913 stationary triangles and 356 moving triangles in the original frame.

The horses use the brown and grey animal models with their authored Eat and Idle clips. The cabin uses its existing chimney and the Black Creek fire ring, smoke, embers and flame meshes.

## Abandoned frontier settlement

The same `python3 scripts/export_canyon_homestead.py` command builds `assets/western/settlement.mesh` from the Synty Town scene in `assets/town/town.glb`. The storefront keeps the window and door frames from Single Front 01 and the stepped false front. The exporter cuts back the side walls and part of the porch roof, slopes the hanging boards and reuses individual fence rails for the sill and window boards. A broken barrel and cart wheel sit on the deck. The well and sagging fence form a second mesh so the generator can fit them to a different ground height.

The canyon renderer reads both pieces only after it finds a supporting cliff shelf. Both are drawn in a single scenery batch. Keep this file beside `homestead.mesh` in desktop builds. The preview saves require the same build and assets that created them.

## Canyon flags

`flag.mesh` comes from the existing Synty Frontier `assets/frontier/source/Models/SM_Prop_FlagPole_01.fbx`. The export retains the pole and fabric as separate components with 48 and 136 triangles. Each has normalized local coordinates. The renderer sets the size, colours and diamond from the Dust Devils lookout or trestle. The source texture and insignia are omitted. The cart, water tower, barrel and crate reuse the existing Western catalogue.

To rebuild only the flag from the project root using Blender 4.5, run

```sh
blender -b -t 1 --python scripts/export_canyon_crossing.py -- "$PWD" --flag-only
```

## In the game

- Seeded crate stacks fill the generated cover boxes; their outer bounds match the existing collision volumes.
- Fence panels follow room and passage boundaries. These remain solid gameplay barriers, including the visual gaps between fence rails.
- Tracks follow connecting passages; imported lanterns retain colored door-state lights.
- Buildings and other props surround rooms, with overlap rejection keeping them outside every playable floor strip. They are scenery, with no accessible interiors.
- Every room in both themes has small seeded clusters of dry grass, stones, sticks and occasional bones/skulls. Density follows usable floor area, with placements favouring edges and cover. Flat-ground checks keep props grounded and outside obstacles. Door approaches, connecting passages, keys and objective spaces stay clear. These cosmetic instances cast and receive shadows, but add no collision and are ignored by mouse picking. Original textures, native proportions and arbitrary yaw keep them consistent with the static maps.
- Pause-menu vegetation density adjusts grass and cacti only, from 0–200%. A stable candidate pool preserves all remaining placements as density changes. Cacti in canyon terrain require flat support beneath their complete footprint and a surrounding margin; slopes and cliff-edge overhangs are rejected.
- Canyon missions use a continuous triangulated terrain generated from seeded basins, curved trails and irregular outcrops. This surface defines collision as well as rendering; there are no rectangular cover proxies or low border walls. The terrain samples the original atlas: brown cliff faces and sandy caps retain the source palette. Steep shoulders, broad flat-shaded cap facets, directional shadows and small imported rocks/cacti complete the canyon. Cliffs and outcrops always keep their full height.
- The optional generated canyon river either replaces selected perimeter cliffs with low banks or crosses rooms with shallow fords, selected by the seed. Both types use procedural terrain and a clipped water mesh. Existing atlas colors, stones and sticks dress its banks; no replacement assets or downloaded textures are required. Water receives the shared sunlight/shadows and follows the native/WebGL post-process. See [river controls and generation](../../docs/mission_themes.md#canyon-river-trial).
- Flat textured floors follow the exact generated footprint. The irregular sand mesh supplies its palette; it does not introduce holes or terrain collision.
- Generated floors layer seeded dirt/sand variation, fine grain and gravel over that palette. A shared world-space material avoids room-sized texture stretches, and a soil mask blends ground beside rocks, cliffs and mine cover. Mission pause settings can restore the original flat floor. Source meshes and the atlas are unchanged.

Scenery uses a separate seeded random stream. Mine scenery preserves its gameplay geometry. Canyon terrain uses its own seeded geometry stream and retains the room graph, objectives and locks; encounter counts follow the resulting navigable area. Rendering groups repeated models into GPU instances and omits distant scenery. Generated missions use the same warm daylight colors, cool sky fill and post-processing grade as the static hubs. The canyon adds no separate orange material tint or brown distance fog. Glass draws after opaque objects without writing depth. A shared depth map handles terrain, imported scenery and animated actor shadows; canyon transparency preserves physical shadow casting. Unity baked lighting, reflections and metallic/smoothness texture effects are not reproduced.

## Rebuild

Authoring requires Python 3 with PyYAML and Blender 3.6 LTS. The copied sources are sufficient:

```sh
python3 scripts/import_western.py --blender /path/to/blender
```

To collect again from the original Unity project:

```sh
python3 scripts/import_western.py \
  --source '/mnt/c/Users/bohus/My project (1)/Assets/PolygonWestern' \
  --blender /path/to/blender
```

`import_western.py` resolves prefab mesh and material GUIDs, including mesh names from FBX importer metadata. It copies the selected FBXs, prefabs, materials, atlas and metadata into `source/`, without modifying the Unity project. `bake_western.py` imports the meshes into Blender, applies their material assignments and UV transforms, normalizes pivots while preserving meters, and exports the GLB. This is a converter for these selected static prefabs, not a general Unity scene importer. The track's dirt submesh is omitted because the game's continuous floor provides its bed.

`western.source.json` records the conversion recipe, source hashes and original collider metadata. Gameplay uses the fitted room volumes described above, not Unity mesh colliders. `western.manifest.json` records model bounds, mesh counts and the output hash. `western.catalog` maps assets to raylib mesh ranges; keep it paired with its GLB.

CMake copies the GLB and catalog into `assets/western` beside each graphics executable. Keep that directory and `assets/bandit` when moving a build. Missing or invalid scenery assets fall back to the primitive environment.

```sh
./build/deathward_western_assets_tests
```

The graphics test checks the texture, glass, meter scale, matching mesh/catalog bounds, fitted cover, route clearance, repeatable placement across five seeds in both themes, terrain collision/mesh agreement with vertical and oblique rays, scenery cache invalidation, drawing and resource reload/cleanup. It needs an OpenGL display.
