# Default vegetation:250%

The user requested250% vegetation by default. `VisualSettings` now starts at250, and `WesternScene` takes its initial density from that same default. Existing pause/front-end controls and the0–500% range remain available.

The main saved visual preference at `/home/kambo/.local/share/deathward/visual.cfg` was changed from200 to250. Ground detail and river preferences are preserved. A timestamped backup and exact before/after values are recorded in [saved-preference.json](saved-preference.json). Other existing custom-save directories may still contain their own explicit density override. An already running game retains its current in-memory setting until changed in Settings or relaunched.

Vegetation remains a visual preference, separate from the78-field balance preset. The complete165% preset matches its previous SHA256.

Native game/input-test builds pass. The existing `deathward_input_tests --vegetation-only` suite passes with its default-dependent expectations updated: immediate LESS/MORE,0/500 limits, restored seeded placements, paused gameplay, settings persistence, legacy values, invalid-file default fallback, town controls and river preferences. See [verification.json](verification.json), [build.log](build.log) and [input-tests.log](input-tests.log). No new performance or browser claim is made.
