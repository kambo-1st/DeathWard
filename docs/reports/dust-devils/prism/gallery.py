"""Preserve original 384 x 240 RGB windows, including all five actor exceptions."""
from compare import out, root, ref, read, np, Image, ImageFilter, csv, json


def rows(name):
    with (out / name).open() as stream:
        return {v['name']: v for v in csv.DictReader(stream, delimiter='\t')}


def box(source, mask):
    # Choose the most high-contrast rock detail using only the source.
    # Same 3x3 neighbourhood and 24-level criterion as the edge measurement.
    inner = np.asarray(Image.fromarray(mask.astype('uint8')).filter(ImageFilter.MinFilter(7))) > 0
    grey = Image.fromarray(source.astype('uint8')).convert('L')
    span = np.asarray(grey.filter(ImageFilter.MaxFilter(3)), dtype=np.int16) - np.asarray(grey.filter(ImageFilter.MinFilter(3)))
    edge = (span > 24) & inner
    integral = np.pad(np.cumsum(np.cumsum(edge, axis=0), axis=1), ((1, 0), (1, 0)))
    scores = integral[240:, 384:] + integral[:-240, :-384] - integral[:-240, 384:] - integral[240:, :-384]
    y, x = np.unravel_index(scores.argmax(), scores.shape)
    return int(x), int(y)


def write(key, source, paths, anchor, stats):
    x, y = anchor
    frames = [source]+[read(folder, key, 'roughshod') for folder in paths]
    crops = np.vstack([v[y:y+240, x:x+384] for v in frames]).astype(np.uint8)
    assert crops.shape == (1200, 384, 3)
    path = out / (key+'.webp')
    Image.fromarray(crops).save(path, lossless=True, method=3)
    with Image.open(path) as im:
        assert np.array_equal(crops, np.asarray(im.convert('RGB')))
    data[key] = dict(x=x, y=y, **stats)


rock = {os: rows(os+'-rock.tsv') for os in ['win', 'linux']}
poses = {os: rows(os+'-poses.tsv') for os in ['win', 'linux']}
data = {}
for key in ['mouth-75', 'mouth-110', 'mouth-111', 'mouth-150', 'shelves-110', 'west-110', 'east-110',
            'ridge-110-floor', 'temple-110-floor', 'bend-110-floor', 'floor-150-rooms15-seed879']:
    source = read(ref, key, 'dust-devils')
    stats = {os: [float(rock[os][key]['edge_'+tag]) for tag in ('before', 'after')] for os in rock}
    folders = [root / (tag+'-'+os) for os in rock for tag in ('before', 'after')]
    write(key, source, folders, box(source, read(ref, key, 'dust-devils', True)), stats)

for key in ['coat-lamp', 'pass-5', 'west-span', 'east-end', 'top-mark']:
    group = poses['win'][key]['group']
    folder = root / 'base-linux' / group
    pose = next(r for r in json.loads((folder/'donor.json').read_text()) if r['name'] == key)
    source = read(folder, key, 'source-under' if pose['alpha'] < 1 else 'source')
    x, y = map(round, pose['feet'])
    stats = {os: [float(poses[os][key][tag+'_gap']) for tag in ('before', 'after')] for os in poses}
    stats['reference'] = float(poses['win'][key]['source_gap'])
    paths = [root / (tag+'-'+os) / group for os in poses for tag in ('base', 'new')]
    write(key, source, paths, (x-192, y-168), stats)

(out/'values.js').write_text('const values = '+json.dumps(data, indent=2)+';\n')
print('Verified', len(data), 'sets of five lossless windows')
