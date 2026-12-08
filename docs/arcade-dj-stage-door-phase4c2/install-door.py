#!/usr/bin/env python3
"""Trace only the approved doorway and build NBG1 tiles and review frames."""
import argparse
from hashlib import sha256
import importlib.util
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parent
PREVIOUS = OUT.parent / "arcade-dj-stage-phase4c1"
spec = importlib.util.spec_from_file_location("previous_door", PREVIOUS / "enlarge-door.py")
previous = importlib.util.module_from_spec(spec)
spec.loader.exec_module(previous)
approved, baseline, preview = previous.approved, previous.baseline, previous.preview
installed = previous.installed
ASSETS, ROOT = previous.ASSETS, previous.ROOT
NEW_BOUNDS = (265, 101, 317, 164)
C1_BOUNDS = previous.FOOTPRINT
SOURCE_SIZE = (1448, 1086)
SOURCE_CROP = (1172, 456, 1437, 776)
# Trace the exterior of the approved bevel, the jambs and the stair threshold.
OUTLINE = ((11, 65), (57, 13), (200, 13), (254, 64), (255, 305),
           (236, 309), (94, 309), (68, 301), (48, 296), (12, 289))


def extract(path):
    source = Image.open(path).convert("RGB")
    assert source.size == SOURCE_SIZE
    door = source.crop(SOURCE_CROP)
    mask = Image.new("L", door.size)
    ImageDraw.Draw(mask).polygon(OUTLINE, fill=255)
    door.putalpha(mask)
    return door.crop(mask.getbbox())


def repack(art, palette):
    installed_wall = previous.wall_indices(previous.ORIGINAL.read_bytes())
    base = (ASSETS / "DANCEWAL.BIN").read_bytes()
    bare = previous.wall_indices(base)
    edited = installed_wall.copy()
    # Reset the original door and the later doorway footprint to the wall
    # material before applying the new traced silhouette.
    old_area = previous.box(C1_BOUNDS)
    edited[old_area] = bare[old_area]
    x0, y0, x1, y1 = NEW_BOUNDS
    rgba = np.asarray(art.resize((x1-x0, y1-y0), Image.Resampling.LANCZOS))
    mask = rgba[..., 3] >= 128
    indices = approved.quantize(approved.rgb5(rgba[..., :3]), palette[1:])+1
    target = edited[previous.box(NEW_BOUNDS)]
    target[mask] = indices[mask]

    # Reuse one near-identical jamb segment; leave the lamp and treads intact.
    cells = approved.tile_view(edited)
    cells[7, 83] = cells[6, 83]
    changed = np.ones(edited.shape, dtype=bool)
    changed[old_area] = False
    changed[previous.box(NEW_BOUNDS)] = False
    assert np.array_equal(edited[changed], installed_wall[changed])
    assert np.array_equal(edited[:20], installed_wall[:20])

    patterns = [tile.tobytes() for tile in approved.read_tiles(base)]
    index = {tile: i for i, tile in enumerate(patterns)}
    names = np.zeros((11, 90), dtype=">u2")
    for y, row in enumerate(approved.tile_view(edited)):
        for x, tile in enumerate(row):
            key = tile.tobytes()
            if key not in index:
                index[key] = len(patterns)
                patterns.append(key)
            names[y, x] = index[key]
    payload = names.tobytes() + b"".join(patterns)
    assert np.array_equal(edited, previous.wall_indices(payload))
    return payload


def verify_region(before, after, camera, bounds):
    changed = np.any(np.asarray(before) != np.asarray(after), axis=2)
    for left, top, right, bottom in bounds:
        x0 = min(320, left+1840-camera)
        x1 = min(320, right+1840-camera)
        changed[top:bottom, x0:x1] = False
    assert not changed.any()


