#!/usr/bin/env python3
"""Crop the supplied illustrated atlas and pack RGB555 and indexed NBG1 assets."""
import argparse
import hashlib
from pathlib import Path
import struct

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SHAPES = ((16, 32), (16, 24), (32, 24), (32, 16), (40, 80), (32, 8), (8, 48))
NAMES = ("Tread", "Riser", "Stringer", "Landing", "Door", "Handrail", "Post")


def crop(atlas, box, size):
    # Atlas coordinates are measured against the 900px reference contact image.
    scale = atlas.width / 900
    bounds = tuple(round(v * scale) for v in box)
    return atlas.crop(bounds).resize(size, Image.Resampling.LANCZOS)


def materials(atlas):
    tread = crop(atlas, (10, 99, 209, 146), SHAPES[0])
    tread.paste(crop(atlas, (236, 417, 558, 432), (16, 3)), (0, 29))
    post = crop(atlas, (319, 189, 345, 265), SHAPES[-1]).convert("RGBA")
    for y in range(post.height):
        for x in range(post.width):
            # Trace the narrow upright and its wider illustrated foot.
            if (y < 41 and not 2 <= x <= 5) or (y >= 41 and not 1 <= x <= 6):
                post.putpixel((x, y), (0, 0, 0, 0))
    return (
        tread,
        crop(atlas, (9, 173, 210, 267), SHAPES[1]),
        crop(atlas, (295, 301, 442, 361), SHAPES[2]),
        crop(atlas, (10, 297, 209, 438), SHAPES[3]),
        crop(atlas, (589, 43, 761, 434), SHAPES[4]),
        crop(atlas, (250, 30, 536, 42), SHAPES[5]),
        post,
    )


def rgb555(r, g, b):
    return 0x8000 | (b >> 3) << 10 | (g >> 3) << 5 | (r >> 3)


def wall_pack(source):
    wall = Image.new("RGB", (464, 656))
    base = source.resize((448, 208), Image.Resampling.LANCZOS)
    wall.paste(base, (0, 448))
    wall.paste(base.crop((432, 0, 448, 208)).transpose(Image.Transpose.FLIP_LEFT_RIGHT), (448, 448))
    sections = (
        source.crop((169, 86, 371, 301)).resize((64, 48), Image.Resampling.LANCZOS),
        source.crop((1390, 351, 1650, 584)).resize((64, 48), Image.Resampling.LANCZOS),
        source.crop((729, 615, 846, 860)).resize((32, 32), Image.Resampling.LANCZOS),
    )
    for y in range(0, 448, 48):
        for x in range(0, 464, 64):
            patch = sections[1 if (x, y) in ((64, 48), (320, 192), (128, 336)) else 0]
            wall.paste(patch.crop((0, 0, 64, min(48, 448-y))), (x, y))
            if y+48 <= 448 and (x // 64 + y // 48) % 4 == 1:
                wall.paste(sections[2], (x, y + 16))
    indexed = wall.quantize(colors=255, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    palette = indexed.getpalette()[:255 * 3]
    palette += [0] * (255 * 3 - len(palette))
    colors = [0] + [rgb555(*palette[i:i+3]) for i in range(0, len(palette), 3)]
    ids, tiles, names = {}, [], []
    pixels = bytes(value + 1 for value in indexed.tobytes())
    for y in range(0, 656, 8):
        for x in range(0, 464, 8):
            tile = b"".join(pixels[(y+row)*464+x:(y+row)*464+x+8] for row in range(8))
            if tile not in ids:
                ids[tile] = len(tiles)
                tiles.append(tile)
            names.append(ids[tile])
    assert len(tiles) <= 1664, len(tiles)
    return struct.pack(">H256H4757H", len(tiles), *colors, 0, *names) + b"".join(tiles)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--source", type=Path, default=ROOT / "art/stairwell-phase1d1")
    p.add_argument("--write", action="store_true")
    args = p.parse_args()
    atlas = Image.open(args.source / "atlas.png").convert("RGB")
    wall = Image.open(args.source / "wall.png").convert("RGB")
    assert atlas.size == wall.size == (1774, 887)
    pixels = (p for tile in materials(atlas) for p in tile.convert("RGBA").getdata())
    material = b"".join(struct.pack(">H", rgb555(r, g, b) if a else 0) for r, g, b, a in pixels)
    for name, payload in (("STARMAT.BIN", material), ("STARWAL.BIN", wall_pack(wall))):
        path = ROOT / "assets/stairwell" / name
        if args.write:
            path.write_bytes(payload)
        assert path.read_bytes() == payload
        print(name, len(payload), hashlib.sha256(payload).hexdigest())


if __name__ == "__main__":
    main()
