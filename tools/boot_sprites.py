"""Batch existing opening TGAs for one sequential read before parallax loads."""
import re
import runpy
import struct
from pathlib import Path


def street_tiles(files):
    # Expand once at authoring time using the existing verified block codec.
    root = Path(__file__).resolve().parents[1]
    decode = runpy.run_path(str(root/'tools/validate-mega-arcade.py'))['decode_block']
    header = (root/'src/intersection_data.h').read_text()
    tree = [tuple(map(int, pair)) for pair in re.findall(r'\{(-?\d+),(-?\d+)\}', header)]
    offsets = struct.unpack('>1285I', files['IXOFF.BIN'])
    packed = files['IXPACK.BIN']
    return b''.join(decode(packed[a:b], tree) for a,b in zip(offsets, offsets[1:]))


def boot_sprites(files):
    data = bytearray()
    for path, image in sorted(files.items()):
        if not path.endswith('.TGA'):
            continue
        folder, _, name = path.rpartition('/')
        if folder == 'COMBAT':
            if not name.startswith('CA') or int(name[2:4]) not in (*range(8), *range(28, 36)):
                continue
        elif folder:
            if folder not in ('HQTORCH', 'HQJUMP', 'HQHURT', 'HQDEATH', 'COMBO', 'RICKY'):
                continue
        elif not (name.startswith(('AB1','AB2','AB3','AC1','AC2','AC3','GB','GC',
                                   'FL','EM','DR','TC','TU','CHARGE','EXPLODE','HIT',
                                   'SHADOW','MF88','RBV00')) or
                  name in ('P000.TGA','P001.TGA','P002.TGA','P018.TGA','P019.TGA','P020.TGA')):
            continue
        assert len(folder) < 12 and len(name) < 16
        size = (len(image)+3) & ~3
        data.extend(struct.pack('>I12s16s', size, folder.encode(), name.encode()))
        data.extend(image.ljust(size, b'\0'))
    assert 0 < len(data) < 0xa0000 - 2048
    return bytes(data)


if __name__ == '__main__':
    cd = Path('build/cd')
    # Two sequential reads share the same low WRAM window. Drop the old
    # static logo, keeping the exact 4A.1 prompt and both PCM samples.
    artwork = Path('docs/title/phase4b1/layers/preview.rgb555').read_bytes()
    sound = Path('assets/title/TITLE.BIN').read_bytes()[304*147*2:]
    assert len(artwork) == 328192 and len(sound) == 104*14*2 + 231392*2 + 15840
    (cd/'ZTITLE.BIN').write_bytes(artwork)
    (cd/'TITLE.BIN').write_bytes(sound)
    (cd/'ZSTREET.BIN').write_bytes(street_tiles({
        name: (cd/name).read_bytes() for name in ('IXOFF.BIN', 'IXPACK.BIN')
    }))
    (cd/'ZBOOT.BIN').write_bytes(boot_sprites({
        str(p.relative_to(cd)): p.read_bytes() for p in cd.rglob('*.TGA')
    }))
