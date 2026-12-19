"""Blender 4.5 VSE. Run the copy beside edit.json in the exported Edit folder."""

import bpy
import json
from pathlib import Path

here = Path(__file__).resolve().parent
config = json.loads((here / "edit.json").read_text(encoding="utf-8"))
assert (here / "sound/master.wav").exists() and (here / "media/title.png").exists()
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version = 0
scene = bpy.context.scene
scene.name = "Roughshod | Through the Canyon"
render = scene.render
render.resolution_x, render.resolution_y = config["resolution"]
render.resolution_percentage = 100
render.fps = config["fps"]
render.fps_base = 1
render.image_settings.file_format = "FFMPEG"
render.ffmpeg.format = "MPEG4"
render.ffmpeg.codec = "H264"
render.ffmpeg.audio_codec = "AAC"
render.ffmpeg.audio_bitrate = 320
render.filepath = "//Roughshod-Export.mp4"
scene.view_settings.view_transform = "Standard"
scene.view_settings.look = "None"
scene.frame_start = 1
scene.frame_end = sum(s["frames"] for s in config["shots"])
scene.sync_mode = "AUDIO_SYNC"
editor = scene.sequence_editor_create()
seq = editor.strips
start = 1
for n, s in enumerate(config["shots"], 1):
    label = f"{n:02d}  {s['name']}"
    if "take" in s:
        path = here / "media" / s["take"] / "video.mp4"
        strip = seq.new_movie(label, str(path), 1, start - s["in_frame"])
        assert strip.frame_duration >= s["frames"] + s["in_frame"], label
        strip.frame_offset_start = s["in_frame"]
        strip.frame_final_duration = s["frames"]
        strip.transform.scale_x = strip.transform.scale_y = s.get("crop_zoom", 1)
        strip.color_tag = (
            "COLOR_04"
            if s["take"] in ("camp", "train", "fort-merchant")
            else "COLOR_03" if "dust_storm" in s else "COLOR_05"
        )
    else:
        strip = seq.new_image(label, str(here / "media/title.png"), 1, start)
        strip.frame_final_duration = s["frames"]
        strip.blend_type = "ALPHA_OVER"
        scale = render.resolution_x / strip.elements[0].orig_width
        for key in ("scale_x", "scale_y"):
            setattr(strip.transform, key, scale)
            strip.transform.keyframe_insert(key, frame=start)
            setattr(strip.transform, key, scale * s["zoom_end"])
            strip.transform.keyframe_insert(key, frame=start + s["frames"] - 1)
        strip.blend_alpha = 1
        strip.keyframe_insert("blend_alpha", frame=start + s["frames"] - s["fade_out_frames"])
        strip.blend_alpha = 0
        strip.keyframe_insert("blend_alpha", frame=start + s["frames"] - 1)
    assert (strip.frame_final_start, strip.frame_final_end) == (start, start + s["frames"])
    scene.timeline_markers.new(label, frame=start)
    start += s["frames"]
for channel, label, file in [
    (2, "Southern Grit", "music"),
    (3, "Game effects", "effects"),
    (4, "Reference master (muted)", "master"),
]:
    sound = seq.new_sound(label, str(here / "sound" / (file + ".wav")), channel, 1)
    sound.frame_final_duration = scene.frame_end
    sound.mute = channel == 4
    sound.volume = 1.0
scene["music_bpm"] = 132
scene["game_checkpoint"] = "d69aea8e"
scene["mix"] = "Channels 2 and 3 are editable. Mute both to use the reference master on channel 4."
scene.frame_set(1)
for screen in [bpy.context.screen]:
    for area in screen.areas:
        if area.type == "VIEW_3D":
            area.type = "SEQUENCE_EDITOR"
            if area.spaces.active.type != "SEQUENCE_EDITOR":
                continue
            area.spaces.active.view_type = "SEQUENCER_PREVIEW"
            area.spaces.active.show_region_ui = False
            with bpy.context.temp_override(
                screen=screen, area=area, region=next(r for r in area.regions if r.type == "WINDOW")
            ):
                if bpy.ops.sequencer.view_all.poll():
                    bpy.ops.sequencer.view_all()
project = here / "Roughshod-Canyon.blend"
bpy.ops.wm.save_as_mainfile(filepath=str(project), relative_remap=True)
bpy.ops.file.make_paths_relative()
bpy.ops.wm.save_as_mainfile(filepath=str(project))
bpy.ops.wm.open_mainfile(filepath=str(project))
clips = bpy.context.scene.sequence_editor.strips
assert len(clips) == 31
for strip in clips:
    name = (
        strip.filepath
        if strip.type == "MOVIE"
        else (
            strip.sound.filepath
            if strip.type == "SOUND"
            else strip.directory + strip.elements[0].filename
        )
    )
    assert name.startswith("//") and Path(bpy.path.abspath(name)).is_file(), name
print("VERIFIED 31 linked strips after reopening", project)
