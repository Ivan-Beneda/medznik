"""Fetch only the listed CC0 surface maps. Never invoked by the game.

A source checkout already contains prepared Unreal packages. Re-running this
optional workshop step requires the Poly Haven public API over HTTPS.
"""
from pathlib import Path
import argparse
import csv
import hashlib
import io
import json
import time
from urllib.request import Request, urlopen
from urllib.parse import urlparse

USER_AGENT = 'Medznik-FieldKit/1.0 (student game art tool, local asset selection)'
MAPS = {
    # Two metres of terrain per repeat near the player.
    'Grass': ('withered_grass', '2k'),
    'Trail': ('stony_dirt_path', '2k'),
    'Talus': ('gray_rocks', '2k'),
    'Lichen': ('lichen_rock', '2k'),
    'Stone': ('rock_face_04', '2k'),
    'Moss': ('mossy_rock', '2k'),
    'Pine': ('pine_bark', '2k'),
    'Timber': ('knotted_pine_bark', '1k'),
    'Drift': ('snow_01', '1k'),
    'Shakes': ('weathered_brown_planks', '2k'),
    'Heartwood': ('stained_pine', '1k'),
    'Beam': ('rough_wood', '1k'),
    'Table': ('wood_table_worn', '1k'),
    'Iron': ('rusty_metal_04', '1k'),
    'Steel': ('metal_plate_02', '1k'),
    'Hide': ('leather_red_02', '1k'),
    'Slate': ('roof_slates_03', '1k'),
    'Floor': ('wood_floor_worn', '1k'),
    'Granite': ('granite_wall', '1k'),
}
LIGHT = {
    'October': ('qwantani_late_afternoon_puresky', '4k'),
    'Front': ('kloofendal_misty_morning_puresky', '2k'),
    'Twilight': ('qwantani_dusk_1_puresky', '2k'),
}
LOCK = Path(__file__).with_name('SurfaceSources.csv')


def read_url(url, size=6_000_000):
    def trusted(link):
        ref = urlparse(link)
        if ref.scheme != 'https' or ref.hostname not in ('api.polyhaven.com', 'dl.polyhaven.org'):
            raise ValueError('Unrecognised source')
    trusted(url)
    for attempt in range(3):
        try:
            request = Request(url, headers={'User-Agent': USER_AGENT})
            with urlopen(request, timeout=60) as response:
                trusted(response.url)
                payload = response.read(size + 1)
            if not 0 < len(payload) <= size:
                raise ValueError('Unexpected response length')
            return payload
        except OSError:
            if attempt == 2:
                raise
            time.sleep(2 + 3 * attempt)


def api(resource):
    return json.loads(read_url('https://api.polyhaven.com/' + resource))


def store(path, payload):
    if not path.exists():
        with path.open('xb') as stream:
            stream.write(payload)
    if path.read_bytes() != payload:
        raise ValueError('Existing file differs ' + path.name)


def obtain(target, file_info):
    length = int(file_info['size'])
    if not 16 < length <= 64 * 1024**2:
        raise ValueError('Unexpected size')
    data = target.read_bytes() if target.exists() else read_url(file_info['url'], length)
    prefix = b'#?' if target.suffix == '.hdr' else b'\xff\xd8\xff'
    if len(data) != length or not data.startswith(prefix):
        raise ValueError('Unexpected header ' + target.name)
    if hashlib.md5(data, usedforsecurity=False).hexdigest() != file_info['md5']:
        raise ValueError('Publisher file mismatch ' + target.name)
    store(target, data)
    return hashlib.sha256(data).hexdigest()


def acquire(folder, draft):
    folder.mkdir(exist_ok=True, parents=True)
    records = io.StringIO(newline='')
    report = csv.writer(records, lineterminator='\n')
    report.writerow(['Input', 'Reference', 'Author', 'License', 'Channel', 'Resolution', 'Bytes', 'SHA256'])
    for kind, selection in [('textures', MAPS), ('hdris', LIGHT)]:
        assets = api('assets?t=' + kind)
        for label, (key, scale) in selection.items():
            entry = assets[key]
            author = ' and '.join(entry['authors'])
            source = api('files/' + key)
            if kind == 'textures':
                channels = [('Base', 'Diffuse'), ('Normal', 'nor_dx'), ('Mask', 'arm')]
                if key == 'leather_red_02':
                    channels[0] = ('Base', 'coll1')
                if 'arm' not in source:
                    channels[-1] = ('Rough', 'Rough')
                suffix = 'jpg'
            else:
                channels = [('Sky', 'hdri')]
                suffix = 'hdr'
            for purpose, channel in channels:
                path = folder / f'{label}_{purpose}.{suffix}'
                metadata = source[channel][scale][suffix]
                signature = obtain(path, metadata)
                report.writerow([path.name, 'https://polyhaven.com/a/' + key, author,
                                 'CC0-1.0', channel, scale, metadata['size'], signature])
                print(path.name, metadata['size'], signature[:10], flush=True)
                time.sleep(.12)
    destination = folder.parent / 'SurfaceSources.csv' if draft else LOCK
    if not draft and not destination.is_file():
        raise ValueError('Source inventory required')
    store(destination, records.getvalue().encode('utf-8'))


if __name__ == '__main__':
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument('folder', type=Path)
    args.add_argument('--draft', action='store_true', help='Write a local inventory for source review')
    options = args.parse_args()
    acquire(options.folder, options.draft)
