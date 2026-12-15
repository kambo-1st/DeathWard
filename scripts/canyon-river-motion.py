"""Measure unchanged deck frames and encode native river review frames at 30 Hz."""
from argparse import ArgumentParser
from pathlib import Path
import subprocess
import numpy as np
from PIL import Image


def measure(sites, baseline=False):
    for name in ('ford', 'shore'):
        # Short-dev draws its FPS counter above y=24. Compare the rest of the
        # whole frame to avoid selecting only water that already meets a target.
        def deck(tag):
            with Image.open(sites / f'{name}-{tag}.png') as image:
                assert image.size == (1280, 800)
                return np.asarray(image.convert('RGB'), dtype=np.int16)[24:]
        delta = np.abs(deck('deck') - deck('held')).max(axis=2)
        print(sites.name, name, 'changed', np.count_nonzero(delta), 'over one',
              np.count_nonzero(delta > 1), 'maximum', delta.max())
        if not baseline:
            assert delta.max() <= 1, 'frozen deck changed during the clock check'


def encode(directory, stem, output, filename):
    import imageio_ffmpeg
    files = list(directory.glob(stem + '-*.png'))
    assert len(files) >= 30
    if 'orbit' in stem:
        assert len(files) == 120
    assert all((directory / f'{stem}-{i}.png').is_file() for i in range(len(files)))
    subprocess.run([imageio_ffmpeg.get_ffmpeg_exe(), '-loglevel', 'error', '-n',
                    '-framerate', '30', '-i', str(directory / (stem + '-%d.png')),
                    '-vf', 'scale=960:600:flags=lanczos', '-pix_fmt', 'yuv420p',
                    '-c:v', 'libvpx-vp9', '-threads', '4', '-row-mt', '1',
                    '-b:v', '0', '-crf', '25', '-cpu-used', '4', '-g', '15',
                    str(output / (filename + '.webm'))], check=True)
    print(filename, len(files), 'frames')


if __name__ == '__main__':
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('sites', type=Path, help='output of --canyon-ford')
    parser.add_argument('--baseline', action='store_true', help='measure a previous build without asserting stability')
    parser.add_argument('--source', type=Path, help='output of canyon-ford-reference.mjs --orbit')
    parser.add_argument('--motion', type=Path, help='output of --canyon-river-motion')
    parser.add_argument('--output', type=Path, help='new WebM directory')
    args = parser.parse_args()
    measure(args.sites, args.baseline)
    if args.source or args.motion:
        if not args.output:
            parser.error('specify --output for video capture')
        args.output.mkdir(exist_ok=True, parents=True)
        if args.source:
            encode(args.source, 'orbit', args.output, 'source-orbit')
        if args.motion:
            for river in ('ford', 'shore'):
                for label in ('walk', 'orbit'):
                    encode(args.motion, f'{river}-{label}', args.output, f'{river}-{label}')
