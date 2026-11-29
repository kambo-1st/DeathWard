"""Run with Blender --background --python; relink the accepted timeline to committed media."""
import json
from pathlib import Path
import bpy

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
project = HERE / 'roughshod-fort-scenes-v2-edit.blend'
mapping = {(ROOT / row['origin']).resolve(): ROOT / row['archive']
           for row in json.loads((HERE / 'media-origins.json').read_text())}
bpy.ops.wm.open_mainfile(filepath=str(project))
scene = bpy.context.scene
links = []
for strip in scene.sequence_editor.sequences_all:
    if strip.type == 'MOVIE':
        current = Path(bpy.path.abspath(strip.filepath)).resolve()
        strip.filepath = str(mapping.get(current, current))
        links.append(Path(strip.filepath))
    elif strip.type == 'SOUND':
        current = Path(bpy.path.abspath(strip.sound.filepath)).resolve()
        strip.sound.filepath = str(mapping.get(current, current))
        links.append(Path(strip.sound.filepath))
    elif strip.type == 'IMAGE':
        links.extend(Path(bpy.path.abspath(strip.directory)) / entry.filename for entry in strip.elements)
for path in links:
    assert path.exists() and path.resolve().is_relative_to(ROOT)
    assert not path.resolve().is_relative_to(ROOT / 'artifacts'), path
scene['accepted_date'] = '2026-11-29'
scene['preservation_note'] = 'Accepted trailer; linked movies/stems are committed under source-media. Fork a revision before changing this baseline.'
bpy.ops.file.make_paths_relative()
bpy.ops.wm.save_as_mainfile(filepath=str(project))
report = {'frames': scene.frame_end, 'media_files': sorted({str(p.resolve().relative_to(ROOT)) for p in links}),
          'ignored_or_external_media_dependencies': False}
(ROOT / 'docs/reports/trailer-fort-scenes-v2/archive-timeline-media.json').write_text(json.dumps(report, indent=2) + '\n')
print('ARCHIVE TIMELINE PASS:', len(report['media_files']), 'committed media files; no artifacts/ dependency')
