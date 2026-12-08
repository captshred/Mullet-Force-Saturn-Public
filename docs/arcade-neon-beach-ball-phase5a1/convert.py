#!/usr/bin/env python3
"""Convert the eight owner-approved poses to preview-only Saturn VDP1 payloads."""
import argparse
import json
from pathlib import Path
import runpy

import numpy as np
from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
SIZES = (16, 24, 32)
FRAMES = (0, 2, 4, 6)
# Index zero is transparent. The shared table covers the four panels, their
# shadows, the cap seams and the white specular highlight.
SWATCHES = (
    (36, 5, 87), (48, 22, 190), (49, 64, 255), (99, 126, 255),
    (0, 114, 177), (0, 194, 245), (20, 251, 255), (149, 255, 255),
    (124, 0, 97), (196, 0, 150), (255, 0, 217), (255, 122, 235),
    (242, 153, 0), (255, 232, 0), (255, 255, 249),
)
WEIGHT = np.array([2, 3, 2])


def rgb5(image):
    return (image.astype(int)*31+127)//255


def expand(image):
    return (image.astype(int)*255//31).astype("u1")


def isolate(sheet, column, row):
    # Split within the measured black gutters between the illustrated poses.
    edges = (0, 399, 762, 1124, 1536)
    region = np.asarray(sheet.crop((edges[column], row*512, edges[column+1], (row+1)*512)))
    mask = np.max(region, axis=2) >= 32
    y, x = np.nonzero(mask)
    assert x.min() and x.max() < region.shape[1]-1 and y.min() and y.max() < 511
    box = np.s_[y.min():y.max()+1, x.min():x.max()+1]
    rgb, mask = region[box], mask[box]
    assert abs(rgb.shape[0]-rgb.shape[1]) <= 16
    return rgb, mask


def scale(pose, size):
    rgb, mask = pose
    height, width = mask.shape
    edge = max(width, height)
    rgba = np.zeros((edge, edge, 4), dtype="u1")
    x, y = (edge-width)//2, (edge-height)//2
    rgba[y:y+height, x:x+width] = np.dstack((rgb, mask.astype("u1")*255))
    # Filter individual poses in premultiplied space. Threshold coverage for
    # VDP1's single transparency index and unpremultiply surviving pixels.
    scaled = np.asarray(Image.fromarray(rgba).convert("RGBa").resize(
        (size, size), Image.Resampling.BOX).convert("RGBA"))
    return rgb5(scaled[..., :3]), scaled[..., 3] >= 128


def quantize(rgb, palette):
    return np.argmin(np.sum((rgb[..., None, :]-palette)**2*WEIGHT, axis=-1), axis=-1)


def pack(indices):
    raster = ((indices[:, ::2] << 4) | indices[:, 1::2]).astype("u1").tobytes()
    return raster + bytes(-len(raster) % 32)


def decode(data, size, index):
    palette = np.frombuffer(data[:32], ">u2")
    stride = ((size*size//2 + 31)//32)*32
    packed = np.frombuffer(data[32+index*stride:32+index*stride+size*size//2], "u1")
    indices = np.column_stack((packed >> 4, packed & 15)).reshape(size, size)
    words = palette[indices]
    colors = expand(np.stack([(words >> shift) & 31 for shift in (0, 5, 10)], axis=-1))
    return Image.fromarray(np.dstack((colors, (indices != 0).astype("u1")*255))), indices


def sheets(images, size):
    sheet = Image.new("RGBA", (size*4, size*2))
    for i, image in enumerate(images):
        sheet.paste(image, (i%4*size, i//4*size))
    sheet.save(OUT / f"poses-{size}.png")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("owner_sheet", type=Path)
    args = parser.parse_args()
    sheet = Image.open(args.owner_sheet).convert("RGB")
    assert sheet.size == (1536, 1024)
    poses = [isolate(sheet, col, row) for row in range(2) for col in range(4)]
    palette = rgb5(np.array(SWATCHES))
    lut = np.r_[0, 0x8000 | palette[:, 0] | (palette[:, 1] << 5) | (palette[:, 2] << 10)].astype(">u2")
    assert (lut[1:] >= 0x8000).all() and len(set(lut)) == 16 and lut[0] == 0
    arpal = np.frombuffer((ROOT / "assets/mega-arcade/ARPAL.BIN").read_bytes(), ">u2")[1:]
    arpal = np.stack([(arpal >> shift) & 31 for shift in (0, 5, 10)], axis=-1).astype(int)
    report = {}
    samples = {}
    for size in SIZES:
        rasters = [scale(pose, size) for pose in poses]
        indices = [np.where(mask, quantize(rgb, palette)+1, 0) for rgb, mask in rasters]
        data = lut.tobytes() + b"".join(map(pack, indices))
        stride = len(pack(indices[0]))
        assert stride % 32 == 0 and len({pack(frame) for frame in indices}) == 8
        (OUT / f"ball-{size}-8poses.bin").write_bytes(data)
        images = []
        for i, frame in enumerate(indices):
            image, decoded = decode(data, size, i)
            assert np.array_equal(decoded, frame)
            assert 0 < np.count_nonzero(decoded) < size*size
            images.append(image)
        sheets(images, size)
        samples[size] = images[0]
        colors = np.concatenate([rgb[mask] for rgb, mask in rasters])
        report[size] = dict(
            align_bytes=32, frame_bytes=stride,
            rgb555_rmse_4bpp=round(float(np.sqrt(np.mean((colors-palette[quantize(colors, palette)])**2))), 3),
            rgb555_rmse_arpal=round(float(np.sqrt(np.mean((colors-arpal[quantize(colors, arpal)])**2))), 3),
            configurations={count: dict(
                definitions=count,
                lut4=32+stride*count,
                lut4_free=2072-32-stride*count,
                cram8=size*size*count,
                rgb555=2*size*size*count,
            ) for count in (1, 2, 4, 8)},
        )
        if size == 24:
            # Independent payload for the four-pose recommendation.
            selected = data[:32] + b"".join(pack(indices[i]) for i in FRAMES)
            assert len(selected) == 1184
            (OUT / "ball-24-4poses.bin").write_bytes(selected)
            motion = [decode(selected, size, i)[0] for i in range(4)]

    for factor in (1, 4):
        comp = Image.new("RGB", (264*factor, 63*factor), "#1f2438")
        draw = ImageDraw.Draw(comp)
        for i, size in enumerate(SIZES):
            sample = samples[size].resize((size*factor, size*factor), Image.Resampling.NEAREST)
            comp.paste(sample, ((88*i+(88-size)//2)*factor, (42-size)*factor), sample.getchannel("A"))
            draw.text(((88*i+44)*factor, 48*factor), f"{size} × {size}", fill="white",
                      font=ImageFont.truetype("DejaVuSans.ttf", 12*factor), anchor="mt")
        comp.save(OUT / ("comparison.png" if factor == 1 else "comparison-4x.png"))

    gif_frames = []
    colors = expand(np.vstack([np.zeros((1, 3), dtype=int), palette])).flatten().tolist()
    for i in range(4):
        _, frame = decode(selected, 24, i)
        gif = Image.frombytes("P", (24, 24), frame.tobytes())
        gif.putpalette(colors + [0]*(768-len(colors)))
        gif_frames.append(gif)
    gif_frames[0].save(OUT / "rotation.gif", save_all=True, append_images=gif_frames[1:],
                       duration=[70, 60, 70, 70], loop=0, disposal=2, transparency=0, optimize=False)
    room = Image.open(OUT.parent / "arcade-dj-stage-relocation-final/native.png").convert("RGB")
    buck = runpy.run_path(str(OUT.parent / "arcade-dj-stage-phase4c1/enlarge-door.py"))["buck_pose"]()
    room.paste(buck, (77, 129), buck.getchannel("A"))
    single = room.copy()
    single.paste(motion[0], (155, 177), motion[0].getchannel("A"))
    single.save(OUT / "buck-scale.png")
    for index, position in enumerate(((78, 104), (155, 177), (236, 135))):
        room.paste(motion[index], position, motion[index].getchannel("A"))
    room.save(OUT / "three-balls.png")
    (OUT / "resources.json").write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
