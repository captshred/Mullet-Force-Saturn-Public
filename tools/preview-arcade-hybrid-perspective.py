#!/usr/bin/env python3
"""Draw offline reference views from the actual hybrid host command stream."""
import argparse
from collections import defaultdict
import csv
from importlib import import_module
import os
from pathlib import Path
import struct
import subprocess
import tempfile

import numpy as np
from PIL import Image, ImageDraw

materials = import_module("pack-arcade-hybrid-image2")
ROOT = materials.ROOT
BASE = "6c01fd155cc2f365434c334f41627e84b4f53f7e"
STOPS = ((392, "Approach"), (456, "Opening pillar"), (632, "Cabinets and tables"),
         (888, "High Scores and staff door"), (1056, "Restrooms"),
         (1280, "Dance Party entrance"), (1840, "Far end"))


def background():
    painted = Image.open(ROOT / "art/mega-arcade-phase2a/saturn-panorama.png").convert("RGB")
    palette = struct.unpack(">256H", (ROOT / "assets/mega-arcade/ARPAL.BIN").read_bytes())
    world = Image.new("RGB", (2160, 240))
    world.paste(painted)
    draw = ImageDraw.Draw(world)
    for row in range(30):
        index = 151 if row < 10 or row >= 20 else 74 if row in (10, 19) else 138
        color = tuple(((palette[index] >> s) & 31) * 255 // 31 for s in (0, 5, 10))
        draw.rectangle((1440, row * 8, 2159, row * 8 + 7), fill=color)
    return world


def colors(bank, width):
    words = np.frombuffer(bank, dtype=">u2").astype(np.int32)
    return np.stack([((words >> s) & 31) * 255 // 31 for s in (0, 5, 10)], axis=1).reshape(-1, width, 3)


def phase2a(camera):
    """Reference implementation of the preserved Phase 2A command geometry."""
    center = camera + 159
    for ceiling in range(2):
        def edge(row, x):
            depth = 8-row if ceiling else row
            den = 256-12*depth
            screen_y = 79-79*20*depth//den if ceiling else 164+76*20*depth//den
            scale = 192*4096//den
            return int(x*scale/4096), screen_y-120
        for row in range(0, 8, 2):
            _, yt = edge(row, 0)
            _, yb = edge(row+2, 0)
            limit = (896 if yb+119<=24 else 950 if yb+119<=40 else
                     1048 if yb+119<=56 else 1192) if ceiling else (1112 if yt+120<209 else 724)
            left = max(0, limit-camera+1)
            if left>319:
                continue
            yield (8, 0, 0, left, 0, 0, 0, 319, 239, 0, 0)
            for page in range(-1, 4):
                x = 720 + page*480-center
                a, _ = edge(row, x)
                b, _ = edge(row, x+480)
                c, _ = edge(row+2, x+480)
                d, _ = edge(row+2, x)
                yield (2 | (16 if page%2 else 0), (ceiling*32+row*4)*40, 0x1408,
                       a, yt, b-1, yt, c-1, yb-1, d, yb-1)


def render(world, camera, commands, texture, diagnostic=False):
    # Approximate VDP1 with one affine sample per output pixel per scanline.
    # The trace gives hardware commands, but this is not Saturn raster output.
    pixels = np.zeros((240, 320, 3), dtype=np.uint8)
    pixels[1:, 1:] = np.asarray(world.crop((camera, 0, camera+319, 239)))
    if camera % 128:
        pixels[1:, 0] = np.asarray(world.crop((camera-1, 0, camera, 239)))[:, 0]
    clip = (0, 0, 319, 239)
    outlines = []
    for cmd, source, size, ax, ay, bx, by, cx, cy, dx, dy in commands:
        if cmd == 8:
            clip = ax, ay, cx, cy
            if (ay, cy)!=(0, 239) or ax:
                outlines.append(clip)
            continue
        # VDP1 local coordinates in this SGL setup are centered.
        top, bottom = ay+120, cy+120
        width, rows = texture.shape[1], size & 255
        first = source*4//width
        for y in range(max(top, clip[1]), min(bottom, clip[3])+1):
            v = (y-top)/max(1, bottom-top)
            x0 = round(ax+(dx-ax)*v)+160
            x1 = round(bx+(cx-bx)*v)+160
            x = np.arange(max(x0, clip[0]), min(x1, clip[2])+1)
            u = (x-x0)*(width-1)//max(1, x1-x0)
            if cmd & 16:
                u = width-1-u
            pixels[y, x] = texture[first+round(v*(rows-1)), u]
    image = Image.fromarray(pixels)
    if diagnostic:
        draw = ImageDraw.Draw(image)
        draw.line((0, 122, 319, 122), fill="#83e7ff")
        for edge in outlines:
            draw.rectangle(edge, outline="#fdaf57")
        draw.text((4, 222), "Gold: projection clips   Blue: shared horizon", fill="white")
    return image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    output = parser.parse_args().output
    output.mkdir(parents=True, exist_ok=True)
    traces = defaultdict(list)
    with tempfile.TemporaryDirectory(prefix="arcade-preview-") as work:
        trace = Path(work) / "commands.csv"
        env = dict(os.environ, MF_HYBRID_PREVIEW_CSV=str(trace))
        subprocess.run(["python3", "tools/test-arcade-enemy-bank.py", "--hybrid"],
                       cwd=ROOT, env=env, check=True)
        with trace.open() as file:
            for row in csv.reader(file):
                camera, *command = map(int, row)
                traces[camera].append(tuple(command))
    new = colors(materials.OUTPUT.read_bytes(), materials.WIDTH)
    old = colors(subprocess.check_output(["git", "show", f"{BASE}:assets/arcade-hybrid-image2/ARHYBRID.BIN"],
                                        cwd=ROOT), 160)
    world = background()
    sheet = Image.new("RGB", (960, 26+260*len(STOPS)), "#11131a")
    draw = ImageDraw.Draw(sheet)
    for x, title in enumerate(("Approved flat / hybrid off", "Phase 2A projection", "Phase 2B projection")):
        draw.text((x*320+8, 7), title, fill="white")
    for index, (camera, title) in enumerate(STOPS):
        y = 26+260*index
        for x, (commands, texture) in enumerate((((), new), (phase2a(camera), old), (traces[camera], new))):
            sheet.paste(render(world, camera, commands, texture), (x*320, y))
        draw.text((8, y+242), f"Camera X{camera}   {title}", fill="white")
    sheet.save(output / "comparison.png")
    render(world, 888, traces[888], new, diagnostic=True).save(output / "aperture.png")
    frames = []
    for camera in [*range(392, 1840, 16), 1840]:
        frame = render(world, camera, traces[camera], new)
        preserved = max(0, min(320, 721-camera))
        if preserved:
            assert frame.crop((0, 0, preserved, 240)).tobytes() == render(
                world, camera, (), new).crop((0, 0, preserved, 240)).tobytes()
        frames.append(frame)
    frames[0].save(output / "scroll.gif", save_all=True, append_images=frames[1:], duration=80, loop=0)


if __name__ == "__main__":
    main()
