"""Build standalone test libraries from the two cached release instruction windows."""
import hashlib
from pathlib import Path
import subprocess
import sys
import shutil
from zipfile import ZipFile

for name, site, expected in [
    ("chroma", 0x333e88, "ff20ca0c0a8849800efb4b9815c6e5783a4de124a7478657162bbcd8f63296c8"),
    ("NoodleExtensions", 0x2a5554, "fde7d97f9b975928be3c6720f6549e27d1e6e6a01ec6bbca41d977a009fc5e2f"),
]:
    archive = Path(sys.argv[1]) / (name + ".qmod")
    assert hashlib.sha256(archive.read_bytes()).hexdigest() == expected
    lib = "lib" + name.lower() + ".so"
    with ZipFile(archive) as z:
        data = z.read(lib)
    build = data[0x2e0:0x2f4].hex()
    window = data[site:site + 32]
    # x11 = 0 means the original b.gt is never taken for our positive base.
    text = f"""
.section .probe,"ax"
.global probe
.type probe,%function
probe:
stp x19,x24,[sp,#-16]!
mov x19,x0
mov x24,x1
mov x11,xzr
.byte {','.join(map(str, window))}
mov x0,x1
ldp x19,x24,[sp],#16
ret
"""
    subprocess.run(["clang", "--target=aarch64-linux-android24", "-x", "assembler",
                    "-c", "-", "-o", "probe.o"], input=text.encode(), check=True)
    subprocess.run([shutil.which("ld.lld"), "-shared", "--build-id=0x" + build,
                    "--section-start=.note.gnu.build-id=0x2d0",
                    f"--section-start=.probe={site-16:#x}", "-soname", lib, "probe.o",
                    "-o", lib], check=True)
