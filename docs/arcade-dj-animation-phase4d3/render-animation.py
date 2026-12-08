#!/usr/bin/env python3
"""Render the DJ animation layers from production VDP1 commands."""
from collections import defaultdict
import csv
import importlib.util
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

import numpy as np
from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
BASE = OUT.parent / "arcade-disco-lighting-phase4d1"
spec = importlib.util.spec_from_file_location("lighting_preview", BASE / "render-lighting.py")
lighting = importlib.util.module_from_spec(spec)
spec.loader.exec_module(lighting)
approved, baseline, preview, installed = lighting.approved, lighting.baseline, lighting.preview, lighting.installed
ASSETS = ROOT / "assets/arcade-dance-floor"
CLOSE = (91, 117, 238, 174)


def trace():
    room, scenery, effects = defaultdict(list), defaultdict(list), defaultdict(list)
    with TemporaryDirectory(prefix="saturn-disco-trace-") as work:
        main_path = Path(work) / "room.csv"
        effects_path = Path(work) / "effects.csv"
        subprocess.run(
            [sys.executable, "tools/test-arcade-enemy-bank.py", "--hybrid"], cwd=ROOT,
            env=dict(os.environ, MF_HYBRID_PREVIEW_CSV=str(main_path), MF_DJ_STAGE_PREVIEW="1",
                     MF_DISCO_PREVIEW="1", MF_DISCO_BALL_PREVIEW_CSV=str(effects_path)), check=True,
        )
        with main_path.open() as file:
            for row in csv.reader(file):
                camera, tick, *command = map(int, row)
                stream = scenery if command[0] == 2 and command[-1] == -1 else room
                stream[camera, tick].append(command)
        with effects_path.open() as file:
            for row in csv.reader(file):
                camera, tick, *command = map(int, row)
                effects[camera, tick].append(command)
    return room, scenery, effects


def draw_effects(raster, commands, shine, lights, option):
    for depth, control, color, ax, ay, bx, by, cx, cy, dx, dy in commands:
        if depth==708:
            if option=="A":
                continue
            # Lip is an opaque rectangle in both production stage projections.
            # Apply the actual immutable light table to the decoded base pixels.
            assert ax==dx and bx==cx
            a,b=ax+160,bx+160
            x0,x1=max(0,a),min(320,b+1)
            if x0<x1:
                bounds=(x0,ay+120,x1,cy+121)
                pixels=approved.rgb5(np.asarray(raster.crop(bounds))).astype(int)
                table=lights[color-(0x7f9f8//8)]
                shift=np.rint(table[0]+(np.arange(x0,x1)-a)[:,None]*(table[1]-table[0])/max(1,b-a))
                raster.paste(Image.fromarray(approved.expand(np.clip(pixels+shift,0,31))),bounds[:2])
        elif control == 4:
            rgb = tuple(int(channel*255//31) for channel in
                        ((color >> shift)&31 for shift in (0,5,10)))
            ImageDraw.Draw(raster).polygon(
                [(x+160, y+120) for x, y in ((ax,ay),(bx,by),(cx,cy),(dx,dy))], fill=rgb,
            )
        else:
            assert control == 2
            sprite = shine.resize((bx-ax+1, cy-ay+1), Image.Resampling.NEAREST)
            raster.paste(sprite, (ax+160, ay+120), sprite.getchannel("A"))
    return raster


def gif(name, frames, durations):
    frames[0].save(OUT / name, save_all=True, append_images=frames[1:], duration=durations, loop=0)


def main():
    room, scenery, effects = trace()
    world = baseline.read_world()
    raw = (ASSETS / "DJWALL.BIN").read_bytes()
    indices = approved.read_tiles(raw)[approved.read_map(raw)]
    palette = approved.unpack((ROOT / "assets/mega-arcade/ARPAL.BIN").read_bytes())
    wall = palette[indices].transpose(0, 2, 1, 3, 4).reshape(88, 720, 3)
    world.paste(Image.fromarray(approved.expand(wall)), (1440, 80))
    raw = (ASSETS / "ARHYBRID.BIN").read_bytes()
    material_end = 2*preview.materials.WIDTH*preview.materials.HEIGHT*2
    material = approved.unpack(raw[:material_end]).reshape(-1, preview.materials.WIDTH, 3)
    lights = approved.unpack(raw[material_end:]).astype(int).reshape(-1, 4, 3)-16
    bank = (ASSETS / "DJSTAGE.BIN").read_bytes()
    sparkle = (ASSETS / "DJSHINE.BIN").read_bytes()
    shine_rgb = approved.expand(approved.unpack(sparkle)).reshape(8, 8, 3)
    shine_alpha = (np.frombuffer(sparkle, dtype=">u2").reshape(8, 8) != 0).astype("u1")*255
    shine = Image.fromarray(np.dstack((shine_rgb, shine_alpha)))

    def base(camera, tick):
        raster = preview.render(world, camera, room[camera,tick], material, lights)
        overlay = installed.stage_overlay(scenery[camera,tick], camera, bank, material_end)
        raster.paste(overlay, mask=overlay.getchannel("A"))
        return raster

    stationary = [(base(1840, tick), effects[1840,tick]) for tick in range(0, 240, 2)]
    pan = [(base(camera, baseline.tick_at(camera)), effects[camera,baseline.tick_at(camera)])
           for camera in range(1088, 1841, 8)]
    timing = [30,30,40]*40
    panels = []
    for option in ("A","B"):
        frames = [draw_effects(image.copy(), commands, shine, lights, option) for image, commands in stationary]
        gif(f"{option}-stationary.gif", frames, timing)
        close = [image.crop(CLOSE) for image in frames]
        gif(f"{option}-native-detail.gif", close, timing)
        gif(f"{option}-closeup-4x.gif",
                     [img.resize((img.width*4,img.height*4), Image.Resampling.NEAREST) for img in close],
                     timing)
        scroll = [draw_effects(image.copy(), commands, shine, lights, option) for image, commands in pan]
        gif(f"{option}-scroll.gif", scroll, [70]*(len(scroll)-1)+[930])
        panels.append((f"Candidate {option}", frames[62]))
    approved.stacked_sheet(OUT / "comparison.png", panels, columns=2, zoom=2)
    print("PASS production room commands, staged texture decode and isolated A/B effect layers")


if __name__ == "__main__":
    main()
