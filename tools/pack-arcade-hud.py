#!/usr/bin/env python3
"""Author and deduplicate the Phase 5B NBG0 artwork in native Saturn pixels."""
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PALETTE = (
    '#141420', '#5b6477', '#99a2b6', '#cbd1dd', '#eef4ff',  # ink and silver
    '#ae3b1a', '#ed6a2d', '#ff9640', '#ffd077',              # Chuck
    '#353542', '#474755', '#22232e',                        # rail/empty
    '#376719', '#5da516', '#80cf1c', '#a7ed2d', '#d4ff59', # health
    '#a14a1b', '#ec8d2c', '#ffbb49', '#ffe28d', '#fff5ce', # torch and gold
    '#7a3c29', '#ff7430',
    '#ffc1ea', '#0084ff', '#7bde08', '#ff6276', '#bd284a', '#ecff65', '#a2d924',
    '#c01828',  # Ricky RK00 rose ink; Trevor's CP00 mohawk uses index 0x3a.                                   # low/locked torch
)
INK, SHADOW, SILVER, LIGHT, WHITE = range(0x20, 0x25)
RUST, ORANGE, TANGERINE, SUN = range(0x25, 0x29)
TROUGH, RECESS, DEEP = range(0x29, 0x2C)
GREEN = range(0x2C, 0x31)
AMBER = range(0x31, 0x36)
LOCK_SHADOW, LOCK_LIGHT = range(0x36, 0x38)

# Hand-drawn stencil family, with custom diagonals and proportional widths.
CAPS = {
    'B': ['####.', '##.##', '##.##', '####.', '##.##', '##.##', '##.##', '####.'],
    'U': ['##.##', '##.##', '##.##', '##.##', '##.##', '##.##', '##.##', '.###.'],
    'C': ['.####', '##...', '##...', '##...', '##...', '##...', '##...', '.####'],
    'K': ['##.##', '##.##', '####.', '###..', '####.', '##.##', '##.##', '##.##'],
    'H': ['##.##', '##.##', '##.##', '#####', '#####', '##.##', '##.##', '##.##'],
}
FONT = {
    '0': ['.###.', '##.##', '##.##', '##.##', '##.##', '##.##', '.###.'],
    '1': ['.##..', '###..', '.##..', '.##..', '.##..', '.##..', '####.'],
    '2': ['.###.', '##.##', '...##', '..##.', '.##..', '##...', '#####'],
    '3': ['####.', '...##', '...##', '.###.', '...##', '...##', '####.'],
    '4': ['##.##', '##.##', '##.##', '.####', '...##', '...##', '...##'],
    '5': ['#####', '##...', '##...', '####.', '...##', '##.##', '.###.'],
    '6': ['.###.', '##...', '##...', '####.', '##.##', '##.##', '.###.'],
    '7': ['#####', '...##', '...##', '..##.', '..##.', '.##..', '.##..'],
    '8': ['.###.', '##.##', '##.##', '.###.', '##.##', '##.##', '.###.'],
    '9': ['.###.', '##.##', '##.##', '.####', '...##', '...##', '.###.'],
    '/': ['....#', '...#.', '...#.', '..#..', '.#...', '.#...', '#....'],
    'K': ['##.##', '##.##', '####.', '###..', '####.', '##.##', '##.##'],
    'O': ['.###.', '##.##', '##.##', '##.##', '##.##', '##.##', '.###.'],
    's': ['.....', '.####', '##...', '.###.', '...##', '####.', '.....'],
}

TINY = {
    'C': ('011', '100', '100', '100', '011'),
    'E': ('111', '100', '110', '100', '111'),
    'H': ('101', '101', '111', '101', '101'),
    'O': ('010', '101', '101', '101', '010'),
    'R': ('110', '101', '110', '101', '101'),
    'S': ('011', '100', '010', '001', '110'),
    'T': ('111', '010', '010', '010', '010'),
}


