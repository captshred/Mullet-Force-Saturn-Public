#!/usr/bin/env python3
"""Generate the original Phase 1D RGB555 tile pack and its native-pixel contact sheet."""
import argparse
from pathlib import Path
import struct

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
SHAPES = ((64, 64), (16, 32), (16, 32), (16, 16), (32, 16), (32, 64), (32, 16))
NAMES = ("Concrete", "Tread", "Riser", "Fascia", "Landing", "Door", "Sconce")


def tiles():
    wall = Image.new("RGB", SHAPES[0])
    for y in range(64):
        for x in range(64):
            # Periodic, low-contrast masonry with a repeating conduit.
            grain = ((x * 13 + y * 17) ^ (x * y * 3)) % 4
            shadow = (x >= 56) + 2 * (x >= 61)
            color = (29 + 2 * grain - 3 * shadow, 12 + grain - 2 * shadow,
                     42 + 2 * grain - 5 * shadow)
            wall.putpixel((x, y), color)
    d = ImageDraw.Draw(wall)
    d.line((0, 51, 63, 51), fill="#3a153c")
    d.line((0, 52, 63, 52), fill="#732052")
    d.line((0, 53, 63, 53), fill="#ab3576")
    d.line((0, 54, 63, 54), fill="#541640")
    d.line((60, 0, 60, 50), fill="#4d2357")
    d.line((61, 0, 61, 50), fill="#1b0b2c")
    d.line((58, 15, 63, 15), fill="#642951")
    d.line((58, 16, 63, 16), fill="#38132f")
    for x, y in ((4, 5), (55, 5), (4, 46), (55, 46)):
        d.point((x, y), "#643456")

    def metal(size, bg, raised, low):
        im = Image.new("RGB", size, bg)
        d = ImageDraw.Draw(im)
        for y in range(3, size[1], 5):
            for x in range(2 + (y % 2) * 3, size[0], 7):
                d.line((x, y, x + 2, y - 1), fill=raised)
                d.line((x, y + 1, x + 2, y), fill=low)
        return im

    tread = metal(SHAPES[1], "#4f344f", "#6b4b67", "#38263b")
    d = ImageDraw.Draw(tread)
    for x in range(16):
        d.point((x, 30), "#e18039" if x % 5 else "#965030")
        d.point((x, 31), "#8a4933")
    riser = metal(SHAPES[2], "#32203b", "#45304f", "#261529")
    d = ImageDraw.Draw(riser)
    d.line((0, 0, 15, 0), fill="#65405f")
    d.line((0, 31, 15, 31), fill="#210f28")
    fascia = metal(SHAPES[3], "#231127", "#2c1833", "#1b0b22")
    d = ImageDraw.Draw(fascia)
    d.line((0, 0, 15, 0), fill="#663457")
    d.line((0, 1, 15, 1), fill="#42213b")
    d.line((0, 14, 15, 14), fill="#2e1632")
    landing = metal(SHAPES[4], "#4a2b43", "#654156", "#342132")
    d = ImageDraw.Draw(landing)
    d.line((0, 0, 31, 0), fill="#784255")
    d.point((3, 2), "#9b6657")
    d.point((28, 2), "#9b6657")

    door = Image.new("RGB", SHAPES[5], "#270d2a")
    d = ImageDraw.Draw(door)
    d.rectangle((2, 2, 29, 63), fill="#52203e", outline="#7b4050")
    d.rectangle((5, 5, 26, 62), fill="#792840", outline="#b96e48")
    d.rectangle((7, 8, 24, 56), fill="#641933", outline="#8f3950")
    d.line((15, 8, 15, 61), fill="#42112c")
    d.line((16, 8, 16, 61), fill="#9b4053")
    d.rectangle((13, 31, 18, 34), fill="#eab067")
    d.rectangle((9, 13, 22, 17), fill="#371228", outline="#ab734b")
    d.line((11, 15, 20, 15), fill="#f4bc71")
    d.line((3, 61, 28, 61), fill="#ad6b48")

    lamp = Image.new("RGB", SHAPES[6], "#21102c")
    d = ImageDraw.Draw(lamp)
    for inset, color in ((0, "#28102d"), (1, "#35142f"), (2, "#4a1d32"), (3, "#692734")):
        d.rectangle((inset + 1, inset, 30 - inset, 15 - inset), fill=color)
    d.rounded_rectangle((3, 4, 28, 11), radius=2, fill="#37182b", outline="#9c4b32")
    d.rounded_rectangle((6, 6, 25, 9), radius=1, fill="#ff9b3b")
    d.line((8, 7, 23, 7), fill="#ffe8a3")
    return (wall, tread, riser, fascia, landing, door, lamp)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    parser.add_argument("--preview", type=Path)
    args = parser.parse_args()
    packed = bytearray()
    images = tiles()
    for tile, shape in zip(images, SHAPES):
        assert tile.size == shape
        for r, g, b in tile.getdata():
            packed.extend(struct.pack(">H", 0x8000 | (b >> 3) << 10 | (g >> 3) << 5 | (r >> 3)))
    path = ROOT / "assets/stairwell/STARMAT.BIN"
    if args.write:
        path.write_bytes(packed)
    assert path.read_bytes() == packed
    if args.preview:
        sheet = Image.new("RGB", (610, 171), "#1c1428")
        x = 12
        for name, tile in zip(NAMES, images):
            native = tile.point(lambda value: (value >> 3) * 255 // 31)
            sheet.paste(native.resize((tile.width * 2, tile.height * 2), Image.Resampling.NEAREST), (x, 10))
            ImageDraw.Draw(sheet).text((x, 145), name, fill="#e8c8dc")
            x += max(tile.width * 2, len(name) * 8) + 10
        sheet.save(args.preview, optimize=True)
    print(f"PASS {len(images)} stairwell RGB555 materials, {len(packed)} bytes")


if __name__ == "__main__":
    main()
