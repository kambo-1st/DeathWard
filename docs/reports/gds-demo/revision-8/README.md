# Idle trailer mode — 2026-12-10

The accepted GDS demo was committed first as `a30d4018`. This continuation adds
an actual video attract mode, using the accepted30-second Fort scenes v2 movie.
The master remains unchanged. An editable conversion script produces a portable
720p MPEG1 picture/Ogg soundtrack, with source/output checksums. The vendored
[PL_MPEG decoder](https://github.com/phoboslab/pl_mpeg) is pinned and its MIT
notice is included in both packages; no external player or network is required.

After60 seconds of keyboard/mouse inactivity on any demo screen, an abandoned
visitor attempt resets before playback. The simulation freezes. Any key, click,
mouse movement or wheel input returns to a fresh title and must be released
before menu/play input is accepted. Held gameplay controls prevent timeout.
The current operator audio preference survives the automatic reset. Ordinary
game mode is unchanged. `assets/gds/attract.cfg` selects0(disabled) or1–3600 seconds.

The picture retains its aspect ratio. With a sound device, the streaming audio
clock drives video decoding; silent launches use frame time. Resources unload
when playback stops. Missing video falls back to the start screen.

Evidence records build/visitor checks, complete decode, looping, audio timing,
missing media and protected inputs. Automated timeout checks use a near-deadline
clock; they do not represent a full booth rehearsal. The actual main-process
launch records the real60-second transition separately. Human listening and
booth acceptance remain open. No further commit/push is included.

Linux and Windows visitor checks and the31.5-second real audio-clock/full-video
loop checks pass. Both packages pass CRC/manifests with418 identical assets;85
protected inputs retain their hashes. The actual Linux CLI also entered video
after its normal idle timeout, with the Ogg stream open and audio initialized.

The first Windows visitor check crashed because the manually staged incremental
cache retained GameTuning/GameQuest objects built against an older Game header.
Recompiling all five dependent translation units restored a consistent build;
the complete visitor and playback checks then passed. Logs retain both attempts.
