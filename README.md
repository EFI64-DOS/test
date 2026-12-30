# EFI64-DOS Example programs

Builds the native [hello](src/hello.c), [framebuffer](src/sketch.c) and [curses](src/curses.c) examples. The Java and DOS assembly examples in `src/` are separate from those native targets.

## Build with the EFI64-DOS SDK

With the [EFI64-DOS SDK](https://github.com/EFI64-DOS/system#install-the-userland-sdk) installed on Apple Silicon macOS, you can build this repository independently. Run these commands from `test/`.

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

## EMU2 console and exit status

Build both versions of the DOS probe from this directory.

```sh
nasm -f bin src/dosout.asm -o dosout.com
nasm -f bin -DMZ src/dosout.asm -o dosout.exe
```

Copy the files to a scratch guest directory and run the following in the
root Bash shell from that directory.

```sh
dos dosout.com
echo $?
dos dosout.exe
echo $?
```

The COM prints `COM output OK` and exits with 0 via INT 21h/AH=00h even
though AL is nonzero. The MZ loader must relocate the data segment for
`MZ relocation OK` to appear. This probe exits with 37 via AH=4Ch.
Both results must remain readable at the prompt.

## Ring 3 checks

From the configured workspace with bundled programs enabled, build a separate
test image and boot it with NX support.

```sh
sh test/ring3.sh cmake-build-debug
qemu-system-x86_64 -cpu max -m 512 -nic none -serial stdio \
  -drive file=cmake-build-debug/ring3.img,format=raw,if=ide,snapshot=on
```

Choose option 1. Stage 1 of runit runs the EDOS probes and a PE32+ parent and child.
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

## Out-of-memory recovery

From a configured workspace, build a separate test image and boot it with
temporary writes. The normal installer excludes OOM.EXE.

```sh
sh test/oom.sh
qemu-system-x86_64 -m 512 -drive file=cmake-build-debug/oom.img,format=raw,if=ide,snapshot=on
```

Choose option 1 and run these commands in the guest.

```sh
free
oom
echo $?
oom /pressure.bin
echo $?
ps
free
```

The first run makes up to 16 sleeping copies of a worker. The second opens
an 8 MiB file up to 24 times. Both runs should print `Local ENOMEM OK` and
`OOM victim reaped with SIGKILL`, then return zero. Check that no workers
remain and free memory stabilizes across repeated runs.

## License

Original EFI64-DOS contributions use [GPL-2.0-only OR GPL-3.0-or-later](LICENSE).

## Native syscall regression

Build with `cmake --build cmake-build-debug --target NATIVE.EXE -j4`.
Place the result at `/bin/NATIVE.EXE` on a disposable writable test volume
with the matching kernel. Run `native` in the shell. The test creates and
removes `/tmp/abi`. It deliberately faults one child on a protected write.
Expect one Ring 3 exception 14 with error 7 on serial, followed by
`NATIVE PASS` and the shell prompt on screen. The test is excluded from
the normal installer.

## musl ABI regression

Build the optional MUSL.EXE target, then include the executable and
src/musl.c on a disposable boot image with TCC.EXE. Run the following
commands at the shell prompt.

```sh
musl
tcc musl.c -o /tmp/m.exe
/tmp/m.exe
```

Both builds should print MUSL PASS. The probe covers LLP64 formatting
and scanning, a UTF-16 surrogate pair, math, large reallocations and
a temporary stream with write, seek, read, close and unlink.

## Live TLS smoke test

Build the explicit HTTPS.EXE target with the current SDK. Run it from /bin
on a writable installation with QEMU -cpu max -nic user,model=e1000.
It checks a raw request and an HTTPS GET against example.com, rejects
plaintext, exercises a short buffer, and expects expired.badssl.com to
fail verification. Repeat on each provider and look for HTTPS PASS.
The test depends on live DNS, NTP and the public test endpoints.

### EDOS dynamic linking

Build target `DYNAMIC.EXE` in an SDK build of this repository. Copy
`libedosmath.dynll` and `libedosplugin.dynll` into `/usr/lib64` on a disposable
guest and place `DYNAMIC.EXE` in `/bin`. Run `dynamic` and check for
`EDOS DYNAMIC PASS`. This exercises startup and runtime imports, data
and function symbols, missing libraries, shared handles, fork, unload
and a clean reload. To test guest TinyCC, copy the three C sources and run

```sh
tcc -shared edosmath.c -o /usr/lib64/libedosmath.dynll
tcc -shared edosplugin.c -ledosmath -o /usr/lib64/libedosplugin.dynll
tcc dynamic.c -ledosmath -o /tmp/test.exe
/tmp/test.exe
```

## Heap, threads and TLS

Build `THREADS.EXE` and `NATIVE.EXE` explicitly and put both under
`/bin` on a disposable EFS image. Use 1 GiB RAM and `-cpu max -smp 4`
for the parallel test. Run `threads` followed by `native`. The tests
check allocation through 68 MiB, stack bounds, thread-local state, locks,
cancellation, fork callbacks and the native ABI. A worker APIC mask of
3 means both CPU 0 and CPU 1 executed workers. In this configuration
the fault probe also expects SIGSEGV in a child touching supervisor
memory. A single-CPU run should show mask 1 and skip that fault probe.
