#!/usr/bin/env python3
"""Draw offline reference views from the actual hybrid host command stream."""
import argparse
from collections import defaultdict
import csv
from importlib import import_module
import os
from pathlib import Path
import subprocess
import tempfile

import numpy as np
from PIL import Image, ImageDraw

materials = import_module("pack-arcade-dance-floor")
ROOT = materials.ROOT
STOPS = ((1088, "Restrooms / unchanged Image 2"), (1280, "Threshold at X1440"),
         (1512, "Inside the Dance Floor"), (1840, "Far end / future stage area"))


def background():
    painted = Image.open(ROOT / "art/mega-arcade-phase2a/saturn-panorama.png").convert("RGB")
    palette = np.frombuffer((ROOT / "assets/mega-arcade/ARPAL.BIN").read_bytes(), dtype=">u2")
    wall = materials.OUTPUT.with_name("DANCEWAL.BIN").read_bytes()
    materials.validate_wall(wall)
    ids = np.frombuffer(wall[:1980], dtype=">u2").reshape(11, 90)
    tiles = np.frombuffer(wall[1980:], dtype="u1").reshape(-1, 8, 8)
    indices = tiles[ids].transpose(0, 2, 1, 3).reshape(88, 720)
    rgb = (channels(palette[indices].astype(">u2").tobytes()) * 255 // 31).reshape(88, 720, 3)
    world = Image.new("RGB", (2160, 240), tuple(channels(palette.astype(">u2").tobytes())[151] * 255 // 31))
    world.paste(painted)
    world.paste(Image.fromarray(rgb.astype("u1")), (1440, 80))
    return world


def channels(bank):
    words = np.frombuffer(bank, dtype=">u2").astype(np.int32)
    return np.stack([(words >> s) & 31 for s in (0, 5, 10)], axis=1)


def render(world, camera, commands, texture, lights):
    # Approximate VDP1 with one affine sample per output pixel per scanline.
    # The trace gives hardware commands, but this is not Saturn raster output.
    pixels = np.zeros((240, 320, 3), dtype=np.uint8)
    pixels[1:, 1:] = np.asarray(world.crop((camera, 0, camera+319, 239)))
    if camera % 128:
        pixels[1:, 0] = np.asarray(world.crop((camera-1, 0, camera, 239)))[:, 0]
    clip = (0, 0, 319, 239)
    for cmd, source, size, ax, ay, bx, by, cx, cy, dx, dy, table in commands:
        if cmd == 8:
            clip = ax, ay, cx, cy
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
            span = max(1, x1-x0)
            # Approximate native Gouraud interpolation and additive RGB555.
            light = lights[table]
            shift = np.rint(light[0] + (x-x0)[:, None] * (light[1]-light[0]) / span).astype(int)
            texels = texture[first+round(v*(rows-1)), u]
            pixels[y, x] = np.clip(texels + shift, 0, 31) * 255 // 31
    return Image.fromarray(pixels)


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
                camera, tick, *command = map(int, row)
                traces[camera, tick].append(tuple(command))
    bank = materials.OUTPUT.read_bytes()
    texture_size = 2 * materials.WIDTH * materials.HEIGHT * 2
    texels = channels(bank[:texture_size]).reshape(-1, materials.WIDTH, 3)
    lights = channels(bank[texture_size:]).reshape(-1, 4, 3) - 16
    world = background()

    def scroll_view(camera):
        tick = (camera-1088)//2 % (materials.PHASES * materials.LIGHT_TICK_DIVISOR)
        return render(world, camera, traces[camera, tick], texels, lights)

    def station_view(tick):
        return render(world, 1512, traces[1512, tick], texels, lights)

    sheet = Image.new("RGB", (640, 808), "#11131a")
    draw = ImageDraw.Draw(sheet)
    draw.text((8, 7), "Dance Floor Phase 3B - software approximation", fill="white")
    stops = [*((scroll_view(c), title) for c, title in STOPS),
             (station_view(24), "Stationary camera / tick 24"),
             (station_view(72), "Stationary camera / tick 72")]
    for index, (image, title) in enumerate(stops):
        x, y = index % 2 * 320, 24 + index // 2 * 260
        sheet.paste(image, (x, y))
        draw.text((x+8, y+242), title, fill="white")
    sheet.save(output / "transition.png")

    frames = []
    for camera in [*range(1088, 1840, 16), 1840]:
        frame = scroll_view(camera)
        preserved = max(0, min(320, 1441-camera))
        if preserved:
            assert frame.crop((0, 0, preserved, 240)).tobytes() == render(
                world, camera, (), texels, lights).crop((0, 0, preserved, 240)).tobytes()
        frames.append(frame)
    frames[0].save(output / "scroll.gif", save_all=True, append_images=frames[1:],
                   duration=80, loop=0)

    stationary = [station_view(tick) for tick in range(0, 240, 6)]
    assert len({image.tobytes() for image in stationary}) > 20
    stationary[0].save(output / "lighting.gif", save_all=True,
                       append_images=stationary[1:], duration=100, loop=0)


if __name__ == "__main__":
    main()
