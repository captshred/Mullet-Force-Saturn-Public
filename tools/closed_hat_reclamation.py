"""Preserve program IDs while dropping the unreachable Level 1 closed hat."""
import struct

CLOSED = 5
OPEN = 6


def layer_and_address(tone, program):
    voice, = struct.unpack_from(">H", tone, 8 + 2 * program)
    assert tone[voice + 2] == 0, "Expected one layer"
    layer = voice + 4
    return layer, ((tone[layer + 3] & 15) << 16) | struct.unpack_from(">H", tone, layer + 4)[0]


def reclaim(tone):
    count = (struct.unpack_from(">H", tone)[0] - 8) // 2
    entries = [layer_and_address(tone, p) for p in range(count)]
    closed, start = entries[CLOSED]
    opened, end = entries[OPEN]
    assert tone[closed + 3] & 0xF0 == 0x10
    assert struct.unpack_from(">HH", tone, closed + 6) == (0, 5512)
    assert end - start == 5516
    assert sum(address == start for _, address in entries) == 1
    result = bytearray(tone[:start] + tone[end:])
    for layer, address in entries:
        if address >= end:
            address -= end - start
            result[layer + 3] = (result[layer + 3] & 0xF0) | (address >> 16)
            struct.pack_into(">H", result, layer + 4, address & 0xFFFF)
    # A complete valid layer, including its bounds, without another PCM copy.
    result[closed:closed + 32] = result[opened:opened + 32]
    return bytes(result)
