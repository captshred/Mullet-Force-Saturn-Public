"""Byte-for-byte SH decoder check against every crop, including pinned entries."""
import runpy
import subprocess
import tempfile
from pathlib import Path
frames=runpy.run_path('tools/pack-brion.py')['build']()
with tempfile.TemporaryDirectory() as temp:
    exe=Path(temp)/'decode'
    subprocess.run(['cc','-Isrc','-O2','-Wall','-Wextra','-Werror','-fsanitize=undefined',
                    'tests/brion_decode.c','-o',exe],check=True)
    assert subprocess.check_output([exe])==b''.join(f[-1] for f in frames)
print('PASS all 123 indexed poses and effects, byte exact')

# Independently decode the relocated Level 2 sustain program in the roof lease.
import hashlib
tone=runpy.run_path('tools/pack-brion.py')['jet_tone']()
voice=runpy.run_path('tools/validate-flame-tone.py')['decode'](tone,3,0)
assert (voice['lpctl'],voice['sa'],voice['lsa'],voice['lea'],voice['base_note'])==(1,204,0,12832,61)
assert len(tone)==25872 and tone[-4:]==tone[204:208]
assert hashlib.sha256(tone[204:-4]).hexdigest()=='effcb354cef8271d53590c298c5f32b9df29946a29e203582988941d88c0122d'
print('PASS Brion jet uses exact Level 2 hold PCM, loop and guard')
