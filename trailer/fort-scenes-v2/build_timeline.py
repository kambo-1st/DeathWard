"""Run with Blender --background --python to create an editable VSE review project.
The MP4 renderer remains the reference for exact loudness normalization.
"""
import bpy,json,os
from pathlib import Path
HERE=Path(__file__).resolve().parent;ROOT=HERE.parents[1]
config=json.loads((HERE/'edit.json').read_text());work=ROOT/'artifacts/trailer-fort-scenes-v2/edit'
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene;scene.name='ROUGHSHOD — revised Fort scenes';scene.render.fps=config['fps'];scene.render.fps_base=1
scene.render.resolution_x,scene.render.resolution_y=config['resolution'];scene.render.resolution_percentage=100
scene.frame_start=1;scene.frame_end=sum(s['frames'] for s in config['shots']);scene.render.image_settings.file_format='FFMPEG';scene.render.ffmpeg.format='MPEG4';scene.render.ffmpeg.codec='H264';scene.render.ffmpeg.audio_codec='AAC';scene.render.ffmpeg.audio_bitrate=320
scene.render.filepath='//roughshod-vse-export.mp4';scene.view_settings.view_transform='Standard'
# Movie/image assets are already display-referred; avoid Filmic or an added contrast look.
scene.view_settings.look='None';scene.view_settings.exposure=0;scene.view_settings.gamma=1
editor=scene.sequence_editor_create();start=1
for shot in config['shots']:
 if 'take' in shot:
  path=ROOT/shot.get('source_root','artifacts/trailer-vegetation-350')/shot['take']/'video.mp4'
  strip=editor.sequences.new_movie(shot['name'],str(path),channel=1,frame_start=start-shot['in_frame'])
  strip.frame_offset_start=shot['in_frame'];strip.frame_final_duration=shot['frames']
  strip.transform.scale_x=strip.transform.scale_y=shot.get('crop_zoom',1)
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
 if 'action_anchor' in shot:
  scene.timeline_markers.new('HIT / '+shot['name'],frame=round(shot['action_anchor']['musical_accent_seconds']*scene.render.fps)+1)
 assert strip.frame_final_start==start and strip.frame_final_end==start+shot['frames'],(strip.name,strip.frame_final_start,strip.frame_final_end)
 start+=shot['frames']
# The two edited stems stay independently adjustable. Their sum is the premix;
# the reference MP4 additionally applies the documented master loudness pass.
for channel,name,file in [(2,'MUSIC — Southern Grit','music.wav'),(3,'GAME SOUND — recorded revolver / event cues','effects.wav')]:
 strip=editor.sequences.new_sound(name,str(work/file),channel=channel,frame_start=1);strip.volume=1
 strip.frame_final_duration=scene.frame_end
# Include the mastered mix as an optional muted reference, not a doubled sound layer.
reference=editor.sequences.new_sound('REFERENCE MASTER — muted (enable after muting stems)',str(work/'master.wav'),channel=4,frame_start=1);reference.mute=True;reference.frame_final_duration=scene.frame_end
scene['beat_tempo_bpm']=132
scene['vegetation_percent']=350
scene['weather_note']='Native85% dust storms in exactly three clips: Spider rush,Charge escape,Last gunfight dodge.'
scene['hub_camera_note']='Three scene inserts share gameplay255% zoom/default angle/45degree FOV/1.04crop; no camera dolly.'
scene['sync_note']='Focal actions are trimmed to musical accents; corresponding game cues have sub-frame timing adjustments. Capture-only warning circles/rays are omitted.'
scene['fort_scene_note']='Reframed locomotive, clear trading wagon approach and actual campfire courtyard; original scene assets and native navigation. Ambient actors pre-rolled 4.2 seconds.'
scene['source_note']='Actual game footage: three authored canyon encounters plus five new spider/burrow/swarm/sentry/red-bee encounters and retained train/merchant/camp moments. Ordinary navigation, original actor models/animation and 60 Hz updates;30fps footage. No speed-up.'
scene['mix_note']='Tracks2+3 are editable stems; track4 is the muted reference master. Use render.py for exactly matched final loudness. Original music: trailer/southern-grit_short-03.wav.'
scene['duration_note']='Exactly30seconds including the title card. 28shots with2–3beat live clips and3brief surrounding-scene moments. One boar clip only; eight distinct combat encounters. No fort gate or courtyard shots.'
scene.frame_set(1)
for screen in bpy.data.screens:
 for area in screen.areas:
  if area.type=='VIEW_3D':
   area.type='SEQUENCE_EDITOR'
# Store relative links; source movies/stems must accompany the project.
project=HERE/'roughshod-fort-scenes-v2-edit.blend'
bpy.ops.wm.save_as_mainfile(filepath=str(project))
bpy.ops.file.make_paths_relative()
bpy.ops.wm.save_as_mainfile(filepath=str(project))
links=[]
for seq in editor.sequences:
 if seq.type in ('MOVIE','SOUND'):
  file=Path(bpy.path.abspath(seq.filepath if seq.type=='MOVIE' else seq.sound.filepath));assert file.exists(),file;links.append(str(file))
(ROOT/'docs/reports/trailer-fort-scenes-v2/timeline-media.json').write_text(json.dumps({'frames':scene.frame_end,'picture_strips':len(config['shots']),'existing_media':links},indent=2)+'\n')
print(f'TIMELINE PASS:{scene.frame_end} frames,{len(config["shots"])} picture strips,2 editable sound stems,1 muted reference',flush=True)
