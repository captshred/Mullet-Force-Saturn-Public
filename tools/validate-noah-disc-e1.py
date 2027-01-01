#!/usr/bin/env python3
"""Verify legacy RUN and street exclusions from the Noah disc against the approved asset layout."""
import argparse
import json
import struct
from hashlib import sha256
from pathlib import Path

from wingsuit_disc import GFS_LIMIT, SECTOR, directory_records

ARCADE_DIRECTORY = "COMBAT"
ARCADE_ASSETS = Path(__file__).resolve().parents[1] / "assets/mega-arcade"

LEGACY_RUN = frozenset(f"RN{index:02}.TGA" for index in range(24))
LEGACY_STREET = frozenset(f"ST{index}.TGA" for index in range(1, 5))
LEGACY_STREET_VDP2 = {"STCELLS.BIN", "STMAP.BIN", "STPAL.BIN"}
EXCLUDED = LEGACY_RUN | LEGACY_STREET | LEGACY_STREET_VDP2
PICKUP = "COMBAT/MJUICE.BIN"
HEAVY = "COMBAT/HEAVY.BIN"
RAT = "COMBAT/RATBIRD.BIN"
RAT_SHA256 = "52162b28d24a91a3a1bf3a354319406866d333d6ea1867d621fb59cda8fd52af"
HEAVY_SHA256 = "8283707513f05b2b31f8df7c2b10f603510f9b9bd3dc491df714c1ec25f5cd57"
PICKUP_SHA256 = "94000aa6e1e75bb974ced10faa2a82c618415a14c5c2c23ba29075489b7c42af"
# Payloads pin the F2 disc inventory with the approved P1 parking panorama.
# Record order comes from the approved e0c65d3f disc.
# Both fingerprints omit EXCLUDED.
# The executable payload varies per build.
APPROVED_PAYLOADS = "9c5463bb86906a5c1f8a201de45cceba2c7a29f9e811b5f1a1ca4b14077ead32"
APPROVED_RECORDS = "9139d774ca9dc94a7ca38652ad137a7a4fe4212d9e511f9d8ac5f1888b6c6ce4"
ROOT_LOOKUPS = {
    "0.BIN": 2, "ALEVEL2": 42, "CARPASS.TON": 65,
    "CICELL.BIN": 82, "CIMAP.BIN": 83, "COMBAT": 85, "COMBO": 86,
    "CUSTOM.MAP": 108, "FX.SEQ": 131, "FX.TON": 132, "HQDEATH": 140, "HQHURT": 141,
    "HQJUMP": 142, "HQTORCH": 143, "IXMAP.BIN": 144, "IXOFF.BIN": 145,
    "IXPACK.BIN": 146, "LCMAP.BIN": 147, "LCSKY.BIN": 148, "NSPAL.BIN": 166,
    "RBV00.TGA": 209, "RICKY": 223,
    "SHADOW.TGA": 224, "ST0.TGA": 225, "STAGE.SEQ": 226, "STAGE.TON": 227,
}
ROOT_BYTES = 6 * SECTOR
BOOT_LOAD_ADDRESS = 0x06004000


def word(record, offset):
    value = int.from_bytes(record[offset:offset + 4], "little")
    assert value == int.from_bytes(record[offset + 4:offset + 8], "big")
    return value


def payload_digest(files):
    return sha256("".join(
        f"{name}\t{len(data)}\t{sha256(data).hexdigest()}\n"
        for name, data in sorted(files.items())
    ).encode()).hexdigest()


def arcade_payloads():
    manifest = json.loads((ARCADE_ASSETS / "manifest.json").read_text())
    return {f"{ARCADE_DIRECTORY}/{name}": (meta["bytes"], meta["sha256"])
            for name, meta in manifest["files"].items()}


def roxie_payloads():
    root = ARCADE_ASSETS.parent / "roxie"
    return {f"COMBAT/{path.name}": path.read_bytes() for path in root.glob("ROXIE[01].BIN")}


