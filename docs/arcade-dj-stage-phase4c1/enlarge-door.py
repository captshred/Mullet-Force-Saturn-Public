#!/usr/bin/env python3
"""Repack the Phase 4C door footprint and render native before/after views."""
import argparse
from hashlib import sha256
import importlib.util
import json
from pathlib import Path
import sys

import numpy as np
from PIL import Image

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
PHASE_C = OUT.parent / "arcade-dj-stage-phase4c"
spec = importlib.util.spec_from_file_location("installed", PHASE_C / "preview-installed.py")
installed = importlib.util.module_from_spec(spec)
sys.modules[spec.name] = installed
spec.loader.exec_module(installed)
approved = installed.approved
baseline = installed.baseline
preview = baseline.preview
ASSETS = ROOT / "assets/arcade-dance-floor"
ORIGINAL = OUT.parent / "arcade-dj-stage-phase4b/B/wall-map-tiles.bin"
ORIGIN = (399, -81)  # Far-right raster X +399, Y -81 gives x/y in the wall map.
FOOTPRINT = (265, 83, 313, 164)


def box(bounds):
    x0, y0, x1, y1 = bounds
    dx, dy = ORIGIN
    return slice(y0+dy, y1+dy), slice(x0+dx, x1+dx)


def wall_indices(data):
    ids = approved.read_map(data)
    return approved.read_tiles(data)[ids].transpose(0, 2, 1, 3).reshape(88, 720)


def repack(original, palette):
    wall = wall_indices(original)
    base = (ASSETS / "DANCEWAL.BIN").read_bytes()
    bare = wall_indices(base)
    x0, y0, x1, y1 = FOOTPRINT
    # Use only the approved entrance. Its bottom few pixels include a tapered
    # reflection, so sample the straight jamb and treads through raster Y159.
    donor = wall[box((270, 117, 304, 160))]
    art = Image.fromarray(approved.expand(palette[donor]))
    art = art.resize((x1-x0, y1-y0), Image.Resampling.BICUBIC)
    scaled = approved.quantize(approved.rgb5(np.asarray(art)), palette[1:])+1
    # Reuse the dark vertical frame tiles through the shaft. Interior treads
    # and amber light remain individually sampled from the original opening.
    for jamb in (slice(0, 8), slice(40, 48)):
        sample = scaled[22:30, jamb].copy()
        for start in range(6, 78, 8):
            scaled[start:start+8, jamb] = sample
    mask = np.ones(scaled.shape, dtype=bool)
    # Trace the existing cropped upper-left chamfer in its new proportions.
    for row, inset in enumerate((8, 6, 5, 4, 3, 2, 1, 1)):
        mask[row, :inset] = False
    edited = wall.copy()
    target = edited[box(FOOTPRINT)]
    target[:] = np.where(mask, scaled, bare[box(FOOTPRINT)])
    # One nearly identical dark recess cell shares its neighboring pattern.
    cells = approved.tile_view(edited)
    cells[3, 85] = cells[4, 84]
    changed = edited != wall
    assert np.count_nonzero(changed) == np.count_nonzero(changed[box(FOOTPRINT)])

    tiles = [tile.tobytes() for tile in approved.read_tiles(base)]
    ids = {tile: index for index, tile in enumerate(tiles)}
    names = np.zeros((11, 90), dtype=">u2")
    for y, row in enumerate(approved.tile_view(edited)):
        for x, tile in enumerate(row):
            key = tile.tobytes()
            if key not in ids:
                ids[key] = len(tiles)
                tiles.append(key)
            names[y, x] = ids[key]
    data = names.tobytes() + b"".join(tiles)
    assert np.array_equal(wall_indices(data), edited)
    return data


def buck_pose():
    """The committed, native-size 88-pixel Buck idle pose."""
    image = Image.new("RGBA", (80, 88))
    for name, x, y in (("GB0.TGA", 21, 0), ("GB1.TGA", 9, 20), ("GB2.TGA", 0, 76)):
        piece = Image.open(ROOT / "assets/gallery" / name)
        rgb = approved.expand(approved.rgb5(np.asarray(piece.convert("RGB"))))
        alpha = np.where(np.asarray(piece) == 0, 0, 255).astype("u1")
        image.alpha_composite(Image.fromarray(np.dstack([rgb, alpha])), (x, y))
    return image


