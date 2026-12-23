"""Build the Mastering Materia (Remake) release zip from the built DLL. Prints its hash and contents.

    python tools/make_release.py <version> [--installed <game folder>]

The zip holds End/Binaries/Win64/ue4ss/Mods/MasteringMateria/ (dlls/main.dll and an empty enabled.txt, so mods.txt needs
no line), the player README (build/release/README-in-zip.txt), the licence and the changelog. With --installed, the DLL
must be identical to the one installed in that game folder (the one tested), and no test file may be there.
"""
import hashlib, pathlib, sys, zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
MOD = "End/Binaries/Win64/ue4ss/Mods/MasteringMateria"
version = sys.argv[1]
dll = ROOT / "build" / "native" / "Release" / "main.dll"
sha = lambda p: hashlib.sha256(pathlib.Path(p).read_bytes()).hexdigest()
source = (ROOT / "native/src/dllmain.cpp").read_text(encoding="utf-8")
if f'ModVersion = STR("{version}")' not in source or f"for Remake {version}\"" not in source:
    raise SystemExit(f"dllmain.cpp does not say version {version}")
if f"for Remake {version}".encode() not in dll.read_bytes():
    raise SystemExit(f"main.dll was not built from version {version}: build first")
if f"## {version}" not in (ROOT / "CHANGELOG.md").read_text(encoding="utf-8"):
    raise SystemExit(f"CHANGELOG.md has no {version}")
if "--installed" in sys.argv:
    installed = pathlib.Path(sys.argv[sys.argv.index("--installed") + 1]) / MOD
    if sha(installed / "dlls/main.dll") != sha(dll):
        raise SystemExit("main.dll differs from the installed, tested file: reinstall and retest first")
    if (installed / "dev.txt").exists():
        raise SystemExit("the installed copy has dev.txt: that was a test install, not the release")
    print("main.dll matches the installed file")
out = ROOT / "build" / "release" / f"MasteringMateria-Remake-v{version}.zip"
crlf = lambda p: (ROOT / p).read_text(encoding="utf-8").replace("\r\n", "\n").replace("\n", "\r\n")
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
    z.write(dll, f"{MOD}/dlls/main.dll")
    z.writestr(f"{MOD}/enabled.txt", "")
    z.writestr("README-MasteringMateria.txt", crlf("build/release/README-in-zip.txt"))
    z.writestr("LICENSE-MasteringMateria.txt", crlf("LICENSE"))
    z.writestr("CHANGELOG-MasteringMateria.md", crlf("CHANGELOG.md"))
print(out, out.stat().st_size, sha(out))
print("main.dll", sha(dll))
with zipfile.ZipFile(out) as z:
    for i in z.infolist():
        print(f"{i.file_size:>10}  {i.filename}")
