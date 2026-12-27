# Roughshod — What should replace the poop piles?

**Selected and integrated.** Dried buffalo dung is the default. Pack rat nests and tumbleweed clusters are selectable in [Game Tuning](short_development_mode.md#breakable-cover). Each model has four stable variations. The comparison notes below describe the original choice.

The three GLBs are built from the existing Town and Western packs using [the Blender exporter](../scripts/export_cover_models.py). The rendering code selects a mesh by the existing prop ID and damage state. The original pile remains as a fallback if a model cannot be loaded.

The player should be able to tell at a glance that this object blocks the path, is safe to touch and can be shot apart. It should look at home in a canyon even when several appear together. An occasional pickup should feel like something the player uncovered.

## Three candidates to compare

| Option | What the player sees | Main question |
|---|---|---|
| **A — Pack rat nest** | A broad mound of tangled branches, dry grass and a few collected scraps. Shots tear away the outer layers and expose the interior. | Can we make the nest recognizable at gameplay zoom without making it look like an enemy spawner? |
| **B — Tumbleweed cluster** | Two or three dry bushes tangled together, flattened at the base. Shots break off clumps until only twigs remain. | Does it look firmly lodged enough to block movement, or would players expect it to roll away? |
| **C — Dried buffalo dung** | A low, broad pile of cracked, sun-dried clods. Hits break chunks off the top and leave crumbs on the ground. | Can players distinguish it from rocks and ordinary ground debris? |

**Visual review.** The warm lighting made the nests and tumbleweeds look too bright. Dried buffalo dung has a darker silhouette, so it became the default. The 27 December revision darkens the wood and straw on those two models, mutes the chips and dust and reduces the gold in their impact flashes. The level lighting, effect timing and default model stay unchanged.

[Compare the same shots](/mnt/e/Roughshod/canyon-transfer/cover-light/Compare.html) at `E:\Roughshod\canyon-transfer\cover-light\Compare.html`. Use the close-up replay for the flash and **Gameplay · 165%** for the intact, hit and broken views. Seed 2, room 6 was cleared before the shot sequence. All 42 buffalo dung control frames matched the prior build outside the top 24 rows containing the FPS counter. The new wood and straw colours still need a visual decision.

For A and B, start with the existing [Synty tumbleweed model](../assets/town/source/Models/SM_Prop_Tumbleweed_01.fbx). For C, revisit the [earlier mound and remnant comparison](reports/first-floor-model-batch-10/candidates/poop-detail.png). That review retained the current pile.

## Why a cactus is a harder choice

Roughshod already uses cacti as scenery and as stationary [enemy models](../src/render/EnemyModels.hpp). Spines also suggest contact damage. A flowering cactus cluster would need a silhouette that players can reliably distinguish from both existing uses.

Other possibilities include wild beehives, termite mounds and abandoned supply sacks. A hive might imply an incoming swarm. Sacks make sense near settlements but need an explanation in an empty canyon.

## What stays the same

- Keep the current placement, broad footprint, height, collision and harmless contact.
- Preserve bullet damage, dynamite destruction and visible stages of damage.
- Keep the same reward chances and one-time payout. A destroyed pile leaves nonblocking debris.
- Preserve insect interactions, including the existing interaction with destroyed remnants.

The relevant code lives in [DungGeometry.hpp](../src/world/DungGeometry.hpp), [Destruction.cpp](../src/combat/Destruction.cpp) and [BuzzFlies.cpp](../src/combat/BuzzFlies.cpp).

## How to choose

Compare the current pile and A, B and C in the same room at the same camera angle and 165% zoom. Show each intact, partly destroyed and broken. Include one view beside rocks and cacti, then another with several piles blocking a path.

Ask someone seeing the room for the first time which objects they would shoot to get through, which they would avoid touching and when they think the path is clear.

Start with one recognizable object across the game. If players learn it quickly, revisit regional variations such as brush in open desert, nests in cactus valleys, dung on grazing grounds, sacks around settlements and broken ore baskets in mines.
