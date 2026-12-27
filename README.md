# EFI64-DOS Example programs

Builds the native [hello](src/hello.c), [framebuffer](src/sketch.c) and [curses](src/curses.c) examples. The Java and DOS assembly examples in `src/` are separate from those native targets.

## Build with the EFI64-DOS SDK

With the [EFI64-DOS SDK](https://github.com/EFI64-DOS/system#install-the-userland-sdk) and matching target Newlib installed on Apple Silicon macOS, you can build this repository independently. Run these commands from `test/`.

```sh
cmake -S . -B build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=/usr/local/efi64dos-sdk/lib/cmake/efi64dos/efi64dos-toolchain.cmake
cmake --build build -j4
```

## Workspace build

This repository is part of the [EFI64-DOS organization](https://github.com/EFI64-DOS). Follow the [workspace clone instructions](https://github.com/EFI64-DOS/system#clone-the-workspace) and [build prerequisites](https://github.com/EFI64-DOS/system#build). Keep `test/` alongside `system/` and run the following commands from their parent directory.

```sh
cmake -S system -B cmake-build-debug -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/system/x86_64-efi-toolchain.cmake"
cmake --build cmake-build-debug --target HELLO.EXE SKETCH.EXE CURSES.EXE -j4
```

## Ring 3 checks

From the configured workspace with bundled programs enabled, build a separate
test image and boot it with NX support.

```sh
sh test/ring3.sh cmake-build-debug
qemu-system-x86_64 -cpu max -m 512 -nic none -serial stdio \
  -drive file=cmake-build-debug/ring3.img,format=raw,if=ide,snapshot=on
```

Choose option 1. AUTOEXEC runs the EDOS probes and a PE32+ parent and child.
The EDOS program checks CPL, rejects inaccessible syscall buffers and sleeps
across a scheduler switch. Expected page fault codes below are hexadecimal.

| Command | Expected result |
| --- | --- |
| `ring3` | Read at 0xffff800000000000 faults with 04 |
| `ring3 l` | Supervisor identity mapping at 0x200000 faults with 05 |
| `ring3 w` | Write to RX code faults with 07 |
| `ring3 x` | Stack instruction fetch faults with 15 on NX hardware |
| `ring3 s` | Normal exit with 0 |
| `probe n` | Child faults with 04. Parent checks private data and returns 42 |

Each fault exits the offending program with 142. Check that the directory
listing follows and run `curses`, then press Q to exit.

## License

Original EFI64-DOS contributions use [GPL-2.0-only](LICENSE).
