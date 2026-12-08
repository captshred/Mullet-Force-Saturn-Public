#!/usr/bin/env python3
"""Convert approved interior artwork and the existing Drop Zone native score."""
import argparse
import hashlib
import json
import runpy
import struct
from pathlib import Path

from PIL import Image

from drop_zone_sequence import encode, packets
from seq import decode

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'assets' / 'mega-arcade'
WIDTH, HEIGHT = 720, 240
BASE_SEQ_SHA = '8c24f95f35ddc7b6cc81de739077093dab8ff0c3fa27f89de8d0c5fc7d6e015f'


def pack_background(source):
    codec = runpy.run_path(str(ROOT / 'tools/pack-level1-panorama.py'))
    image = Image.open(source).convert('RGB')
    assert image.width * HEIGHT == image.height * WIDTH
    artwork = image.resize((WIDTH, HEIGHT), Image.Resampling.LANCZOS)
    # Quantize in the display's native RGB555 space and reserve index zero.
    rgb555 = artwork.point([((n >> 3) << 3) | (n >> 5) for n in range(256)] * 3)
    indexed = rgb555.quantize(colors=255, method=Image.Quantize.MEDIANCUT)
    palette = [0]
    for red, green, blue in zip(*[iter(indexed.getpalette()[:765])] * 3):
        palette.append(0x8000 | (red >> 3) | ((green >> 3) << 5) | ((blue >> 3) << 10))
    palette = struct.pack('>256H', *palette)
    tile_ids, cells = {}, []
    for first in range(0, WIDTH, 128):
        for y in range(0, HEIGHT, 8):
            for x in range(first, first + 128, 8):
                if x >= WIDTH:
                    x = WIDTH - 8
                tile = bytes(value + 1 for value in indexed.crop((x, y, x + 8, y + 8)).tobytes())
                cells.append(tile_ids.setdefault(tile, len(tile_ids)))
    raw = b''.join(tile_ids)
    blocks = [list(codec['tokens'](raw[i:i + 512].ljust(512, b'\0')))
              for i in range(0, len(raw), 512)]
    table, codes = codec['huffman'](blocks)
    packed, offsets = bytearray(), []
    for index, block in enumerate(blocks):
        assert len(packed) <= index * 512, 'In-place expansion would overwrite input'
        offsets.append(len(packed))
        packed.extend(codec['encode'](block, codes))
    offsets.append(len(packed))
    packed.extend(bytes(-len(packed) % 4))
    assert len(packed) <= len(blocks) * 512
    files = {
        'ARPACK.BIN': bytes(packed),
        'AROFF.BIN': struct.pack(f'>{len(offsets)}I', *offsets),
        'ARMAP.BIN': struct.pack(f'>{len(cells)}H', *cells),
        'ARPAL.BIN': palette,
    }
    stats = dict(source_dimensions=image.size, source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),
                 dimensions=artwork.size, map_dimensions=(96, HEIGHT // 8),
                 palette_colors=len(set(struct.unpack('>256H', palette)[1:])),
                 tiles=len(tile_ids), blocks=len(blocks), packed_data_bytes=offsets[-1],
                 low_work_ram=len(blocks) * 512)
    return files, stats, table


def pack_music_tail(original):
    assert hashlib.sha256(original).hexdigest() == BASE_SEQ_SHA
    street, = struct.unpack_from('>I', original, 2)
    ppqn, tempo_count, stream, loop_offset, end, tempo = struct.unpack_from('>HHHHII', original, street)
    assert (ppqn, tempo_count, loop_offset, end, tempo) == (480, 1, 8, 277920, 365854)
    # Original bar 81 resumes 4/4 at 153120. One 1920-tick bar was removed.
    start = 153120 + (114 - 81) * 1920 - 1920
    state, tail = {}, []
    for tick, gate, event in packets(original[street + stream:]):
        opcode = event[0] & 0xf0
        if tick < start:
            if opcode in (0xb0, 0xc0, 0xe0):
                if opcode == 0xb0 and event[1] >= 120:
                    continue
                key = event[:2] if opcode == 0xb0 else event[:1]
                state[key] = event
        else:
            tail.append((tick - start, gate, event))
    assert tail[-1] == (end - start, b'', b'\x82')
    # Preserve the score's original setup ordering (including RPN selection).
    initial = [(0, b'', event) for event in state.values()]
    stream = encode([(0, b'', b'\x82')] + initial + tail)
    duration = end - start
    bank = struct.pack('>HIHHHHHII', 1, 8, 0, ppqn, 1, 16, 8, duration, tempo) + stream + b'\x83'
    bank += bytes(-len(bank) % 4)
    native = decode(bank)
    approved = decode(original)
    assert native['notes'] == [(a-start, b-start, *note) for a, b, *note in approved['notes'] if a >= start]
    assert native['loops'] == [0, duration] and native['end'] == duration
    assert native['tempos'] == [(duration, tempo)] and len(bank) <= len(original)
    return bank, dict(original_measure=114, adjusted_measure=113, ppqn=ppqn,
                      original_tick=start+1920, adjusted_tick=start, adjusted_end_tick=end,
                      tempo_microseconds=tempo, loop_ticks=duration,
                      prior_sustains=sum(a < start < b for a, b, *_ in approved['notes']))


