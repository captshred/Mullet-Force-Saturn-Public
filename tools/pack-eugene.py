#!/usr/bin/env python3
"""Pack approved private Eugene exports into indexed8 Saturn runtime assets."""
import argparse
import json
import struct
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
FRAMES = (
    *(f'idle-{i:02}' for i in range(1, 4)),
    *(f'walk-{i:02}' for i in range(1, 5)),
    *(f'fling-{i:02}' for i in range(1, 4)),
    *(f'sneeze-{i:02}' for i in range(1, 4)),
    'hurt-01', 'hurt-02', 'knockdown-01', 'knockdown-02', 'knockdown-03',
    'snot-projectile', 'snot-impact', 'sneeze-spray',
)


def pack(source):
    manifest = json.loads((source / 'manifest.json').read_text())
    records = [manifest['frames'][name] for name in FRAMES]
    images = [np.asarray(Image.open(source / r['file']).convert('RGBA')) for r in records]
    assert images[0].shape[0] == manifest['standing_height_px'] == 78
    assert len(manifest['frames']) == len(FRAMES)
    rgb5 = np.concatenate([a[a[:, :, 3] != 0, :3] >> 3 for a in images])
    rgb8 = (rgb5 << 3) | (rgb5 >> 2)
    quantized = Image.fromarray(rgb8.reshape(1, -1, 3)).quantize(
        colors=254, dither=Image.Dither.NONE)
    colors = np.asarray(quantized.getpalette()[:762], dtype=np.uint8).reshape(-1, 3) >> 3
    lookup = np.zeros((32, 32, 32), dtype=np.uint8)
    for rgb in np.unique(rgb5, axis=0):
        distances = np.sum((colors.astype(np.int16) - rgb) ** 2, axis=1)
        lookup[tuple(rgb)] = int(distances.argmin()) + 2
    words = [0x801f] + [0x8000 | int(r) | int(g) << 5 | int(b) << 10 for r, g, b in colors]
    chunks = [bytearray(struct.pack('>255H', *words) + b'\0\0'), bytearray()]
    pieces, frames = [], []
    split = None
    total = 0
    for name, record, image in zip(FRAMES, records, images):
        r, g, b = np.moveaxis(image[:, :, :3] >> 3, -1, 0)
        indices = np.where(image[:, :, 3], lookup[r, g, b], 0).astype(np.uint8)
        assert tuple(indices.shape[::-1]) == tuple(record['size'])
        texture = Image.fromarray(indices)
        restored = np.zeros_like(indices)
        first = len(pieces)
        for piece in record['pieces']:
            w, h = piece['texture_size']
            x, y = piece['frame_offset']
            ax, ay = piece['anchor_offset']
            size = (w * h + 31) & ~31
            assert w % 8 == 0 and size == piece['texture_bytes']
            assert (x - record['anchor'][0], y - record['anchor'][1]) == (ax, ay)
            crop = texture.crop((x, y, x+w, y+h))
            valid_w = min(w, texture.width-x)
            valid_h = min(h, texture.height-y)
            restored[y:y+valid_h, x:x+valid_w] = np.asarray(crop)[:valid_h, :valid_w]
            if total + size > 36000 and split is None:
                split = len(pieces)
            chunks[split is not None].extend(crop.tobytes() + bytes(size-w*h))
            total += size
            pieces.append((w, h, ax, ay))
        assert np.array_equal(restored, indices), name
        frames.append((first, len(pieces)-first, name))
    assert total <= 71680 and len(pieces) <= 73 and split
    assert total == manifest['texture_plan']['eugene_texture_bytes']
    assert len(pieces) == manifest['texture_plan']['eugene_sprite_definitions']
    out = ROOT / 'assets/eugene'
    out.mkdir(parents=True, exist_ok=True)
    for i, chunk in enumerate(chunks):
        (out / f'EUGENE{i}.BIN').write_bytes(chunk)
    lines = [f'#define MF_EUGENE_BYTES {total}u', f'#define MF_EUGENE_DEFS {len(pieces)}',
             f'#define MF_EUGENE_SPLIT {split}']
    lines += [f'#define MF_EUGENE_CHUNK_{i}_BYTES {len(chunk)}' for i, chunk in enumerate(chunks)]
    lines += ['static const struct { short w,h,x,y; } eugene_pieces[] = {']
    lines += [f'    {{{w},{h},{x},{y}}},' for w,h,x,y in pieces]
    lines += ['};', 'static const struct { unsigned char first,count; } eugene_frames[] = {']
    lines += [f'    {{{first},{count}}}, /* {name} */' for first,count,name in frames]
    lines += ['};']
    (ROOT/'src/eugene_data.h').write_text('\n'.join(lines)+'\n')
    print(f'{len(frames)} frames, {total} texture bytes, {len(pieces)} definitions')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('private_phase_a', type=Path)
    pack(parser.parse_args().private_phase_a)
