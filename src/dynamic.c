// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <dlfcn.h>

extern int add(int,int);
#define CHECK(x) do { if (!(x)) { char *s=dlerror(); printf("DL FAIL %d %s\n",__LINE__,s?s:""); return 1; } } while(0)
int main(void) {
    CHECK(add(40,2)==42);
    CHECK(dlsym(RTLD_DEFAULT,"add")== (void *)add);
    CHECK(!dlopen("absent.dynll",RTLD_NOW) && dlerror() && !dlerror());
    void *a=dlopen("libedosplugin.dynll",RTLD_NOW|RTLD_GLOBAL);
    CHECK(a);
    void *b=dlopen("/lib64/libedosplugin.dynll",RTLD_LAZY);
    CHECK(a==b);
    CHECK(!dlsym(a,"missing") && dlerror());
    int (*next)(int)=dlsym(a,"next_value");
    CHECK(next && next(40)==42 && dlsym(RTLD_DEFAULT,"next_value")== (void *)next);
    CHECK(!dlclose(b) && next(40)==43);
    int pid=fork(), status;
    CHECK(pid>=0);
    if (!pid) _exit(next(40)!=44 || dlclose(a));
    CHECK(waitpid(pid,&status,0)==pid && !status);
    CHECK(next(40)==44 && !dlclose(a));
    CHECK(!dlopen("libedosplugin.dynll",RTLD_NOLOAD|RTLD_NOW) && dlerror());
    CHECK(!dlsym(a,"next_value") && dlerror());
    a=dlopen("libedosplugin.dynll",RTLD_NOW);
    CHECK(a);
    next=dlsym(a,"next_value");
    CHECK(next && next(40)==42 && !dlclose(a));
    puts("EDOS DYNAMIC PASS");
    return 0;
}
