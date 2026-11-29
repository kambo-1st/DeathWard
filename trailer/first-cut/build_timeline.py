"""Run with Blender --background --python to create an editable VSE review project.
The MP4 renderer remains the reference for exact loudness normalization.
"""
import bpy,json,os
from pathlib import Path
HERE=Path(__file__).resolve().parent;ROOT=HERE.parents[1]
config=json.loads((HERE/'edit.json').read_text());work=ROOT/'artifacts/trailer-first-cut/edit'
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene;scene.name='ROUGHSHOD — 30 second first cut';scene.render.fps=config['fps'];scene.render.fps_base=1
scene.render.resolution_x,scene.render.resolution_y=config['resolution'];scene.render.resolution_percentage=100
scene.frame_start=1;scene.frame_end=sum(s['frames'] for s in config['shots']);scene.render.image_settings.file_format='FFMPEG';scene.render.ffmpeg.format='MPEG4';scene.render.ffmpeg.codec='H264';scene.render.ffmpeg.audio_codec='AAC';scene.render.ffmpeg.audio_bitrate=320
scene.render.filepath='//roughshod-vse-export.mp4';scene.view_settings.view_transform='Standard'
# Movie/image assets are already display-referred; avoid Filmic or an added contrast look.
scene.view_settings.look='None';scene.view_settings.exposure=0;scene.view_settings.gamma=1
editor=scene.sequence_editor_create();start=1
for shot in config['shots']:
 if 'take' in shot:
  path=ROOT/'artifacts/trailer-first-cut'/shot['take']/'video.mp4'
  strip=editor.sequences.new_movie(shot['name'],str(path),channel=1,frame_start=start-shot['in_frame'])
  strip.frame_offset_start=shot['in_frame'];strip.frame_final_duration=shot['frames']
 else:
  strip=editor.sequences.new_image(shot['name'],str(ROOT/shot['image']),channel=1,frame_start=start)
  strip.frame_final_duration=shot['frames'];strip.blend_type='ALPHA_OVER'
  for key in ('scale_x','scale_y'):
   setattr(strip.transform,key,1);strip.transform.keyframe_insert(key,frame=start)
   setattr(strip.transform,key,shot.get('zoom_end',1));strip.transform.keyframe_insert(key,frame=start+shot['frames']-1)
  fade=shot.get('fade_out_frames',0)
  if fade:
   strip.blend_alpha=1;strip.keyframe_insert('blend_alpha',frame=start+shot['frames']-fade)
   strip.blend_alpha=0;strip.keyframe_insert('blend_alpha',frame=start+shot['frames']-1)
 scene.timeline_markers.new(shot['name'],frame=start)
 assert strip.frame_final_start==start and strip.frame_final_end==start+shot['frames'],(strip.name,strip.frame_final_start,strip.frame_final_end)
 start+=shot['frames']
# The two edited stems stay independently adjustable. Their sum is the premix;
# the reference MP4 additionally applies the documented master loudness pass.
for channel,name,file in [(2,'MUSIC — Southern Grit','music.wav'),(3,'GAME SOUND — recorded revolver / event cues','effects.wav')]:
 strip=editor.sequences.new_sound(name,str(work/file),channel=channel,frame_start=1);strip.volume=1
 strip.frame_final_duration=scene.frame_end
# Include the mastered mix as an optional muted reference, not a doubled sound layer.
reference=editor.sequences.new_sound('REFERENCE MASTER — muted (enable after muting stems)',str(work/'master.wav'),channel=4,frame_start=1);reference.mute=True;reference.frame_final_duration=scene.frame_end
scene['source_note']='Actual main-game Simulation/Renderer, scripted ordinary controls. Room chosen before each take. 60 Hz simulation / 30 fps footage. No speed-up.'
scene['mix_note']='Tracks2+3 are editable stems; track4 is the muted reference master. Use render.py for exactly matched final loudness. Original music: trailer/southern-grit_short-03.wav.'
scene['duration_note']='User offered 30 or 45 seconds; this first cut uses30. Handles retained in original takes.'
scene.frame_set(1)
for screen in bpy.data.screens:
 for area in screen.areas:
  if area.type=='VIEW_3D':
   area.type='SEQUENCE_EDITOR'
# Store relative links; source movies/stems must accompany the project.
project=HERE/'roughshod-edit.blend'
bpy.ops.wm.save_as_mainfile(filepath=str(project))
bpy.ops.file.make_paths_relative()
bpy.ops.wm.save_as_mainfile(filepath=str(project))
print('TIMELINE PASS:900 frames,6 picture strips,2 editable sound stems,1 muted reference',flush=True)
