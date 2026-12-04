#!/usr/bin/env python3
"""Read-only verification of the Phase B1 binary delta and B2 candidates."""
import re
import struct
import subprocess
from pathlib import Path

from closed_hat_reclamation import layer_and_address, reclaim
from drop_zone_sequence import packets

ROOT = Path(__file__).resolve().parents[1]
BASE = '41b1b058a59f0922e4d84361e14367b5141331d7'


def original(path):
    return subprocess.check_output(['git', 'show', f'{BASE}:{path}'], cwd=ROOT)


def voice(tone, program):
    layer, address = layer_and_address(tone, program)
    record = tone[layer:layer+32]
    frames, = struct.unpack_from('>H', record, 8)
    width = 1 if record[3] & 16 else 2
    return record[:3] + bytes([record[3] & 0xf0]) + record[6:], tone[address:address+frames*width], width


def check_score(data):
    count, = struct.unpack_from('>H', data)
    open_hits = []
    for song in range(count):
        start, = struct.unpack_from('>I', data, 2+4*song)
        offset, = struct.unpack_from('>H', data, start+4)
        bank, program = [0]*16, [0]*16
        hats = 0
        for _, _, event in packets(data[start+offset:]):
            op = event[0]
            channel = op & 15
            if op >> 4 == 12:
                program[channel] = event[1]
            elif op >> 4 == 11 and event[1] == 32:
                bank[channel] = event[2]
            elif op < 128:
                assert (bank[channel], program[channel]) != (1,5)
                hats += (bank[channel], program[channel]) == (1,6)
        open_hits.append(hats)
    return open_hits


def main():
    path = 'assets/cd/STAGE.TON'
    old, new = original(path), (ROOT/path).read_bytes()
    assert new == reclaim(old) and len(old)-len(new) == 5516
    for program in range(13):
        if program == 5:
            assert layer_and_address(new,5)[1] == layer_and_address(new,6)[1]
            assert voice(new,5) == voice(new,6)
        else:
            assert voice(old,program) == voice(new,program)
    for path, hats in [('assets/cd/STAGE.SEQ',[218,301]),
                       ('assets/mega-arcade/ARCADE.SEQ',[29])]:
        data = (ROOT/path).read_bytes()
        assert data == original(path) and check_score(data) == hats
    paths = ('assets/wingsuit','src/wingsuit_audio.c','src/wingsuit_audio_data.h',
             'src/music.c','assets/cd/FX.TON','assets/cd/FX.SEQ',
             'assets/cd/CARPASS.TON','assets/bruce-sfx')
    subprocess.run(['git','diff','--exit-code',BASE,'--',*paths],cwd=ROOT,check=True)
    map_path = 'assets/cd/CUSTOM.MAP'
    expected = bytearray(original(map_path))
    expected[45:48] = len(new).to_bytes(3,'big')
    assert (ROOT/map_path).read_bytes() == expected
    assert int.from_bytes(expected[37:40],'big') == 59516
    header = (ROOT/'src/music_data.h').read_text()
    field = lambda name: int(re.search(rf'^#define {name} (\d+)$',header,re.M)[1])
    assert field('MF_STAGE_SEQ_BYTES') == 59516 and field('MF_STAGE_TON_BYTES') == len(new)
    peak = field('MF_STAGE_TON_ADDR') + len(new) + 27004 + 168
    assert (peak,524288-peak) == (511784,12504)

    for bank, program, reduction in [('FX',5,5396),('FX',0,2620),('FX',1,1552),
                                     ('STAGE',4,524),('STAGE',10,520)]:
        data = (ROOT/f'assets/cd/{bank}.TON').read_bytes()
        _, pcm, width = voice(data, program)
        zero_frames = (len(pcm)-len(pcm.rstrip(b'\0'))) // width
        assert zero_frames*width//4*4 == reduction
        print(f'{bank} program {program}: {zero_frames} exact zero frames, {reduction} aligned candidate bytes')
    print('PASS 5,516 bytes reclaimed, retained layers and PCM exact, all music sequences exact, Level 2 unchanged')


if __name__ == '__main__':
    main()
