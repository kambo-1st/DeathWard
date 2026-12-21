# Later-floor combat and overlapping doors

The four original timeouts occurred in three worlds. Seed 7 used the two-offer preset and Balanced risk. An ordinary run on 7 exercises a different fight. The two other worlds used the ordinary expedition with Expert, Cautious and behavior seed 1.

## What changed in the player

- The bot pursues a visible fleeing spawner, even if a newly spawned enemy is closer. It can shoot a nearer threat while closing on the source. When the source leaves view, the bot can walk toward its last sighting for up to three seconds while other enemies are visible. It never fires at a remembered location.
- A lone fleeing target gets the closer pursuit behavior after eight seconds without damage. Other prolonged fights switch halfway through the existing 120-second limit. The bot estimates horizontal velocity from two consecutive observations of the same visible body. It rejects discontinuities and caps the prediction at 450 ms and 55% of the current distance. It accounts for shot speed and inherited player movement, falls back to direct aim at cover or screen edges, and still applies the profile's reaction interval and spread. The game's cursor ray and aim assist decide the final direction.
- A stationary hatch behind cover needs a two-way line of sight. After repeated misses the bot finds a nearer lane and waits for the opening. It can also recognize armor on segmented bosses, pick up a visible supplied bomb, throw it with the fire button, avoid the blast and shoot exposed sections. Ordinary inventory dynamite remains a separate action.
- On seed 207 two door prompts overlap. The game routes E to the first passage within 2.8 units. The bot keeps walking until the competing prompt clears. It still pays the ordinary key cost.

The controller uses the same WASD, cursor and action inputs as before. No new player ability, extra health, altered enemy speed, simulation skip or extended timeout is used. It recognizes visible model roles from the content catalog. It has no access to the seed or a target's next destination.

## What happened on floor 2

The original executable reproduced all four timeouts with byte-identical input recordings. In the new Linux runs the recordings still match the old ones through entry into each problem room. The [encounter table](encounters.csv) includes the common prefix length, last damage tick and exit tick.

| World and policy | Room | Previous shots | New shots | New time in room | Result |
|---|---:|---:|---:|---:|---|
| 42, ordinary | 5 | 224 | 70 | 45.0 s | Reached floor 3, died in boss room 11 |
| 715, ordinary | 2 | 173 | 169 | 108.4 s | Reached floor 3, died in room 6 |
| 7, first offer | 5 | 115 | 88 | 89.2 s | Completed both requested floors |
| 7, scored offer | 5 | 90 | 73 | 78.4 s | Completed both requested floors |

Each previous attempt hit the 120-second limit. Room time includes walking after combat until the room number changes. A different approach to the spawner changes how many enemies it produces. On 715, damage per shot actually fell from 2.93 to 2.22, but killing the source stopped the recurring waves. Damage per shot includes effects and explosives. It cannot establish how many bullets hit. On 7, both previous runs went more than 85 seconds without dealing damage before the timeout.

On 42, the player fetched and threw five supplied bombs on floor 3 and dealt 763 damage in the boss room. It lost its remaining four half-hearts. On 211, focusing on exposed sections from the start raised total damage per second in the boss room from about 19 to 22 versus waiting a minute to switch. It also died after about 72 seconds. This is a risk for survival, especially when crossing the room to collect supplies.

## Broader checks

| Ordinary Expert, Cautious | Previous floor clears | Updated floor clears | Previous timeouts / stalls | Updated timeouts / stalls |
|---|---:|---:|---:|---:|
| Original eight worlds | 10 | 13 | 2 / 0 | 0 / 0 |
| Additional worlds 201–212 | 17 | 20 | 4 / 1 | 0 / 0 |
| Total | 27 | 33 | 6 / 1 | 0 / 0 |

All 20 updated expeditions ended in combat deaths. None won the expedition. Seed 212 got furthest, clearing three floors. Progress also varied within floors. On 53 the player died earlier than before. The additional worlds exposed the door conflict on 207 and a later boss problem on 211. Both informed the final changes, so reserve new seeds for an independent evaluation. See the [expedition comparison](expeditions.csv).

On the [first-floor regression](regressions.csv), all 66 outcomes matched the earlier rerun with 56 clears and 10 defeats. All 33 pairs passed the reward audit. The two-floor experiment also passed the audit, with both sides of 6 and 7 completing both floors. These are synthetic players on deliberately selected worlds. No balance settings were changed.

## Platform checks

Linux passed all eight headless autoplay tests and the graphical control test on a private display. Windows passed route, economy, abilities and profile checks. Both native replays on each platform matched their recordings for every tick. Linux matched 38,079 and 32,568 ticks. Windows matched 36,567 and 32,568 ticks with zero sampled window handles.

The [platform comparison](platforms.csv) checks recorded input fields, health, inventory and actions. Ordinary 42, ordinary 715 and 7B matched across platforms. On 7A the first different input occurred at tick 17,054 in floor 2 room 2. Linux reported three targets and Windows reported four, resulting in different cursor positions. Both runs completed both floors. Cross-platform replay of that branch is unverified. For a strict comparison use the same build and platform for both sides.

## Reproduce the checks

From the repository root with a Linux build, the following commands use isolated output directories and need no desktop or audio.

```sh
out=$(mktemp -d build/targeting-XXXXXXXX)
for seed in 42 715 207 211; do
  ./build/deathward --headless --seed "$seed" --autoplay-floors all --cpu-percent 70 --output "$out/ordinary"
done
./build/deathward --headless --experiment docs/autoplay/targeting/menus.json --output "$out/menus"
./build/deathward --headless --experiment docs/autoplay/floors/affected.json --output "$out/regression"
python3 scripts/autoplay-reward-audit.py "$out"/menus/experiment-*
python3 scripts/autoplay-reward-audit.py "$out"/regression/experiment-*
ctest --test-dir build -R '^canyon_autoplay_' --output-on-failure
```

For Windows use `E:\Roughshod\canyon-transfer\autoplay\targeting`. The two **Run … Headless** shortcuts run ordinary expeditions in the background at 35% of one core. **Watch 42** and **Watch 715** start new visible expeditions. **Replay 7 A** and **Replay 7 B** use the Windows recordings with the two reward policies. The earlier floor shortcuts still use their earlier build.
