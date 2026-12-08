#!/usr/bin/env python3
"""Reproduce the Phase 4A reference images from the baseline command fixture."""
from collections import defaultdict
import csv
from importlib import import_module
import os
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

import numpy as np
from PIL import Image, ImageDraw, ImageFont

OUTPUT = Path(__file__).resolve().parent
ROOT = OUTPUT.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
preview = import_module("preview-arcade-dance-floor")
validator = import_module("validate-mega-arcade")

START, END, LIMIT = 1440, 2160, 1840
SIZE = (320, 240)
SCALE = 3
FONT = "DejaVuSans.ttf"
PANEL = "#111722"
INK = "#f2f5fb"
CYAN = "#73e8f4"
AMBER = "#ffd17b"
PINK = "#ffa2d7"


def read_world():
    world = preview.background()
    # Decode the exact entrance tiles for the lead-in frames as the game does.
    assets = ROOT / "assets/mega-arcade"
    header = (ROOT / "src/mega_arcade_data.h").read_text()
    tree = [tuple(map(int, pair)) for pair in re.findall(r"\{(-?\d+),(-?\d+)\}", header)]
    pack = (assets / "ARPACK.BIN").read_bytes()
    offsets = np.frombuffer((assets / "AROFF.BIN").read_bytes(), dtype=">u4")
    raw = b"".join(validator.decode_block(pack[a:b], tree) for a, b in zip(offsets, offsets[1:]))
    tiles = np.frombuffer(raw, dtype="u1").reshape(-1, 8, 8)
    ids = np.frombuffer((assets / "ARMAP.BIN").read_bytes(), dtype=">u2")
    ids = ids.reshape(-1, 30, 16).transpose(1, 0, 2).reshape(30, -1)[:, :180]
    indices = tiles[ids].transpose(0, 2, 1, 3).reshape(240, START)
    palette = preview.channels((assets / "ARPAL.BIN").read_bytes())
    world.paste(Image.fromarray((palette[indices] * 255 // 31).astype("u1")))
    return world


def read_commands():
    traces = defaultdict(list)
    with TemporaryDirectory(prefix="dj-stage-reference-") as scratch:
        path = Path(scratch) / "commands.csv"
        subprocess.run(
            [sys.executable, "tools/test-arcade-enemy-bank.py", "--hybrid"],
            cwd=ROOT, env=dict(os.environ, MF_HYBRID_PREVIEW_CSV=str(path)), check=True,
        )
        with path.open() as source:
            for row in csv.reader(source):
                camera, tick, *command = map(int, row)
                traces[camera, tick].append(command)
    return traces


def tick_at(camera):
    period = preview.materials.PHASES * preview.materials.LIGHT_TICK_DIVISOR
    return (camera - 1088) // 2 % period


def sheet(view, title, subtitle, height):
    page = Image.new("RGB", (1008, height), PANEL)
    page.paste(view.resize((960, 720), Image.Resampling.NEAREST), (24, 100))
    draw = ImageDraw.Draw(page, "RGBA")
    text(draw, (24, 18), title, 31)
    text(draw, (25, 62), subtitle, 17)
    return page, draw


def text(draw, position, label, size=16, fill=INK, anchor=None):
    draw.text(position, label, fill=fill, font=ImageFont.truetype(FONT, size), anchor=anchor)


def point(x, y):
    return 24 + x * SCALE, 100 + y * SCALE


def line(draw, points, color, width=2):
    draw.line([point(*p) for p in points], fill=color, width=width)


def geometry(view, commands):
    page, draw = sheet(view, "Far-right geometry",
                       "Camera X1840  /  default 8 strips  /  world X along the rear wall", 905)
    draw.rectangle((*point(0, 0), *point(320, 240)), fill=(8, 12, 24, 150))
    for ctrl, _, _, ax, ay, bx, by, cx, cy, dx, dy, _ in commands:
        if ctrl != 2:
            continue
        quad = [(x + 160, y + 120) for x, y in [(ax, ay), (bx, by), (cx, cy), (dx, dy)]]
        draw.line([point(*p) for p in quad + quad[:1]], fill=(115, 232, 244, 135), width=2)
    # Mask the part of quad outlines beyond the renderer's 320-pixel clip.
    draw.rectangle((0, 97, 23, 820), fill=PANEL)
    draw.rectangle((984, 97, 1007, 820), fill=PANEL)
    for y, label, color in [
        (79, "Y79   Ceiling / wall", CYAN), (122, "Y122   Horizon", PINK),
        (164, "Y164   Wall / floor", CYAN), (172, "Y172   Rear feet limit", AMBER),
        (229, "Y229   Front feet limit", AMBER),
    ]:
        if color == CYAN:
            line(draw, [(0, y), (320, y)], color, 3)
        else:
            for x in range(0, 320, 8):
                line(draw, [(x, y), (x + 4, y)], color)
        x_label = 131 if y == 172 else 5
        x0, y0 = point(x_label, y)
        draw.rectangle((x0, y0-23, x0+211, y0-2), fill=PANEL)
        text(draw, (x0+7, y0-24), label, fill=color)
    for world_x in [1840, 1920, 2000, 2080, 2134, 2160]:
        x = world_x - LIMIT + 1
        if world_x == END:
            x = 320
        line(draw, [(x, 240), (x, 243)], CYAN)
        text(draw, point(x, 248), f"X{world_x}", fill=CYAN,
             anchor="rt" if world_x in (2134, END) else "mt")
    line(draw, [(155, 122), (165, 122)], PINK, 3)
    line(draw, [(160, 117), (160, 127)], PINK, 3)
    text(draw, (24, 871), "Cyan mesh  VDP1 command edges     |     Amber  gameplay bounds     |     X2160  exclusive edge")
    page.save(OUTPUT / "geometry-reference.png")


def composition(view):
    page, draw = sheet(view, "DJ stage placement study",
                       "Far-right viewport  /  placeholders on baseline projection", 985)
    draw.rectangle((*point(0, 0), *point(320, 240)), fill=(8, 12, 24, 70))
    # Wall artwork is positioned on the NBG1 plane with its +1 raster offset.
    def wall(x, y):
        return (x - LIMIT + 1, y)

    # Project platform width at baseline depth rows 0 and 2, at camera X1840.
    center = LIMIT + 159

    def floor(x, row, rise=0):
        depth = 704 - 57 * row
        scale = 2560 * 704 // depth
        return (160 + int((x - center) * scale / 4096), 122 + 42 * 704 // depth - rise)

    def poly(vertices, color):
        draw.polygon([point(*p) for p in vertices], fill=(*color, 155),
                     outline=(*color, 255), width=3)

    def box(x1, y1, x2, y2, color):
        poly([(x1, y1), (x2, y1), (x2, y2), (x1, y2)], color)

    def marker(x, y, n, color):
        sx, sy = point(x, y)
        draw.ellipse((sx-12, sy-12, sx+12, sy+12), fill=PANEL, outline=color, width=2)
        text(draw, (sx, sy), str(n), 13, color, "mm")

    left, right = 1896, 2112
    gold, blue, pink = (255, 209, 123), (115, 232, 244), (255, 162, 215)
    top = [floor(left, 0, 9), floor(right, 0, 9), floor(right, 2, 9), floor(left, 2, 9)]
    poly(top, gold)
    poly([top[3], top[2], floor(right, 2), floor(left, 2)], (210, 135, 76))
    line(draw, [top[3], top[2]], INK, 4)
    marker(150, 167, 1, AMBER)
    for x in (1912, 2064):
        sx, _ = wall(x, 0)
        box(sx, 110, sx+30, 155, blue)
        box(sx+6, 117, sx+24, 130, (73, 121, 161))
        box(sx+6, 135, sx+24, 148, (73, 121, 161))
    booth_left, _ = wall(1960, 0)
    box(booth_left, 133, booth_left+88, 157, blue)
    for offset, width in ((8, 22), (38, 12), (59, 22)):
        box(booth_left+offset, 130, booth_left+offset+width, 136, (109, 159, 216))
    marker(booth_left+44, 151, 3, CYAN)
    sign_x, _ = wall(1952, 0)
    box(sign_x, 93, sign_x+104, 114, pink)
    text(draw, point(sign_x+52, 104), "DANCE PARTY", 24, INK, "mm")
    marker(sign_x+105, 93, 4, PINK)
    line(draw, [(160, 57), (160, 71)], INK, 2)
    x, y = point(160, 77)
    draw.ellipse((x-20, y-20, x+20, y+20), fill=(234, 242, 255, 170), outline=INK, width=3)
    marker(172, 75, 5, INK)
    for x in (90, 230):
        box(x-7, 79, x+7, 85, pink)
        poly([(x-4, 85), (x+4, 85), (x+18, 118), (x-18, 118)], (188, 112, 188))
    marker(230, 75, 6, PINK)
    marker(*wall(1915, 108), 2, CYAN)
    exit_x, _ = wall(2120, 0)
    box(exit_x, 105, exit_x+32, 163, (189, 198, 211))
    for step in range(4):
        line(draw, [(exit_x+4+3*step, 153-6*step), (exit_x+28-3*step, 153-6*step)], INK)
    marker(exit_x+16, 115, 7, INK)
    for y in (172, 229):
        line(draw, [(26 if y == 172 else 0, y), (294, y)], CYAN)
    text(draw, point(159, 202), "KEEP THE Y172–229 FEET BAND CLEAR", 21, CYAN, "mm")
    labels = [
        ("Raised deck + chrome front lip", AMBER), ("Paired speaker stacks", CYAN),
        ("DJ booth, two decks and mixer", CYAN), ("Rear-wall neon sign", PINK),
        ("Suspended mirrored ball", INK), ("Decorative fixtures and light cones", PINK),
        ("Future stairwell aperture", INK),
    ]
    for index, (label, color) in enumerate(labels):
        x = 24 + index % 2 * 490
        y = 844 + index // 2 * 32
        text(draw, (x, y), f"{index+1}  {label}", 17, color)
    page.save(OUTPUT / "stage-composition.png")


def main():
    traces = read_commands()
    world = read_world()
    data = preview.materials.OUTPUT.read_bytes()
    texel_bytes = 2 * preview.materials.WIDTH * preview.materials.HEIGHT * 2
    texels = preview.channels(data[:texel_bytes]).reshape(-1, preview.materials.WIDTH, 3)
    lights = preview.channels(data[texel_bytes:]).reshape(-1, 4, 3) - 16
    neutral = np.zeros_like(lights)
    assert not lights[:80].any()  # Baseline floor is neutral even on the colored pass.

    def frame(camera, tables):
        return preview.render(world, camera, traces[camera, tick_at(camera)], texels, tables)

    right = frame(LIMIT, neutral)
    right.save(OUTPUT / "far-right-neutral.png")
    right.resize((1280, 960), Image.Resampling.NEAREST).save(OUTPUT / "far-right-neutral-4x.png")
    color = frame(LIMIT, lights)
    assert color.crop((0, 164, 320, 240)).tobytes() == right.crop((0, 164, 320, 240)).tobytes()
    assert color.tobytes() != right.tobytes()
    color.save(OUTPUT / "far-right-colored.png")

    # Each world column uses the nearest recorded centered camera. Clamp at
    # the far right to preserve the full width of the last native viewport.
    panorama = Image.new("RGB", (END-START, SIZE[1]))
    strip_camera = None
    for world_x in range(START, END):
        camera = min(LIMIT, 1088 + 8 * round((world_x - 159 - 1088) / 8))
        if camera != strip_camera:
            strip = frame(camera, neutral)
            strip_camera = camera
        x = world_x - camera + 1
        if x == SIZE[0]:
            # NBG1's raster offset makes world X2159 end at raster X320.
            # Preserve the sampled floor and ceiling and restore its wall column.
            column = strip.crop((319, 0, 320, 240))
            column.paste(world.crop((world_x, 79, world_x+1, 163)), (0, 80))
        else:
            column = strip.crop((x, 0, x+1, 240))
        panorama.paste(column, (world_x - START, 0))
    panorama.save(OUTPUT / "dance-floor-panorama.png")

    frames = [frame(camera, lights) for camera in range(1088, LIMIT+1, 8)]
    frames[0].save(OUTPUT / "approach-scroll.gif", save_all=True, append_images=frames[1:],
                   duration=[60]*(len(frames)-1)+[1100], loop=0)
    geometry(right, traces[LIMIT, tick_at(LIMIT)])
    composition(right)


if __name__ == "__main__":
    main()
