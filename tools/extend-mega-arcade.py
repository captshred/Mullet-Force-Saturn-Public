#!/usr/bin/env python3
"""Extend the Phase 2A master and VDP2 pack using the approved Dance Party PNG."""
import argparse
import hashlib
import json
import re
import runpy
import struct
import subprocess
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
BASE = '7cd878a7e86cda0ce9ba48c9a5fe43c8f1a0ccef'
ASSETS = ROOT / 'assets/mega-arcade'
OLD_WIDTH, HEIGHT, SCALE = 1440, 240, 3
CROP_X, WIDTH = 396, 2032


def original(path):
    return subprocess.check_output(['git', 'show', f'{BASE}:{path}'], cwd=ROOT)


def stitch(old, source):
    assert old.size == (OLD_WIDTH * SCALE, HEIGHT * SCALE)
    assert source.size == (2172, 724)
    extension = source.crop((CROP_X, 0, source.width, old.height))
    # Register ceiling trim and floor courses at the old edge. Ease the
    # adjustment out before the stage and leave the approved right wall intact.
    source_pixels = np.asarray(extension)
    pixels = source_pixels.copy()
    edge = np.asarray(old)[:, -1].astype(float)
    rows = np.arange(old.height)
    aligned = np.interp(rows, [0, 222, 248, 442, 492, 575, 641, 719],
                        [0, 214, 236, 440, 484, 566, 632, 719])
    # Move the partial fluorescent fixture out of the join. The offset
    # falls to zero within the ceiling tiles immediately around the fixture.
    ceiling_shift = np.interp(rows, [0, 106, 125, 163, 182, 719],
                              [0, 0, 56, 56, 0, 0])
    for x in range(144):
        weight = (1 - x / 144) ** 2
        sample = rows + (aligned - rows) * weight
        sample_rows = sample.astype(int)
        fraction = (sample - sample_rows)[:, None]
        sample_x = x + ceiling_shift * max(0, 1 - x / 96)
        column_x = sample_x.astype(int)
        mix_x = (sample_x - column_x)[:, None]
        next_rows = np.minimum(sample_rows + 1, old.height - 1)
        top = source_pixels[sample_rows, column_x] * (1 - mix_x)
        top += source_pixels[sample_rows, column_x + 1] * mix_x
        bottom = source_pixels[next_rows, column_x] * (1 - mix_x)
        bottom += source_pixels[next_rows, column_x + 1] * mix_x
        column = top * (1 - fraction) + bottom * fraction
        # Match the edge colors only inside the first few source pixels.
        feather = max(0, 1 - x / 12) ** 2
        pixels[:, x] = np.rint(column * (1 - feather) + edge * feather)
    master = Image.new('RGB', (WIDTH * SCALE, old.height))
    master.paste(old)
    master.paste(Image.fromarray(pixels), (old.width, 0))
    return master


