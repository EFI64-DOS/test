#!/bin/sh
# Opt-in disposable pressure image. Run from the workspace root.
set -eu
out=${1:-cmake-build-debug}
cmake --build "$out" --target bootdisk OOM.EXE -j4
python3 -c 'import sys; open(sys.argv[1],"wb").truncate(8 << 20)' "$out/pressure.bin"
python3 qemu/make_boot_disk.py "$out/legacy/fatboot.bin" "$out/BOOTX64.EFI" \
    "$out/KERNEL.EXE" boot/blcfg.plist "$out/oom.img" --efsctl "$out/legacy/efsctl" \
    --shell "$out/sh.exe" --setup "$out/SETUP.EXE" --hello "$out/HELLO.EXE" \
    --init-tree runit --app "$out/RUNIT.EXE" --app "$out/RUNSVDIR.EXE" --app "$out/LOGIN.EXE" \
    --app "$out/OOM.EXE" --app "$out/pressure.bin"
