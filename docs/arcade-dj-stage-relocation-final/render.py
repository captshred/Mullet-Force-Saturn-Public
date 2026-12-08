#!/usr/bin/env python3
"""Render installed DJ scenery from the actual production C commands and assets."""
import json
from pathlib import Path
import re
import runpy
import subprocess

import numpy as np
from PIL import Image

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
review = runpy.run_path(str(OUT.parent / "arcade-dj-stage-relocation-phase4e/render.py"))
animation, art, baseline = (review[key] for key in ("animation", "art", "baseline"))
SHIFT, CENTER, STILL = 150, 1690, 74
BASE_SHA = "5a48e91a5acca6672610247c94e2a7ae8d648155"
ASSETS = ROOT / "assets/arcade-dance-floor"


def original(path):
    return subprocess.check_output(["git", "show", f"{BASE_SHA}:{path}"], cwd=ROOT)


def main():
    before_payload = original("assets/arcade-dance-floor/DJWALL.BIN")
    payload = (ASSETS / "DJWALL.BIN").read_bytes()
    before, base_peaks = review["trace"](0, original("src/arcade_hybrid.c").decode())
    moved, peaks = review["trace"](SHIFT, (ROOT / "src/arcade_hybrid.c").read_text())

    # At each real camera the room must match. Compare scenic commands with the
    # old projection exactly 150 pixels ahead, including clipping and source IDs.
    for camera in range(1120, 1841):
        assert [c for c in moved[camera, STILL] if c[0] >= 710] == [
            c for c in before[camera, STILL] if c[0] >= 710]
        assert [c for c in moved[camera, STILL] if c[0] < 710] == [
            c for c in before[camera+SHIFT, STILL] if c[0] < 710]
    for tick in range(0, 240, 4):
        assert [c for c in moved[CENTER, tick] if c[0] < 710] == [
            c for c in before[1840, tick] if c[0] < 710]

    palette = art.unpack((ROOT / "assets/mega-arcade/ARPAL.BIN").read_bytes())
    raw = (ASSETS / "ARHYBRID.BIN").read_bytes()
    width = animation.preview.materials.WIDTH
    split = 2*width*animation.preview.materials.HEIGHT*2
    material = art.unpack(raw[:split]).reshape(-1, width, 3)
    lights = art.unpack(raw[split:]).astype(int).reshape(-1, 4, 3)-16
    scenery = (ASSETS / "DJSTAGE.BIN").read_bytes()
    sparkle = (ASSETS / "DJSHINE.BIN").read_bytes()
    shine = Image.fromarray(np.dstack((art.expand(art.unpack(sparkle)).reshape(8, 8, 3),
                           (np.frombuffer(sparkle, ">u2").reshape(8, 8) != 0).astype("u1")*255)))

    def make_world(wall):
        world = baseline.read_world()
        world.paste(Image.fromarray(art.expand(palette[review["decode"](wall)])), (1440, 80))
        return world

    old_world, new_world = make_world(before_payload), make_world(payload)

    def render(camera, tick, previous=False):
        frame = (before if previous else moved)[camera, tick]
        room = [c[1:-1] for c in frame if c[0] >= 710]
        stage = [c[1:-1] for c in frame if 706 <= c[0] <= 709]
        effects = [[c[0], c[1], c[-1], *c[4:12]] for c in frame if c[0] <= 705 or c[0] == 708]
        image = animation.preview.render(old_world if previous else new_world, camera, room, material, lights)
        layer = animation.installed.stage_overlay(stage, camera if previous else camera+SHIFT, scenery, split)
        image.paste(layer, mask=layer.getchannel("A"))
        return animation.draw_effects(image, effects, shine, lights, "B")

    still = render(CENTER, STILL)
    still.save(OUT / "native.png")
    still.resize((1280, 960), Image.Resampling.NEAREST).save(OUT / "native-4x.png")
    right = render(1840, STILL)
    old_right = render(1840, STILL, previous=True)
    diff = np.any(np.asarray(right) != np.asarray(old_right), axis=2)
    # Old VDP1 decking could cover the threshold at Y160 and below.
    assert not diff[100:160, 265:].any()
    right.save(OUT / "far-right.png")

    timing = [70, 60, 70]
    scroll = [render(camera, index*4%240) for index, camera in enumerate(review["SCROLL"])]
    review["gif"](OUT / "scroll.gif", scroll, timing*60)
    review["gif"](OUT / "lighting.gif", [render(CENTER, tick) for tick in range(0, 240, 4)], timing*20)
    art.stacked_sheet(OUT / "comparison.png",
                      [("Before / camera X1768", render(1768, STILL, previous=True)),
                       ("Final / camera X1768", render(1768, STILL)),
                       ("Before / camera X1840", render(1840, STILL, previous=True)),
                       ("Final / camera X1840", right)], columns=2, zoom=2)
    linked = (ROOT / "build/game.map").read_text()
    address = int(re.search(r"0x([0-9a-f]+)\s+__bend = \.", linked)[1], 16)
    stats = dict(shift=SHIFT, wall_tiles=len(art.read_tiles(payload)), wall_bytes=len(payload),
                 baseline_commands=base_peaks, commands=peaks, high_wram_headroom=0x060c0000-address,
                 **art.cache_usage(art.read_map(payload)), **review["check_cache"](payload))
    (OUT / "resources.json").write_text(json.dumps(stats, indent=2) + "\n")


if __name__ == "__main__":
    main()
