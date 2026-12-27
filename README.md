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

## License

Original EFI64-DOS contributions use [GPL-2.0-only](LICENSE).
