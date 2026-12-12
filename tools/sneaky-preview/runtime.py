"""Pack the stairwell-only native score and its resident PCM aliases."""
from pathlib import Path
from hashlib import sha256
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'tools'))
from closed_hat_reclamation import layer_and_address
from drop_zone_sequence import packets, encode
from seq import decode
from hat import revise

BASE = 0x43be0
BANK = 8
# Destination lane, source lane, delay in ticks, alias program, pan.
TAPS = [(7,3,24,1,127), (8,2,4,2,43), (9,2,13,3,86), (10,2,33,4,64)]
OUTPUT = ROOT/'assets/stairwell/SNEAKY.SEQ'


def pack():
    score = Path(__file__).with_name('SNEAKY.SEQ').read_bytes()
    stage = (ROOT/'assets/cd/STAGE.TON').read_bytes()
    assert sha256(score).hexdigest() == '5b6dbad30ad20e88050e5268b5ed87ad0ee861b20d350fe1c75b1dcbf61d04e6'
    hat, short = revise(stage,score)
    events = []
    for tick, ext, data in packets(short[24:]):
        if data == b'\x82' and not tick:
            for lane, _, _, program, pan in TAPS:
                for cc,value in ((32,BANK),(7,127),(11,127),(10,pan)):
                    events.append((0,b'',bytes([0xb0|lane,cc,value])))
                events.append((0,b'',bytes([0xc0|lane,program])))
        # Use just the primary open guitar layer (about 85% of the pair).
        if data == bytes([0xb3,32,7]):
            data = bytes([0xb3,32,1])
        events.append((tick,ext,data))
        op = data[0]
        if op<128 or op>>4==14:
            for lane, source, delay, _, _ in TAPS:
                if op&15 == source:
                    assert tick+delay < 12288
                    events.append((tick+delay,ext,bytes([op&240|lane])+data[1:]))
    events.sort(key=lambda event:event[0])
    seq = score[:24]+encode(events)+b'\x83'
    seq += bytes(-len(seq)%4)
    before, after = decode(score),decode(seq)
    for field in ('tempos','ppqn','loops','end','tempo_loop_offset'):
        assert before[field]==after[field]
    assert [n for n in after['notes'] if n[2]<7] == before['notes']
    for lane, source, delay, _, _ in TAPS:
        assert [n for n in after['notes'] if n[2]==lane] == [
            (a+delay,b+delay,lane,key,v) for a,b,c,key,v in before['notes'] if c==source]
        assert [n for n in after['bends'] if n[1]==lane] == [
            (a+delay,lane,v) for a,c,v in before['bends'] if c==source]

    # The descriptor table follows the score in a single joined DMA.
    address = BASE+len(seq)
    mix,vel,peg,lfo,first = struct.unpack_from('>5H',stage)
    offset = 18-mix
    table = [v+offset for v in (mix,vel,peg,lfo)]
    voices = bytearray()
    for program,tl,attack,release in ((6,14,31,31),(0,30,31,31),
                                      (2,42,22,17),(2,48,21,16),(2,56,20,15)):
        table.append(first+offset+len(voices))
        layer,pcm = layer_and_address(stage,program)
        voice = bytearray(stage[layer-4:layer+32])
        if program==6:
            h,_ = layer_and_address(hat,0)
            voice[14:18] = hat[h+10:h+14]
        elif program==2:
            # Soft attacks and longer releases approximate a diffuse return.
            struct.pack_into('>HH',voice,14,attack,(15<<10)|release)
        relative = 0x5245c+pcm-address
        assert 0 <= relative < 0x80000
        voice[7] = (voice[7]&240)|(relative>>16)
        struct.pack_into('>H',voice,8,relative&65535)
        voice[19] = tl
        if program==0:
            voice[28] |= 15  # direct output pan, mute left
        elif program==2 and tl!=56:
            voice[28] |= 0x12 if tl==42 else 2
        voices.extend(voice)
    tone = struct.pack('>9H',*table)+stage[mix:first]+voices
    tone += bytes(-len(tone)%4)
    for i,p in enumerate((6,0,2,2,2)):
        assert layer_and_address(tone,i)[1]+address == layer_and_address(stage,p)[1]+0x5245c
    assert address+len(tone)<=0x50490
    return seq,tone


if __name__=='__main__':
    seq,tone=pack()
    if '--write' in sys.argv:
        OUTPUT.write_bytes(seq+tone)
    assert OUTPUT.read_bytes()==seq+tone
    print(len(seq),len(tone),hex(BASE+len(seq)),len(seq+tone),sha256(seq+tone).hexdigest())