def make_previews(before_wall, after_wall, palette, screenshot):
    rooms, stages = installed.trace_commands()
    world = baseline.read_world()
    raw = (ASSETS / "ARHYBRID.BIN").read_bytes()
    texel_bytes = 2*preview.materials.WIDTH*preview.materials.HEIGHT*2
    texture = approved.unpack(raw[:texel_bytes]).reshape(-1, preview.materials.WIDTH, 3)
    lights = approved.unpack(raw[texel_bytes:]).astype(int).reshape(-1, 4, 3)-16
    bank = (ASSETS / "DJSTAGE.BIN").read_bytes()
    worlds = []
    for data in (before_wall, after_wall):
        scene = world.copy()
        scene.paste(Image.fromarray(approved.expand(palette[wall_indices(data)])), (1440, 80))
        worlds.append(scene)

    y0, y1 = FOOTPRINT[1], FOOTPRINT[3]
    frames = []
    comparisons = None
    for camera in range(1088, 1841, 8):
        key = camera, baseline.tick_at(camera)
        overlay = installed.stage_overlay(stages[key], camera, bank, texel_bytes)
        pair = [preview.render(scene, camera, rooms[key], texture, lights) for scene in worlds]
        for image in pair:
            image.paste(overlay, mask=overlay.getchannel("A"))
        changed = np.any(np.asarray(pair[0]) != np.asarray(pair[1]), axis=2)
        x0 = min(320, FOOTPRINT[0]+1840-camera)
        x1 = min(320, FOOTPRINT[2]+1840-camera)
        assert np.count_nonzero(changed) == np.count_nonzero(changed[y0:y1, x0:x1])
        frames.append(pair[1])
        if camera == 1840:
            comparisons = pair
    before, after = comparisons
    assert before.tobytes() == Image.open(PHASE_C / "installed-colored.png").tobytes()
    buck = buck_pose()
    for name, scene in zip(("before", "after"), comparisons):
        scene.save(OUT / f"{name}-clean.png")
        character = scene.copy()
        character.paste(buck, (185, 104), buck.getchannel("A"))
        character.save(OUT / f"{name}-buck.png")
        character.resize((1280, 960), Image.Resampling.NEAREST).save(OUT / f"{name}-buck-4x.png")
        scene.resize((1280, 960), Image.Resampling.NEAREST).save(OUT / f"{name}-clean-4x.png")
    approved.stacked_sheet(OUT / "comparison.png", [
        ("Phase 4C", Image.open(OUT / "before-buck.png")),
        ("Phase 4C.1", Image.open(OUT / "after-buck.png")),
        ("Phase 4C · clean", before),
        ("Phase 4C.1 · clean", after),
    ], zoom=2)
    frames[0].save(OUT / "approach.gif", save_all=True, append_images=frames[1:],
                   duration=[60]*(len(frames)-1)+[1100], loop=0)
    if screenshot:
        actual = Image.open(screenshot).convert("RGB")
        reference = actual.copy()
        x0, y0, x1, y1 = FOOTPRINT
        x_scale, y_scale = actual.width/320, actual.height/240
        bounds = tuple(round(value*scale) for value, scale in
                       zip(FOOTPRINT, (x_scale, y_scale, x_scale, y_scale)))
        patch = after.crop(FOOTPRINT).resize((bounds[2]-bounds[0], bounds[3]-bounds[1]), Image.Resampling.NEAREST)
        delta = np.any(np.asarray(before.crop(FOOTPRINT)) != np.asarray(after.crop(FOOTPRINT)), axis=2)
        alpha = Image.fromarray(delta.astype("u1")*255).resize(patch.size, Image.Resampling.NEAREST)
        reference.paste(patch, bounds[:2], alpha)
        approved.stacked_sheet(OUT / "yabause-comparison.png",
                               [("Owner capture · Phase 4C", actual),
                                ("Owner capture with proposed doorway composited", reference)],
                               panel_size=actual.size)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--yabause", type=Path, help="optional owner screenshot for the comparison composite")
    parser.add_argument("--assets-only", action="store_true")
    args = parser.parse_args()
    palette = approved.unpack((ROOT / "assets/mega-arcade/ARPAL.BIN").read_bytes())
    before = ORIGINAL.read_bytes()
    after = repack(before, palette)
    (ASSETS / "DJWALL.BIN").write_bytes(after)
    count = len(approved.read_tiles(after))
    report = {
        "sha256": sha256(after).hexdigest(),
        "wall_bytes": len(after),
        "tile_count": count,
        "unique_added_tiles": count-28,
        "footprint_native": FOOTPRINT,
        **approved.cache_usage(approved.read_map(after)),
    }
    (OUT / "resources.json").write_text(json.dumps(report, indent=2)+"\n")
    print(json.dumps(report), flush=True)
    if not args.assets_only:
        make_previews(before, after, palette, args.yabause)


if __name__ == "__main__":
    main()
