#include <stdio.h>

int main(void) {
    puts("Hello World from external HELLO.EXE! Enter anything here!");
    puts("Press z key to return to EFI64-DOS");
    int c;
    while ((c = getchar()) != EOF && c != 'z') {
        putchar(c);
        fflush(stdout);
    }
    putchar('\n');
    return 0;
}
