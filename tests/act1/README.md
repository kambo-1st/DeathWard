# Headless Act I

On this PC run `F:\Roughshod\Test Act I.cmd`. It builds the current WSL checkout, including local geometry edits. Each case uses a private slot. No window, audio device, personal save, invulnerability, teleports, debug clears or balance overrides are needed.

From the checkout, with Python 3.10+ and the normal CMake dependencies, run

```sh
python3 tools/act1_headless.py --seeds 3 12 20-23
```

The default is seed 3, three workers and all four modes. Limit parallel cases with `--jobs 2`. For an existing native build use `--binary build/deathward_rourke_review`.

- `--heroes campaign` starts fresh at the Fort after the optional train. It reuses the seed for all three departures and stops on death. Only a signed report and departure after all three chapters count as an Act I clear.
- `--heroes rourke eleanor mercer` tests individual chapters. Rourke starts fresh. Eleanor and Mercer start from saved Fort returns from earlier assisted QA. Their earlier history earns no credit. To use different completed Fort saves, pass `--checkpoints DIR` with `eleanor.fixture` and/or `mercer.fixture` at the corresponding gates. Successful chapters also leave the next gate in their case's `run` folder.
- `--oil spend --report draft` selects the alternate decisions. Defaults are save and amend. Only decisions actually reached appear in the result.
- The driver knows scheduled objectives and public links. It walks to actual door approaches, runs the normal combat pilot and checks evidence, paid exits, settlement and the next Fort gate. It cannot certify player discoverability, visuals or difficulty.

## Results and comparison

Each run creates a dated folder under `F:\Roughshod\act1-tests\batches` on this PC. Elsewhere the fallback is `build/act1-tests/batches`. See `summary.txt` for rates and stops, `summary.json` for every case and comparison. Floors and rooms start at 1. The default comparison uses the prior batch with the most matching inputs, preferring newer runs on a tie.

```sh
python3 tools/act1_headless.py --replay /path/to/previous-batch/mercer-3
python3 tools/act1_headless.py --seeds 3 12 --baseline /path/to/previous-batch
```

Replay reruns the recorded inputs on the selected build. It checks the starting save hash. For an exact repeat keep the binary, assets and platform unchanged. Each case retains the input, outcome, game log, event stream, generated routes, and combat CSVs under `run/autoplay`. Match seeds, mode, choices, limits and checkpoint before interpreting deltas. Only common floors are compared. Terrain and collision fingerprints include exact floats, so compiler or platform differences can register. Visual-only edits may leave them unchanged.

Matched cases with intact combat traces also compare fights cleared, health lost during combat and story notes. The JSON includes shots and damage dealt. Health lost sums the Session trace, so later healing never cancels earlier damage. A longer run can take more total damage while clearing more fights.

Floor 4 coverage counts one case when the game reports its fourth layout for any rider. A campaign that reaches floor 4 several times still counts once. Compare per-rider coverage using the independent starts. Matched comparisons separate simulation timeouts from process watchdogs.

Deaths are normal bot losses. Stalls, blocked routes and combat limits need trace review. Progression failures identify a failed expectation for investigation. None alone proves a game defect. A killed process reports its last flushed location. The defaults are 480 ticks without displacement during requested movement, the existing encounter limit, 500000 ticks total and a 1800-second process watchdog. Use `--stuck-ticks`, `--max-ticks` and `--timeout` for shorter probes.

Exit code 0 allows ordinary deaths. Use `--fail-on-death` to require clears. Other stops and tool failures return nonzero. Run driver checks with `python3 -B tests/act1/test_runner.py`.
