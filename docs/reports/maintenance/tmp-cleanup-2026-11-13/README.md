# Temporary-file cleanup audit — 2026-11-13

Initial read-only audit, followed by the user’s explicit instruction to remove the reviewed files. **Cleanup completed on 2026-11-13: all four main paths and845 verified duplicate/empty logs were deleted after rechecking usage, hashes and preserved copies.** Free space increased from0.82GiB to6.00GiB (about5.18GiB reclaimed). [Execution record](cleanup-result.json). No game code, saves, presets or acceptance status changed. The existing source4 room playtest remains pending.

At inspection, `/tmp` occupied approximately18GiB. The root filesystem reported836MiB available and100% used. Sizes below are allocated disk usage unless stated otherwise. Candidate ownership and process usage were inspected; no candidate is currently detected as an executable, working directory, mapped file, open descriptor or command-line path in the accessible process scan. Repeat that check immediately before any later removal.

## Recommended first cleanup

| Exact path | Approximate space | Why removable |
| --- | ---: | --- |
| `/tmp/stoneframe-artist-test-target` | 4.86GiB | Cargo-tagged generated build cache, mostly incremental output. The next build recreates it. |
| `/tmp/deathward-blender/blender.tar.xz` | 260MiB | Installer archive; the Blender installation is already extracted. Keep the rest of the Blender directory. |
| `/tmp/deathward-raylib-5.5.tar.gz` | 40MiB | Downloaded archive; extracted raylib sources exist in the project build dependencies. |
| `/tmp/deathward-manifold-3.3.2.tar.gz` | 28MiB | Downloaded archive; extracted Manifold source exists separately. |

These four paths total about5.18GiB. This recommendation concerns generated/downloaded files; it does not authorize deletion of nearby source trees or backups.

There are also845 direct `/tmp` DeathWard-related `.log` files that are empty or byte-identical to a preserved file under this repository's reports/artifacts. Their logical size totals3,693,152bytes (3.52MiB). The [exact manifest](candidates.json) includes individual paths, SHA256 hashes and preserved-copy paths. Recheck hashes before removal; preserve the counterpart. This is not permission to delete every similarly named log. Another897 logs (7.5MiB logical) were not confirmed duplicated and remain outside the list.

## Keep for now

- `/tmp/claude-1000` (6.4GiB): live sessions have open task directories/files. Most space belongs to the active ubi-ast session's scratch work; it is not simply an expendable log folder. Coordinate cleanup within that session.
- `/tmp/deathward-emsdk` (1.7GiB): current `build-web/CMakeCache.txt` points to its compiler/toolchain and Node executable. Removing it breaks the configured web build until restored/reconfigured.
- `/tmp/deathward-blender` except its archive: contains the asset-generation tool and libraries, not generated game output.
- `/tmp/deathward-native-emulator` (56MiB) and `/tmp/deathward-isaac-reference-env` (21MiB): research dependencies; documented native evidence commands use the emulator path. They are reinstallable, but not zero-impact cleanup.
- `/tmp/deathward-h02-archive`, `/tmp/deathward-before-health-test-migration`, `/tmp/deathward-h02-baseline-review`, `/tmp/deathward-rejected-d02`, `/tmp/deathward-d03-backup-85982n1h`, `/tmp/deathward-archived-canyon-se5a9wv7` and other recovery/before/prototype/trial files: source snapshots, patches, saves or research artifacts may be unique. Compare with durable project archives before clearing them.
- `/tmp/egui-webview-xvfb`: a running Xvfb process uses its executable and libraries.
- Session locks, X11 sockets and runtime directories such as `/tmp/codex-daemon-1000`, `/tmp/.X11-unix`, `/tmp/ssh-*` and `/tmp/cc-socks-1000`: exclude from blanket cleanup.

## Remaining housekeeping

The reviewed first cleanup is complete. The smaller DeathWard research/backup directories still need comparison against preserved artifacts. The subsequent [artifacts-folder audit](../artifacts-audit-2026-11-13/README.md) records the subsequently authorized removal of20 duplicate/generated artifact directories. Do not use a blanket `/tmp/deathward-*` deletion: that prefix mixes rebuildable output, tools and potentially unique recovery material. Tool installations should eventually be relocated to a persistent tools location with their build/research references updated; that migration was not performed by this audit.
