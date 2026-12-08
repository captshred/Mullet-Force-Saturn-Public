#!/usr/bin/env python3
"""Extract the supplied DJ booth master and render candidate Saturn payloads."""
import argparse
import hashlib
from dataclasses import dataclass
import importlib.util
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
spec = importlib.util.spec_from_file_location("phase4a", OUT.parent / "arcade-dj-stage-phase4a/render-references.py")
baseline = importlib.util.module_from_spec(spec)
spec.loader.exec_module(baseline)
preview = baseline.preview

CAMERA_LIMIT = 1840
WALL_START = 1440
WALL_MAP_BYTES = 1980
BASE_WALL_TILES = 28
COLORS = (2, 3, 1)
BACKGROUND = "#151925"
OPTIONS = {
    "A": ("Maximum quality", ("rgb", ((192, 8), (192, 9), (104, 12), (32, 35)))),
    "B": ("Mixed", ("rgb", ((88, 5), (88, 8), (72, 8), (24, 27)))),
    "C": ("Compact", ("lut", ((64, 5), (80, 8), (64, 8), (16, 18)))),
}

# Coordinates are in a proportional 933 × 700 tracing view of the supplied master.
# The converter maps them back into the 1448 × 1086 source before sampling.
SCENERY = {
    "left-rig": [(294, 129), (431, 129), (438, 166), (435, 195), (423, 201), (322, 199),
                 (322, 406), (293, 408), (297, 195), (289, 168)],
    "right-rig": [(720, 129), (855, 129), (856, 165), (845, 193), (818, 202), (723, 197),
                  (716, 173)],
    "left-stack": [(342, 199), (428, 198), (435, 206), (434, 244), (443, 249),
                   (442, 409), (328, 409), (328, 249), (342, 242)],
    "right-stack": [(727, 199), (814, 199), (820, 208), (817, 243), (824, 250),
                    (822, 409), (709, 409), (709, 249), (721, 242)],
    "sign": [(440, 181), (552, 168), (686, 156), (700, 162), (703, 247), (708, 265),
             (708, 296), (642, 296), (537, 310), (449, 295), (441, 285)],
    "booth-front": [(439, 346), (451, 342), (697, 342), (715, 347), (713, 413), (438, 413)],
    "stairwell": [(834, 259), (855, 237), (932, 237), (932, 422), (890, 420),
                  (834, 409)],
}
SURFACES = {
    # PIL QUAD ordering is upper left, lower left, lower right, upper right.
    "deck": [(306, 408), (253, 426), (891, 426), (833, 408)],
    "lip": [(253, 426), (253, 457), (889, 457), (891, 426)],
    "equipment": [(469, 317), (439, 347), (712, 347), (679, 317)],
}
DETAILS = {
    "equalizer": (524, 360, 631, 407),
    "left-fixtures": (291, 143, 437, 200),
    "right-fixtures": (716, 143, 855, 200),
    "speaker-trim": (328, 245, 443, 410),
}
BALL = [(571, 57), (586, 58), (587, 89), (602, 97), (617, 116), (622, 136),
        (615, 156), (598, 172), (575, 178), (553, 173), (538, 159), (530, 138),
        (534, 116), (548, 99), (566, 90), (571, 82)]


def rgb5(rgb):
    return np.rint(rgb.astype(float) * 31 / 255).astype("u1")