def eugene_payloads():
    root = ARCADE_ASSETS.parent / "eugene"
    files = {f"COMBAT/EUGENE{i}.BIN": (root / f"EUGENE{i}.BIN").read_bytes() for i in range(2)}
    vocals = root.parent / "arcade-death-vocals"
    manifest = json.loads((vocals / "manifest.json").read_text())
    tone = (vocals / "DEATHVOX.TON").read_bytes()
    assert len(tone) == manifest["bytes"] and sha256(tone).hexdigest() == manifest["sha256"]
    assert manifest["residency"] == "arcade" and manifest["shared_tone_bank"] == 2
    assert manifest["address"] == 478776 and len(tone) <= 27004
    files["COMBAT/DEATHVOX.TON"] = tone
    casino = json.loads((vocals / "casino.json").read_text())
    bank = (vocals / "CASVOX.TON").read_bytes()
    assert len(bank) == casino["bytes"] <= 27004 - 6492 and sha256(bank).hexdigest() == casino["sha256"]
    files["COMBAT/CASVOX.TON"] = bank
    for data, meta in ((tone, manifest), (bank, casino)):
        for sample in meta["samples"]:
            assert (sample["pcm_rate"], sample["pcm_bits"], sample["pcm_channels"]) == (11025, 8, 1)
            start = sample["offset"]
            assert sha256(data[start:start+sample["pcm_frames"]]).hexdigest() == sample["pcm_sha256"]
    from importlib import import_module
    packer = import_module("pack-arcade-dance-floor")
    hybrid = packer.OUTPUT.read_bytes()
    assert hybrid == packer.pack(), "Dance Floor materials and choreography"
    assert sha256(hybrid[:24576]).hexdigest() == (
        "e72707985e7e7267b326e2cf7f01e3fdc0bf655776c29cbbe57f6dd6ce8d4dc4"
    ), "Approved RGB555 floor and ceiling texels"
    wall = packer.OUTPUT.with_name("DANCEWAL.BIN").read_bytes()
    packer.validate_wall(wall)
    assert sha256(hybrid).hexdigest() == "3a15713342fb65730228ee7fc5e1bb8690ccbfd1431985d5cd1067c89bdb3431", "Approved Phase 4D.1 choreography"
    shine = (packer.OUTPUT.parent / "DJSHINE.BIN").read_bytes()
    assert len(shine) == 128 and sha256(shine).hexdigest() == "1fd40781641f2705872099962221fd579abc71c9313af11af5e17f7c06473f7b"
    pixels = struct.unpack(">64H", shine)
    assert all(color == 0 or color & 0x8000 for color in pixels)
    assert pixels[0] == pixels[7] == pixels[56] == pixels[63] == 0 and pixels[27] == 0xffff
    ball = (packer.OUTPUT.parent / "NEONBALL.BIN").read_bytes()
    approved = ARCADE_ASSETS.parents[1] / "docs/arcade-neon-beach-ball-phase5a1/ball-24-4poses.bin"
    assert len(ball)==1184 and ball==approved.read_bytes()
    lut = struct.unpack(">16H", ball[:32])
    assert lut[0]==0 and all(word & 0x8000 for word in lut[1:])
    files["COMBAT/NEONBALL.BIN"] = ball
    poses = (packer.OUTPUT.parent / "VPOSE.BIN").read_bytes()
    assert len(poses) == 14256
    assert sha256(poses).hexdigest() == "24d30e2f5d58bf8dba5af602763096c98678b78cb806d7f9a8bd71110e166038"
    files["COMBAT/VPOSE.BIN"] = poses
    contact = (packer.OUTPUT.parent / "BALLHIT.TON").read_bytes()
    contact_audit = json.loads((ARCADE_ASSETS.parents[1] / "docs/arcade-dance-party-phase5a5/audio.json").read_text())
    contact_rate = contact_audit["rate"]
    assert contact_rate == 11025 and len(contact) == contact_audit["allocation"] == 7100
    assert sha256(contact).hexdigest() == contact_audit["sha256"] == "6acbef1851268e703dc43384815294d4d8372a00d2e4671e5c076659c5a26213"
    assert contact_audit["address"] + len(contact) <= 0x80000
    files["COMBAT/BALLHIT.TON"] = contact
    files["COMBAT/DJSHINE.BIN"] = shine
    files["COMBAT/ARHYBRID.BIN"] = hybrid
    for name, size, digest in (
        ('SNEAKY.SEQ', 8844, '89ed12cf62278c7344015e6d06869a535649188d01e49ca432d7c08bf1390354'),
        ('STARMAT.BIN', 12032, 'a6f556f6453dbbfc458bac516c6ed2ff69806d704632ed037ea9ab4cb4c79911'),
        ('STARWAL.BIN', 113516, 'c3a08e74d30eea975117fc334e25824402b151cd7d32792e1690473c39a228c9'),
    ):
        data = (root.parent / "stairwell" / name).read_bytes()
        assert len(data) == size and sha256(data).hexdigest() == digest
        if name == "STARWAL.BIN":
            cols, rows, header = 58, 82, 258
            count, = struct.unpack_from(">H", data)
            names = struct.unpack_from(f">{cols*rows}H", data, header*2)
            pixels = data[(header+cols*rows)*2:]
            assert 0 < count <= 1664 and len(pixels) == count*64
            assert max(names) < count and min(pixels) > 0
            assert cols*8 >= 320+274//2 and rows*8 >= 240+415
        files[f"COMBAT/{name}"] = data
    casino = (root.parent / "casino/CASINO.BIN").read_bytes()
    assert len(casino) == 512+251*30*64 and min(casino[512:]) > 0
    colors = struct.unpack_from(">256H", casino)
    assert colors[0] == 0 and min(colors[1:]) >= 0x8000 and len(set(colors)) == 256
    original = casino[:512]+b"".join(casino[512+(y*251+71)*64:512+(y+1)*251*64]
                                     for y in range(30))
    assert sha256(original).hexdigest() == "e8b43fea5e4265d99c75e36dbb66541f179791d1171cd769bdeee97a7f005982"
    # Compare decoded Saturn pixels, including the join, to the signed-off art.
    from PIL import Image
    folder = ARCADE_ASSETS.parents[1] / "docs/secret-casino/phase4b4"
    proof = Image.new("P", (2008,240))
    proof.putpalette([(c>>s & 31)*255//31 for c in colors for s in (0,5,10)])
    for n in range(251*30):
        tile = Image.frombytes("P", (8,8), casino[512+n*64:576+n*64])
        proof.paste(tile, (n%251*8,n//251*8))
    proof = proof.convert("RGB")
    assert proof.tobytes() == Image.open(folder/"Panorama.png").convert("RGB").tobytes()
    assert proof.crop((0,0,568,240)).tobytes() == Image.open(folder/"Extension.png").convert("RGB").tobytes()
    seam = proof.crop((408,0,728,240))
    assert seam.resize((960,720), Image.Resampling.NEAREST).tobytes() == Image.open(folder/"Bar-seam-3x.png").convert("RGB").tobytes()
    files["COMBAT/CASINO.BIN"] = casino
    for name, size in (("PENT.BIN", 512+1266*64), ("LIFT.TON", 6492)):
        payload = (root.parent / "casino" / name).read_bytes()
        assert len(payload) == size
        files["COMBAT/"+name] = payload
    files["COMBAT/CHASE.BIN"] = (root.parent / "chase/CHASE.BIN").read_bytes()
    files["COMBAT/ROOF.BIN"] = (root.parent / "casino/ROOF.BIN").read_bytes()
    for name, size in (("BRION.BIN",430704),("BRPIN.BIN",112804)):
        data=(root.parent/"casino"/name).read_bytes()
        assert len(data)==size
        if name=="BRPIN.BIN":
            import runpy
            data+=runpy.run_path("tools/pack-brion.py")["jet_tone"]()
        files["COMBAT/"+name]=data
    for name, width, path in (
            ("PENT.BIN", 320, folder.parent/"phase4b5/Lobby.png"),
            ("ROOF.BIN", 720, folder.parents[1]/"midnight-rooftop/Roof.png")):
        data = files["COMBAT/"+name]
        assert len(data) == 512+width*240+(66*64 if name=="PENT.BIN" else 0)
        colors = struct.unpack_from(">256H", data)
        assert colors[0] == 0 and min(colors[1:]) >= 0x8000 and len(set(colors)) == 256
        assert min(data[512:]) > 0
        frame = Image.new("P", (width,240))
        frame.putpalette([(c>>s & 31)*255//31 for c in colors for s in (0,5,10)])
        stride = width//8
        for n in range(stride*30):
            tile = Image.frombytes("P", (8,8), data[512+n*64:576+n*64])
            frame.paste(tile, (n%stride*8,n//stride*8))
        assert frame.convert("RGB").tobytes() == Image.open(path).convert("RGB").tobytes()
    hank = ARCADE_ASSETS.parents[1] / "docs/secret-casino/tourist/hank"
    poses = ["HANKB", "walk/HANKW1", "walk/HANKW6", "walk/HANKW3",
             *(f"snap/HSNAP{i}" for i in range(1,5)), "snap/HFLASH", "snap/HPHOTO",
             "hurt/HHIT1", "hurt/HHIT2", "hurt/HSTAG", "hurt/HLAND", "hurt/HDOWN",
             *(f"hurt/HHAT{i}" for i in range(1,5))]
    total = 0
    for index,pose in enumerate(poses):
        data = (hank / (pose+".TGA")).read_bytes()
        w,h = struct.unpack_from("<HH", data, 12)
        assert w%8 == h%2 == 0 and len(data)==786+w*h and data[16]==8
        assert data[18:786] == (hank/"HANKB.TGA").read_bytes()[18:786]
        total += (w*h+31)&~31
        files[f"COMBAT/HK{index:02}.TGA"] = data
    assert total == 77920
    vic = hank.parents[1] / "slic-vic"
    frames = ["midpoint/SVC", *(f"walk-revised/SVW{i}" for i in (1,2,4,3)),
              *("attacks-revised/V"+n for n in "K1 K2 K3 K4 S1 S2 S3H S3M".split()),
              *(f"hurt/VH{i}" for i in (1,4,5)),
              *("attacks/V"+n for n in ("Trail","Beer","Glass","Flash"))]
    total = 0
    for index,pose in enumerate(frames):
        data = (vic / (pose+".TGA")).read_bytes()
        w,h = struct.unpack_from("<HH", data, 12)
        assert w%8 == 0 and len(data)==786+w*h and data[16]==8
        assert data[18:786] == (vic/"midpoint/SVC.TGA").read_bytes()[18:786]
        total += (w*h+31)&~31
        files[f"COMBAT/SV{index:02}.TGA"] = data
    assert total == 88032
    files.update(import_module("validate-dj-stage").payloads())
    victory = root.parent / "bruce-victory"
    report = json.loads((victory / "manifest.json").read_text())
    for name, section in (("YOUWIN.SEQ", "jingle"), ("CHUG.TON", "chug")):
        data = (victory / name).read_bytes()
        assert len(data) == report[section]["bytes"] and sha256(data).hexdigest() == report[section]["sha256"]
        files[f"COMBAT/{name}"] = data
    assert report["chug"]["address"] == manifest["address"] + 27004 + 168
    assert 0x80000 - report["chug"]["address"] - report["chug"]["bytes"] == report["chug"]["free"] > 0
    from level1_housekeeping import sample
    from seq import decode
    audio = import_module("pack-bruce-victory-chug")
    jingle = files["COMBAT/YOUWIN.SEQ"]
    stage_tone = (root.parent / "cd/STAGE.TON").read_bytes()
    assert sha256(jingle[:audio.VICTORY_TONE_OFFSET]).hexdigest() == "cd24357cb83b84ede7952491c1f18b5573b0ab991ed0b5801c0192e81e363881"
    descriptor = jingle[audio.VICTORY_TONE_OFFSET:]
    assert descriptor == audio.victory_descriptor(stage_tone)
    assert report["jingle"]["tone_descriptor_address"] == audio.VICTORY_TONE_ADDRESS
    assert audio.VICTORY_TONE_ADDRESS == 277472 + len((ARCADE_ASSETS / "ARCADE.SEQ").read_bytes())
    assert audio.VICTORY_TONE_ADDRESS + len(descriptor) <= audio.STAGE_TON_ADDR
    for alias, source, attenuation in ((0, 0, 5), (1, 7, 2), (2, 9, 2)):
        layer, relative = sample(descriptor, alias)
        assert descriptor[layer+15] == attenuation
        assert (audio.VICTORY_TONE_ADDRESS + relative ==
                audio.STAGE_TON_ADDR + sample(stage_tone, source)[1])
    score = decode(jingle)
    assert score["end"] == 3840 and score["tempos"] == [(3840, 394737)]
    guitars = [note for note in score["notes"] if note[2] < 3]
    assert {c for _, _, c, _, _ in guitars} == {0, 1, 2}
    assert (min(n[3] for n in guitars), max(n[3] for n in guitars)) == (50, 69)
    assert {(c, v) for _, c, cc, v in score["controls"] if cc in (7, 11)} == {
        (c, 127) for c in (0, 1, 2, 4, *range(8, 16))
    }
    assert all(p == 0 for _, c, p in score["programs"] if c < 3)
    assert all(v == audio.VICTORY_TONE_BANK for _, c, cc, v in score["controls"]
               if (c < 3 or c in audio.CYMBAL_LANES) and cc == 32)
    cymbals = [(a, k) for a, b, c, k, v in score["notes"] if c in audio.CYMBAL_LANES]
    assert cymbals == [(4, 49), (480, 49), (965, 49), (1200, 52), (2280, 49)]
    bass = [n for _, _, c, n, _ in score["notes"] if c == 4]
    assert (min(bass), max(bass)) == (24, 37)
    glug = files["COMBAT/CHUG.TON"]
    layer, pcm = sample(glug, 0)
    frames, = struct.unpack_from(">H", glug, layer+8)
    assert glug[layer+3] & 0xf0 == 0x10 and glug[layer+15] == 0 and glug[layer+25] == 90
    assert report["chug"]["trimmed_source_frames"] == 0 and frames == report["chug"]["pcm_frames"]
    assert max(abs(value) for value, in struct.iter_unpack("b", glug[pcm:pcm+frames])) == 127
    layer, pcm = sample(contact, 0)
    count, = struct.unpack_from(">H", contact, layer+8)
    assert pcm == 88 and count == contact_audit["samples"] == 7005 and contact[layer+25] == 84
    assert contact[layer+3] & 0xf0 == 0x10 and contact[layer+15] == 0
    values = [value for value, in struct.iter_unpack("b", contact[pcm:pcm+count])]
    assert (min(values),max(values)) == (-120,127) and not any(contact[pcm+count:])
    assert contact_audit["address"] == report["chug"]["address"] + len(glug)
    import sys
    sys.path.insert(0, str(root.parents[1] / "tools/dance-metal"))
    from phase1b import payloads as approved_dance_payloads
    from phase1d import payloads as rebalanced_payloads
    from phase1e import payloads as sustain_payloads
    files.update(approved_dance_payloads())
    files.update(rebalanced_payloads())
    files.update(sustain_payloads())
    return files


def validate_payloads(files, mega_arcade=False, arcade_enemy_bank=False, eugene=False):
    if eugene:
        assert mega_arcade and arcade_enemy_bank
        payloads = eugene_payloads()
        for name, data in payloads.items():
            assert files[name] == data, name
        files = {name: data for name, data in files.items() if name not in payloads}
    if arcade_enemy_bank:
        roxie = roxie_payloads()
        assert len(roxie) == 2
        for name, data in roxie.items():
            assert files[name] == data, name
        files = {name: data for name, data in files.items() if name not in roxie}
    if mega_arcade:
        payloads = arcade_payloads()
        for name, (size, digest) in payloads.items():
            data = files[name]
            assert len(data) == size and sha256(data).hexdigest() == digest, name
        files = {name: data for name, data in files.items() if name not in payloads}
    if eugene:
        from boot_sprites import boot_sprites, street_tiles
        assert files["ZSTREET.BIN"] == street_tiles(files)
        assert files["ZBOOT.BIN"] == boot_sprites(files)
        root = Path(__file__).resolve().parents[1]
        assert files["TITLE.BIN"] == (root / "assets/title/TITLE.BIN").read_bytes()[89376:]
        assert files["ZTITLE.BIN"] == (root / "docs/title/phase4b1/layers/preview.rgb555").read_bytes()
        files = {k: v for k, v in files.items() if k not in ("TITLE.BIN", "ZBOOT.BIN", "ZSTREET.BIN", "ZTITLE.BIN")}
    assert "ST0.TGA" in files, "Startup requires ST0.TGA"
    remaining = EXCLUDED.intersection(files)
    assert not remaining, f"Excluded assets still present: {sorted(remaining)}"
    assert len(files) == 415, f"Expected 415 assets, found {len(files)}"
    payload = files[PICKUP]
    assert len(payload) == 1536 and sha256(payload).hexdigest() == PICKUP_SHA256, PICKUP
    payload = files[HEAVY]
    assert len(payload) == 48640 and sha256(payload).hexdigest() == HEAVY_SHA256, HEAVY
    payload = files[RAT]
    assert len(payload) == 2368 and sha256(payload).hexdigest() == RAT_SHA256, RAT
    previous = {name: data for name, data in files.items() if name not in (PICKUP, HEAVY, RAT)}
    assert payload_digest(previous) == APPROVED_PAYLOADS, "Approved disc payload inventory differs"


def validate_stage(stage, mega_arcade=False, arcade_enemy_bank=False, eugene=False):
    files = {
        path.relative_to(stage).as_posix(): path.read_bytes()
        for path in stage.rglob("*") if path.is_file() and path != stage / "0.bin"
    }
    validate_payloads(files, mega_arcade, arcade_enemy_bank, eugene)


def inspect_disc(image, removed=(), boot_executable=None):
    assert image[:16] == b"SEGA SEGASATURN " and len(image) % SECTOR == 0
    pvd = image[16 * SECTOR:17 * SECTOR]
    assert pvd[:7] == b"\x01CD001\x01"
    root = pvd[156:190]
    root_records = directory_records(image, root)
    # Saturn starts with the first program record, following dot and dot-dot
    # in the first root sector. Its LBA is assigned by the ISO authoring tool.
    first = root_records[:3]
    assert [name for name, _ in first] == [".", "..", "0.BIN"], "First program must be root 0.BIN"
    root_offset = word(root, 2) * SECTOR
    prefix = b"".join(record for _, record in first)
    assert image[root_offset:root_offset+len(prefix)] == prefix, "Boot records must be contiguous"
    boot = first[2][1]
    assert boot[33:33+boot[32]] == b"0.BIN;1", "Invalid boot identifier"
    assert boot[25] == boot[1] == boot[26] == boot[27] == 0, "Boot program must be one regular extent"
    assert int.from_bytes(image[0xf0:0xf4], "big") == BOOT_LOAD_ADDRESS, "Wrong IP.BIN program load address"

    def sectors(lba, size):
        return lba, lba+(size+SECTOR-1)//SECTOR

    # Protect the system area, volume descriptors and both byte orders of the
    # path table independently of how many sectors the directories take.
    for terminator in range(16, len(image)//SECTOR):
        header = image[terminator*SECTOR:terminator*SECTOR+7]
        assert header[1:] == b"CD001\x01", "Invalid ISO volume descriptor"
        if header[0] == 255:
            break
    else:
        raise AssertionError("Missing ISO volume descriptor terminator")
    occupied = [(0, terminator+1)]
    path_bytes = word(pvd, 132)
    for offset, order in ((140, "little"), (144, "little"), (148, "big"), (152, "big")):
        lba = int.from_bytes(pvd[offset:offset+4], order)
        if lba and path_bytes:
            occupied.append(sectors(lba, path_bytes))

    files = {}
    metadata = []
    root_names = []

    def extent(record):
        return word(record, 2), word(record, 10)

    def walk(directory, parent, prefix):
        names = []
        for name, record in (directory_records(image, directory) if prefix else root_records):
            path = prefix + name
            if path in removed:
                continue
            lba, size = extent(record)
            start = lba * SECTOR
            assert start + size <= len(image), path
            if path != "0.BIN" and size:
                occupied.append(sectors(lba, size))
            names.append(name)
            metadata.append(f"{path}\t{len(record)}\t{record[25]}\t{record[33:33 + record[32]].hex()}\n")
            if name == ".":
                assert record[25] & 2 and (lba, size) == extent(directory), path
                continue
            if name == "..":
                assert record[25] & 2 and (lba, size) == extent(parent), path
                continue
            if record[25] & 2:
                walk(record, directory, path + "/")
            elif path != "0.BIN":
                files[path] = image[start:start + size]

        if prefix:
            assert len(names) <= GFS_LIMIT, prefix
        else:
            root_names.extend(names)

    walk(root, root, "")
    lba, size = extent(boot)
    start, end = sectors(lba, size)
    assert size > 0 and end <= min(len(image)//SECTOR, word(pvd, 80)), "Invalid boot executable extent"
    assert all(end <= left or start >= right for left, right in occupied), "Boot executable overlaps another ISO extent"
    if boot_executable is not None:
        assert image[lba*SECTOR:lba*SECTOR+size] == boot_executable, "ISO boot executable differs from the native link"
    return files, metadata, root_names, word(root, 10)


def validate_disc(image, mega_arcade=False, arcade_enemy_bank=False, eugene=False, boot_executable=None):
    files, metadata, names, root_bytes = inspect_disc(image, boot_executable=boot_executable)
    assert len(names) <= GFS_LIMIT, "Root directory exceeds the GFS window"
    if mega_arcade:
        arcade_rows = tuple(f"{name}\t" for name in arcade_payloads())
        metadata = [row for row in metadata if not row.startswith(arcade_rows)]
    if arcade_enemy_bank:
        roxie_rows = tuple(f"{name}\t" for name in roxie_payloads())
        metadata = [row for row in metadata if not row.startswith(roxie_rows)]
    if eugene:
        eugene_rows = tuple(f"{name}\t" for name in eugene_payloads())
        assert names.count("TITLE.BIN") == names.count("ZBOOT.BIN") == names.count("ZSTREET.BIN") == names.count("ZTITLE.BIN") == 1
        metadata = [row for row in metadata if not row.startswith(("TITLE.BIN\t", "ZBOOT.BIN\t", "ZSTREET.BIN\t", "ZTITLE.BIN\t"))]
        metadata = [row for row in metadata if not row.startswith(eugene_rows)]
    assert len(names) == 234 + 4 * int(eugene) and root_bytes == ROOT_BYTES, "Root directory geometry changed"
    for name, index in ROOT_LOOKUPS.items():
        assert index < GFS_LIMIT and names[index] == name, (name, index)
    pickup_records = [row for row in metadata if row.startswith(PICKUP + "\t")]
    assert pickup_records == [f"{PICKUP}\t46\t0\t{b'MJUICE.BIN;1'.hex()}\n"], pickup_records
    heavy_records = [row for row in metadata if row.startswith(HEAVY + "\t")]
    assert heavy_records == [f"{HEAVY}\t44\t0\t{b'HEAVY.BIN;1'.hex()}\n"], heavy_records
    rat_records = [row for row in metadata if row.startswith(RAT + "\t")]
    assert rat_records == [f"{RAT}\t46\t0\t{b'RATBIRD.BIN;1'.hex()}\n"], rat_records
    previous = [row for row in metadata if not row.startswith((PICKUP + "\t", HEAVY + "\t", RAT + "\t"))]
    assert sha256("".join(previous).encode()).hexdigest() == APPROVED_RECORDS, "ISO directory records or order changed"
    validate_payloads(files, mega_arcade, arcade_enemy_bank, eugene)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--stage", type=Path)
    source.add_argument("--disc", type=Path)
    parser.add_argument("--boot-executable", type=Path, help="byte-check the ISO first program against the native link")
    parser.add_argument("--mega-arcade", action="store_true")
    parser.add_argument("--arcade-enemy-bank", action="store_true")
    parser.add_argument("--eugene", action="store_true")
    args = parser.parse_args()
    if args.stage:
        if args.boot_executable:
            parser.error("--boot-executable requires --disc")
        validate_stage(args.stage, args.mega_arcade, args.arcade_enemy_bank, args.eugene)
        print("PASS Noah production staging: exactly the approved legacy RUN and street exclusions")
    else:
        boot_executable = args.boot_executable.read_bytes() if args.boot_executable else None
        validate_disc(args.disc.read_bytes(), args.mega_arcade, args.arcade_enemy_bank, args.eugene, boot_executable)
        print("PASS Noah production disc: exact assets and directory records, required lookups within GFS window")
