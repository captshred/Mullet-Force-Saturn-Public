"""Convert the private paired victory master into native indexed previews."""

import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import binary_propagation

HERE = Path(__file__).resolve().parent
GALLERY = HERE.parents[1] / "assets/gallery"


def extract(source, colors, height):
    rgb = np.asarray(source)
    near_black = rgb.max(axis=2) <= 5
    border = np.zeros_like(near_black)
    border[[0, -1], :] = near_black[[0, -1], :]
    border[:, [0, -1]] = near_black[:, [0, -1]]
    background = binary_propagation(border, mask=near_black)
    rgba = Image.fromarray(np.dstack([rgb, (~background * 255).astype("u1")]))
    rgba = rgba.crop(rgba.getbbox())
    width = round(rgba.width * height / rgba.height)
    rgba = rgba.resize((width, height), Image.Resampling.LANCZOS)
    px = np.asarray(rgba)
    opaque = px[:, :, 3] >= 128
    indexed = np.zeros((height, (width + 7) // 8 * 8), dtype="u1")
    pixels = (px[opaque, :3] >> 3).astype("i4")
    distance = ((pixels[:, None, :] - colors[None, 1:, :]) ** 2).sum(axis=2)
    indexed[:, (indexed.shape[1]-width)//2:][:, :width][opaque] = distance.argmin(axis=1)+1
    result = Image.fromarray(indexed).convert("P")
    result.putpalette(((colors * 255 + 15) // 31).astype("u1").ravel())
    result.info["transparency"] = 0
    return result


def idle(actor, colors):
    result = Image.new("RGBA", (88, actor["height"]))
    for part in actor["parts"]:
        tile = Image.open(GALLERY / part["name"])
        tile.putpalette(((colors * 255 + 15) // 31).astype("u1").ravel())
        tile.info["transparency"] = 0
        result.alpha_composite(tile.convert("RGBA"), (part["x"], part["y"]))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("master", type=Path)
    args = parser.parse_args()
    master = Image.open(args.master).convert("RGB")
    actors = json.loads((GALLERY / "manifest.json").read_text())["actors"]
    comparison = Image.new("RGB", (400, 122), "#272236")
    draw = ImageDraw.Draw(comparison)
    for i, actor in enumerate(actors):
        name = actor["name"]
        tile = Image.open(GALLERY / actor["parts"][0]["name"])
        colors = np.array(tile.getpalette(), dtype="i4").reshape(-1, 3) >> 3
        colors = np.pad(colors, ((0, 256-len(colors)), (0, 0)), mode="edge")
        victory = extract(master.crop(((1-i)*master.width//2, 0, (2-i)*master.width//2,
                                       master.height)), colors, actor["height"])
        victory.save(HERE / f"{name.lower()}-victory.png")
        for col, (label, pose) in enumerate((("idle", idle(actor, colors)),
                                             ("victory", victory.convert("RGBA")))):
            x = i*200+col*100
            draw.text((x+6, 4), f"{name} {label}", fill="#f7efff")
            comparison.paste(pose, (x+(100-pose.width)//2, 23), pose)
        print(name, victory.size, "8bpp bytes", victory.width*victory.height)
    comparison.save(HERE / "native-comparison.png")
    comparison.resize((comparison.width*4, comparison.height*4),
                      Image.Resampling.NEAREST).save(HERE / "comparison-4x.png")


if __name__ == "__main__":
    main()
