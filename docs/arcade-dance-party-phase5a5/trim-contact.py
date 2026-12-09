"""Recreate the phase 5A.5 contact sample from the committed PCM8 tone."""
from hashlib import sha256
import json
from pathlib import Path
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from level1_housekeeping import sample

BASELINE = "77b75c4cdf4e540a3aaac0e115ee39406ad470b4"
ASSET = "assets/arcade-dance-floor/BALLHIT.TON"
RATE = 11025
ADDRESS = 513624
# A zero crossing just before the first sustained contact transient.
CUT = 2978

original = subprocess.check_output(["git", "show", f"{BASELINE}:{ASSET}"], cwd=ROOT)
layer, start = sample(original, 0)
frames, = struct.unpack_from(">H", original, layer + 8)
assert start == 88 and frames == 9983 and original[start + CUT] == 0
pcm = original[start + CUT:start + frames]
tone = bytearray(original[:start])
struct.pack_into(">H", tone, layer + 8, len(pcm))
tone.extend(pcm + bytes(4))
tone.extend(bytes(-len(tone) % 4))
digest = sha256(tone).hexdigest()
(ROOT / ASSET).write_bytes(tone)
Path(__file__).with_name("audio.json").write_text(json.dumps(dict(
    source_commit=BASELINE, source_sha256=sha256(original).hexdigest(),
    sha256=digest, rate=RATE, address=ADDRESS, original_samples=frames,
    cut_samples=CUT, cut_ms=1000 * CUT / RATE, samples=len(pcm),
    allocation=len(tone), scsp_free=0x80000 - ADDRESS - len(tone),
), indent=2) + "\n")
ticks = (len(pcm) * 60 + RATE - 1) // RATE
(ROOT / "src/beach_contact_data.h").write_text(
    "#ifndef MF_BEACH_CONTACT_DATA_H\n#define MF_BEACH_CONTACT_DATA_H\n"
    f"#define MF_BALL_HIT_TONE_BYTES {len(tone)}u\n"
    f"#define MF_BALL_HIT_TICKS {ticks}u\n#endif\n"
)
print(len(tone), len(pcm), ticks, digest)
