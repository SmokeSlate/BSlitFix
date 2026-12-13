"""Build standalone test libraries from the cached release instruction windows."""
import hashlib
from pathlib import Path
import subprocess
import sys
import shutil
from zipfile import ZipFile

for name, site, expected in [
    ("chroma", 0x333e88, "ff20ca0c0a8849800efb4b9815c6e5783a4de124a7478657162bbcd8f63296c8"),
    ("NoodleExtensions", 0x2a5554, "fde7d97f9b975928be3c6720f6549e27d1e6e6a01ec6bbca41d977a009fc5e2f"),
    ("custommodels", 0x31e57c, "4f5de035f535dc118c6834634516b8aa31a3344122d71e38273f709751330a4a"),
    ("playlistcore", 0x34810c, "967be7b0b753858d9d2848141ce943e6f42b4adbb5e9b65c656324c4895e03f7"),
    ("replay", 0x39a170, "b725a92973eaaf3db067e693c3116c86efd014576912598bca02cde2c5b376fc"),
]:
    archive = Path(sys.argv[1]) / (name + ".qmod")
    assert hashlib.sha256(archive.read_bytes()).hexdigest() == expected
    lib = "lib" + name.lower() + ".so"
    with ZipFile(archive) as z:
        data = z.read(lib)
    build = data[0x2e0:0x2f4].hex()
    window = data[site:site + 32]
    # x11 = 0 means the original b.gt is never taken for our positive base.
    base, instruction = ("x20", "x19") if name in ("replay", "playlistcore", "custommodels") else ("x19", "x24")
    text = f"""
.section .probe,"ax"
.global probe
.type probe,%function
probe:
stp {base},{instruction},[sp,#-16]!
mov {base},x0
mov {instruction},x1
mov x11,xzr
.byte {','.join(map(str, window))}
mov x0,x1
ldp {base},{instruction},[sp],#16
ret
"""
    subprocess.run(["clang", "--target=aarch64-linux-android24", "-x", "assembler",
                    "-c", "-", "-o", "probe.o"], input=text.encode(), check=True)
    subprocess.run([shutil.which("ld.lld"), "-shared", "--build-id=0x" + build,
                    "--section-start=.note.gnu.build-id=0x2d0",
                    f"--section-start=.probe={site-16:#x}", "-soname", lib, "probe.o",
                    "-o", lib], check=True)
