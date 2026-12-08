#!/usr/bin/env python3
"""Render the installed assets using the production C command trace."""
from collections import defaultdict
import csv
import importlib.util
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

import numpy as np
from PIL import Image

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
REVIEW = OUT.parent / "arcade-dj-stage-phase4b"
spec = importlib.util.spec_from_file_location("phase4b", REVIEW / "convert-stage.py")
approved = importlib.util.module_from_spec(spec)
sys.modules[spec.name] = approved
spec.loader.exec_module(approved)
baseline = approved.baseline
preview = baseline.preview
STAGE = ROOT / "build/cd/COMBAT"


def trace_commands():
    room, stage = defaultdict(list), defaultdict(list)
    with TemporaryDirectory(prefix="installed-dj-stage-") as work:
        trace = Path(work) / "stage.csv"
        subprocess.run([sys.executable, "tools/test-arcade-enemy-bank.py", "--hybrid"],
                       cwd=ROOT, env=dict(os.environ, MF_HYBRID_PREVIEW_CSV=str(trace),
                                          MF_DJ_STAGE_PREVIEW="1"), check=True)
        with trace.open() as file:
            for row in csv.reader(file):
                camera, tick, *command = map(int, row)
                stream = stage if command[0] == 2 and command[-1] == -1 else room
                stream[camera, tick].append(command)
    return room, stage


def stage_overlay(commands, camera, bank, texel_bytes):
    panel = np.zeros((240, 320, 4), dtype="u1")
    expected = approved.stage_quads(camera)
    for command in commands:
        _, source, size, ax, ay, bx, by, cx, cy, dx, dy, _ = command
        assert ay == by and cy == dy
        first = source * 8 - texel_bytes
        name = {0: "deck", 896: "lip", 2304: "equipment", 3456: "ball"}[first]
        left, right, top = ax+160, bx+161, ay+120
        back_left, back_right, bottom = dx+160, cx+161, cy+121
        assert expected[name] == ((left, right, top), (back_left, back_right, bottom))
        width, height = (size >> 8)*8, size & 255
        raw = bank[first:first+width*height*2]
        rgb = approved.expand(approved.unpack(raw)).reshape(height, width, 3)
        alpha = np.frombuffer(raw, dtype=">u2").reshape(height, width) != 0
        for y in range(top, bottom):
            v = (y-top)/(bottom-top)
            a = round(left+(back_left-left)*v)
            b = round(right+(back_right-right)*v)
            xs = np.arange(max(a, 0), min(b, 320))
            u = (xs-a)*width//max(1, b-a)
            row = min(height-1, int(v*height))
            opaque = alpha[row, u]
            panel[y, xs[opaque], :3] = rgb[row, u[opaque]]
            panel[y, xs[opaque], 3] = 255
    assert not panel[172:, :, 3].any()
    return Image.fromarray(panel)


def main():
    room, stage = trace_commands()
    world = baseline.read_world()
    wall = (STAGE / "DJWALL.BIN").read_bytes()
    indices = approved.read_tiles(wall)[approved.read_map(wall)]
    palette = approved.unpack((STAGE / "ARPAL.BIN").read_bytes())
    wall_pixels = palette[indices].transpose(0, 2, 1, 3, 4).reshape(88, 720, 3)
    world.paste(Image.fromarray(approved.expand(wall_pixels)), (1440, 80))

    hybrid = (STAGE / "ARHYBRID.BIN").read_bytes()
    texel_bytes = 2*preview.materials.WIDTH*preview.materials.HEIGHT*2
    texels = approved.unpack(hybrid[:texel_bytes]).reshape(-1, preview.materials.WIDTH, 3)
    lights = approved.unpack(hybrid[texel_bytes:]).astype(int).reshape(-1, 4, 3)-16
    stage_bank = (STAGE / "DJSTAGE.BIN").read_bytes()

    def frame(camera, colors):
        key = camera, baseline.tick_at(camera)
        image = preview.render(world, camera, room[key], texels, colors)
        overlay = stage_overlay(stage[key], camera, stage_bank, texel_bytes)
        image.paste(overlay, mask=overlay.getchannel("A"))
        return image

    for name, colors in [("neutral", np.zeros_like(lights)), ("colored", lights)]:
        image = frame(1840, colors)
        image.save(OUT / f"installed-{name}.png")
        image.resize((1280, 960), Image.Resampling.NEAREST).save(OUT / f"installed-{name}-4x.png")
        expected = Image.open(REVIEW / "B" / f"{name}.png").convert("RGB")
        assert image.tobytes() == expected.tobytes(), f"Installed {name} differs from Candidate B"
    frames = [frame(camera, lights) for camera in range(1088, 1841, 8)]
    frames[0].save(OUT / "installed-approach.gif", save_all=True, append_images=frames[1:],
                   duration=[60]*(len(frames)-1)+[1100], loop=0)
    approved.stacked_sheet(
        OUT / "candidate-comparison.png",
        [("Phase 4B · Candidate B", Image.open(REVIEW / "B/colored.png")),
         ("Phase 4C · Production trace", frames[-1])],
        zoom=2,
    )
    print("PASS all traced stage quads match approved geometry; both native stills match Candidate B pixel for pixel")


if __name__ == "__main__":
    main()
