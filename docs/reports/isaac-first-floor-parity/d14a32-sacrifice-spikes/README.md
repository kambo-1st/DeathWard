# D14a.32 — sacrifice spike interaction, first two offerings

This accepted D14a.32 checkpoint is committed as `2af7bc40`. Its surrounding-content continuation is tracked in [D14a.33](../d14a33-sacrifice-surroundings/README.md).

Accepted D14a.31 is committed as `2379a325`. The user selected continuation on2026-11-21. This delivery implements the central spike interaction needed by recorded sacrifice room13.7.0 in ordinary opening-floor canyon generation. Build, six focused CTest suites, bounded native comparisons, actual Game/Renderer and three CLI preset loads pass. The user accepted this bounded playtest on2026-11-21 ("nice commit and contoinue") and requested its commit and continuation. Full native acceptance remains open.

## Bounded playable delivery

- One eligible existing quiet room becomes a visible sacrifice site. It retains its canyon outline, size, corridors and physical access. The interaction is optional; the room may be a transit room because connections are a retained canyon exception. No compatible site means omission; resize remains available. This is a bounded allocation, not native floor selection or complete13.7.0.
- Walk onto the editable timber/iron spike plate. A successful default contact consumes two half-heart units (one full heart), using existing soul-first health, hurt immunity and retained universal dodge. Rejected contact never advances the offering counter or reward RNG. Damage uses the existing DW health/event adapter; native contact timing, knockback and full TakeDamage callbacks are not certified.
- First and second accepted offerings each have the source ordinary50% chance of one penny. Rewards retain their identity through queue pressure and revisits. Luck does not alter this scoped selector. Current source profile has the special no-bombs achievement flag absent; that alternate first-offering bomb branch is not integrated.
- **Only the first two offerings are enabled.** The plate retracts afterward and cannot consume a third payment. This is an explicit temporary delivery boundary, not an Isaac rule. UI identifies it. Source later offerings have blessing/angel-room/angel-item/bomb/boss/teleport dependencies; they have not been replaced with fabricated rewards.
- The surrounding eight source slots (four1002 rocks, one1000 rock, one1300 grid, one1940 web and one4500.1 prop) remain unimplemented in this delivery. `recorded-room.json` preserves all nine slots, including the central1930 spike. No complete-room claim.

## Controls and persistence

TUNING → REWARDS → SOURCE ROOM LAYOUTS → SACRIFICE:

- ROOM allocation is staged until **Apply map changes** and requires SOURCE layouts/props.
- OFFERINGS on/off and COST0–6 half hearts apply to the next accepted contact. Cost steps are one half heart. The source reference is2; other costs are labelled testing overrides. Zero cost still observes the accepted hurt cooldown and never bypasses invulnerability gates.
- Schema74 exports/loads/remembers both live controls and staged allocation. Older presets migrate to enabled/default2. The previous user preset is backed up unchanged; existing map/view/player/combat values remain separate.
- Revisits retain count/RNG and pending/collected rewards. Apply is the existing testing regeneration boundary: resets floor interactions, preserves player/build/health/settings. Retry creates a fresh floor and returns the review directly to the plate. Later floors retain tuning without inserting this opening-floor site. Configuration persistence is not gameplay-save reconstruction.

## Source evidence

Installed executable SHA256 `04469d0c3d3581936fcf85bea5f9f4f3a65b2ccf96b36310456c9626bac36dc6`.

`capture-sacrifice-spikes.py` executes4,108 first/second reward cases and24 supplied post-damage admission gates. Preserved disassembly identifies spike damage2/flags0x10000080, checks the successful damage result before reward handling, gates room/grid/player/descriptor, increments the counter, and executes the first two reward branches. Grid RNG uses source constructor shifts5/9/7; each reward has a separate local1/5/19 RNG. Original grid initialization/seed wrapper is not executed: main-game site seed is an explicit DW adapter. Source world factory/placement is hosted in the bounded comparison.

Reproduce source evidence:

```sh
PYTHONPATH=/tmp/deathward-native-emulator python3 scripts/isaac-reference/capture-sacrifice-spikes.py --check
```

## Review and verification

Seed2 opens directly in displayed room5, at normal health and the retained165% zoom. Its two unforced offerings yield one penny total. At75%,100% and150% generated sizes the site remains reachable and paid progress survives ordinary revisit. The actual Game/Renderer check exercises physical walking, payment, coin collection, mouse controls, export, a reset followed by Load, staged map Apply, retry and remembered startup. `validation.json` records scope and counts. All75 prior resolved preset fields compare unchanged; only `sacrifice` and `source_sacrifice_rooms` are added.

For the short human check: walk onto the spikes, step away, and confirm exactly one full heart is spent. After hurt flashing ends, repeat. The plate retracts after two offerings; returning to the room must not reset it. Tuning changes are available through REWARDS → LAYOUTS → SACRIFICE.

```sh
build/deathward --expedition --seed 2 --review-sacrifice --mute --balance-preset /home/kambo/.local/share/deathward/reviews/first-floor-d14a32/campaign.save.balance/export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-d14a32/interactive-review/campaign.save
```

## Unfinished and next

Full surrounding13.7.0 grid/prop arrangement; third-and-later offerings and their blessing/angel consumers, item pool, bosses and transitions; full native grid seeding/collision/knockback/scheduler/profile/save equivalence. D14a's ultra-secret room, map artifact and coherent complete-floor integration also remain open. Pixel/performance work remains deferred.

After acceptance, the next small dependency is the recorded room's surrounding grid/prop arrangement, followed by the next offering stages with their actual reward consumers.
