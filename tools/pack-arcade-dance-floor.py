#!/usr/bin/env python3
"""Pack orthographic neon tiles, nightclub fixtures and indexed wall art for Saturn."""
import argparse
import colorsys
import math
from pathlib import Path
import struct

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
WIDTH, HEIGHT = 128, 48
WALL_WIDTH, WALL_HEIGHT = 720, 88
PHASES = 80
LIGHT_TICK_DIVISOR = 3
OUTPUT = ROOT / "assets/arcade-dance-floor/ARHYBRID.BIN"

# Straight neon profile and entrance column sampled from Phase 3A's indexed
# Image 3 treatment. The column is used only at world X1440–1447.
WALL_PROFILE = bytes.fromhex(
    "0f2e53e3e4ef6f65341b635d300ba2a6"
    "bf7dbcccd9d9d9d9d9d9d9d1d1d1d1d1"
    "cecececec9c9c9c9bbbbbbbbbb77b5b5"
    "b5b6b6b4b4b4b4aeacacaca75ea11b32"
    "611b1ba2acb6c9ced1d1d1f14778ddfd"
    "efe6e6e6e6e6e6e6"
)
ENTRANCE = bytes.fromhex(
    "a466ac6966ac298622365e5e5c5e238422345b5b312233c8a8321b0a0a0b33cb"
    "5e36365ea3a7b7c4325fa7a7a76f75791c315b5c5c5e63775d5b311c1c0a1db6"
    "40231d1b1c2240d97666a35ea3a8698bbaaeac6869b64077cebbbababb7f4a77"
    "d1c9c9cdcdd94abbd1d1d1d1d9de4777ddd9d9d9d9de4777ddddd9d9d9ee4775"
    "ddddddd9d9de4775ddddddddd9ee4775ddddddddd9ee477fdddddddedade477f"
    "ddddd9d9d9de477fddddd9d994d9477fddd9d1d194d9478addd1d1d1d1d94791"
    "ddd1d1d1d1d94793d3d1d1d1d1dd4791d3d1d1d1cfd94791d3d1d1cfced14891"
    "d3d1cececdcf4091d0cecec9c9ce4091d0cecec9c9ce4a91cecec9c9c9c94a91"
    "cac9c9c9bbc94791cac9c9bbbbc94791cac9c9bbbbc92991cac9bbbbbbc9298a"
    "cac7bbbbbbbb298ac7c7bbbb77bb2991c7c7bbbb77bb298ac7bbbb7777bb2991"
    "c7bbbb7777bb2991c7bbbb7777bb2991c7bb777776bb2991c7bb777776bb298a"
    "c7bb7777b6bb298ac7bb7777b677298ac7bb77777777298ac7b7777777bb298a"
    "c7bb7777b677298ac7bb7777b677298acabbbb77b677298ac7b7bb77b577298a"
    "c7b77777b677298ac7b777777777298ac7b7777777bb298ac7b7777777bb298a"
    "c7bb777777bb298ac7bb77b577bb298ab7b777b57777298ac77777b5b677298a"
    "b777b5b673b52978b5b5b4aeaeb42978b6b4acacac69297869aca763a7663c78"
    "a8a4a45e5ea3337823365da25e5e3d7f221d1b1b1d1b23c26161363636616ab9"
    "1c35616160a6b0686332221c1b1b23b068331d1c1c223dcfaca8a46161a6698a"
    "77aeacae69ae2978c9bbbabab9c0298ad0c97fcdcdcf298ad0cececf93d94758"
    "d0d0d1d1d9de4791d2d1d1d1d9ee4791d2d3ddddddee475ae8ebddddd9ee475a"
    "cfd1ddeeeef6475acfd99491914e4796cfd99491914e4796cfd99491914e4796"
    "cfd99491914e4796cfd99491914e4796cfd99491914e4796cfd99491914e4796"
)


NEON = ((4, 104, 141), (145, 20, 113), (13, 81, 176), (145, 37, 97),
        (177, 63, 17), (20, 109, 147), (154, 20, 110), (37, 34, 133))


