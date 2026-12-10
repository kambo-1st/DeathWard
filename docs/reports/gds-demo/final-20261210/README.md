# Final GDS packages — 10 December 2026

The user requested committing remaining work and preparing final Linux/Windows
packages. Source/artifact checkpoint: `68beafcb3fb63c654246abf64f133cd3dd082bca`.
The preceding idle/manual trailer commit is `eb21090a`.

## Packages

Both are in `C:\Users\bohus\AppData\Local\Roughshod\gds-packages`:

- `roughshod-gds-linux-x64-20261210-final.zip` (152,473,244 bytes)
- `roughshod-gds-windows-x64-20261210-final.zip` (151,020,256 bytes)

Their `.zip.sha256` files are beside them. Repository `dist/` entries link to the
actual C: files to conserve Linux space. Copy the actual ZIP bytes to USB, not
Linux symlinks. Extract the entire ZIP and run Play Roughshod.sh / Play Roughshod.cmd.
Existing revision9 packages remain intact. New packages identify a clean source
checkpoint in BUILD.json; this later documentation commit does not change them.

## Checks

- Linux and Windows production builds, actual Game/Renderer visitor tests and
  full-video/soundtrack-loop tests pass. Linux additionally passes five focused
  boss regression suites, including the pending Tuff/Loki/Hornfel fixes.
- Both ZIPs pass CRC and every decompressed-file checksum against their manifests.
  Packaged executables match checked runtime binaries; all 418 runtime assets are
  identical between platforms and unchanged from accepted revision9.
- Windows staging matches all committed C++ source and CMake inputs. All85
  protected inputs retain their hashes. The accepted123-file editable trailer
  archive verifies intact.
- Separate final-package fullscreen launches from unrelated working directories
  initialize graphics/audio and close normally with exit0 after the test's window
  close request. This is a short startup check, not a full playthrough.
- Initial simultaneous fullscreen idle probes both closed cleanly before observing
  the unattended trailer transition. They do not prove final-package idle timing;
  the recorded first attempts are retained. The final finite startup checks ran
  separately. A Windows probe needed to retain its process handle to retrieve an
  exit code; the corrected harness records0. Production code did not change.
  Idle/reset behavior is covered by the passing Game tests and earlier revision8
  main-process observation; exact laptop acceptance remains open.

See package-validation.json and platform logs/launch records. These checks do not
claim performance on the user's T14 Gen 2 or T470. See [laptop check](laptop-check.md)
for a bounded test and optional presentation-only fallback. The final ZIPs retain
250% vegetation, accepted165% preset,32 enemies per ordinary fight and all accepted
controls and shooting. No new optimization or balancing was introduced.

## Repository preservation

The checkpoint includes remaining source/test fixes, art/fonts, logo, presentation
stills, editable banner experiment, older trailer cuts, review evidence and
housekeeping documentation. The old music file's move into trailer/OLD is
byte-identical. checkpoint-inventory.json records the scope. Build/dist/caches,
Blender autosave copies and the regenerable stills ZIP remain local/ignored;
no originals were deleted and no push was requested.

The pre-existing seed153 later-floor shop route remains open outside this demo.
A normal-health full-floor booth run, two unfamiliar players and the one-hour
rehearsal are still pending. Copy the frozen ZIPs and verify them on the actual
booth machines before relying on them.