def expand(channels):
    return (channels.astype("u2") * 255 // 31).astype("u1")


def words(colors):
    r, g, b = colors.astype("u2").transpose(2, 0, 1) if colors.ndim == 3 else colors.astype("u2").T
    return 0x8000 | r | (g << 5) | (b << 10)


def unpack(data):
    return preview.channels(data).astype("u1")


def quantize(rgb, palette):
    # Match at RGB555 precision. Chunking keeps the distance array small.
    pixels, inverse = np.unique(rgb.reshape(-1, 3), axis=0, return_inverse=True)
    match = []
    for start in range(0, len(pixels), 512):
        distance = pixels[start:start+512, None].astype("i4") - palette[None, :]
        match.extend(((distance ** 2) @ COLORS).argmin(axis=1))
    return np.asarray(match, dtype="u1")[inverse].reshape(rgb.shape[:-1])


def adaptive(rgb, count):
    row = expand(rgb.reshape(1, -1, 3))
    indexed = Image.fromarray(row).quantize(colors=count, dither=Image.Dither.NONE)
    colors = np.asarray(indexed.getpalette(), dtype="u1").reshape(-1, 3)[:count]
    return rgb5(colors)


def art_points(master, polygon):
    return [(x * master.width / 933, y * master.height / 700) for x, y in polygon]


def masked_master(master, outline, neon=False):
    points = art_points(master, outline)
    mask = Image.new("L", master.size)
    ImageDraw.Draw(mask).polygon(points, fill=255)
    if neon:
        # Keep the luminous strokes and their hot edges, excluding the backing wall.
        r, g, b = np.asarray(master).astype("i2").transpose(2, 0, 1)
        brightness = np.maximum.reduce([r, g, b])
        keep = (brightness > 146) & ((r > 104) | (g > 100))
        mask = Image.fromarray(np.where(keep, np.asarray(mask), 0).astype("u1"))
    result = master.copy()
    result.putalpha(mask)
    return result


def wall_component(master, outline, neon=False):
    # Source X290 -> rear wall X1905. Source Y130 -> map Y89.
    sx, sy = 0.345, 0.25
    offset_x, offset_y = 465 - 290*sx, 89 - 130*sy
    matrix = (master.width/933/sx, 0, -offset_x*master.width/933/sx,
              0, master.height/700/sy, -offset_y*master.height/700/sy)
    return masked_master(master, outline, neon).transform(
        (720, 240), Image.Transform.AFFINE, matrix, Image.Resampling.BICUBIC,
    )


def scenic_art(master, option):
    scene = Image.new("RGBA", (720, 240))
    for name, outline in SCENERY.items():
        if option == "C" and name == "right-stack":
            left = wall_component(master, SCENERY["left-stack"])
            component = Image.new("RGBA", scene.size)
            component.paste(left, (128, 0))
        else:
            component = wall_component(master, outline, neon=name == "sign")
        if name == "stairwell":
            scene.alpha_composite(component, dest=(16, 0))
        else:
            scene.alpha_composite(component)
    return scene


def tile_view(indices):
    return indices.reshape(11, 8, 90, 8).transpose(0, 2, 1, 3)


def read_map(data):
    return np.frombuffer(data[:WALL_MAP_BYTES], dtype=">u2").reshape(11, 90)


def read_tiles(data):
    return np.frombuffer(data[WALL_MAP_BYTES:], dtype="u1").reshape(-1, 8, 8)


def wall_payload(master, option, target):
    base = (ROOT / "assets/arcade-dance-floor/DANCEWAL.BIN").read_bytes()
    stage = scenic_art(master, option)
    stage = np.asarray(stage.crop((0, 80, 720, 168)))
    base_map, base_tiles = read_map(base), read_tiles(base)
    old = base_tiles[base_map].transpose(0, 2, 1, 3).reshape(88, 720)
    original = unpack((ROOT / "assets/mega-arcade/ARPAL.BIN").read_bytes())
    opaque = stage[..., 3] >= 128
    art = rgb5(stage[..., :3])
    touched = tile_view(opaque).any(axis=(2, 3))
    candidate = original
    if option == "A":
        # The existing wall colors under the affected tiles must survive exactly.
        copied = np.unique(original[old][np.repeat(np.repeat(touched, 8, 0), 8, 1) & ~opaque], axis=0)
        candidate = np.vstack([np.zeros((1, 3), dtype="u1"), copied, adaptive(art[opaque], 255-len(copied))])
        (target / "wall-palette.bin").write_bytes(words(candidate).astype(">u2").tobytes())
    combined = np.where(opaque[..., None], art, original[old])
    mapped = quantize(combined, candidate[1:]) + 1
    if option != "A":
        mapped[~opaque] = old[~opaque]
    tiles = list(tile.tobytes() for tile in base_tiles)
    ids = {} if option == "A" else {pixels: i for i, pixels in enumerate(tiles)}
    new_map = base_map.copy()
    for row, col in np.argwhere(touched):
        cell = tile_view(mapped)[row, col].tobytes()
        if cell not in ids:
            ids[cell] = len(tiles)
            tiles.append(cell)
        new_map[row, col] = ids[cell]
    payload = new_map.astype(">u2").tobytes() + b"".join(tiles)
    (target / "wall-map-tiles.bin").write_bytes(payload)

    # Decode the packed file as loaded by the candidate wall streamer.
    payload = (target / "wall-map-tiles.bin").read_bytes()
    new_map = read_map(payload)
    indices = read_tiles(payload)[new_map]
    rgb = original[indices]
    if option == "A":
        candidate = unpack((target / "wall-palette.bin").read_bytes())
        rgb[new_map >= BASE_WALL_TILES] = candidate[indices[new_map >= BASE_WALL_TILES]]
    wall = rgb.transpose(0, 2, 1, 3, 4).reshape(88, 720, 3)
    assert np.array_equal(wall[~opaque], original[old][~opaque])
    errors = np.abs(wall[opaque].astype(int) - art[opaque])
    stats = dict(
        added_wall_tiles=len(tiles)-BASE_WALL_TILES,
        added_wall_bytes=len(payload)-len(base),
        wall_payload_bytes=len(payload),
        wall_payload_sha256=hashlib.sha256(payload).hexdigest(),
        wall_map_cells_replaced=int(np.count_nonzero(new_map != base_map)),
        extra_cram_bytes=512 if option == "A" else 0,
        wall_rgb555_mean_absolute_channel_error=round(float(errors.mean()), 2),
        **cache_usage(new_map),
    )
    return Image.fromarray(expand(wall)), stats


def cache_usage(wall_map):
    maps = (ROOT / "assets/mega-arcade/ARMAP.BIN")
    original = np.fromfile(maps, dtype=">u2").reshape(-1, 30, 16).transpose(1, 0, 2).reshape(30, -1)
    world = np.full((30, 270), 5400)
    world[:, :180] = original[:, :180]
    world[10:21, 180:] = wall_map + 5401
    windows = [
        set(world[:, np.clip(np.arange(col-1, col+42), 0, 269)].flat)
        for col in range(231)
    ]
    return dict(
        far_right_pins=len(windows[-1]),
        adjacent_peak=max(len(a | b) for a, b in zip(windows, windows[1:])),
        lookahead_peak=max(len(a | b | c) for a, b, c in zip(windows, windows[1:], windows[2:])),
    )


def surface(master, name, size):
    if name == "ball":
        traced = masked_master(master, BALL)
        return traced.crop(traced.getbbox()).resize(size, Image.Resampling.LANCZOS)
    quad = [value for point in art_points(master, SURFACES[name]) for value in point]
    return master.transform(size, Image.Transform.QUAD, quad, Image.Resampling.BICUBIC).convert("RGBA")


@dataclass
class Texture:
    name: str
    width: int
    height: int
    offset: int
    stored_bytes: int
    lut_offset: int | None = None
    pixels: np.ndarray | None = None


def aligned(data):
    return data + bytes(-len(data) % 32)


def sprite_payload(master, option, target):
    _, (mode, sizes) = OPTIONS[option]
    bank = bytearray()
    textures = []
    for name, (w, h) in zip(("deck", "lip", "equipment", "ball"), sizes):
        rgba = np.asarray(surface(master, name, (w, h)))
        color = rgb5(rgba[..., :3])
        opaque = rgba[..., 3] >= 128
        lut = None
        if mode == "rgb":
            data = np.where(opaque, words(color), 0).astype(">u2").tobytes()
        else:
            palette = adaptive(color[opaque], 15)
            index = np.where(opaque, quantize(color, palette)+1, 0).astype("u1")
            lut = len(bank)
            bank += np.hstack([0, words(palette)]).astype(">u2").tobytes()
            data = ((index[:, ::2] << 4) | index[:, 1::2]).tobytes()
        entry = Texture(name, w, h, len(bank), len(aligned(data)), lut)
        textures.append(entry)
        bank += aligned(data)
    path = target / "sprites.bin"
    path.write_bytes(bank)
    bank = path.read_bytes()
    for entry in textures:
        w, h = entry.width, entry.height
        if entry.lut_offset is None:
            data = bank[entry.offset:entry.offset+w*h*2]
            colors = unpack(data).reshape(h, w, 3)
            opaque = np.frombuffer(data, dtype=">u2").reshape(h, w) != 0
        else:
            data = np.frombuffer(bank[entry.offset:entry.offset+w*h//2], dtype="u1")
            index = np.stack([data >> 4, data & 15], axis=1).reshape(h, w)
            colors = unpack(bank[entry.lut_offset:entry.lut_offset+32])[index]
            opaque = index != 0
        entry.pixels = np.dstack([expand(colors), opaque.astype("u1") * 255])
    return textures, len(bank)


def stage_quads(camera):
    # Rear wall scale is the coordinate reference. Rebase the exact row-scale
    # ratios of the floor renderer on the NBG1 rear-plane registration.
    center = camera + 159

    def x(world, row):
        scale = 2560 * 704 // (704 - 57 * row)
        return 160 + int((world-center)*scale/2560)

    def span(a, b, row, y):
        return x(a, row), x(b, row), y

    return dict(
        deck=(span(1890, 2103, 0, 159), span(1890, 2103, 2, 166)),
        lip=(span(1890, 2103, 2, 166), span(1890, 2103, 2, 172)),
        equipment=(span(1967, 2043, 1, 133), span(1955, 2058, 0, 142)),
        ball=((x(1985, 0), x(2024, 0), 48), (x(1985, 0), x(2024, 0), 83)),
    )


def sprite_layer(textures, camera):
    pixels = np.zeros((240, 320, 4), dtype="u1")
    quads = stage_quads(camera)
    visible = 0
    for tex in textures:
        (left, right, top), (bottom_left, bottom_right, bottom) = quads[tex.name]
        if max(right, bottom_right) <= 0 or min(left, bottom_left) >= 320:
            continue
        visible += 1
        for y in range(top, bottom):
            row = (y-top)/(bottom-top)
            a = round(left+(bottom_left-left)*row)
            b = round(right+(bottom_right-right)*row)
            xs = np.arange(max(a, 0, WALL_START-camera+1), min(b, 320))
            us = (xs-a)*tex.width//max(1, b-a)
            sample = tex.pixels[min(tex.height-1, int(row*tex.height)), us]
            opaque = sample[:, 3] != 0
            pixels[y, xs[opaque]] = sample[opaque]
    assert not pixels[172:, :, 3].any(), "Stage has entered the feet band"
    return Image.fromarray(pixels), visible


def stacked_sheet(path, panels, columns=2, zoom=1, panel_size=(320, 240)):
    margin, caption = 16, 31
    w, h = (dimension*zoom for dimension in panel_size)
    width = columns*(w+margin)+margin
    height = ((len(panels)+columns-1)//columns)*(h+caption+margin)+margin
    sheet = Image.new("RGB", (width, height), BACKGROUND)
    draw = ImageDraw.Draw(sheet)
    font = ImageFont.truetype("DejaVuSans.ttf", 17)
    for i, (label, panel) in enumerate(panels):
        x = margin + (i % columns)*(w+margin)
        y = margin + (i // columns)*(h+caption+margin)
        draw.text((x, y), label, fill="white", font=font)
        panel = panel.copy()
        panel.thumbnail((w, h), Image.Resampling.NEAREST)
        if zoom > 1 and panel.size == panel_size:
            panel = panel.resize((w, h), Image.Resampling.NEAREST)
        sheet.paste(panel, (x, y+caption), panel.getchannel("A") if panel.mode == "RGBA" else None)
    sheet.save(path)


def convert(master, option, world, traces, materials, lights, clean, root):
    label, (mode, _) = OPTIONS[option]
    target = root / option
    target.mkdir(parents=True, exist_ok=True)
    wall, stats = wall_payload(master, option, target)
    textures, memory = sprite_payload(master, option, target)
    world = world.copy()
    world.paste(wall, (WALL_START, 80))
    neutral_light = np.zeros_like(lights)

    def frame(camera, tables, sprites):
        raster = preview.render(world, camera, traces[camera, baseline.tick_at(camera)], materials, tables)
        result = raster.copy()
        result.paste(sprites, (0, 0), sprites.getchannel("A"))
        return result, raster

    sprites, visible = sprite_layer(textures, CAMERA_LIMIT)
    neutral, vdp2_composite = frame(CAMERA_LIMIT, neutral_light, sprites)
    colored, _ = frame(CAMERA_LIMIT, lights, sprites)
    assert neutral.crop((0, 172, 320, 240)).tobytes() == clean.crop((0, 172, 320, 240)).tobytes()
    neutral.save(target / "neutral.png")
    colored.save(target / "colored.png")
    for name, frame_image in (("neutral", neutral), ("colored", colored)):
        frame_image.resize((1280, 960), Image.Resampling.NEAREST).save(target / f"{name}-4x.png")

    layer = Image.new("RGB", (320, 240), BACKGROUND)
    layer.paste(world.crop((CAMERA_LIMIT, 80, CAMERA_LIMIT+319, 168)), (1, 81))
    stacked_sheet(target / "layers.png", [
        ("NBG1 · wall tile payload", layer),
        ("VDP1 · stage additions", sprites),
        ("Baseline planes and candidate NBG1", vdp2_composite),
        ("Composite · neutral", neutral),
    ], zoom=2)
    stacked_sheet(target / "textures.png", [
        (f"{tex.name} · {tex.width} × {tex.height} · {mode.upper()}", Image.fromarray(tex.pixels))
        for tex in textures
    ], panel_size=(240, 100))
    cameras = range(1088, CAMERA_LIMIT+1, 8)
    stage_layers = [sprite_layer(textures, camera) for camera in cameras]
    frames = [frame(camera, lights, layer)[0] for camera, (layer, _) in zip(cameras, stage_layers)]
    frames[0].save(target / "approach.gif", save_all=True, append_images=frames[1:],
                   duration=[60]*(len(frames)-1)+[1100], loop=0)
    stats.update(
        label=label, sprite_mode=mode, sprite_definitions=len(textures),
        sprite_commands_at_limit=visible,
        sprite_commands_peak=max(count for _, count in stage_layers),
        sprite_bank_bytes=memory,
        sprite_bank_sha256=hashlib.sha256((target / "sprites.bin").read_bytes()).hexdigest(),
        sprite_lut_bytes=sum(32 for tex in textures if tex.lut_offset is not None),
        vdp1_unreserved_remaining=6968-memory,
        sprite_definitions_remaining=255-220-len(textures),
        cache_slots_remaining=1664-stats["lookahead_peak"],
        low_wram_indoor_arena_remaining=308036-stats["added_wall_bytes"],
        textures=[{key: value for key, value in vars(tex).items() if key != "pixels"} for tex in textures],
    )
    assert stats["sprite_commands_peak"] <= 4
    if option != "A":
        assert stats["added_wall_tiles"] <= 256 and memory <= 5120
        assert stats["cache_slots_remaining"] >= 0 and stats["extra_cram_bytes"] == 0
    (target / "resources.json").write_text(json.dumps(stats, indent=2)+"\n")
    print(option, stats, flush=True)
    return colored


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("master", type=Path, help="original owner-approved djbooth.png")
    parser.add_argument("--output", type=Path, default=OUT)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    master = Image.open(args.master).convert("RGB")
    assert master.size == (1448, 1086)
    layer_panels = []
    for name, outline in SCENERY.items():
        image = masked_master(master, outline, neon=name == "sign")
        layer_panels.append((name, image.crop(image.getbbox())))
    for name, bounds in DETAILS.items():
        points = art_points(master, [bounds[:2], bounds[2:]])
        layer_panels.append((name, master.crop(tuple(v for point in points for v in point))))
    layer_panels.extend((name, surface(master, name, (224, 54))) for name in SURFACES)
    ball = masked_master(master, BALL)
    layer_panels.append(("ball and suspension", ball.crop(ball.getbbox())))
    extracted = args.output / "extracted"
    extracted.mkdir(exist_ok=True)
    for name, panel in layer_panels:
        panel.thumbnail((270, 150), Image.Resampling.LANCZOS)
        panel.save(extracted / (name.replace(" and ", "-").replace(" ", "-") + ".png"))
    stacked_sheet(args.output / "extracted-components.png", layer_panels, columns=3, panel_size=(270, 150))

    world = baseline.read_world()
    traces = baseline.read_commands()
    payload = preview.materials.OUTPUT.read_bytes()
    texel_bytes = 2*preview.materials.WIDTH*preview.materials.HEIGHT*2
    materials = unpack(payload[:texel_bytes]).reshape(-1, preview.materials.WIDTH, 3)
    lights = unpack(payload[texel_bytes:]).astype(int).reshape(-1, 4, 3) - 16
    clean = preview.render(world, CAMERA_LIMIT, traces[CAMERA_LIMIT, baseline.tick_at(CAMERA_LIMIT)],
                           materials, np.zeros_like(lights))
    panels = [
        (OPTIONS[option][0], convert(master, option, world, traces, materials, lights, clean, args.output))
        for option in OPTIONS
    ]
    stacked_sheet(args.output / "comparison.png", panels, columns=3, zoom=2)


if __name__ == "__main__":
    main()
