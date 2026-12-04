"""Share adjacent zero PCM bytes without changing any SCSP playback bound."""
import struct

from closed_hat_reclamation import layer_and_address

FX_PROGRAMS = (1, 5)
GUARD = 4


def entries(tone):
    count = (struct.unpack_from(">H", tone)[0] - 8) // 2
    for program in range(count):
        layer, address = layer_and_address(tone, program)
        width = 1 if tone[layer + 3] & 0x10 else 2
        frames, = struct.unpack_from(">H", tone, layer + 8)
        yield layer, address, frames * width, width


def reclaim(tone, programs):
    savings = {}
    for program in programs:
        layers = list(entries(tone))
        layer, start, size, width = layers[program]
        payload_end = start + size
        next_start = min(address for _, address, _, _ in layers if address > start)
        assert payload_end <= next_start and not tone[layer + 3] & 0xe0
        assert start % 4 == next_start % 4 == 0
        assert sum(address == start for _, address, _, _ in layers) == 1

        pcm = tone[start:payload_end]
        zeros = (len(pcm) - len(pcm.rstrip(b"\0"))) // width * width
        next_size = min(size for _, address, size, _ in layers if address == next_start)
        following_pcm = tone[next_start:next_start + next_size]
        leading = len(following_pcm) - len(following_pcm.lstrip(b"\0"))
        # Keep existing padding and at least four identical bytes after LEA,
        # including the inclusive end sample and interpolation lookahead.
        guard = max(GUARD, next_start - payload_end)
        shared = min(zeros, max(0, leading - guard)) // 4 * 4
        if shared:
            result = bytearray(tone[:next_start-shared] + tone[next_start:])
            for record, address, _, _ in layers:
                if address >= next_start:
                    address -= shared
                    result[record + 3] = (result[record + 3] & 0xf0) | (address >> 16)
                    struct.pack_into(">H", result, record + 4, address & 0xffff)
            for (_, before, length, _), (_, after, _, _) in zip(layers, entries(result)):
                assert tone[before:before+length+guard] == result[after:after+length+guard]
            tone = bytes(result)
        savings[program] = shared
    return tone, savings
