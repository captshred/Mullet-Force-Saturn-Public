#!/usr/bin/env python3
"""Exercise the committed panorama codec and native music entrance."""
import hashlib
import json
import re
import runpy
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / 'assets/mega-arcade'


def decode_block(data, table):
    bits = iter((byte >> shift) & 1 for byte in data for shift in range(7, -1, -1))
    out = bytearray()
    while len(out) < 512:
        node = 0
        while node >= 0:
            node = table[node][next(bits)]
        literal = -node - 1
        if literal < 256:
            out.append(literal)
        else:
            distance = 0
            for _ in range(9):
                distance = (distance << 1) | next(bits)
            assert distance < len(out)
            for _ in range(literal - 256 + 3):
                out.append(out[-distance - 1])
    assert len(out) == 512
    remainder = list(bits)
    assert len(remainder) < 8 and not any(remainder)
    return out


def main():
    manifest = json.loads((ASSETS / 'manifest.json').read_text())
    files = {name: (ASSETS / name).read_bytes() for name in manifest['files']}
    for name, data in files.items():
        info = manifest['files'][name]
        assert info['bytes'] == len(data) and info['sha256'] == hashlib.sha256(data).hexdigest(), name

    header = (ROOT / 'src/mega_arcade_data.h').read_text()
    table = [tuple(map(int, match)) for match in re.findall(r'\{(-?\d+),(-?\d+)\}', header)]
    expected = dict(TILES=manifest['tiles'], BLOCKS=manifest['blocks'], HUFF_NODES=len(table),
                    PACK_BYTES=len(files['ARPACK.BIN']), PACK_DATA_BYTES=manifest['packed_data_bytes'],
                    OFFSET_BYTES=len(files['AROFF.BIN']), MAP_BYTES=len(files['ARMAP.BIN']),
                    SEQ_BYTES=len(files['ARCADE.SEQ']))
    for key, size in expected.items():
        assert f'#define MF_ARCADE_{key} {size}u\n' in header

    packed = files['ARPACK.BIN']
    offsets = [v for v, in struct.iter_unpack('>I', files['AROFF.BIN'])]
    assert len(offsets) == manifest['blocks'] + 1
    assert offsets[0] == 0 and offsets[-1] == manifest['packed_data_bytes']
    work = bytearray(packed.ljust(manifest['low_work_ram'], b'\0'))
    for i in range(len(offsets) - 2, -1, -1):
        start, end = offsets[i:i+2]
        assert start < end and start <= i * 512
        work[i*512:(i+1)*512] = decode_block(work[start:end], table)
    tiles = [bytes(work[at:at+64]) for at in range(0, manifest['tiles']*64, 64)]
    assert len(set(tiles)) == manifest['tiles'] and all(0 not in tile for tile in tiles)
    palette = [v for v, in struct.iter_unpack('>H', files['ARPAL.BIN'])]
    assert len(palette) == 256 and palette[0] == 0 and len(set(palette[1:])) == manifest['palette_colors']
    assert all(color & 0x8000 for color in palette[1:])

    width, height = manifest['dimensions']
    stride, rows = manifest['map_dimensions']
    cell_ids = [v for v, in struct.iter_unpack('>H', files['ARMAP.BIN'])]
    assert len(cell_ids) == rows * stride and set(cell_ids) == set(range(len(tiles)))
    assert (width, height, rows) == (1440, 240, 30)
    assert manifest['source_dimensions'][0] * height == manifest['source_dimensions'][1] * width
    assert 'MF_ARCADE_WIDTH = 1440' in (ROOT / 'src/mega_arcade.h').read_text()

    def visible(column):
        cols = {min(width//8-1, max(0, x)) for x in range(column-1,column+42)}
        return {cell_ids[(x//16*rows+y)*16+x%16] for x in cols for y in range(rows)}

    # Check both approved sections against the previous map with the bay removed.
    import subprocess
    baseline = "427e97cda45bcd86d1e46d4781d9a98bb1edfb1c"
    def original(path):
        return subprocess.check_output(["git", "show", f"{baseline}:{path}"], cwd=ROOT)
    old_header = original("src/mega_arcade_data.h").decode()
    old_table = [tuple(map(int, m)) for m in re.findall(r'\{(-?\d+),(-?\d+)\}', old_header)]
    old_offsets = [v for v, in struct.iter_unpack('>I', original("assets/mega-arcade/AROFF.BIN"))]
    old_pack = original("assets/mega-arcade/ARPACK.BIN")
    old_pixels = b''.join(decode_block(old_pack[a:b], old_table) for a,b in zip(old_offsets,old_offsets[1:]))
    old_map = [v for v, in struct.iter_unpack('>H', original("assets/mega-arcade/ARMAP.BIN"))]
    assert files['ARPAL.BIN'] == original("assets/mega-arcade/ARPAL.BIN")
    for x in range(width//8):
        source=x if x<90 else x+10
        for y in range(rows):
            at=(x//16*rows+y)*16+x%16
            index=old_map[(source//16*rows+y)*16+source%16]
            assert tiles[cell_ids[at]] == old_pixels[index*64:(index+1)*64]

    windows = [visible(col) for col in range((width-320)//8+1)]
    max_live = max(len(a | b) for a, b in zip(windows, windows[1:]))
    assert max_live + 8 < 1664

    packer = runpy.run_path(str(ROOT / 'tools/pack-mega-arcade.py'))
    native, mapping = packer['pack_music']((ROOT / 'assets/cd/STAGE.SEQ').read_bytes())
    assert native == files['ARCADE.SEQ'] and mapping == manifest['music']
    assert (mapping['original_tick'], mapping['adjusted_tick'], mapping['intro_ticks'],
            mapping['loop_original_tick'], mapping['loop_ticks']) == (216480, 214560, 63360, 1920, 277920)
    print(f'PASS Mega Arcade assets: {len(tiles)} unique cells, {max_live} adjacent pinned cells, exact SEQ entrance and full loop')


if __name__ == '__main__':
    main()
