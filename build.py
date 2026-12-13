"""Build the local QMOD using LLVM and arm64 Bionic libraries from the target Quest."""
from pathlib import Path
from shutil import which
from subprocess import run
from zipfile import ZipFile, ZIP_DEFLATED
import hashlib
import json

src = Path(__file__).resolve().parent
out = src / "build"
out.mkdir(parents=True, exist_ok=True)
manifest = json.loads((src / "mod.json").read_bytes())
lib, = manifest["modFiles"]
cover = manifest["coverImage"]
cover_bytes = (src / cover).read_bytes()
run(["clang", "--target=aarch64-linux-android24", "-DBIONIC_ABI_ONLY", "-ffreestanding",
     "-fPIC", "-fvisibility=hidden", "-Oz", "-Wall", "-Werror", "-c", src / "literalfix.c",
     "-o", "fix.o"], cwd=out, check=True)
run([which("ld.lld"), "-shared", "--hash-style=both", "-z", "now", "-z", "relro", "-z", "defs",
     "-z", "max-page-size=16384", "-soname", lib, "-s", "-o", lib, "fix.o", "libc.so",
     "libdl.so", "liblog.so"], cwd=out, check=True)
target = src / ("LiteralFix-" + manifest["version"] + ".qmod")
with ZipFile(target, "w", ZIP_DEFLATED) as z:
    z.writestr("mod.json", json.dumps(manifest, indent=2))
    z.write(out / lib, lib)
    z.writestr(cover, cover_bytes)
with ZipFile(target) as z:
    assert z.testzip() is None and z.read(lib) == (out / lib).read_bytes()
    assert json.loads(z.read("mod.json")) == manifest
    assert z.read(cover) == cover_bytes
print(target.name, target.stat().st_size, hashlib.sha256(target.read_bytes()).hexdigest())