def floor(x, y):
    col, u = divmod(x, 16)
    row, v = divmod(y, 8)
    tile = (col * 17 + row * 11) % 9
    # Upright bands suggest reflected neon. Every tile edge remains orthogonal.
    beam = max(0, 1 - abs(u - (6 + col % 3)) / 7)
    gloss = beam * (.79 + .28 * math.cos(y * math.tau / HEIGHT)
                    + .21 * math.cos((y + col * 3) * math.tau / 16))
    if u == 0 or v == 0:
        return 15, 5 + tile, 28 + tile
    glint = 15 if u == 1 or v == 1 else 0
    return tuple(int(base + tile + glint + light * max(0, gloss))
                 for base, light in zip((16, 8, 34), NEON[col]))


def ceiling(x, y):
    col, u = divmod(x, 16)
    row, v = divmod(y, 8)
    if u == 0 or v == 0:
        return 42, 24, 53
    panel = 5 * math.sin(u * math.pi / 16) * math.sin(v * math.pi / 8)
    light = (col + 2 * row) % 5 == 1
    if light and 3 <= u <= 12 and 3 <= v <= 5:
        level = 122 if (col + row) % 2 else 147
        return (level + 8, level, level + 12) if v == 4 else (69, 58, 75)
    if light and 2 <= u <= 13 and 2 <= v <= 6:
        return 38, 29, 44
    return int(14 + panel), int(10 + panel), int(22 + panel + (col + row) % 4)


def rgb555(r, g, b):
    return 0x8000 | b << 10 | g << 5 | r


# The first three motifs use a cyclic 16-entry edge ramp. Every fourth
# sample is a common boundary pose. Explosion uses eight four-edge poses.
RAINBOW = (.90, .96, .02, .09, .15, .22, .34, .43, .50, .54, .59, .64, .73, .78, .82, .86)
CROSSFIRE = (.90, .86, .91, .02, .15, .51, .55, .52, .50, .54, .61, .67, .73, .79, .84, .89)
CHASE = (.90, .94, .99, .05, .15, .24, .35, .45, .50, .54, .61, .67, .73, .78, .83, .88)
ANCHOR_GAIN = (.92, .50, .76, .58)
WAVES = (
    (.92, .85, .81, .68, .50, .64, .72, .83, .76, .84, .88, .68, .58, .72, .85, .96),
    (.92, 1.04, .92, .40, .50, .46, 1.0, 1.0, .76, .94, 1.08, .88, .58, .77, .97, 1.04),
    (.92, 1.19, 1.10, .70, .50, .22, .26, .41, .76, 1.18, 1.05, .70, .58, .26, .28, .58),
)
EXPLOSION = (0, .15, .38, .72, 1, .77, .44, .17)


def lighting():
    def color(hue, gain, surface):
        # Add colored energy while holding the lowest channel near neutral.
        # Existing texture contrast stays visible in the strongest floor wash.
        rgb = colorsys.hsv_to_rgb((hue + surface * .035) % 1, 1, 1)
        strength = 12 if surface else 8
        return rgb555(*(16 + round((channel * strength - 2.5) * gain) for channel in rgb))

    def edge(a, b):
        # Top and bottom share edge values so every UV strip boundary matches.
        return struct.pack(">4H", a, b, b, a)

    output = bytearray()
    for surface in range(2):
        for hues, gains in zip((RAINBOW, CROSSFIRE, CHASE), WAVES):
            ramp = [color(hue, gain, surface) for hue, gain in zip(hues, gains)]
            for index, left in enumerate(ramp):
                output.extend(edge(left, ramp[(index+4) & 15]))
        for amount in EXPLOSION:
            # Each page retains its own color, so the release never becomes
            # a single room-wide color or a white flash.
            corners = [
                color(RAINBOW[4*i] + amount*(.14 if i % 2 else -.12),
                      gain + amount*(.56 if surface else .49), surface)
                for i, gain in enumerate(ANCHOR_GAIN)
            ]
            for i, left in enumerate(corners):
                output.extend(edge(left, corners[(i+1) & 3]))
    assert len(output) == PHASES * 2 * 8
    return bytes(output)


