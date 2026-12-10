# Exhibition configuration

`demo.cfg` chooses the seed and enemy multiplier for the next process;
`--seed NUMBER` overrides the seed. Format: `ROUGHSHOD_GDS 2 SEED ENEMY_COPIES`.
The current candidate is **72**, with **4** copies (allowed range1–4).

The entrance is the only quiet ordinary room. The other former quiet site becomes
an ordinary fight without restoring its retired service. There are32 ordinary
enemies across five combat rooms (8/8/4/4/8), one boss and seven existing fireplaces.
Shop and treasure keep their roles. Factories, terrain/body/door clearance and
unique IDs are preserved. Room revisits and later births do not reapply the
multiplier. Each visitor reset reconstructs the original launch baseline.

`preset.json` is an unchanged copy of the user's accepted export at
`~/.local/share/deathward/reviews/first-floor-d02/campaign.save.balance/export.json`.
The normal preset loader migrates the older schema and remembers staged map
settings. The base resolved revision is `8a27006ff0c8ab30`; exhibition setup disables
`sourceSacrificeRooms` and `sacrifice.enabled`, yielding `2eb73527e4fd1c8a`.
Default zoom165%, room scale110%, size range7–9 and route scale26% remain.

`visual.cfg` is the accepted250% vegetation/ground-detail preference with the
river off. Its older format loads helpers OFF and the accepted35% shot size.
Shooting-bee aiming guides follow that helper toggle. Actual projectiles and
attack poses remain. The original user files are never written by exhibition mode.

`presentation.txt` contains editable quoted source/replacement phrases. Public
exhibition names, descriptions, notifications and stats use Roughshod wording.
Internal keys, fingerprints and research UI remain. Enemy/boss labels are hidden;
health bars remain. The demo objective box and minimap are hidden; coin/key
counts remain beside the hearts. The initial35-second help panel sits in the
upper-right corner. Q places dynamite in exhibition mode without rotating the
camera; ordinary mode retains B placement and Q rotation. Restart after editing configuration or presentation files.

Use `--balance-preset PATH` to try another exported preset. Every process creates
a separate session directory. A changed seed, copies or preset needs another
route/playtest check before exhibition. Linux is primary; Windows is the backup.
See `docs/reports/gds-demo/revision-9/README.md` in the source checkout for checks.

`attract.cfg`: `ROUGHSHOD_ATTRACT 1 60` enables the trailer after60 idle seconds
on any demo screen. Use0 to disable or1–3600 to change the delay on next launch.
An abandoned run resets before the film starts; gameplay freezes while it loops.
Any keyboard/mouse input returns to the title, with release protection preventing
that same gesture from starting gameplay. Current operator mute/volume is retained.

`attract/trailer.mpg` and `trailer.ogg` are playback copies of the unchanged accepted
30-second movie, at1280×720/30fps with its soundtrack. The player fits the whole
picture to the window and uses the audio clock to keep playback synchronized.
It works without audio as well. `scripts/prepare-gds-attract.py` recreates the files;
`attract/provenance.json` records their hashes and the source. Playback needs no
external program. Missing video returns to the ordinary title instead of blocking
the visitor. Decoder code/license provenance is in `src/third_party/pl_mpeg.md`.

PLAY TRAILER is also available on the start, pause and end screens. Manual
playback freezes and preserves the current attempt, then returns to the same
menu. Release the activation key/click before a later input dismisses the film.
Automatic inactivity playback still resets an abandoned attempt first.
