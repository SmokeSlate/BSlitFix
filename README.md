# BSlitFix | Literal Fix 0.1.0

Experimental Scotland2 early mod for Beat Saber 1.40.8_7379 on Quest ARM64.

The mod checks each filename, GNU build ID, segment and eight instructions before replacing one address calculation in a private memory page. The new instruction adds the masked offset as a signed 32-bit value. Files on disk stay unchanged. The mod relies on Scotland2 opening late libraries before calling early mods' late_load. 

## Build

Use Python 3, Clang and LLD 19. Run these commands from the BSlitFix repository root with the target Quest selected via ANDROID_SERIAL. The archive contains the mod library, `mod.json` and `cover.png`.

~~~powershell
New-Item -ItemType Directory -Force build
adb pull /apex/com.android.runtime/lib64/bionic/libc.so build/libc.so
adb pull /apex/com.android.runtime/lib64/bionic/libdl.so build/libdl.so
adb pull /system/lib64/liblog.so build/liblog.so
python build.py
~~~

The build writes LiteralFix-0.1.0.qmod to the repository root.

For standalone verification, use a dedicated empty test folder. Never install the synthetic targets into Beat Saber. In build, run the following after setting QMOD_DIR to a folder containing the original chroma.qmod and NoodleExtensions.qmod releases.

~~~powershell
python ../fixtures.py "$env:QMOD_DIR"
clang --target=aarch64-linux-android24 -ffreestanding -fPIE -O2 -c ../test.c -o test.o
ld.lld -pie --dynamic-linker /system/bin/linker64 -o verify test.o libc.so libdl.so
~~~

Copy verify, libliteralfix.so and the two generated probe libraries to the dedicated test folder under /data/local/tmp. Give verify execute permission and run it from that directory on the Quest.


This mod was generated using GPT-6.3-Astra and verified by a human.
