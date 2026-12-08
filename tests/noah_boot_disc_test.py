"""Exercise boot record checks with small cooked-sector ISO fixtures."""
import importlib
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
validator = importlib.import_module("validate-noah-disc-e1")
SECTOR = validator.SECTOR
PROGRAM = b"SH2 boot program fixture" * 110


def both(value, width=4):
    return value.to_bytes(width, "little") + value.to_bytes(width, "big")


def record(lba, size, name, flags=0):
    length = 33 + len(name) + (len(name) % 2 == 0)
    result = bytearray(length)
    result[0] = length
    result[2:10] = both(lba)
    result[10:18] = both(size)
    result[25] = flags
    result[28:32] = both(1, 2)
    result[32] = len(name)
    result[33:33+len(name)] = name
    return bytes(result)


def disc(lba, *, size=len(PROGRAM), flags=0, reorder=False, padding=False):
    data = bytearray(48 * SECTOR)
    data[:16] = b"SEGA SEGASATURN "
    data[0xf0:0xf4] = (0x06004000).to_bytes(4, "big")
    pvd = 16 * SECTOR
    data[pvd:pvd+7] = b"\x01CD001\x01"
    data[pvd+80:pvd+88] = both(48)
    data[pvd+132:pvd+140] = both(10)
    data[pvd+140:pvd+144] = (18).to_bytes(4, "little")
    data[pvd+148:pvd+152] = (19).to_bytes(4, "big")
    data[17*SECTOR:17*SECTOR+7] = b"\xffCD001\x01"

    dot = record(20, 2*SECTOR, b"\0", 2)
    parent = record(20, 2*SECTOR, b"\1", 2)
    data[pvd+156:pvd+190] = dot
    executable = record(lba, size, b"0.BIN;1", flags)
    other = record(44, 1, b"ASSET.BIN;1")
    data[44*SECTOR] = 1
    if 22 <= lba < 44:
        data[lba*SECTOR:lba*SECTOR+len(PROGRAM)] = PROGRAM
    entries = dot + parent
    if padding:
        entries = entries.ljust(SECTOR, b"\0")
    entries += other + executable if reorder else executable + other
    data[20*SECTOR:20*SECTOR+len(entries)] = entries
    return data


class BootDiscTest(unittest.TestCase):
    def test_sector_can_move_without_changing_root_order(self):
        for lba in (39, 40, 42):
            with self.subTest(lba=lba):
                files, _, names, _ = validator.inspect_disc(disc(lba), boot_executable=PROGRAM)
                self.assertEqual(names, [".", "..", "0.BIN", "ASSET.BIN"])
                self.assertEqual(files, {"ASSET.BIN": b"\1"})

    def test_rejects_malformed_boot_layout(self):
        cases = (
            (disc(40, reorder=True), "First program"),
            (disc(40, padding=True), "contiguous"),
            (disc(40, flags=128), "regular extent"),
            (disc(40, size=0), "Invalid boot executable extent"),
            (disc(48), "0.BIN"),
            (disc(17), "overlaps"),
            (disc(18), "overlaps"),
            (disc(20), "overlaps"),
            (disc(43), "overlaps"),
        )
        for image, message in cases:
            with self.subTest(message=message, image_id=id(image)):
                with self.assertRaisesRegex(AssertionError, message):
                    validator.inspect_disc(image)

    def test_rejects_different_boot_bytes(self):
        with self.assertRaisesRegex(AssertionError, "differs from the native link"):
            validator.inspect_disc(disc(40), boot_executable=b"wrong image")


if __name__ == "__main__":
    unittest.main()
