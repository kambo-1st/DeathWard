# Denser exhibition route — 2026-12-10

The user requested another doubling of enemies and a starting map without empty
rooms. Seed72 replaces seed52; the multiplier is4 (previously2).

The generator always reserves an empty entrance and a retired service site, so a
seed change alone cannot satisfy that request. Exhibition setup converts ordinary
quiet rooms into combat using the normal basic enemy factory and guarded placement.
Their geometry/props remain; the removed service stays absent. Special rooms are
preserved. The opening fight starts sealed, with zero premature room-clear credit.
Normal games never call this exhibition setup. Visitor reset reconstructs it once;
room revisits do not multiply actors again.

## Result

| Displayed room | Role | Ordinary enemies |
| --- | --- | ---: |
| 1 | Opening fight | 4 |
| 2 | Combat | 8 |
| 3 | Combat with existing fireplaces | 8 |
| 4 | Combat | 4 |
| 5 | Combat in former quiet site | 4 |
| 6 | Combat | 8 |
| 7 | Shop | 0 |
| 8 | Treasure | 0 |
| 9 | Boss | One boss |

Total:36 ordinary enemies, one boss and seven existing fireplaces. The multiplier
is doubled; the additional opening/quiet fights make the total greater than twice
the preceding14-enemy floor. No ordinary rooms remain empty. Enemy HP/speed/AI,
player combat/controls, the165% preset,250% vegetation/helpers OFF, public names,
disabled sacrifice and one-floor visitor flow remain.

## Verification

Linux and Windows builds and actual Game/Renderer visitor suites pass: public
wording, normal movement/firing, pause/guards, death/retry, exact repeated resets,
reward/exit completion, six nonempty ordinary rooms and uncredited opening combat.
All20 approach paths also pass actual walking with encounters cleared only in the
test fixture. Exact per-room counts, unique IDs, original-body preservation and
new-body terrain/separation checks pass. The ordinary main-game control matches
once the documented exhibition modifications are applied.

The first check correctly rejected the still-empty retired service site; that site
is now a normal encounter only in this demo. No NPC/trade/model was restored.
The earlier test output is retained; final Linux and Windows checks pass.

Packages are `dist/roughshod-gds-linux-x64-20261210-r3.zip` and
`dist/roughshod-gds-windows-x64-20261210-r3.zip`. See package JSON, CRC/checksum
validation, selected-map catalog and platform logs/screenshots alongside this file.
Earlier r2 packages remain available as historical versions.

Next: human review of this more crowded route and a timed booth-PC rehearsal.
Difficulty, duration and sustained booth performance are not established by these
automated checks. No commit/push/publication is included.
