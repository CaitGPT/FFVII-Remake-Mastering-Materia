"""Make UE4SS.def (for lib.exe) from the exports of the UE4SS.dll the mod will run with.

    python tools/make_import_lib.py <UE4SS.dll> <out.def>
    python tools/make_import_lib.py --check <UE4SS.dll> <mod main.dll>   # every UE4SS import of the mod is exported

Reads the DLLs only. Needs pefile.
"""
import sys

import pefile


def exports(path):
    pe = pefile.PE(path, fast_load=True)
    pe.parse_data_directories([pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]])
    code = [(s.VirtualAddress, s.VirtualAddress + s.Misc_VirtualSize) for s in pe.sections if s.Characteristics & 0x20000000]
    return {e.name.decode(): any(a <= e.address < b for a, b in code) for e in pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name}


def main():
    if sys.argv[1] == "--check":
        have = exports(sys.argv[2])
        pe = pefile.PE(sys.argv[3])
        need = [i.name.decode() for d in pe.DIRECTORY_ENTRY_IMPORT if d.dll.lower() == b"ue4ss.dll" for i in d.imports]
        missing = [n for n in need if n not in have]
        print(f"{len(need)} UE4SS imports, {len(missing)} missing", *missing, sep="\n")
        sys.exit(1 if missing or not need else 0)
    names = exports(sys.argv[1])
    with open(sys.argv[2], "w", encoding="ascii", newline="\r\n") as f:
        f.write("LIBRARY UE4SS.dll\nEXPORTS\n")
        for n, code in sorted(names.items()):
            f.write(f"    {n}{'' if code else ' DATA'}\n")
    print(len(names), "exports")


if __name__ == "__main__":
    main()