def small_gold(canvas, text, x, y):
    for letter in text:
        for row, bits in enumerate(TINY[letter]):
            for col, bit in enumerate(bits):
                if bit == '1':
                    canvas.putpixel((x + col + 1, y + row + 1), INK)
                    canvas.putpixel((x + col, y + row), AMBER[3] if row < 2 else AMBER[2])
        x += 4


def lettering(canvas, label, x, y, alphabet, pitch, colors):
    points = []
    for letter in label:
        shape = alphabet[letter]
        for row, line in enumerate(shape):
            for col, pixel in enumerate(line):
                if pixel == '#':
                    points.append((x + col, y + row, row))
        x += pitch
    for x, y, _ in points:
        for dx, dy in ((1, 0), (0, 1), (-1, 0), (0, -1), (1, 1)):
            if 0 <= x + dx < canvas.width and 0 <= y + dy < canvas.height:
                canvas.putpixel((x + dx, y + dy), INK)
    for x, y, row in points:
        canvas.putpixel((x, y), colors[row])


def player(index, health_fill=0, torch_fill=0, low=False):
    canvas = Image.new('L', (96, 32))
    name = 'CHUCK' if index else 'BUCK'
    ramp = ((SUN, TANGERINE, TANGERINE, TANGERINE, ORANGE, ORANGE, ORANGE, RUST) if index
            else (WHITE, WHITE, WHITE, LIGHT, LIGHT, LIGHT, SILVER, LIGHT))
    lettering(canvas, name, 60 if index else 3, 1, CAPS, 7, ramp)
    for y in range(12, 24):
        for x in range(96):
            if y == 12 or x == 0:
                color = SILVER
            elif y == 23 or x == 95:
                color = SHADOW
            elif y == 13 or x == 1:
                color = LIGHT
            elif y == 22 or x == 94:
                color = INK
            elif y >= 16 and x - 2 < health_fill:
                color = (GREEN[4], GREEN[3], GREEN[2], GREEN[2], GREEN[1], GREEN[0])[y - 16]
            else:
                color = RECESS if y < 19 else TROUGH
            canvas.putpixel((x, y), color)
    for i in range(6):
        for y, color in enumerate((AMBER[4], AMBER[3], AMBER[2], AMBER[2], AMBER[1], AMBER[0])
                                  if i < torch_fill and not low else
                                  (SUN, LOCK_LIGHT, LOCK_LIGHT, ORANGE, RUST, LOCK_SHADOW)
                                  if i < torch_fill else
                                  (RECESS, TROUGH, TROUGH, DEEP, DEEP, LOCK_SHADOW if low else INK), 25):
            for x in range(32 + i * 10, 40 + i * 10):
                canvas.putpixel((x, y), color)
    small_gold(canvas, 'TORCH', 2, 26)
    return canvas


def tile(canvas, col, row):
    return canvas.crop((col * 8, row * 8, col * 8 + 8, row * 8 + 8)).tobytes()


def rgb555(hex_color):
    r, g, b = bytes.fromhex(hex_color[1:])
    return 0x8000 | (b >> 3) << 10 | (g >> 3) << 5 | (r >> 3)


def pack(raw):
    """Groups of eight literals or short/long matches in a 256-byte window."""
    result = bytearray()
    offset = 0
    while offset < len(raw):
        control = len(result)
        result.append(0)
        for bit in range(8):
            if offset == len(raw):
                break
            for length in range(min(18, len(raw) - offset), 2, -1):
                match = raw.rfind(raw[offset:offset + length],
                                  max(0, offset - 256), offset + length - 1)
                if match >= 0:
                    result[control] |= 1 << bit
                    distance = offset - match - 1
                    if distance < 16 and length <= 10:
                        result.append(0x80 | distance << 3 | (length - 3))
                    else:
                        result.extend((length, distance))
                    offset += length
                    break
            else:
                result.append(raw[offset])
                offset += 1
    return result


