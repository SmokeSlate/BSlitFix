# BSlitFix | Literal Fix 0.1.1

Experimental Scotland2 early mod for Beat Saber 1.40.8_7379 on Quest ARM64.

This build supports the Quest releases of Chroma 2.10.3, Noodle Extensions 1.6.3, Replay 0.5.2, Custom Models 1.2.1 and PlaylistCore 1.5.5. Install the original mods separately.

Replay, Custom Models and PlaylistCore use X20 for the base address where Chroma and Noodle Extensions use X19. In all five, masking a negative offset leaves the upper 32 bits clear. Adding that value as an unsigned offset reads 4 GiB too high. Literal Fix sign-extends the masked offset before adding it to the correct base.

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

The build writes LiteralFix-0.1.1.qmod to the repository root.

For standalone verification, use a dedicated empty test folder. Never install the synthetic targets into Beat Saber. In build, run the following after setting QMOD_DIR to a folder containing the original chroma.qmod, NoodleExtensions.qmod, replay.qmod, custommodels.qmod and playlistcore.qmod releases.

~~~powershell
python ../fixtures.py "$env:QMOD_DIR"
clang --target=aarch64-linux-android24 -ffreestanding -fPIE -O2 -c ../test.c -o test.o
ld.lld -pie --dynamic-linker /system/bin/linker64 -o verify test.o libc.so libdl.so
~~~

Copy verify, libliteralfix.so and the five generated probe libraries to the dedicated test folder under /data/local/tmp. Give verify execute permission and run it from that directory on the Quest.

The verifier reproduces the six recorded bad addresses before applying the fix. It then calls the fix twice and checks all 524,288 signed literal offsets for each target. Check the game log for a LiteralFix entry saying `applied` for each installed target.

The original 0.1.0 mod was generated using GPT-6.3-Astra and verified by a human.
