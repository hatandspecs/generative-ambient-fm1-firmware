#!/usr/bin/env python3
"""Can this firmware package run on this FM-1? It reads files; it never talks to the FM-1.

    python3 -I tools/check_firmware.py PACKAGE.fwsc [--backup BACKUP.bin]

--backup: a backup of the FM-1 it is meant for. Its .json names the model, the flash chip and the chip key; without it
the usual FM-1 values stand in. Exit code 0: nothing speaks against it. 1: do not install, with the reasons. 2: usage."""
import argparse
import binascii
import hashlib
import json
import os
import struct
import sys

BLOCK, KEEP = 0x30, 0x2F                # one identity byte after each of the first blocks of 0x2F bytes
SECTOR, BOOT_AREA, FLASH = 0x1000, 0x4000, 1 << 20
UNIT_DATA = 0xFF000                     # the unit's own keys and Bluetooth address
CHIP, CHIP_KEY = b"AC791N", 0x980F
MODELS = ("FM-1", "MiniFM")
RESOURCE = 101
CHIPS = {"856014": "Puya P25Q80 (old)", "B36014": "UC25HQ80 (new)"}


class Bad(Exception):
    pass


def crc(b):
    return binascii.crc_hqx(b, 0)


def keystream(key, n):
    out = bytearray()
    for _ in range(n):
        out.append(key & 0xFF)
        key = (key << 1 ^ (0x1021 if key & 0x8000 else 0)) & 0xFFFF
    return bytes(out)


def enc(b, key=0xFFFF):
    k = keystream(key, len(b))
    return (int.from_bytes(b, "little") ^ int.from_bytes(k, "little")).to_bytes(len(b), "little")


def cstr(b):
    return "".join(chr(c) if 32 < c < 127 else "?" for c in b.split(b"\0", 1)[0])


def what_else(raw, path):
    """a likely wrong file, said in words"""
    if not raw:
        return "the file is empty"
    if raw[:2] == b"PK":
        return "this is a zip archive: unpack it and choose the .fwsc file inside"
    if raw[:2] == b"\x1f\x8b":
        return "this is a gzip archive: unpack it and choose the .fwsc file inside"
    if raw[:4] == b"\x7fELF":
        return "this is a program before packaging (.elf): choose the .fwsc file"
    if raw[:512].lstrip()[:1] == b"<":
        return "this is a web page, so the download went wrong: download the .fwsc file itself"
    if len(raw) == FLASH:
        return "this is the size of a whole flash backup: put a backup back with fm1.sh --restore"
    if not path.lower().endswith(".fwsc"):
        return "this is not an FM-1 firmware package (.fwsc)"
    return None


def parse(raw, path):
    """-> identity, chip name, [(type, name, flash address, data)]; Bad when the package is damaged"""
    wrong = what_else(raw, path)
    if len(raw) < 0x1000:
        raise Bad(wrong or f"only {len(raw)} bytes: too short for a firmware package")
    head = enc(raw[:KEEP] + raw[BLOCK:0x41])
    if crc(head[2:]) != struct.unpack_from("<H", head)[0]:
        raise Bad(wrong or "the package header fails its checksum: a damaged file, or not an FM-1 package")
    list_crc, size, count = struct.unpack_from("<HIH", head, 2)
    n = len(raw) - size
    if n < 0:
        raise Bad(f"the package is cut short: it holds {len(raw)} bytes and its header names {size}. Download or build it again")
    if n < 20 or n > len(raw) // BLOCK:
        raise Bad(f"the file length does not fit its header ({len(raw)} bytes for an image of {size})")
    ident = ""
    for i in range(n):
        m = raw[i * BLOCK + KEEP]
        if m == 0x7D:
            break
        ident += chr((m - i - 1) & 0xFF)
    image = b"".join(raw[i * BLOCK:i * BLOCK + KEEP] for i in range(n)) + raw[n * BLOCK:]
    lst = image[0x40:0x40 + 0x50 * count]
    if len(lst) != 0x50 * count or crc(lst) != list_crc:
        raise Bad("the package's list of files fails its checksum: the file is damaged")
    files = []
    for i in range(count):
        e = enc(lst[i * 0x50:(i + 1) * 0x50])
        typ, _, want, _, off, ln = struct.unpack_from("<HHHHII", e)
        addr, name = struct.unpack_from("<I", e, 0x14)[0], cstr(e[0x40:]) or "unnamed"
        if off + ln > len(image):
            raise Bad(f"{name} reaches past the end of the package: the file is damaged")
        d = image[off:off + ln]
        # only what is installed: M-VAVE's own package has wrong checksums on parts that no installer writes
        if crc(d) != want and ((typ == 0 and name == "flash.bin") or typ == RESOURCE):
            raise Bad(f"{name} inside the package fails its checksum: the file is damaged")
        files.append((typ, name, addr, d))
    return "".join(c if 32 <= ord(c) < 127 else "?" for c in ident), cstr(head[16:32]), files


def app_read(flash, off, n, key):
    """n plain bytes at off of the firmware area, which is scrambled per 32 bytes with the chip key"""
    a, out = off - off % 32, bytearray()
    while a < off + n:
        b = flash[BOOT_AREA + a:BOOT_AREA + a + 32]
        out += enc(b, (key ^ a >> 2) & 0xFFFF)
        a += 32
    return bytes(out[off % 32:off % 32 + n])


