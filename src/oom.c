// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
// Opt-in native pressure tests for a disposable VM with a 128 MiB kernel heap.
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static void pressure(const char *file) {
    if (file) {
        // Each independent open caches a private copy of the file.
        for (int i=0;i<24;i++)
            if (open(file,O_RDONLY)<0) _exit(2);
    } else {
        // Only this worker forks. The copies expire even on a broken kernel.
        // CoW shares unchanged pages. Dirty a bounded arena in the
        // worker after each fork so each sleeping copy retains old pages.
        volatile unsigned char *arena=malloc(10u<<20);
        if (!arena) _exit(8);
        for (int i=0;i<16;i++) {
            pid_t pid=fork();
            if (pid<0) _exit(3);
            if (!pid) {
                struct timespec timeout={30,0};
                nanosleep(&timeout,NULL);
                _exit(0);
            }
            for (size_t j=0;j<(10u<<20);j+=4096) arena[j]=(unsigned char)i;
        }
    }
    _exit(4);
}

int main(int argc,char **argv) {
    // Local musl exhaustion must not invoke the kernel OOM killer.
    if (malloc(20u<<20) || errno!=ENOMEM) return 5;
    puts("Local ENOMEM OK");
    fflush(stdout);
    pid_t worker=fork();
    if (worker<0) return 6;
    if (!worker) pressure(argc>1 ? argv[1] : NULL);
    int status=0;
    if (waitpid(worker,&status,0)!=worker || !WIFSIGNALED(status) ||
        WTERMSIG(status)!=SIGKILL) {
        printf("Unexpected worker status %d\n",status);
        return 7;
    }
    puts("OOM victim reaped with SIGKILL");
    return 0;
}
