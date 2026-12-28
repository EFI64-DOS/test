#!/bin/sh
# Run from the workspace root. The normal boot disk never includes the probes.
set -eu
out=${1:-cmake-build-debug}
llvm=${LLVM_BIN:-/opt/homebrew/opt/llvm/bin}
lld=${LLD_LINK:-/opt/homebrew/opt/lld/bin/lld-link}
cmake --build "$out" --target bootdisk RING3.EXE -j4
"$llvm/clang" --target=x86_64-unknown-windows -ffreestanding -fno-stack-protector \
    -mno-red-zone -U_WIN32 -U_WIN64 -nostdlibinc \
    -I"$out/musl-libc/edos/include" -c test/src/peprobe.c -o "$out/probe.obj"
"$lld" -nodefaultlib -subsystem:native -entry:start -fixed:no \
    "-out:$out/PROBE.EXE" "$out/probe.obj"
mkdir -p "$out/ring3-init"
cp -R runit/etc runit/include "$out/ring3-init/"
printf '%s\n' ring3 'ring3 l' 'ring3 w' 'ring3 x' 'ring3 s' 'probe n' ls >"$out/ring3-init/etc/runit/1"
python3 qemu/make_boot_disk.py "$out/legacy/fatboot.bin" "$out/BOOTX64.EFI" \
    "$out/KERNEL.EXE" boot/blcfg.plist "$out/ring3.img" --efsctl "$out/legacy/efsctl" \
    --shell "$out/sh.exe" --setup "$out/SETUP.EXE" --init-tree "$out/ring3-init" \
    --app "$out/RUNIT.EXE" --app "$out/RUNSVDIR.EXE" --app "$out/LOGIN.EXE" \
    --app "$out/RING3.EXE" --app "$out/PROBE.EXE" \
    --app "$out/CURSES.EXE" --app "$out/HELLO.EXE"
