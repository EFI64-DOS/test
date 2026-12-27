#!/bin/sh
# Run from the workspace root. The normal boot disk never includes the probes.
set -eu
out=${1:-cmake-build-debug}
llvm=${LLVM_BIN:-/opt/homebrew/opt/llvm/bin}
lld=${LLD_LINK:-/opt/homebrew/opt/lld/bin/lld-link}
newlib=${NEWLIB_DIR:-/usr/local/efi64dos-newlib/x86_64-elf}
cmake --build "$out" --target bootdisk RING3.EXE -j4
"$llvm/clang" --target=x86_64-unknown-windows -ffreestanding -fno-stack-protector \
    -mno-red-zone -U_WIN32 -U_WIN64 -D__wchar_t=__newlib_wchar_t \
    -Inewlib/include -I"$newlib/include" -c test/src/peprobe.c -o "$out/probe.obj"
"$lld" -nodefaultlib -subsystem:native -entry:start -fixed:no \
    "-out:$out/PROBE.EXE" "$out/probe.obj"
printf '%s\r\n' ring3 'ring3 l' 'ring3 w' 'ring3 x' 'ring3 s' 'probe n' dir >"$out/ring3.bat"
python3 qemu/make_boot_disk.py "$out/legacy/fatboot.bin" "$out/BOOTX64.EFI" \
    "$out/KERNEL.EXE" boot/blcfg.plist "$out/ring3.img" --efsctl "$out/legacy/efsctl" \
    --autoexec "$out/ring3.bat" --app "$out/RING3.EXE" --app "$out/PROBE.EXE" \
    --app "$out/CURSES.EXE" --app "$out/HELLO.EXE"
