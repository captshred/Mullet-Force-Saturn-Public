#!/usr/bin/env python3
"""Render isolated placement experiments with the existing Saturn host mocks."""
import argparse
import csv
import importlib.util
import json
import os
from collections import defaultdict
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

import numpy as np
from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
ASSETS = ROOT / "assets/arcade-dance-floor"
SHIFTS = {"A": 160, "B": 192, "C": 240}
START, END, LIMIT = 1440, 2160, 1840
SCROLL = list(range(1120, LIMIT + 1, 8)) + list(range(LIMIT - 8, 1120, -8))
STILL = 74


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[name] = module
    spec.loader.exec_module(module)
    return module


animation = load("animation4d3", OUT.parent / "arcade-dj-animation-phase4d3/render-animation.py")
art, baseline = animation.approved, animation.baseline


def relocated_source(shift):
    source = subprocess.check_output(
        ["git", "show", "5a48e91a5acca6672610247c94e2a7ae8d648155:src/arcade_hybrid.c"],
        cwd=ROOT, text=True,
    )
    # Shift the world operands only. Projection, clipping, sorting, tick and room
    # code remain the production implementation.
    anchors = (1890, 2103, 1967, 2043, 1955, 2058, 1985, 2024, 1845, 1925, 2005, 1993, 1680)
    return re.sub(r"\b(" + "|".join(map(str, anchors)) + r")\b",
                  lambda m: str(int(m[0]) - shift), source)


def trace(shift, source=None):
    with TemporaryDirectory(prefix="phase4e-") as folder:
        scratch = Path(folder)
        (scratch / "assets").symlink_to(ROOT / "assets", target_is_directory=True)
        for name in ("src", "tests", "tests/arcade_bank", "tools"):
            (scratch / name).mkdir()
        for path in (ROOT / "src").iterdir():
            if path.name != "arcade_hybrid.c":
                (scratch / "src" / path.name).symlink_to(path)
        (scratch / "tests/enemy_banks").symlink_to(ROOT / "tests/enemy_banks", target_is_directory=True)
        shutil.copy(ROOT / "tools/test-arcade-enemy-bank.py", scratch / "tools")
        (scratch / "src/arcade_hybrid.c").write_text(relocated_source(shift) if source is None else source)
        test = (ROOT / "tests/arcade_bank/lifecycle.c").read_text()
        test = test.replace("int main(void)", (OUT / "trace.c").read_text() + "\nint main(void)")
        hook = "assert(MF_SHARED_BYTES+mf_enemy_bank_bytes()==449280);"
        assert test.count(hook) == 1
        test = test.replace(hook, hook + f"\n        relocated_preview({shift});\n        return 0;")
        (scratch / "tests/arcade_bank/lifecycle.c").write_text(test)
        path = scratch / "commands.csv"
        result = subprocess.run([sys.executable, "tools/test-arcade-enemy-bank.py", "--hybrid"],
                                cwd=scratch, check=True, text=True, stdout=subprocess.PIPE,
                                env=dict(os.environ, MF_RELOCATION_TRACE=str(path)))
        frames = defaultdict(list)
        with path.open() as stream:
            for row in csv.reader(stream):
                camera, tick, *command = map(int, row)
                frames[camera, tick].append(command)
        return frames, dict((key, int(value)) for key, value in
                            (field.split("=") for field in result.stdout.split()))


