cmake_minimum_required(VERSION 3.24)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(efi64dos_examples LANGUAGES C)
    find_package(efi64dos CONFIG REQUIRED)
endif()

foreach(app hello sketch curses)
    string(TOUPPER "${app}" target)
    add_executable(${target}.EXE src/${app}.c)
endforeach()
target_link_libraries(HELLO.EXE PRIVATE EFI64DOS::runtime)
target_link_libraries(SKETCH.EXE PRIVATE EFI64DOS::runtime)
target_link_libraries(CURSES.EXE PRIVATE EFI64DOS::pdcurses)

# Explicit target only. Keep fault probes off normal installation media.
add_executable(RING3.EXE EXCLUDE_FROM_ALL src/ring3.c)
target_link_libraries(RING3.EXE PRIVATE EFI64DOS::runtime)
if(TARGET host-tcc)
    add_dependencies(RING3.EXE host-tcc)
endif()

# Deliberately exhaust shared memory only on a disposable test image.
add_executable(OOM.EXE EXCLUDE_FROM_ALL src/oom.c)
target_link_libraries(OOM.EXE PRIVATE EFI64DOS::runtime)
target_compile_definitions(OOM.EXE PRIVATE EFI64DOS_HEAP_SIZE=12582912)
if(TARGET host-tcc)
    add_dependencies(OOM.EXE host-tcc)
endif()
