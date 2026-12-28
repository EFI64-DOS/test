// Opt-in isolation smoke test. Only run under the new Ring 3 kernel.
#include <stdint.h>
#include <stdio.h>
#include <errno.h>
#include <sys/stat.h>
#include <time.h>

int main(int argc, char **argv) {
    unsigned short cs;
    __asm__ volatile("mov %%cs,%0" : "=r"(cs));
    printf("CPL=%u\n", cs & 3);
    if ((cs & 3) != 3)
        return 1;
    struct stat st;
    if (stat((const char *)0xffff800000000000ull, &st) != -1 || errno != EFAULT)
        return 2;
    // Check the actual low identity mapping and a writable output that
    // straddles the stack guard. The kernel must validate the entire range.
    if (stat((const char *)0x200000, &st) != -1 || errno != EFAULT)
        return 5;
    if (stat("/bin/RING3.EXE", (struct stat *)0x407fffffeff8ull) != -1 || errno != EFAULT)
        return 6;
    if (stat("/bin/RING3.EXE", (struct stat *)(uintptr_t)main) != -1 || errno != EFAULT)
        return 7;
    // Sleep across a cooperative context switch before the fault.
    struct timespec delay = {0, 10000000};
    if (nanosleep(&delay, NULL))
        return 3;
    puts("Rejected supervisor pointer, resumed after sleep");
    fflush(stdout);
    if (argc > 1 && argv[1][0] == 's')
        return 0;
    if (argc > 1 && argv[1][0] == 'w') {
        *(volatile unsigned char *)(uintptr_t)main = 0;
    } else if (argc > 1 && argv[1][0] == 'x') {
        unsigned char stack[] = {0xc3};
        ((void (*)(void))(uintptr_t)stack)();
    } else if (argc > 1 && argv[1][0] == 'l') {
        return *(volatile unsigned char *)0x200000;
    } else {
        return *(volatile unsigned char *)0xffff800000000000ull;
    }
    return 4;
}
