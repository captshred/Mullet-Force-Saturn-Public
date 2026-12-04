#!/usr/bin/env python3
"""Verify B1 audio preservation and B2 zero-tail sharing."""
import json
import re
import struct
import subprocess
from pathlib import Path

from closed_hat_reclamation import layer_and_address, reclaim
from drop_zone_sequence import packets
from player_jump_pcm8 import convert
import silent_tail_reclamation as tails

ROOT = Path(__file__).resolve().parents[1]
BASE = '41b1b058a59f0922e4d84361e14367b5141331d7'

B1 = '080307f7ecd8efcc472111f09bbdffdf560c6b44'


def original(path, revision=BASE):
    return subprocess.check_output(['git', 'show', f'{revision}:{path}'], cwd=ROOT)


def check_repack(path, b1, current, expected):
    assert b1 == original(path, B1)
    packed, savings = tails.reclaim(b1, expected)
    assert current == packed and savings == expected
    assert len(b1) - len(current) == sum(expected.values())
    old_entries, new_entries = list(tails.entries(b1)), list(tails.entries(current))
    assert len(old_entries) == len(new_entries)
    metadata_end = min(address for _, address, _, _ in old_entries)
    relocated_metadata = bytearray(current[:metadata_end])
    for program, (old, new) in enumerate(zip(old_entries, new_entries)):
        layer, address, size, width = new
        assert old[0] == layer and old[2:] == (size, width)
        assert address % 4 == 0 and address + size <= len(current)
        assert voice(b1, program) == voice(current, program)
        _, before, _, _ = old
        assert b1[before:before+size+4] == current[address:address+size+4]
        relocated_metadata[layer+3:layer+6] = b1[layer+3:layer+6]
    assert relocated_metadata == b1[:metadata_end]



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
    b1 = reclaim(old)
    assert len(old)-len(b1) == 5516
    check_repack(path, b1, new, {4: 0, 10: 0})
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
             'src/music.c','assets/cd/FX.SEQ',
             'assets/cd/CARPASS.TON','assets/bruce-sfx')
    subprocess.run(['git','diff','--exit-code',BASE,'--',*paths],cwd=ROOT,check=True)
    fx_path = 'assets/cd/FX.TON'
    old_fx, new_fx = original(fx_path), (ROOT/fx_path).read_bytes()
    b1_fx = convert(old_fx)
    assert len(old_fx)-len(b1_fx) == 5732
    check_repack(fx_path, b1_fx, new_fx, {0: 0, 1: 76, 5: 28})
    for program in range(9):
        old_layer, old_pcm, old_width = voice(old_fx, program)
        layer, pcm, width = voice(new_fx, program)
        if program == 1:
            assert layer == old_layer[:3] + bytes([old_layer[3] | 16]) + old_layer[4:]
            assert (len(old_pcm), len(pcm), old_width, width) == (11464, 5732, 2, 1)
            samples = struct.iter_unpack('>h', old_pcm)
            converted = struct.iter_unpack('b', pcm)
            assert max(abs(before - after*256)
                       for (before,), (after,) in zip(samples, converted)) <= 128
        else:
            assert (layer, pcm, width) == (old_layer, old_pcm, old_width)
    map_path = 'assets/cd/CUSTOM.MAP'
    expected = bytearray(original(map_path))
    expected[29:32] = len(new_fx).to_bytes(3,'big')
    expected[33:36] = (149232+len(new_fx)).to_bytes(3,'big')
    expected[41:44] = (149232+len(new_fx)+59516).to_bytes(3,'big')
    expected[45:48] = len(new).to_bytes(3,'big')
    assert (ROOT/map_path).read_bytes() == expected
    assert int.from_bytes(expected[37:40],'big') == 59516
    header = (ROOT/'src/music_data.h').read_text()
    field = lambda name: int(re.search(rf'^#define {name} (\d+)$',header,re.M)[1])
    assert field('MF_STAGE_SEQ_BYTES') == 59516 and field('MF_STAGE_TON_BYTES') == len(new)
    assert field('MF_FX_TON_BYTES') == len(new_fx)
    assert field('MF_STAGE_SEQ_ADDR') == int.from_bytes(expected[33:36],'big')
    assert field('MF_STAGE_TON_ADDR') == int.from_bytes(expected[41:44],'big')
    # Validate contiguous uploads and the traffic/Bruce overlay, which
    # occupies the same address only under the existing ownership rules.
    previous_end = 0
    for offset in range(0, 48, 8):
        start = int.from_bytes(expected[offset+1:offset+4], 'big')
        length = int.from_bytes(expected[offset+5:offset+8], 'big')
        assert start >= previous_end and length > 0
        previous_end = start + length
    assert previous_end == field('MF_STAGE_TON_ADDR') + len(new)
    assert len((ROOT/'assets/cd/CARPASS.TON').read_bytes()) == field('MF_CAR_TON_BYTES')
    bruce_tone = len((ROOT/'assets/bruce-sfx/BSFX.TON').read_bytes())
    bruce_seq = len((ROOT/'assets/bruce-sfx/BSFX.SEQ').read_bytes())
    peak = previous_end + bruce_tone + bruce_seq
    assert previous_end + field('MF_CAR_TON_BYTES') <= peak <= 524288
    assert (peak,524288-peak) == (505948,18340)
    report = json.loads((ROOT/'assets/music/report.json').read_text())['silent_tail_reclamation']
    assert report == dict(fx={'1': 76, '5': 28}, reclaimed_bytes=104,
                          reserved_high_water=peak, globally_unreserved=524288-peak)
    assert len((ROOT/'assets/mega-arcade/ARCADE.SEQ').read_bytes()) <= 59516
    changed = subprocess.check_output(
        ['git', 'diff', '--name-only', B1, '--', 'assets', 'src'], cwd=ROOT
    ).decode().splitlines()
    assert set(changed) <= {fx_path, 'assets/cd/STAGE.TON', map_path,
                           'assets/music/report.json', 'assets/public-runtime-lock.json',
                           'src/music_data.h'}, changed

    for bank, program, reduction in [('FX',5,5396),('FX',0,2620),('FX',1,776),
                                     ('STAGE',4,524),('STAGE',10,520)]:
        data = (ROOT/f'assets/cd/{bank}.TON').read_bytes()
        _, pcm, width = voice(data, program)
        zero_frames = (len(pcm)-len(pcm.rstrip(b'\0'))) // width
        assert zero_frames*width//4*4 == reduction
        print(f'{bank} program {program}: {zero_frames} exact zero frames, {reduction} aligned candidate bytes')
    print('PASS B1 PCM and playback bounds exact, B2 saved 104 bytes, scores and Level 2 exact')


if __name__ == '__main__':
    main()