def make_previews(after, c1_path, palette):
    c1 = c1_path.read_bytes()
    assert sha256(c1).hexdigest() == "ceb00fe574299d1bf007e7db792088ef8169737189b7445a7d9646fcc222c070"
    rooms, stages = installed.trace_commands()
    world = baseline.read_world()
    raw = (ASSETS / "ARHYBRID.BIN").read_bytes()
    texture_end = 2*preview.materials.WIDTH*preview.materials.HEIGHT*2
    texture = approved.unpack(raw[:texture_end]).reshape(-1, preview.materials.WIDTH, 3)
    lights = approved.unpack(raw[texture_end:]).astype(int).reshape(-1, 4, 3)-16
    bank = (ASSETS / "DJSTAGE.BIN").read_bytes()
    scenes = []
    for payload in (previous.ORIGINAL.read_bytes(), c1, after):
        scene = world.copy()
        wall = previous.wall_indices(payload)
        scene.paste(Image.fromarray(approved.expand(palette[wall])), (1440, 80))
        scenes.append(scene)

    def render(scene, camera, tables):
        key = camera, baseline.tick_at(camera)
        frame = preview.render(scene, camera, rooms[key], texture, tables)
        sprites = installed.stage_overlay(stages[key], camera, bank, texture_end)
        frame.paste(sprites, mask=sprites.getchannel("A"))
        return frame

    frames = []
    for camera in range(1088, 1841, 8):
        reference, before, current = [render(scene, camera, lights) for scene in scenes]
        verify_region(reference, current, camera, (C1_BOUNDS, NEW_BOUNDS))
        verify_region(before, current, camera, (C1_BOUNDS, NEW_BOUNDS))
        frames.append(current)
    assert reference.tobytes() == Image.open(previous.PHASE_C / "installed-colored.png").tobytes()
    assert before.tobytes() == Image.open(PREVIOUS / "after-clean.png").tobytes()
    # Compare the upper horizontal bands directly in both lighting passes.
    neutral = render(scenes[2], 1840, np.zeros_like(lights))
    neutral_c = render(scenes[0], 1840, np.zeros_like(lights))
    trim = (0, 79, 320, 101)
    assert current.crop(trim).tobytes() == reference.crop(trim).tobytes()
    assert neutral.crop(trim).tobytes() == neutral_c.crop(trim).tobytes()
    verify_region(neutral_c, neutral, 1840, (C1_BOUNDS, NEW_BOUNDS))
    buck = previous.buck_pose()
    with_buck = current.copy()
    with_buck.paste(buck, (251, 98), buck.getchannel("A"))
    for name, image in (("before", before), ("clean", neutral), ("colored", current), ("buck", with_buck)):
        image.save(OUT / f"{name}.png")
        if name != "before":
            image.resize((1280, 960), Image.Resampling.NEAREST).save(OUT / f"{name}-4x.png")
    approved.stacked_sheet(OUT / "comparison.png", [
        ("Phase 4C.1 · before", before), ("Phase 4C.2 · new artwork", current),
        ("Phase 4C · approved room", reference), ("Phase 4C.2 · Buck scale", with_buck),
    ], zoom=2)
    frames[0].save(OUT / "approach.gif", save_all=True, append_images=frames[1:],
                   duration=[60]*(len(frames)-1)+[1100], loop=0)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("art", type=Path)
    parser.add_argument("--phase-4c1-wall", type=Path)
    args = parser.parse_args()
    palette = approved.unpack((ROOT / "assets/mega-arcade/ARPAL.BIN").read_bytes())
    payload = repack(extract(args.art), palette)
    (ASSETS / "DJWALL.BIN").write_bytes(payload)
    names = approved.read_map(payload)
    tiles = len(approved.read_tiles(payload))
    report = {
        "source_sha256": sha256(args.art.read_bytes()).hexdigest(),
        "wall_sha256": sha256(payload).hexdigest(),
        "wall_bytes": len(payload),
        "tile_count": tiles,
        "unique_added_tiles": tiles-28,
        "footprint_native": NEW_BOUNDS,
        **approved.cache_usage(names),
    }
    (OUT / "resources.json").write_text(json.dumps(report, indent=2)+"\n")
    print(json.dumps(report), flush=True)
    if args.phase_4c1_wall:
        make_previews(payload, args.phase_4c1_wall, palette)
        print("PASS 95 frames against Phase 4C and 4C.1; upper neon trim exact", flush=True)


if __name__ == "__main__":
    main()
