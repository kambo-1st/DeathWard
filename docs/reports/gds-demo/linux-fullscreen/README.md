# Linux fullscreen correction — 10 December 2026

The user reported that Ubuntu's top panel and left dock remained visible. Both
CLI startup and the menu used ToggleBorderlessWindowed(), which makes an
undecorated monitor-sized window without requesting native fullscreen.

Source commit `6ab58f7a` shares a platform window helper between CLI and menu.
Linux now calls native fullscreen at the selected monitor's current dimensions,
restores windowed dimensions/position on exit and retains window state across
New Visitor resets. Windows continues its existing borderless path. No gameplay,
assets, preset, sound or vegetation changes are included.

Native build and the actual Game/Renderer visitor suite pass. New checks exercise
two fullscreen round trips, current-monitor dimensions, restored window size and
exact paused-run state. The first test incorrectly assumed the restored window
would stay on one monitor; WSLg placed it on the other display. The corrected
fixture checks the current monitor for each entry, observing1920x1080 then
1920x1200. The original failed log remains as first-check.log. Separate visible
and hidden window probes retain the expected dimensions and native state.

The packaged CLI was launched fullscreen with audio from an unrelated directory.
X11 reported `_NET_WM_STATE_FULLSCREEN`, audio initialized and an ordinary window
close exited0. This verifies the actual window-manager request locally; the
user's Ubuntu/GNOME appearance and laptop performance still require confirmation.

## Delivery

In C:/Users/bohus/AppData/Local/Roughshod/gds-packages (also linked from repo dist):

- Full Linux ZIP: roughshod-gds-linux-x64-20261210-fullscreen-fix.zip
- Small update ZIP: roughshod-linux-fullscreen-update-20261210.zip (4,463,268 bytes)

Close the game. Extract the small update and copy its contents into the existing
extracted Roughshod folder containing Play Roughshod.sh, replacing matching files.
It contains game/deathward, BUILD.json, SHA256SUMS.txt and READ ME.txt. It leaves
assets, preferences and any locally adjusted visual.cfg untouched. The metadata
checksums describe the stock final package; deliberate local visual changes will
naturally differ. Relaunch Play Roughshod.sh or use the menu's Toggle Fullscreen.
The full ZIP is an alternative fresh extraction using the accepted defaults.

CRC, every manifest checksum, executable permissions and logical patch overlay on
the earlier final package pass. All418 runtime assets and85 protected inputs are
unchanged. The Windows final ZIP retains its exact hash. Previous Linux/Windows
packages remain intact. verification.json records both delivery checksums; each
ZIP has its own adjacent .sha256 file. No push.