def check_cache(payload):
    # Serve the candidate in a scratch working directory using the real cache fixture.
    build = ROOT / "build"
    with TemporaryDirectory(prefix="phase4e-cache-") as folder:
        scratch = Path(folder)
        (scratch / "assets/arcade-dance-floor").mkdir(parents=True)
        (scratch / "assets/arcade-dance-floor/DJWALL.BIN").write_bytes(payload)
        for asset in (ROOT / "assets").iterdir():
            if asset.name != "arcade-dance-floor":
                (scratch / "assets" / asset.name).symlink_to(asset)
        source = (ROOT / "tests/intersection/cache.c").read_text()
        source = re.sub(r"assert\(arcade_pins==1320 && arcade_far_pins==\d+(?: && sequential==8)?\);",
                        "assert(arcade_pins<=MF_INTERSECTION_CACHE_TILES);", source)
        unit = scratch / "cache.c"
        unit.write_text(source)
        info = (build / "build-info.h").read_text()
        for flag in ("MF_EUGENE_COMBAT", "MF_ROXIE_COMBAT"):
            info = info.replace(f"#define {flag} 1\n", f"#define {flag} 0\n")
        (scratch / "build-info.h").write_text(info)
        exe = scratch / "cache"
        subprocess.run(["cc", "-std=c99", "-fsanitize=undefined", "-fno-sanitize-recover=all",
                        "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
                        "-DMF_ARCADE_HYBRID=1", "-DMF_MEGA_ARCADE=1",
                        "-include", str(scratch / "build-info.h"),
                        "-I" + str(scratch), "-I" + str(ROOT / "src"), "-I" + str(build),
                        "-I" + str(ROOT / "tests/parallax_mock"), str(unit), "-o", str(exe)],
                       cwd=scratch, check=True)
        result = subprocess.check_output([str(exe)], cwd=scratch, text=True)
        match = re.search(r"DJ wall streamed.*: (\d+) pinned peak, (\d+) far-right, (\d+) sequential", result)
        assert match
        return dict(zip(("streamed_pin_peak", "streamed_far_right_pins", "sequential_upload_peak"),
                        map(int, match.groups())))


def native_end(commands, shift):
    # Relink only the modified hybrid translation unit with the exact objects
    # of the verified link-only build. Candidate binaries stay temporary.
    build = ROOT / "build"
    with TemporaryDirectory(prefix="phase4e-native-") as folder:
        scratch = Path(folder)
        source, obj, elf, linkmap = (scratch / name for name in
                                    ("arcade_hybrid.c", "arcade_hybrid.o", "game.elf", "game.map"))
        source.write_text(relocated_source(shift))
        replacements = {"arcade_hybrid.c": source, "arcade_hybrid.o": obj,
                        "game.elf": elf, "game.map": linkmap}
        compile_cmd, link_cmd = commands
        for command in (compile_cmd + ["-iquote", str(build)], link_cmd):
            subprocess.run([str(replacements.get(arg, arg)) for arg in command], cwd=build, check=True)
        address = re.search(r"0x([0-9a-f]+)\s+__bend = \.", linkmap.read_text())
        assert address
        return int(address[1], 16)


def gif(path, frames, durations):
    frames[0].save(path, save_all=True, append_images=frames[1:], duration=durations, loop=0)


def decode(payload):
    return art.read_tiles(payload)[art.read_map(payload)].transpose(0, 2, 1, 3).reshape(88, 720)


def wall_variant(shift, installed, clean, base_payload):
    # x=2104 is in the unpainted gap between the right rig and the stairwell.
    border = 2104 - START
    stage = (installed != clean)
    stage[:, border:] = False
    changed = np.roll(stage, -shift, axis=1)
    assert not changed[:, border:].any()
    wall = installed.copy()
    wall[stage] = clean[stage]
    wall[changed] = np.roll(installed, -shift, axis=1)[changed]
    assert np.array_equal(wall[~(stage | changed)], installed[~(stage | changed)])
    assert np.array_equal(wall[:, border:], installed[:, border:])
    assert np.array_equal(wall[changed], installed[stage])
    # Keep the ordinary wall dictionary intact. Intern every moved tile by index bytes.
    patterns = [tile.tobytes() for tile in art.read_tiles(base_payload)]
    ids = {tile: i for i, tile in enumerate(patterns)}
    names = np.empty((11, 90), dtype=">u2")
    for y, row in enumerate(art.tile_view(wall)):
        for x, tile in enumerate(row):
            key = tile.tobytes()
            if key not in ids:
                ids[key] = len(patterns)
                patterns.append(key)
            names[y, x] = ids[key]
    payload = names.tobytes() + b"".join(patterns)
    assert np.array_equal(decode(payload), wall)
    assert len(patterns) <= len(art.read_tiles((ASSETS / "DJWALL.BIN").read_bytes()))
    return payload


