"""Create a reversible color-grade experiment from the accepted 3D scene."""
import bpy, json, sys, hashlib
from pathlib import Path

OUT = Path(__file__).resolve().parent
BASE = OUT.parents[1]
cfg = json.loads((OUT / 'settings.json').read_text())
preview = '--preview' in sys.argv
bpy.ops.wm.open_mainfile(filepath=str(BASE / 'roughshod-banner.blend'))
scene = bpy.context.scene
transforms = {o.name: o.matrix_world.copy() for o in bpy.data.objects}
original_color = {'look': scene.view_settings.look,
                  'exposure': scene.view_settings.exposure}
scene.view_settings.look = cfg['look']
scene.view_settings.exposure = cfg['exposure']

# Keep the source materials and depth haze; grade their composited 3D render.
nodes = scene.node_tree.nodes
links = scene.node_tree.links
output = nodes.get('Composite')
original_input = output.inputs['Image'].links[0].from_socket
frame = nodes.new('NodeFrame')
frame.name = 'EXPERIMENT · vivid color controls'
frame.label = 'VIVID COLOR · mute Saturation to remove color boost'
saturation = nodes.new('CompositorNodeHueSat')
saturation.name = 'VIVID · saturation'
saturation.label = 'Saturation 1.08 · neutral is 1.00'
saturation.parent = frame
saturation.inputs['Saturation'].default_value = cfg['saturation']
links.new(original_input, saturation.inputs['Image'])
links.new(saturation.outputs['Image'], output.inputs['Image'])
scene['color_experiment'] = 'Vivid contrast: High Contrast Filmic look, exposure +0.45, saturation 1.08. Accepted base is separate.'
assert all(o.matrix_world == transforms[o.name] for o in bpy.data.objects)
assert scene.view_settings.view_transform == 'Filmic'

scene.render.resolution_x = 1280 if preview else 2560
scene.render.resolution_y = 720 if preview else 1440
scene.render.resolution_percentage = 100
scene.cycles.samples = cfg['preview_samples'] if preview else cfg['final_samples']
scene.render.use_border = False
scene.render.filepath = str(OUT / ('roughshod-vivid-preview.png' if preview else 'roughshod-vivid.png'))
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.file.pack_all()
if not preview:
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT / 'roughshod-vivid.blend'), compress=True)
    (OUT / 'variant.json').write_text(json.dumps({
        'base_revision': 8, 'base_commit': cfg['base_commit'],
        'base_blend_sha256': hashlib.sha256((BASE / 'roughshod-banner.blend').read_bytes()).hexdigest(),
        'original_color': original_color, 'settings': cfg,
        'object_transforms_unchanged': True,
        'source_assets_materials_lights_and_camera_unchanged': True,
        'human_visual_acceptance': 'pending',
    }, indent=2) + '\n')
if '--save-only' not in sys.argv:
    bpy.ops.render.render(write_still=True)
    if not preview:
        (OUT / 'render-complete.json').write_text(json.dumps({'rendered': True, 'resolution': [2560, 1440], 'samples': cfg['final_samples']}, indent=2) + '\n')
        scene.render.resolution_x = 320
        scene.render.resolution_y = 180
        scene.cycles.samples = 16
        scene.render.filepath = str(OUT / 'thumbnail-320x180.png')
        bpy.ops.render.render(write_still=True)
