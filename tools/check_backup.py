#!/usr/bin/env python3
"""Check M-Flasher backups of an FM-1 before anything is written to it. It reads files; it never talks to the FM-1.

    python3 -I tools/check_backup.py FIRST.bin SECOND.bin

Two backups made one after the other must be the same, whole, and match the .json files saved beside them."""
import hashlib
import json
import os
import re
import sys

SIZE = 1 << 20


def main(paths):
    if len(paths) != 2:
        return print(__doc__) or 2
    bad, data = [], []
    for p in paths:
        d = open(p, "rb").read()
        data.append(d)
        h = hashlib.sha256(d).hexdigest()
        blank = sum(d[i:i + 4096] == b"\xff" * 4096 for i in range(0, len(d), 4096))
        print(f"{os.path.basename(p)}\n   {len(d)} bytes, {blank} of {len(d) // 4096} sectors blank, sha256 {h}")
        if len(d) != SIZE:
            bad.append(f"{p}: {len(d)} bytes, not {SIZE}")
        if blank > 200 or len(set(d[:4096])) < 16:
            bad.append(f"{p}: nearly empty, or no boot area")
        if "-partial" in p:
            bad.append(f"{p}: M-Flasher marked it partial")
        j = os.path.splitext(p)[0] + ".json"
        if not os.path.exists(j):
            bad.append(f"{j} is missing: M-Flasher needs it to restore")
            continue
        text = open(j).read()
        meta = json.loads(text)
        if h not in re.findall(r"[0-9a-f]{64}", text.lower()):
            bad.append(f"{j}: its sha256 is not this file's")
        print("   " + ", ".join(f"{k}: {v}" for k, v in meta.items() if isinstance(v, (str, int)) and len(str(v)) < 60))
    if os.path.realpath(paths[0]) == os.path.realpath(paths[1]):
        bad.append("the same file twice: make two backups")
    elif data[0] != data[1]:
        n = [i for i in range(0, min(map(len, data)), 4096) if data[0][i:i + 4096] != data[1][i:i + 4096]]
        bad.append(f"the two backups differ in {len(n)} sectors: " + " ".join(f"{i:#x}" for i in n[:12]))
    for b in bad:
        print("PROBLEM: " + b)
    print("NOT SAFE: do not install anything yet" if bad else "GOOD: two whole, equal backups")
    return bool(bad)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
