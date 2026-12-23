"""Offline check of Mastering Materia's game-code pattern (native/src/sites.hpp) against Remake executables.

    python -I tools/check_patterns.py <ff7remake_.exe> [<another exe> ...]

Reads each file only. It counts the pattern's matches in the .text section and, for a single match, prints what the mod
reads from the matched code: the save object global, the object's size, the inventory offset and AddItemNum. Exit code
0 when the pattern is unique in every file and its two references to the global agree.
"""
import pathlib
import re
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = (ROOT / "native" / "src" / "sites.hpp").read_text(encoding="utf-8")


def pattern():
    m = re.search(r"RewardItem =\s*((?:\"[0-9A-F? ]+\"\s*)+);", SRC)
    return " ".join("".join(re.findall(r'"([^"]*)"', m.group(1))).split())


def offsets():
    m = re.search(r"SaveLoad = (0x\w+), ObjectSize = (0x\w+), SaveStore = (0x\w+), Inventory = (0x\w+), AddCall = (0x\w+);", SRC)
    return [int(x, 16) for x in m.groups()]


def text_section(data):
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    count = struct.unpack_from("<H", data, pe + 6)[0]
    opt = struct.unpack_from("<H", data, pe + 20)[0]
    sec = pe + 24 + opt
    for i in range(count):
        name, vsize, va, rsize, raw = struct.unpack_from("<8sIIII", data, sec + i * 40)
        if name.rstrip(b"\0") == b".text":
            return va, raw, min(vsize, rsize)
    raise SystemExit("no .text section")


def main():
    rx = re.compile(b"".join(b"." if t == "??" else re.escape(bytes([int(t, 16)])) for t in pattern().split()), re.DOTALL)
    save_load, size_at, save_store, inv_at, call_at = offsets()
    ok = True
    for path in sys.argv[1:]:
        data = pathlib.Path(path).read_bytes()
        va, raw, size = text_section(data)
        text = data[raw:raw + size]
        hits = [m.start() for m in rx.finditer(text)]
        print(path)
        if len(hits) != 1:
            print(f"    RewardItem {len(hits)} match(es)")
            ok = False
            continue
        o = hits[0]
        rva = va + o

        def rel(at, end):
            return rva + end + struct.unpack_from("<i", text, o + at)[0]

        loaded = rel(save_load + 3, save_load + 7)
        stored = rel(save_store + 3, save_store + 7)
        obj = struct.unpack_from("<I", text, o + size_at + 1)[0]
        inv = struct.unpack_from("<I", text, o + inv_at + 3)[0]
        add = rel(call_at + 1, call_at + 5)
        same = loaded == stored
        ok &= same
        print(f"    RewardItem +0x{rva:x}: save object global +0x{loaded:x} ({'read and written' if same else 'MISMATCH +0x%x' % stored}), "
              f"size 0x{obj:x}, inventory +0x{inv:x}, AddItemNum +0x{add:x}")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
