"""Verify raw Yabause SCSP snapshots from the before/after fixtures.

The captured register stream contains 32 slots × 12 little-endian words per
VBlank. The RAM snapshot uses Yabause's native word order.
"""
import csv
from hashlib import sha256
import json
from pathlib import Path
import sys

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from seq import decode


def trace(root, name, origin, start):
    regs = np.fromfile(root / f"5a8-{name}/regs.bin", "<u2").reshape(-1, 32, 12)
    regs = regs[start-origin:start-origin+190]
    address = (((regs[:, :, 0].astype(int) & 15) << 16) | regs[:, :, 1]) & 0x7ffff
    on = (regs[:, :, 0] & 0x800) != 0
    return regs, address, on


def gates(address, on, pcm):
    active = (address == pcm) & on
    previous = np.vstack([np.zeros((1, 32), dtype=bool), active[:-1]])
    result = []
    for frame, slot in np.argwhere(active & ~previous):
        stops = np.flatnonzero(~active[frame:, slot])
        assert stops.size, "Capture must include cymbal key-off"
        result.append([int(frame), int(stops[0])])
    return result


def main(root):
    result = {}
    for name, old, new, origin, frame in (
        ("dance_party", "before", "after", 3100, 3197),
        ("bruce", "bruce-before", "bruce", 2500, 2668),
    ):
        previous, wrong, old_on = trace(root, old, origin, frame)
        current, right, on = trace(root, new, origin, frame)
        missing = old_on & (wrong == 0x0dcbc)
        corrected = on & (right == 0x52688)
        assert np.array_equal(missing, corrected)
        assert np.array_equal(previous[missing, 2:], current[corrected, 2:])
        impacts = sorted(gates(right, on, 0x63618) + gates(right, on, 0x6bff0))
        assert len(impacts) == 5
        result[name] = {
            "start_vblank": frame, "guitar_keyed_slot_frames": int(corrected.sum()),
            "equal_loop_envelope_pitch_level_and_pan_registers": True,
            "cymbal_onset_and_keyed_duration_vblanks": impacts,
        }
    _, pre57, pre57_on = trace(root, "bruce-pre57", 2500, 2669)
    result["before_5a7_bruce_correct_guitar_slot_frames"] = int(
        np.count_nonzero((pre57 == 0x52688) & pre57_on))
    before = np.fromfile(root / "5a8-before/scsp.bin", "<u2")
    after = np.fromfile(root / "5a8-after/scsp.bin", "<u2")
    start, frames = 0x52688 // 2, 10937
    pcm = after[start:start+frames].astype(">u2").tobytes()
    stage = (ROOT / "assets/cd/STAGE.TON").read_bytes()
    expected = stage[0x22c:0x22c+frames*2]
    assert pcm == expected
    assert np.array_equal(before[start:start+frames], after[start:start+frames])
    assert not np.any(before[0xdcbc//2:0xdcbc//2+frames])
    result["guitar_pcm_sha256"] = sha256(pcm).hexdigest()
    result["wrong_address_nonzero_words"] = 0
    (HERE / "scsp-audit.json").write_text(json.dumps(result, indent=2)+"\n")
    score = decode((ROOT / "assets/bruce-victory/YOUWIN.SEQ").read_bytes())
    with (HERE / "guitar-events.tsv").open("w", newline="") as out:
        rows = csv.writer(out, delimiter="\t", lineterminator="\n")
        rows.writerow(("part", "sequencer_channel", "on_tick", "off_tick", "gate_ticks", "key", "velocity"))
        for a, b, c, key, velocity in score["notes"]:
            if c<3:
                rows.writerow(("GTR1" if c==0 else "GTR2", c+1, a, b, b-a, key, velocity))


if __name__=="__main__":
    main(Path(sys.argv[1]))
