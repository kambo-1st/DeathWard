# Western enemy character skins

The [canyon throwers](../../../docs/reports/dust-devils/leaps/README.md) use the existing Thug01, Thug02 and cropped Thug02 rigs. A clay pot or lantern follows Hand_R until the controller releases the shot. The wandering cropped rig carries a blue barrel cactus throughout its walk. The underlying GLBs are unchanged.

The [split pursuer](../../../docs/reports/dust-devils/shells/README.md) wears the existing cropped Thug02 coat, scaled from the full-size rig. The cattle mask follows `Neck` before the split. The wandering body keeps the coat while the same mask attaches to `joint2` on the pursuing green spider.

The [canyon guards](../../../docs/reports/dust-devils/iron/README.md) use Thug01 for the fast variant, Thug02 for the other intact bodies and the existing cropped Thug02 mesh after the split. The iron plate and ore attach to `Spine_03`. Both sides use the same facing as the armour check. The released ore follows its own entity and jump height.

The [opt-in canyon expedition](../../../docs/reports/dust-devils/ash/README.md) also uses both headless skins underneath cattle skulls, with a bone attached to the right hand during the throw. Burning pursuers use Thug01, then its cropped version following transformation. The five brood variants use the original two coats with different tints. The [signal callers](../../../docs/reports/dust-devils/lanterns/README.md) wear the cropped Thug02 coat with a Western lantern attached to the animated neck. These appearances reuse the existing rig and clips.

These runtime GLBs contain the owned Synty Polygon Western Frontier character meshes and original `PolygonWesternFrontier_Texture_01_A.png` atlas. They reuse the existing Bandit rig's Idle/Walk animations. They do not contain weapons, cameras, source AI or root-motion movement.

| Runtime file | Pack mesh | Main-game identity |
| --- | --- | --- |
| `thug.glb` | `Character_Thug_Male_01` | Ordinary Gaper 10.1.0 |
| `thug_02.glb` | `Character_Thug_Male_02` | Frowning Gaper 10.0.0 (selected candidate A) |
| `thug_headless.glb` | Thug01, cropped/capped above the collar | Gusher11.0 / Pacer11.1 morphed from ordinary Gaper |
| `thug_02_headless.glb` | Thug02, cropped/capped above the collar | Both headless outcomes morphed from Frowning Gaper |

Both full characters retain their source mesh/UVs, an embedded texture, 48 joints and two clips. The renderer fits their height to the existing actor radius, samples walking from the existing Gaper walk phase, and applies a visual unarmed posture. Thug 02's head/torso lift consumes existing Head progress; it creates no new wake delay or gameplay rule.

Rebuild with the existing Blender 3.6 toolchain:

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 \
  --python scripts/convert_enemy_characters.py -- \
  --pack-root '/mnt/c/Users/bohus/My project/Assets/PolygonWesternFrontier'
```

Use an installed Blender executable if the temporary toolchain has been removed. The pack path is configurable. Normal game builds use the checked-in GLBs and need neither Blender nor the original Windows project. The GLBs can also be imported directly into Blender for editing.

`manifest.json` records source, atlas, animation and output hashes, source vertex/triangle counts and the four-influence skinning conversion. The source contains vertices with more than four influences: the converter retains the strongest four and normalizes them, matching the existing runtime skinning limit. Maximum discarded weight fractions are recorded per mesh (about 0.52% for each selected thug). Unity-specific vertex masks are removed; original UV/color artwork is retained. Original asset licenses continue to apply.

The headless derivatives cut at source Z=1.49m and cap the collar, preserving original UVs, interpolated deform weights and both existing clips. The runtime inherits the corresponding full character's height calibration, including a cold load after resume; it never stretches the cropped body back to full height. The presentation-only saved `visualOrigin` retains the parent's clothing. Standalone Gusher/Pacer default to Thug01/Thug02; outside the canyon transfer, unsupported Flaming Gaper morphs retain their procedural visual. The converter's `--headless-only` option rebuilds the derivatives while preserving accepted full-model bytes and manifest records.

Native runtime staging and the web preload list include all four GLBs. The native build and real renderer were exercised; a web build was not run for this delivery.

The rejected `miner.glb` remains a local authoring/review artifact; it is absent from the current runtime mapping, native staging list and web preload list.
