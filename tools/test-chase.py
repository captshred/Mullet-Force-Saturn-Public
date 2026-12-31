"""Check the disc-ready scene directory without private master files."""
import json
import struct
from pathlib import Path

folder = Path(__file__).resolve().parents[1] / "assets/chase"
spec = json.loads((folder / "sequence.json").read_text())
data = (folder / "CHASE.BIN").read_bytes()
count, glyphs, target, audio = struct.unpack_from(">BBHI", data)
assert count == len(spec["shots"]) == 5 and target == spec["target"] == 2
assert len(data) <= 0xc0000 and glyphs + count <= 255
textures = 76800 * count + 384 * glyphs
base = 2048 + count * 512
assert textures <= 457208 and base + textures + audio == len(data)
pos = 8
duration = 0
for i, shot in enumerate(spec["shots"]):
    ticks, reveal, n, cue, at = struct.unpack_from(">HHBBH", data, pos)
    pos += 8
    assert ticks == shot["ticks"] and reveal < ticks
    assert cue == shot.get("cue", 0) and at == shot.get("cue_tick", 0) < ticks
    duration += ticks
    assert shot["file"].startswith(f"{i+1:02}_")
    assert max(data[base+i*76800:base+(i+1)*76800]) <= 251
    assert struct.unpack_from(">HH", data, 2048+i*512+504) == (0x83ff, 0xffff)
    coverage = [0]*ticks
    letters = 0
    for _ in range(n):
        sprite, bank, x, y, start, end = struct.unpack_from(">BBBbHH", data, pos)
        pos += 8
        assert bank == i+1 and start < min(end, ticks)
        if sprite < count:
            assert sprite == i
            for t in range(start, min(end, ticks)):
                coverage[t] += 1
        else:
            assert sprite < count+glyphs and x*2 <= 304 and 0 <= y+120 <= 216
            assert start <= reveal
            letters += 1
    assert set(coverage) == {1}
    assert letters == sum(len(line.replace(" ", "")) for line, *_ in shot.get("lines", []))
assert pos <= 2048 and audio == round(duration*22050/60)
print(f"PASS {count} shots, {duration} ticks, {textures} texture bytes, {audio} PCM bytes")