def pack(master):
    codec = runpy.run_path(str(ROOT / 'tools/pack-level1-panorama.py'))
    decode = runpy.run_path(str(ROOT / 'tools/validate-mega-arcade.py'))['decode_block']
    names = ('AROFF.BIN', 'ARPACK.BIN', 'ARMAP.BIN', 'ARPAL.BIN', 'ARCADE.SEQ')
    baseline = {name: original(f'assets/mega-arcade/{name}') for name in names}
    old_header = original('src/mega_arcade_data.h').decode()
    old_tree = [tuple(map(int, pair)) for pair in re.findall(r'\{(-?\d+),(-?\d+)\}', old_header)]
    offsets = [v for v, in struct.iter_unpack('>I', baseline['AROFF.BIN'])]
    old_pack = baseline['ARPACK.BIN']
    raw = b''.join(decode(old_pack[a:b], old_tree) for a, b in zip(offsets, offsets[1:]))
    tiles = [raw[i:i+64] for i in range(0, len(raw), 64)]
    keys = {tile: index for index, tile in enumerate(tiles)}
    assert len(keys) == len(tiles)
    old_map = [v for v, in struct.iter_unpack('>H', baseline['ARMAP.BIN'])]
    words = [v for v, in struct.iter_unpack('>H', baseline['ARPAL.BIN'])]
    colors = [tuple(((word >> shift) & 31) * 255 // 31 for shift in (0, 5, 10))
              for word in words[1:]]
    palette = Image.new('P', (1, 1))
    # Duplicate the final color in index 255, remapping it into the opaque range.
    palette.putpalette([channel for rgb in colors + colors[-1:] for channel in rgb])
    extension = master.crop((OLD_WIDTH*SCALE, 0, master.width, master.height))
    indices = np.asarray(extension.resize((WIDTH-OLD_WIDTH, HEIGHT), Image.Resampling.LANCZOS)
                         .quantize(palette=palette, dither=Image.Dither.NONE))
    indices = np.minimum(indices, 254) + 1
    runtime = Image.new('P', (WIDTH, HEIGHT))
    runtime.putpalette([0, 0, 0] + [channel for rgb in colors for channel in rgb])
    new_map = []
    rows = HEIGHT // 8
    for first in range(0, WIDTH, 128):
        for y in range(0, HEIGHT, 8):
            for x in range(first, first+128, 8):
                column = min(x, WIDTH-8)
                if column < OLD_WIDTH:
                    index = old_map[(column//128 * rows + y//8)*16 + column//8%16]
                    tile = tiles[index]
                else:
                    left = column - OLD_WIDTH
                    tile = indices[y:y+8, left:left+8].tobytes()
                    index = keys.setdefault(tile, len(tiles))
                    if index == len(tiles):
                        tiles.append(tile)
                new_map.append(index)
                if x < WIDTH:
                    runtime.paste(Image.frombytes('P', (8, 8), tile), (x, y))

    raw = b''.join(tiles)
    blocks = [list(codec['tokens'](raw[i:i+512].ljust(512, b'\0')))
              for i in range(0, len(raw), 512)]
    tree, codes = codec['huffman'](blocks)
    offsets = []
    packed = bytearray()
    for i, block in enumerate(blocks):
        assert len(packed) <= i * 512
        offsets.append(len(packed))
        packed.extend(codec['encode'](block, codes))
    offsets.append(len(packed))
    packed.extend(bytes(-len(packed) % 4))
    files = {'ARPACK.BIN': bytes(packed),
             'AROFF.BIN': struct.pack(f'>{len(offsets)}I', *offsets),
             'ARMAP.BIN': struct.pack(f'>{len(new_map)}H', *new_map),
             'ARPAL.BIN': baseline['ARPAL.BIN'], 'ARCADE.SEQ': baseline['ARCADE.SEQ']}
    manifest = json.loads(original('assets/mega-arcade/manifest.json'))
    manifest.update(source_dimensions=master.size, dimensions=(WIDTH, HEIGHT),
                    map_dimensions=(len(new_map)//rows, rows), tiles=len(tiles),
                    blocks=len(blocks), packed_data_bytes=offsets[-1],
                    low_work_ram=len(blocks)*512)
    manifest['files'] = {n: dict(bytes=len(d), sha256=hashlib.sha256(d).hexdigest())
                         for n, d in files.items()}
    limits = dict(TILES=len(tiles), BLOCKS=len(blocks), PACK_BYTES=len(packed),
                  PACK_DATA_BYTES=offsets[-1], OFFSET_BYTES=len(files['AROFF.BIN']),
                  MAP_BYTES=len(files['ARMAP.BIN']), HUFF_NODES=len(tree),
                  SEQ_BYTES=len(files['ARCADE.SEQ']))
    assert len(blocks) <= 1284
    assert limits['MAP_BYTES'] + limits['OFFSET_BYTES'] + 8 + len(tiles)*2 <= 62478
    for name, data in files.items():
        (ASSETS / name).write_bytes(data)
    (ASSETS / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
    header = '#ifndef MF_MEGA_ARCADE_DATA_H\n#define MF_MEGA_ARCADE_DATA_H\n'
    header += ''.join(f'#define MF_ARCADE_{k} {v}u\n' for k, v in limits.items())
    header += '#ifdef MF_ARCADE_BACKGROUND_DECODER\n'
    header += 'static const short mf_arcade_huffman[MF_ARCADE_HUFF_NODES][2]={' + ','.join(
        '{%d,%d}' % pair for pair in tree) + '};\n#endif\n#endif\n'
    (ROOT / 'src/mega_arcade_data.h').write_text(header)
    return runtime


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('art', type=Path)
    parser.add_argument('review', type=Path)
    args = parser.parse_args()
    old = Image.open(ROOT / 'art/mega-arcade-phase2a/stitched-master.png').convert('RGB')
    source = Image.open(args.art).convert('RGB')
    master = stitch(old, source)
    runtime = pack(master)
    args.review.mkdir(parents=True, exist_ok=True)
    master.save(args.review / 'stitched-master.png')
    runtime.save(args.review / 'saturn-panorama.png')
    seam = old.width
    detail = Image.new('RGB', (840, 2*old.height))
    detail.paste(master.crop((seam-420, 0, seam+420, old.height)))
    detail.paste(old.crop((seam-420, 0, seam, old.height)), (0, old.height))
    detail.paste(source.crop((CROP_X, 0, CROP_X+420, old.height)), (420, old.height))
    detail.save(args.review / 'seam-detail.png')
    views = [runtime.crop((x, 0, x+320, HEIGHT)) for x in range(0, WIDTH-320+1, 8)]
    views[0].save(args.review / '320px-scroll.gif', save_all=True, append_images=views[1:],
                  duration=65, loop=0, optimize=False)
    views[-1].save(args.review / 'final-camera.png')


if __name__ == '__main__':
    main()
