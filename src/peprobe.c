// Freestanding PE32+ entry. The initialized pointer requires a DIR64 relocation.
#include "os_api.h"
static const char *volatile message = "PE32+ user entry\n";
static volatile int depth;

int start(int argc, char **argv, OsApi *api) {
    unsigned short cs;
    __asm__ volatile("mov %%cs,%0" : "=r"(cs));
    if ((cs & 3) != 3 || ++depth != 1)
        return 5;
    api->Print(message);
    if (argc > 1 && argv[1][0] == 'n') {
        char *child[] = {"/bin/PROBE.EXE", "fault", 0};
        int status = api->Spawn(child[0], child);
        if (depth != 1 || status != 142)
            return 6;
        api->Print("Parent resumed in its own address space\n");
    } else if (argc > 1) {
        return *(volatile int *)0xffff800000000000ull;
    }
    return 42;
}
