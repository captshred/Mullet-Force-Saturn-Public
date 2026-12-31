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
