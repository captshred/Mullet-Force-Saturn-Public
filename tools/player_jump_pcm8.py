"""Pack the Level 1 player jump as signed SCSP PCM8 at its original rate."""
import struct

from closed_hat_reclamation import layer_and_address

PROGRAM = 1
FRAMES = 5732


def convert(tone):
    count = (struct.unpack_from(">H", tone)[0] - 8) // 2
    entries = [layer_and_address(tone, program) for program in range(count)]
    jump, start = entries[PROGRAM]
    end = start + 2 * FRAMES
    assert struct.unpack_from(">HH", tone, jump + 6) == (0, FRAMES)
    assert not tone[jump + 3] & 0x10
    assert entries[PROGRAM + 1][1] == end and FRAMES % 4 == 0
    assert sum(address == start for _, address in entries) == 1

    # Round to nearest at unity gain and saturate positive full scale.
    pcm = bytes(min(127, round(value / 256)) & 0xff
                for value, in struct.iter_unpack(">h", tone[start:end]))
    result = bytearray(tone[:start] + pcm + tone[end:])
    result[jump + 3] |= 0x10
    for layer, address in entries:
        if address >= end:
            address -= FRAMES
            result[layer + 3] = (result[layer + 3] & 0xf0) | (address >> 16)
            struct.pack_into(">H", result, layer + 4, address & 0xffff)
    return bytes(result)