def diagram():
    image = Image.new("RGB", (890, 270), "#151925")
    draw = ImageDraw.Draw(image)
    heading = ImageFont.truetype("DejaVuSans.ttf", 16)
    font = ImageFont.truetype("DejaVuSans.ttf", 12)

    def x(world):
        return 80 + world - START

    draw.text((80, 12), "MEGA ARCADE  /  rear wall and camera range", fill="white", font=heading)
    draw.rectangle((x(START), 66, x(END), 175), fill="#252d49")
    draw.rectangle((x(2105), 66, x(2157), 175), fill="#6f364e")
    draw.text((x(END), 41), "Stairwell X2105–2156", fill="white", font=font, anchor="ra")
    draw.text((x(START), 41), "Dance-floor entrance X1440", fill="white", font=font)
    draw.line((x(1800), 59, x(1800), 179), fill="#75829b")
    for row, (name, shift) in enumerate(dict(Original=0, **SHIFTS).items()):
        y = 72 + row*25
        a, b = 1890-shift, 2103-shift
        draw.rectangle((x(a), y, x(b), y+18), fill="#415280" if not shift else "#755184")
        draw.text((x(a)+6, y+1), f"{name}  X{a}–{b}", fill="white", font=font)
    draw.text((x(1800), 183), "Room midpoint X1800", fill="#bbc6db", font=font, anchor="ma")
    draw.text((x(END), 183), "Room boundary X2160", fill="#bbc6db", font=font, anchor="ra")
    draw.line((x(START)-23, 220, x(LIMIT), 220), fill="#61cdf0", width=2)
    draw.line((x(LIMIT), 215, x(LIMIT), 225), fill="#61cdf0", width=2)
    draw.text((x(LIMIT)+10, 213), "Camera cap X1840", fill="#61cdf0", font=font)
    draw.text((80, 238), "Camera left edge enters before X1440  /  one pixel per world X", fill="white", font=font)
    image.save(OUT / "world-coordinate-diagram.png")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--native-log", type=Path, help="verbose output from the Phase 4E link-only build")
    args = parser.parse_args()
    commands = []
    if args.native_log:
        for line in args.native_log.read_text().splitlines():
            if "gcc-8.2.0" in line and (line.endswith(" -o arcade_hybrid.o") or line.endswith(" -o game.elf")):
                commands.append(shlex.split(line))
        assert len(commands) == 2
    native_commands = commands
    original_payload = subprocess.check_output(
        ["git", "show", "5a48e91a5acca6672610247c94e2a7ae8d648155:assets/arcade-dance-floor/DJWALL.BIN"],
        cwd=ROOT,
    )
    base_payload = (ASSETS / "DANCEWAL.BIN").read_bytes()
    original_wall, clean = decode(original_payload), decode(base_payload)
    palette = art.unpack((ROOT / "assets/mega-arcade/ARPAL.BIN").read_bytes())
    raw = (ASSETS / "ARHYBRID.BIN").read_bytes()
    width = animation.preview.materials.WIDTH
    material_end = 2*width*animation.preview.materials.HEIGHT*2
    material = art.unpack(raw[:material_end]).reshape(-1, width, 3)
    lights = art.unpack(raw[material_end:]).astype(int).reshape(-1, 4, 3)-16
    scenery = (ASSETS / "DJSTAGE.BIN").read_bytes()
    sparkle = (ASSETS / "DJSHINE.BIN").read_bytes()
    shine = Image.fromarray(np.dstack((art.expand(art.unpack(sparkle)).reshape(8, 8, 3),
                           (np.frombuffer(sparkle, ">u2").reshape(8, 8) != 0).astype("u1")*255)))

    original, commands = trace(0)
    report = {"baseline": dict(tiles=len(art.read_tiles(original_payload)),
                                wall_bytes=len(original_payload), commands=commands,
                                **check_cache(original_payload),
                                **art.cache_usage(art.read_map(original_payload)))}
    if native_commands:
        report["baseline"]["high_wram_headroom"] = 0x060c0000 - native_end(native_commands, 0)
    panels = []
    for name, shift in SHIFTS.items():
        frames, commands = trace(shift)
        center = LIMIT-shift
        payload = wall_variant(shift, original_wall, clean, base_payload)
        report[name] = dict(shift=shift, stage=[1890-shift, 2103-shift], camera=center,
                            tiles=len(art.read_tiles(payload)), wall_bytes=len(payload), commands=commands,
                            **art.cache_usage(art.read_map(payload)))
        report[name].update(check_cache(payload))
        if native_commands:
            report[name]["high_wram_headroom"] = 0x060c0000 - native_end(native_commands, shift)
        world = baseline.read_world()
        wall = Image.fromarray(art.expand(palette[decode(payload)]))
        world.paste(wall, (START, 80))

        def parts(camera, tick):
            frame = frames[camera, tick]
            room = [c[1:-1] for c in frame if c[0] >= 710]
            stage = [c[1:-1] for c in frame if 706 <= c[0] <= 709]
            effects = [[c[0], c[1], c[-1], *c[4:12]] for c in frame if c[0] <= 705 or c[0] == 708]
            return room, stage, effects

        def render(camera, tick):
            room, stage, effects = parts(camera, tick)
            raster = animation.preview.render(world, camera, room, material, lights)
            layer = animation.installed.stage_overlay(stage, camera+shift, scenery, material_end)
            raster.paste(layer, mask=layer.getchannel("A"))
            return animation.draw_effects(raster, effects, shine, lights, "B")

        for camera in range(1120, LIMIT+1):
            assert [c for c in frames[camera, STILL] if c[0] >= 710] == [
                c for c in original[camera, STILL] if c[0] >= 710]
            assert [c for c in frames[camera, STILL] if c[0] < 710] == [
                c for c in original[camera+shift, STILL] if c[0] < 710]
        for tick in range(0, 240, 4):
            assert [c for c in frames[center, tick] if c[0] < 710] == [
                c for c in original[LIMIT, tick] if c[0] < 710]
        assert report[name]["lookahead_peak"] <= 1664

        native = render(center, STILL)
        native.save(OUT / f"{name}-native.png")
        panels.append((f"{name}  /  {shift} px left", native))
        native.crop((43, 44, 270, 173)).resize((908, 516), Image.Resampling.NEAREST).save(
            OUT / f"{name}-detail-4x.png")
        far = render(LIMIT, STILL)
        far.save(OUT / f"{name}-far-right.png")

        panorama = Image.new("RGB", (720, 240))
        for wx in range(START, END):
            camera = min(LIMIT, max(1120, wx-159))
            frame = render(camera, STILL)
            sx = wx-camera
            panorama.paste(frame.crop((sx, 0, sx+1, 240)), (wx-START, 0))
        panorama.save(OUT / f"{name}-panorama.png")

        scroll = [render(camera, index*4%240) for index, camera in enumerate(SCROLL)]
        timing = [70, 60, 70]
        gif(OUT / f"{name}-scroll.gif", scroll, timing*60)
        moves = [render(center, tick) for tick in range(0, 240, 4)]
        gif(OUT / f"{name}-lighting.gif", moves, timing*20)

    art.stacked_sheet(OUT / "comparison.png", panels, columns=3, zoom=1)
    diagram()
    (OUT / "resources.json").write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