def pack():
    texels = (rgb555(r >> 3, g >> 3, b >> 3)
              for material in (floor, ceiling) for y in range(HEIGHT) for x in range(WIDTH)
              for r, g, b in (material(x, y),))
    return b"".join(struct.pack(">H", word) for word in texels) + lighting()


def wall_pixels():
    for y, base in enumerate(WALL_PROFILE):
        # One 16-pixel panel period. End pixels share the same base color;
        # the recessed bevel is inside each panel and never at a repeat seam.
        strip = bytearray([base] * 16)
        if 17 <= y < 57:
            strip[6:10] = bytes((0x77, 0x4a, 0x29, 0x77))
        yield ENTRANCE[y*8:y*8+8] + (strip * 45)[:WALL_WIDTH-8]


def pack_wall():
    pixels = tuple(wall_pixels())
    tiles = {}
    ids = []
    for y in range(0, WALL_HEIGHT, 8):
        for x in range(0, WALL_WIDTH, 8):
            tile = b"".join(row[x:x+8] for row in pixels[y:y+8])
            ids.append(tiles.setdefault(tile, len(tiles)))
    return b"".join(struct.pack(">H", i) for i in ids) + b"".join(tiles)


def validate_wall(data):
    wall_ids = [value for value, in struct.iter_unpack(">H", data[:90 * 11 * 2])]
    assert data == pack_wall()
    assert 0 not in data[90 * 11 * 2:]
    for y, row in enumerate(wall_pixels()):
        body = row[8:]
        assert body[:16] == body[16:32] and body[0] == body[15], y
        assert all(body[x] == body[x % 16] for x in range(len(body))), y

    arcade_map = (ROOT / "assets/mega-arcade/ARMAP.BIN").read_bytes()
    arcade_ids = [value for value, in struct.iter_unpack(">H", arcade_map)]

    def column(x):
        if x < 180:
            x = max(0, x)
            return {arcade_ids[(x // 16 * 30 + y) * 16 + x % 16] for y in range(30)}
        x = min(89, x - 180)
        return {5400, *(5401 + wall_ids[y * 90 + x] for y in range(11))}

    columns = [column(x) for x in range(-1, 273)]
    peak = max(len(set.union(*columns[x:x + 44])) for x in range(230))
    assert peak + 8 < 1664
    return peak


def images(bank):
    words = struct.iter_unpack(">H", bank[:2 * WIDTH * HEIGHT * 2])
    colors = [tuple(((word >> shift) & 31) * 255 // 31 for shift in (0, 5, 10))
              for word, in words]
    for i in range(2):
        image = Image.new("RGB", (WIDTH, HEIGHT))
        image.putdata(colors[i * WIDTH * HEIGHT:(i + 1) * WIDTH * HEIGHT])
        yield image


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--preview-dir", type=Path)
    args = parser.parse_args()
    bank, wall = pack(), pack_wall()
    validate_wall(wall)
    OUTPUT.write_bytes(bank)
    OUTPUT.with_name("DANCEWAL.BIN").write_bytes(wall)
    if args.preview_dir:
        args.preview_dir.mkdir(parents=True, exist_ok=True)
        for name, image in zip(("floor", "ceiling"), images(bank)):
            image.save(args.preview_dir / f"{name}.png")
        palette = struct.iter_unpack(">H", (ROOT / "assets/mega-arcade/ARPAL.BIN").read_bytes())
        wall_image = Image.frombytes("P", (WALL_WIDTH, WALL_HEIGHT), b"".join(wall_pixels()))
        wall_image.putpalette([((v >> s) & 31) * 255 // 31 for v, in palette for s in (0, 5, 10)])
        wall_image.convert("RGB").save(args.preview_dir / "wall.png")