def pack_music(original):
    """Use the same native intro/loop layout as the Bruce entrance score."""
    entrance, info = pack_music_tail(original)
    approved = decode(original)
    first = decode(entrance)
    tail = list(packets(entrance[24:]))
    prefix = encode(packet for packet in tail if packet[2] != b"\x82")
    street, = struct.unpack_from(">I", original, 2)
    stream, = struct.unpack_from(">H", original, street+4)
    loop = encode(list(packets(original[street+stream:])))
    intro, duration = first["end"], approved["end"]
    tempo = info["tempo_microseconds"]
    bank = struct.pack(">HIHHHHHIIII", 1, 8, 0, 480, 2, 24, 16,
                       intro, tempo, duration, tempo)
    # If no original event anchors the end of the entrance, its existing
    # terminal loop marker becomes the shared loop marker via the offset.
    intro_events = [packet for packet in tail if packet[2] != b"\x82"]
    assert intro_events
    boundary_delta = intro-intro_events[-1][0]
    assert loop[:2] == bytes((0x82,0))
    delta = encode([(boundary_delta,b"",b"\x82")])
    bank += prefix + delta + loop[2:] + b"\x83"
    bank += bytes(-len(bank)%4)
    native = decode(bank)
    assert native["notes"] == first["notes"] + [(a+intro,b+intro,*rest)
                                                   for a,b,*rest in approved["notes"]]
    assert native["loops"] == [intro,intro+duration] and native["end"] == intro+duration
    assert native["tempos"] == [(intro,tempo),(duration,tempo)]
    for key in ("controls","programs","bends"):
        assert native[key] == first[key] + [(a+intro,*rest) for a,*rest in approved[key]]
    assert len(bank) <= len(original), len(bank)
    info.update(intro_ticks=intro, loop_ticks=duration, loop_original_measure=2,
                loop_adjusted_measure=1, loop_original_tick=1920)
    return bank, info


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    args = parser.parse_args()
    files, stats, table = pack_background(args.source)
    files['ARCADE.SEQ'], music = pack_music((ROOT / 'assets/cd/STAGE.SEQ').read_bytes())
    OUT.mkdir(exist_ok=True)
    for name, data in files.items():
        (OUT / name).write_bytes(data)
    stats.update(music=music, files={name: dict(bytes=len(data), sha256=hashlib.sha256(data).hexdigest())
                                   for name, data in files.items()})
    (OUT / 'manifest.json').write_text(json.dumps(stats, indent=2) + '\n')
    macros = dict(TILES=stats['tiles'], BLOCKS=stats['blocks'], PACK_BYTES=len(files['ARPACK.BIN']),
                  PACK_DATA_BYTES=stats['packed_data_bytes'], OFFSET_BYTES=len(files['AROFF.BIN']),
                  MAP_BYTES=len(files['ARMAP.BIN']), HUFF_NODES=len(table), SEQ_BYTES=len(files['ARCADE.SEQ']))
    sizes = ''.join(f'#define MF_ARCADE_{key} {value}u\n' for key, value in macros.items())
    huffman = ','.join('{%d,%d}' % pair for pair in table)
    (ROOT / 'src/mega_arcade_data.h').write_text(
        '#ifndef MF_MEGA_ARCADE_DATA_H\n#define MF_MEGA_ARCADE_DATA_H\n'
        + sizes + '#ifdef MF_ARCADE_BACKGROUND_DECODER\n'
        + f'static const short mf_arcade_huffman[MF_ARCADE_HUFF_NODES][2]={{{huffman}}};\n'
        + '#endif\n#endif\n')


if __name__ == '__main__':
    main()
