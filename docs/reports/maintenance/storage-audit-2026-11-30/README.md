# Storage audit — 2026-11-30

The user subsequently authorized **verified canyon duplicates and old trailer intermediates only**. Cleanup completed on2026-11-30:5,219 exact duplicate files and nine trailer directories were removed, reclaiming **6.424GiB**. Available filesystem space rose from5.337GiB to11.761GiB during the operation. **Package/browser caches were inspected for age and were not deleted.** Source/settings, archives and the accepted editable trailer are preserved. See [execution record](selected-cleanup-result.json), [exact deletion journal](selected-cleanup-deletions.jsonl) and [cache ages](cache-ages.md).

## Audited scopes (original sizes)

| Scope | Allocated size | Consequence / preservation |
| --- | ---: | --- |
| 5,219 exact, untracked canyon-report duplicates | 4.18GiB | Every byte matches the checksum-verified prototype archive. Delete only the manifest's files; retain all tracked files and the three files missing from the archive. |
| `/home/kambo/.cache/pip` | 2.13GiB | Download/build cache; installed packages remain. Future installs may need downloads/rebuilding. |
| Nine `artifacts/trailer-*` folders, optional second pass | 2.25GiB | Superseded capture/encode intermediates. Accepted editable trailer and source media are intact; older raw captures and comparison reruns would require recapture. |

The original proposal paired canyon duplicates with pip cache for6.31GiB, or8.56GiB including trailer intermediates. The user instead selected canyon plus trailer only: **6.424GiB actually reclaimed**; pip and all other caches remain. Filesystem availability also changes with other running work.

## What was checked

The canyon archive SHA-256 matches its committed record. Streaming comparison checked5,223 current files: zero mismatches;5,219 untracked single-link files are exact deletion candidates. The manifest contains each path/hash/size. Seven tracked canyon files stay, along with all unmatched files. No whole report-directory deletion is proposed. Unmatched files:

- `joint-stage-diagnosis/README.md`
- `joint-stage-diagnosis/fixture-manifest.json`
- `joint-stage-diagnosis/whole.adapter.txt.margin-1.000000.xz`

The accepted trailer's `verify_archive.py` passed:123 preserved files,119.85MiB, including the accepted movie and editable dependencies. This verifies the accepted revision, not the editability of every earlier iteration after intermediates are removed. Keep earlier final movies, configs, scripts and reports in `trailer/`.

The project currently occupies about33GiB:10.3GiB of report files,9.52GiB of artifacts and roughly8GiB of Git objects. Report files include5.91GiB tracked and4.37GiB untracked. Removing tracked output in a new commit does not remove its earlier copies from Git history; do not rewrite history or aggressively repack on this nearly full disk as routine cleanup.

DeathWard-prefixed temporary paths total8.29GiB. Of this,2.91GiB is the Blender/Emscripten toolchains, which current workflows use; the other5.37GiB includes binaries, object files, assets, saves and unique diagnostic data. Size and `/tmp` location do not prove these are disposable. Review exact paths, references and current process usage before a later cleanup. The latest uncommitted boss fixes and their previous executable must remain recoverable.

## Preserve

Keep the1.20GiB canceled-canyon archive and3.71GiB original Git-history recovery bundle. These were deliberately retained after the November13 cleanup and are not redundant expendable caches. Also preserve source/assets, current native build, all user saves/presets, accepted banner/Blender scene, accepted trailer/media, current boss-regression evidence and `.git`. Other projects and agent session histories were observed but are outside this project's cleanup scope.

## Execution and future retention

`cleanup-plan.json` defines the proposed scopes. `canyon-duplicates.json` is the exact file list. Before any authorized deletion, recompute archive and candidate hashes, recheck tracked status, paths/symlinks and active use, verify the accepted trailer again if its intermediates are selected, and record actual space before/after. Do not use blanket `git clean`, remove all of `/tmp`, or delete all of `artifacts/`.

For future accepted deliveries, keep source/configuration, a compact report, representative screenshots and one portable accepted artifact. Compress bulky raw JSON traces, and periodically review temporary builds/captures for removal. Keep recovery archives on a separate verified backup destination if one is available. The shop-navigation repair remains the next pending game task; this audit changes no gameplay or acceptance status.

## Aggressive alternative requested by the user

This table is the historical broader estimate. The user subsequently authorized and completed only its canyon/trailer rows; all remaining rows are still proposals. It includes retiring generated builds, temporary test work and shared browser/package caches. Approximate allocated sizes:

| Scope | GiB | Cost |
| --- | ---: | --- |
| Verified canyon duplicates | 4.18 | Preserved archive remains. |
| Old trailer intermediates | 2.25 | Older capture/encode reruns may require recapture. |
| All native/web/debug/ASan builds and distribution packages | 2.74 | Rebuild and repackage before running those versions. |
| DeathWard temporary work currently present | 5.37 | Upper bound; preserve active/unique sources and current regression recovery first. Rebuild probes and retain any unique inputs. |
| Selected package/browser caches across projects | 8.12 | Re-download packages and browser/runtime binaries; check active use first. |

Total inventory ceiling: **22.66GiB**, including the earlier conservative candidates; it is not additional to them. The realizable total will be lower after retaining current/unique temporary inputs. `aggressive-options.json` records the measured scopes. Old non-trailer artifact galleries contain another roughly2.36GiB, but some are unique exports rather than disposable builds. Removing them would discard those historical outputs.

The1.20GiB prototype archive and3.71GiB original Git-history bundle remain excluded. Relocating them to a separately verified backup destination could recover another4.91GiB locally without destroying them. No such destination has been selected or verified. The current `.git`, uncommitted source/test fixes, user saves/presets, accepted editable banner and trailer remain protected. Deleting Codex histories or another project's temporary work is outside this scope.

The temporary-work total fell from8.29GiB in the initial audit to5.37GiB in this follow-up; the previously observed Blender/Emscripten directories are no longer in the measured candidate set. That inventory preceded this cleanup. Its22.66GiB ceiling includes the6.424GiB now removed; do not count either removed data or already-absent toolchains as future savings.

## Completed operation

Immediately before deletion, the prototype and original Git-history bundle hashes were recomputed, every selected canyon file was rehashed, current Git tracking/symlinks were checked, and the accepted trailer's123-file archive verification passed. No process had a detected open file, mapped file, executable, working directory or absolute argument in the targets. Removal used exact file paths and symlink-resistant directory deletion. There were no external hardlinks in the removed set. Empty canyon directories were left in place.

After deletion, both archive hashes, the complete user preset, visual preferences, Git HEAD/index/tracked diff and accepted trailer archive were checked again: unchanged. All seven tracked canyon files and the three files missing from the archive remain. No caches, builds, source assets, recovery archives or temporary regression backups were selected for removal. Documentation was updated afterward to record cleanup and the loss of old raw trailer intermediates; the main game's pending shop-navigation repair is unchanged.
