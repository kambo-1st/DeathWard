# Manual trailer menu — 2026-12-10

PLAY TRAILER sits below Toggle Fullscreen on the title, below New Visitor on
pause, and below Next Visitor on the end screen. Mouse and keyboard navigation
both expose it. Manual playback freezes the current screen/attempt and returns
to the same menu; it does not clear a paused run. Automatic60-second inactivity
playback retains its fresh-visitor reset behavior.

The activation key/click must be released before later input can dismiss the
movie. Wake input remains consumed. Missing video now returns to the same menu
without resetting its run or audio preference.

The visitor check covers mouse launch from title/pause, keyboard selection and
held Enter, Q wake protection and exact paused-snapshot equality. Playback/media
remain those verified by revision8's complete-video and real audio-clock checks.
Linux and Windows builds and visitor checks pass. The title and return-to-pause
captures were visually inspected. All85 protected inputs retain their hashes.
Package integrity and launch records are recorded separately.

The Windows package is written under the existing C: Roughshod application-data
artifact directory to avoid another full copy on the nearly full Linux volume.
`dist` links point to that package. Existing packages remain intact.

The user accepted keeping this handoff and requested its commit on 10 December
("ok, commit.."). This does not establish a complete booth rehearsal or separate
manual coverage of every return path. Next: the target-PC and visitor checklist
in [the demo plan](../../../gds_playable_demo_plan.md). No push is selected.

Both final packages pass integrity checks and contain418 matching runtime assets.
The C: archive writer was interrupted once; the complete staged folder was
verified and its ZIP rebuilt successfully, then the incomplete ZIP was removed.
The actual Linux handoff initialized audio, recorded four trailer starts/returns
and then closed cleanly. These observations are separate from human acceptance.
