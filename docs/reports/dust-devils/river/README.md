# River controls · 14 December

**Playable in the main game.** [Compare the bridge to Dust Devils](../ford/compare.html#deck) or [see the mapped route](../ford/river-map.webp). The river, waterfall and bridge share one setting. Turning it off restores a dry ground trail and leaves the elevated trestle in place.

## Try it

On Windows, run `%LOCALAPPDATA%\Roughshod\canyon-transfer\river\Play River.cmd`. On Linux, run `python3 scripts/canyon-review.py --site ford`. Each opens a private copy of the paused seed 42, 14-room expedition. The review skips earlier battles. Press **Esc** to walk from clearing 5 to treasure room 13. After visiting, check the return path on **M**.

To change the rule, pause and open **Game Tuning → Rooms → Size and routes → River crossing**. Searching for “river” also finds it. The [current setting](river-control.png) identifies both ends of the bridge. Uncheck **Enabled** and review the [pending edit](river-draft.png). **Apply & rebuild floor** resets encounters and pickups and keeps the player's build. Check the [applied result](river-applied.png). Reset and apply again to allow the river. Choose **Save as** to keep an experiment for a later run.

For a new run at the entrance with the same room count, use either command.

```sh
python3 scripts/canyon-review.py --layout 42-14-110 --river on
python3 scripts/canyon-review.py --layout 42-14-110 --river off
```

* **On** permits a crossing where a suitable southbound trail exists. It does not force a particular map or add a new connection. [The planner scan](../ford/README.md#what-was-measured) found 400 suitable links in 1,680 layouts. Dust Devils always has a fixed river pair. That remains a difference.
* **Off** disables both the channel and the bridge. Placement, route planning and restore all use the same choice. Old v3 experiments default to on. The [dry export](42-14-110-dry.json) stores `"canyon.river": false` under `settings`. It uses the 60 FPS review profile. The two commands above both use the same [uncapped layout](../ford/42-14-110.json) for a direct comparison.
* On a **fresh** generated canyon, an explicit `--canyon-river on|off` takes priority over an experiment. A **resumed** expedition keeps its saved terrain. The existing switch remains available on standard missions. Booth mode and the fixed cliff reviews continue to reject the flag.
* This build has its own save fingerprint. Keep the executable beside its own saves. The [292 earlier encounter previews](../ford/restored.txt) still open in the matching Ford build. The launcher selects that build for those previews and the newer build for the river site and layouts.

## Verification

| Test | Result |
| --- | --- |
| [Linux game](linux-sites.txt) and [Windows game](windows-sites.txt) | Export and import, live-only Apply preserving the current bridge, full rebuild, explicit launch choice, saved dry floor, restore, re-enabling, two-way crossing and map discovery passed. |
| [Linux CLI](linux-cli.txt) and [Windows CLI](windows-cli.txt) | Four actual process launches per platform verified the applied flags and 14 rooms in the persisted game. The second launch reused a dry save with an explicit on flag. [Linux review shortcuts](shortcuts.txt) and [one-floor launches](single-floor.txt) opened rendered frames. |
| [Linux routes](linux-travel.txt) and [Windows routes](windows-travel.txt) | 32 arenas, 64 open crossings and 64 locked routes per desktop plus the full 1,680 layout scan at four room sizes. |
| [Combat](campaigns.txt) | Seeds 42, 43 and 5 replayed with normal damage on both desktops. All 18 floors, 128 fights, 217 visits and 700 actor records [matched](replays.txt) each other and the Ford recordings. The broader [17-seed suite](../ford/replays.tsv) ran on Ford. |
| [Appearance](images.txt) | The same 605 placement records. North approach, bridge, far bank and map matched the previous native images on Linux and Windows outside the FPS counter. The [earlier silhouette limits](../ford/README.md#cliff-silhouette) still apply. |
| [Linux](linux-gds.txt) and [Windows](windows-gds.txt) | Visitor, retry, input, HUD and tuning regressions passed. The [snapshot field generator](schema.txt) verified the same 236 records and 2,457 fields. Only function signatures changed in the two tracked headers. |

The initial Windows link reused an obsolete test object. Rebuilding the dependent objects fixed it. The first real launches caught a second argument check that rejected the river switch. The corrected builds passed the CLI checks above. A Windows test wrapper initially failed to read a process exit code. The repeat retained the process handle and verified exit code zero in all four cases.

The checkbox, search, draft and Apply screenshots came from the Linux desktop. Windows exercised the game and file paths programmatically. Human review remains open. The unrelated [legacy road and river test failures](../ford/legacy-tests.txt) remain recorded.
