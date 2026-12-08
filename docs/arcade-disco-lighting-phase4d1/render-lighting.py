#!/usr/bin/env python3
"""Render the release textures using the production renderer's Gouraud commands."""
import importlib.util
import os
from pathlib import Path

import numpy as np
from PIL import Image

OUT = Path(__file__).resolve().parent
C4 = OUT.parent / "arcade-dj-stage-phase4c"
C42 = OUT.parent / "arcade-dj-stage-door-phase4c2"
spec = importlib.util.spec_from_file_location("installed", C4 / "preview-installed.py")
installed = importlib.util.module_from_spec(spec)
spec.loader.exec_module(installed)
approved, baseline, preview = installed.approved, installed.baseline, installed.preview
ROOT = OUT.parents[1]
ASSETS = ROOT / "assets/arcade-dance-floor"


def gif(path, frames, duration):
    frames[0].save(OUT / path, save_all=True, append_images=frames[1:], duration=duration, loop=0)


def main():
    os.environ["MF_DISCO_PREVIEW"] = "1"
    room, stage = installed.trace_commands()
    world = baseline.read_world()
    raw_wall = (ASSETS / "DJWALL.BIN").read_bytes()
    indices = approved.read_tiles(raw_wall)[approved.read_map(raw_wall)]
    palette = approved.unpack((ROOT / "assets/mega-arcade/ARPAL.BIN").read_bytes())
    wall = palette[indices].transpose(0, 2, 1, 3, 4).reshape(88, 720, 3)
    world.paste(Image.fromarray(approved.expand(wall)), (1440, 80))
    raw = (ASSETS / "ARHYBRID.BIN").read_bytes()
    texture_end = 2*preview.materials.WIDTH*preview.materials.HEIGHT*2
    texture = approved.unpack(raw[:texture_end]).reshape(-1, preview.materials.WIDTH, 3)
    lights = approved.unpack(raw[texture_end:]).astype(int).reshape(-1, 4, 3)-16
    bank = (ASSETS / "DJSTAGE.BIN").read_bytes()

    def frame(camera, tick):
        key = (camera, tick)
        assert camera < 1122 or key in room
        raster = preview.render(world, camera, room[key], texture, lights)
        overlay = installed.stage_overlay(stage[key], camera, bank, texture_end)
        raster.paste(overlay, mask=overlay.getchannel("A"))
        return raster

    middle = [frame(1512, tick) for tick in range(0, 240, 2)]
    stage_frames = [frame(1840, tick) for tick in range(0, 240, 2)]
    for index, title in enumerate(("rainbow-wave", "crossfire", "disco-chase", "color-explosion")):
        segment = middle[index*30:(index+1)*30]
        gif(title + ".gif", segment, 60)
    timing = [30, 30, 40] * 40
    gif("choreography.gif", middle, timing)
    gif("dj-stage.gif", stage_frames, timing)
    # Pan slowly through multiple complete sequences with the production tick
    # cadence represented by the existing trace's four ticks per camera step.
    scrolling = [frame(camera, baseline.tick_at(camera)) for camera in range(1088, 1841, 8)]
    gif("scroll.gif", scrolling, [70] * (len(scrolling)-1) + [930])

    for name, raster in [("rainbow", middle[7]), ("stage", stage_frames[105])]:
        raster.save(OUT / f"{name}.png")
        raster.resize((1280, 960), Image.Resampling.NEAREST).save(OUT / f"{name}-4x.png")
    older = Image.open(C42 / "colored.png").convert("RGB")
    current = stage_frames[68]  # tick 136, matching the approved Phase 4C.2 still
    wall_bounds = (0, 79, 320, 164)
    assert current.crop(wall_bounds).tobytes() == older.crop(wall_bounds).tobytes()
    approved.stacked_sheet(OUT / "comparison.png", [
        ("Phase 4C.2 · same camera and tick", older),
        ("Phase 4D.1 · lighting only", current),
    ], zoom=2)
    print("PASS production traces, 240-tick sequence, and pixel-exact stage/rear wall band")


if __name__ == "__main__":
    main()