def app_files(flash, key):
    """[(name, attribute, address, length, checksum)] of the firmware area; empty with a wrong key"""
    out = []
    for i in range(16):
        e = app_read(flash, 32 * i, 32, key)
        if len(e) < 32 or crc(e[2:]) != struct.unpack_from("<H", e)[0]:
            break
        want, addr, ln, attr = struct.unpack_from("<HIIB", e, 2)
        out.append((cstr(e[16:]), attr, addr, ln, want))
    return out


def unit_of(backup):
    j = os.path.splitext(backup)[0] + ".json"
    try:
        with open(j) as f:
            meta = json.load(f)
        return meta["model"], int(meta["chip key"], 16), meta["flash"].upper().removeprefix("0X")
    except (OSError, ValueError, KeyError, AttributeError) as e:
        raise Bad(f"cannot tell which FM-1 the backup is from: {j}: {type(e).__name__} {e}") from None


def beside(path):
    """fm1-base writes firmware.json beside a package; it names the flash chips the firmware can save on"""
    try:
        with open(os.path.join(os.path.dirname(os.path.abspath(path)), "firmware.json")) as f:
            m = json.load(f)
        if m["id"] == os.path.splitext(os.path.basename(path))[0]:
            return [str(x).upper().removeprefix("0X") for x in m["hardware"]["flash"]]
    except (OSError, ValueError, KeyError, TypeError, AttributeError):
        pass
    return None


def check(path, backup):
    bad, notes = [], []

    def test(ok, good, wrong):
        print(f"  ok    {good}" if ok else f"  FAIL  {wrong}")
        if not ok:
            bad.append(wrong)
        return ok

    with open(path, "rb") as f:
        raw = f.read(FLASH * 16 + 1)
    print(f"{path}\n  {len(raw)} bytes, sha256 {hashlib.sha256(raw).hexdigest()}")
    model, key, chip = unit_of(backup) if backup else ("FM-1", CHIP_KEY, None)
    ident, soc, files = parse(raw, path)
    print(f"  ok    whole: header, file list and installed parts match their checksums")
    target = ident.rsplit("_", 1)[0]
    if test(target in MODELS, f"made for the FM-1 (identity {ident})", f"made for the {target or 'unnamed'}, not the FM-1 (identity {ident!r})"):
        if target != "FM-1":
            notes.append(f"it names the {target}, a relative of the FM-1: the screen or keys may differ")
    if backup:
        test("FM-1" in model, "the backup is from an FM-1", f"the backup is from a {model}, not an FM-1")
    test(ident != "FM-1_099", "a firmware, not a boot loader installer",
         "this installs a boot loader, not a firmware. Use: m-flasher bootloader")
    test(soc == CHIP.decode(), f"for the FM-1's processor ({soc})", f"for another processor ({soc or 'unnamed'}); the FM-1 has an {CHIP.decode()}")
    flash = next((d for t, n, _, d in files if t == 0 and n == "flash.bin"), None)
    if not test(flash is not None, "has a firmware image", "has no firmware image (flash.bin): it cannot be installed this way"):
        return bad, notes
    size = len(flash)
    if not test(size > BOOT_AREA and size % SECTOR == 0, f"image of {size // 1024} KB in whole sectors", f"its image has an impossible size, {size} bytes"):
        return bad, notes
    test(size <= UNIT_DATA, f"stays below this unit's own data (ends at {size:#x})",
         f"its image ends at {size:#x} and would overwrite the unit's own keys at {UNIT_DATA:#x}")
    apps = [a for a in app_files(flash, key) if a[1] == 0x82]
    if test(apps, f"unlocks with the chip key {key:#06x}", f"does not unlock with this FM-1's chip key {key:#06x}: it would not start"):
        for name, _, addr, ln, want in apps:
            whole = BOOT_AREA + addr + ln <= size
            test(whole and crc(app_read(flash, addr, ln, key)) == want, f"{name} is whole ({ln // 1024} KB)",
                 f"{name} inside the firmware is " + ("damaged: it would not start" if whole else "longer than the image"))
        test(any(a[0] == "app.bin" for a in apps), "has a program (app.bin)", "has no program (app.bin): nothing would start")
    for t, name, addr, d in files:
        if t == RESOURCE and not addr:
            notes.append(f"{name} ({len(d) // 1024} KB) does not say where it goes, so M-Flasher leaves it out. If the firmware "
                         "then reports missing data, it needs its own installer")
        elif t == RESOURCE:
            test(addr >= size and addr + len(d) <= UNIT_DATA, f"{name} fits at {addr:#x}",
                 f"{name} would land at {addr:#x} to {addr + len(d):#x}, over the firmware or the unit's own data")
    known = beside(path)
    if chip:
        label = CHIPS.get(chip, "unknown")
        if known is not None:
            test(chip in known, f"supports this unit's flash chip, 0x{chip} {label}",
                 f"this unit's flash chip is 0x{chip} {label}; the firmware supports {', '.join('0x' + k for k in known) or 'none'}")
        else:
            notes.append(f"the package does not say whether it supports flash chip 0x{chip} {label}."
                         + ("" if chip == "856014" else " Some firmwares cannot save on it, or do not start: ask its author first"))
    return bad, notes


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("package")
    ap.add_argument("--backup")
    a = ap.parse_args()
    try:
        bad, notes = check(a.package, a.backup)
    except (Bad, OSError) as e:
        print(f"  FAIL  {e}")
        bad, notes = [str(e)], []
    for n in notes:
        print(f"  note  {n}")
    print(f"NOT COMPATIBLE: {len(bad)} problem{'s' * (len(bad) != 1)}, listed above" if bad else "COMPATIBLE: nothing in the package speaks against it")
    return bool(bad)


if __name__ == "__main__":
    sys.exit(main())