def main():
    tiles = {}
    def intern(pixels):
        if not any(pixels):
            return 128 + ord(" ")  # Stock space
        return tiles.setdefault(pixels, len(tiles))

    names = [[[intern(tile(canvas, x, y)) for x in range(12)] for y in range(2)]
             for canvas in (player(0), player(1))]
    rail = [[intern(tile(canvas, x, 2)) for x in range(12)]
            for canvas in (player(0, fill) for fill in range(0, 93, 4))]
    torch = [[[intern(tile(canvas, x, 3)) for x in range(12)]
              for canvas in (player(0, 0, fill, low) for fill in range(7))]
             for low in range(2)]
    def glyph(letter, gold):
        canvas = Image.new('L', (8, 8))
        lettering(canvas, letter, 2, 0, FONT, 8,
                  (AMBER[4], AMBER[3], AMBER[3], AMBER[3], AMBER[2], AMBER[2], AMBER[2])
                  if gold else (WHITE, WHITE, WHITE, WHITE, LIGHT, WHITE, WHITE))
        return intern(canvas.tobytes())
    score = [glyph(letter, False) for letter in '0123456789']
    gold = [glyph(letter, True) for letter in '0123456789/OKs']
    score_label = Image.new('L', (32, 8))
    small_gold(score_label, 'SCORE', 6, 2)
    score_title = [intern(tile(score_label, x, 0)) for x in range(4)]
    # Append Phase 5C patterns so the approved player palette and tile IDs stay fixed.
    combat_font = dict(FONT)
    combat_font.update({
        'T': ('#####','#####','..##.','..##.','..##.','..##.','..##.'),
        'R': ('####.','##.##','##.##','####.','###..','##.##','##.##'),
        'E': ('#####','##...','##...','####.','##...','##...','#####'),
        'V': ('##.##','##.##','##.##','##.##','##.##','.###.','..#..'),
        'I': ('#####','..##.','..##.','..##.','..##.','..##.','#####'),
        'Y': ('##.##','##.##','.###.','..##.','..##.','..##.','..##.'),
        'G': ('.####','##...','##...','##.##','##.##','##.##','.####'),
    })
    def combat_glyph(letter, colors):
        canvas = Image.new('L', (8, 8))
        lettering(canvas, letter, 1, 0, combat_font, 8, colors)
        return intern(canvas.tobytes())
    # Fit the full strokes in six rows, reserving two transparent rows
    # before the meter. The old CAPS slice discarded the bottom strokes.
    enemy_font = {
        'B': ('####.', '##.##', '####.', '##.##', '##.##', '####.'),
        'R': ('####.', '##.##', '####.', '###..', '##.##', '##.##'),
        'U': ('##.##', '##.##', '##.##', '##.##', '##.##', '.###.'),
        'C': ('.####', '##...', '##...', '##...', '##...', '.####'),
        'E': ('#####', '##...', '####.', '##...', '##...', '#####'),
        'I': ('#####', '..##.', '..##.', '..##.', '..##.', '#####'),
        'K': ('##.##', '####.', '###..', '####.', '##.##', '##.##'),
        'Y': ('##.##', '##.##', '.###.', '..##.', '..##.', '..##.'),
        'T': ('#####', '..##.', '..##.', '..##.', '..##.', '..##.'),
        'V': ('##.##', '##.##', '##.##', '##.##', '.###.', '..#..'),
        'O': ('.###.', '##.##', '##.##', '##.##', '##.##', '.###.'),
    }
    labels = []
    for name, color, start, pitch in (
        ('TREVOR', 0x3a, 7, 8), ('RICKY', 0x3f, 7, 8), ('BRUCE', 0x39, 0, 7),
    ):
        canvas = Image.new('L', (56, 8))
        lettering(canvas, name, start, 0, enemy_font, pitch, (color,) * 6)
        # Preserve the dark outline inside the six-row footprint. Trim its
        # left overhang at the rail edge, leaving the first ink pixel aligned.
        canvas.paste(0, (0, 6, 56, 8))
        canvas.paste(0, (0, 0, start, 8))
        labels.append([intern(tile(canvas, col, 0)) for col in range(7)])
    arrow = Image.new('L', (16, 8))
    for y, length in enumerate((2, 5, 9, 13, 13, 9, 5, 2)):
        for x in range(length):
            arrow.putpixel((x+1, y), INK if x == length-1 or y in (0, 7)
                           else 0x3d if y < 4 else 0x3e)
    go = [combat_glyph(c, (0x3d,) * 3 + (0x3e,) * 4) for c in 'GO'] + [160] + [intern(tile(arrow, i, 0)) for i in range(2)]

    strips = []
    for top, middle, bottom in ((TANGERINE, LOCK_LIGHT, RUST), (0x38,0x3b,0x3c)):
        for width in (0, 8):
            rail_tile = Image.new('L', (8, 8))
            for y, color in enumerate((SILVER, INK, top, middle, middle, bottom, INK, SHADOW)):
                for x in range(8):
                    rail_tile.putpixel((x,y), color if width or y not in range(2,6) else TROUGH)
            strips.append(intern(rail_tile.tobytes()))
    caps = []
    # Both rail widths cap the meter with one pixel on each side.
    for edge in (7, 0):
        cap = Image.new('L', (8, 8))
        for y in range(8):
            cap.putpixel((edge, y), SILVER if y < 7 else SHADOW)
        caps.append(intern(cap.tobytes()))
    assert len(tiles) <= 128, len(tiles)

    # A rail is three reusable tile families indexed by its local fill.
    # Verify this compact representation against every formerly expanded row.
    rail_parts = [[rail[step][0] for step in (0,1,2)],
                  [rail[step][1] for step in (0,2,3,4)],
                  [rail[step][11] for step in (0,22,23)]]
    for step, row in enumerate(rail):
        expected = [rail_parts[0][min(step,2)]]
        expected += [rail_parts[1][min(max(step-2*col+1,0),3)] for col in range(1,11)]
        expected.append(rail_parts[2][max(step-21,0)])
        assert expected == row

    def emit(values):
        if isinstance(values, int):
            return str(values)
        return '{' + ', '.join(map(emit, values)) + '}'

    with (ROOT / 'src/arcade_hud_tiles.h').open('w') as out:
        out.write('/* Generated by tools/pack-arcade-hud.py from native pixel artwork. */\n')
        out.write(f'enum {{ HUD_TILE_COUNT = {len(tiles)} }};\n')
        out.write('static const uint8_t packed_patterns[] = {\n')
        packed = pack(b''.join(tiles))
        for i in range(0, len(packed), 16):
            out.write('    ' + ', '.join(f'0x{byte:02x}' for byte in packed[i:i+16]) + ',\n')
        out.write('};\nstatic const uint16_t palette[] = {\n    ')
        out.write(', '.join(f'0x{rgb555(c):04x}' for c in PALETTE))
        out.write('\n};\n')
        for declaration, data in (
            ('name_and_frame[2][2][12]', names),
            ('rail_left[3]', rail_parts[0]),
            ('rail_body[4]', rail_parts[1]),
            ('rail_right[3]', rail_parts[2]),
            ('torch_row[2][7][12]', torch),
            ('score_digits[10]', score),
            ('score_title[4]', score_title),
            ('gold_glyphs[]', gold),
            ('target_labels[3][7]', labels),
            ('go_tiles[5]', go),
            ('target_rails[4]', strips),
            ('target_caps[2]', caps),
        ):
            out.write(f'static const uint8_t {declaration} = {{\n')
            for item in data:
                out.write(f'    {emit(item)},\n')
            out.write('};\n')
    print(f'{len(tiles)} indexed tiles / {len(tiles)*64} bytes')


if __name__ == '__main__':
    main()
