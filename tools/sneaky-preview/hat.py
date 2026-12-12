"""One program alias of resident open hat, specific to the listening fixture."""
import struct
from closed_hat_reclamation import layer_and_address
from seq import decode

ADDRESS = 0x45000
BANK = 8


def revise(stage, score):
    layer, pcm = layer_and_address(stage, 6)
    mix, vel, peg, lfo, first = struct.unpack_from('>5H', stage)
    header = struct.pack('>5H', *(v-mix+10 for v in (mix, vel, peg, lfo, first)))
    voice = bytearray(stage[layer-4:layer+32])
    relative = 0x5245c + pcm - ADDRESS
    voice[7] = (voice[7] & 240) | (relative >> 16)
    struct.pack_into('>H', voice, 8, relative & 65535)
    # AR31, equal decay slopes, KRS15 disables pitch scaling, RR31.
    struct.pack_into('>HH', voice, 14, (21 << 11) | (21 << 6) | 31, (15 << 10) | 31)
    tone = header + stage[mix:first] + voice
    tone += bytes(-len(tone) % 4)
    assert len(score)+0x43be0 <= ADDRESS and ADDRESS+len(tone) <= 0x50490
    assert layer_and_address(tone, 0)[1]+ADDRESS == 0x5245c+pcm
    original = decode(score)
    for old, new in [(bytes([0xb6,32,1,0]),bytes([0xb6,32,BANK,0])),
                     (bytes([0xc6,6,0]),bytes([0xc6,0,0]))]:
        assert score.count(old)==1
        score = score.replace(old,new)
    original['controls'] = [(a,c,k,BANK if c==6 and k==32 else v) for a,c,k,v in original['controls']]
    original['programs'] = [(a,c,0 if c==6 else p) for a,c,p in original['programs']]
    assert original == decode(score)
    return tone,score
