"""Convert the approved private master into anatomy-scaled arcade victory poses."""

import argparse
import importlib.util
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
previous = HERE.parent / "arcade-dance-party-phase5a5" / "convert-victory.py"
spec = importlib.util.spec_from_file_location("victory_converter", previous)
converter = importlib.util.module_from_spec(spec)
spec.loader.exec_module(converter)

# Height selected against each composite idle's crown, belt, boots and soles.
# Source crown rows refer to each uncropped half at the master resolution.
REFERENCES = {"Buck": (98, 89, 836), "Chuck": (100, 95, 838)}
MASTER_FIST_ROW = 8


def comparison(name, idle, victory, crown_above_ground):
    ground = 133
    sheet = Image.new("RGB", (240, 173), "#272236")
    draw = ImageDraw.Draw(sheet)
    guides = (
        (ground, "#9be5ba", "Ground plane"),
        (ground - idle.height + 1, "#80c5ff", "Idle crown"),
        (ground - crown_above_ground, "#ffe094", "Victory crown"),
        (ground - victory.height + 1, "#ff9ed2", "Raised fist"),
    )
    for y, color, _ in guides:
        for x in range(12, 229, 5):
            draw.line((x, y, x + 2, y), fill=color)
    for x, label, pose in ((62, f"{name} idle", idle),
                           (178, f"{name} victory", victory)):
        draw.text((x, 11), label, anchor="mt", fill="#f7efff")
        sheet.paste(pose, (x - pose.width // 2, ground + 1 - pose.height), pose)
    for index, (_, color, label) in enumerate(guides):
        x, y = 12 + 116 * (index % 2), 144 + 13 * (index // 2)
        draw.line((x, y + 5, x + 7, y + 5), fill=color)
        draw.text((x + 12, y), label, fill="#f7efff")
    return sheet


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("master", type=Path)
    args = parser.parse_args()
    master = Image.open(args.master).convert("RGB")
    assert master.size == (1774, 887), "Use the original paired master"
    actors = json.loads((converter.GALLERY / "manifest.json").read_text())["actors"]
    payload = bytearray()
    for i, actor in enumerate(actors):
        name = actor["name"]
        height, crown, silhouette_height = REFERENCES[name]
        palette = Image.open(converter.GALLERY / actor["parts"][0]["name"]).getpalette()
        colors = np.array(palette, dtype="i4").reshape(-1, 3) >> 3
        half = master.crop(((1-i)*master.width//2, 0, (2-i)*master.width//2, master.height))
        victory = converter.extract(half, colors, height)
        assert victory.width % 8 == 0 and victory.info["transparency"] == 0
        payload.extend(victory.tobytes())
        stem = name.lower()
        victory.save(HERE / f"{stem}-victory.png")
        idle = converter.idle(actor, colors)
        above_ground = height - 1 - round((crown - MASTER_FIST_ROW)*height/silhouette_height)
        # At the tightest gameplay tether (26px), the raised fist remains
        # inside the screen for either facing without displacing the feet.
        fist = victory.crop((0, 0, victory.width, 9)).getbbox()
        assert fist[0] >= victory.width//2 - 26
        assert fist[2] <= victory.width//2 + 26
        sheet = comparison(name, idle, victory.convert("RGBA"), above_ground)
        sheet.save(HERE / f"{stem}-comparison.png")
        sheet.resize((sheet.width*4, sheet.height*4), Image.Resampling.NEAREST).save(
            HERE / f"{stem}-comparison-4x.png")
        print(f"{name}: {victory.width}×{height}, {len(victory.tobytes())} B, crown +{above_ground}px")
    (ROOT / "assets/arcade-dance-floor/VPOSE.BIN").write_bytes(payload)


if __name__ == "__main__":
    main()
