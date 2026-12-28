// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <sys/time.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <sys/select.h>
#include <sched.h>
#include <poll.h>
#include <asm/prctl.h>
#include <linux/futex.h>
#include "os_api.h"

#define CHECK(x) do { if (!(x)) { printf("FAIL line %d errno %d\n",__LINE__,errno); return 1; } } while(0)
#define RW (PROT_READ|PROT_WRITE)
static volatile sig_atomic_t received;
static volatile int gate,tid,result;
static int pid,token=123,sharedFd;
static void handler(int s) { received=s; }

static int worker(void *arg) {
    uintptr_t tls=0;
    int value;
    __asm__ volatile("movl %%fs:0,%0":"=r"(value));
    result=arg==&token && value==123 && getpid()==pid && gettid()==tid &&
        arch_prctl(ARCH_GET_FS,(uintptr_t)&tls)==0 && tls==(uintptr_t)&token;
    if (close(sharedFd) || efi64dos_syscall(SYS_CHDIR,(uintptr_t)"/bin",0,0)) result=0;
    gate=1;
    futex(&gate,FUTEX_WAKE_PRIVATE,1,NULL,NULL,0);
    return 0;
}

int main(void) {
    puts("Native ABI regression");
    char *a=mmap(NULL,12288,RW,MAP_ANON|MAP_PRIVATE,-1,0);
    char *b=mmap(NULL,4096,RW,MAP_ANON|MAP_SHARED,-1,0);
    CHECK(a!=MAP_FAILED && b!=MAP_FAILED && !*a && !*b);
    *a=5;
    CHECK(mprotect(a,4096,PROT_READ)==0);
    int child=fork(),status;
    CHECK(child>=0);
    if (!child) {
        if (mprotect(a,4096,RW)) _exit(1);
        *a=7; *b=8; _exit(0);
    }
    CHECK(waitpid(child,&status,0)==child && !status && *a==5 && *b==8);
    child=fork();
    CHECK(child>=0);
    if (!child) {
        *(volatile char *)a=0; // CPU protection fault must stay in the child.
        _exit(3);
    }
    CHECK(waitpid(child,&status,0)==child && WIFSIGNALED(status) && WTERMSIG(status)==SIGSEGV);
    CHECK(*a==5);
    CHECK(!mprotect(a,4096,PROT_NONE));
    CHECK(write(1,a,1)<0 && errno==EFAULT);
    CHECK(!mprotect(a,4096,RW) && *a==5);
    CHECK(mprotect(a,4096,RW|PROT_EXEC)<0);
    CHECK(!munmap(a+4096,4096) && mprotect(a,12288,RW)<0);
    CHECK(mmap(a+4096,4096,RW,MAP_FIXED_NOREPLACE|MAP_ANON|MAP_PRIVATE,-1,0)==a+4096);
    CHECK(mmap(a,4096,RW,MAP_FIXED_NOREPLACE|MAP_ANON|MAP_PRIVATE,-1,0)==MAP_FAILED);
    CHECK(mmap(a,4096,RW,MAP_FIXED|MAP_ANON|MAP_PRIVATE,-1,0)==a && *a==0);
    CHECK(!munmap(a,12288));
    volatile int *shared=(volatile int *)b;
    *shared=0;
    child=fork();
    CHECK(child>=0);
    if (!child) {
        struct timespec pause={0,30000000};
        nanosleep(&pause,NULL);
        *shared=1;
        int n=futex(shared,FUTEX_WAKE,1,NULL,NULL,0);
        _exit(n<0);
    }
    struct timespec limit={2,0};
    CHECK(!futex(shared,FUTEX_WAIT,0,&limit,NULL,0) || errno==EAGAIN);
    CHECK(*shared==1 && waitpid(child,&status,0)==child && !status);
    CHECK(!munmap(b,4096));
    puts("PASS write fault contained and interprocess futex");
    puts("PASS anonymous mappings, protections and fork");
    int f=open("/tmp/abi",O_CREAT|O_TRUNC|O_RDWR,0600);
    CHECK(f>=0 && write(f,"abc",3)==3);
    a=mmap(NULL,4096,RW,MAP_SHARED,f,0);
    CHECK(a!=MAP_FAILED && a[1]=='b' && lseek(f,0,SEEK_CUR)==3);
    char *alias=mmap(NULL,4096,RW,MAP_SHARED,f,0);
    CHECK(alias!=MAP_FAILED);
    a[1]='x';
    CHECK(lseek(f,1,SEEK_SET)==1);
    char check;
    CHECK(read(f,&check,1)==1 && check=='x');
    CHECK(lseek(f,1,SEEK_SET)==1 && write(f,"b",1)==1 && alias[1]=='b');
    CHECK(close(f)==0);
    a[1]='!';
    CHECK(alias[1]=='!' && !munmap(alias,4096));
    CHECK(!msync(a,4096,MS_SYNC) && !munmap(a,4096));
    f=open("/tmp/abi",O_RDONLY);
    char data[4];
    CHECK(f>=0 && read(f,data,3)==3 && data[1]=='!');
    CHECK(mmap(NULL,4096,RW,MAP_SHARED,f,0)==MAP_FAILED);
    close(f); unlink("/tmp/abi");
    puts("PASS mapped file writeback");
    int pair[2];
    CHECK(!pipe(pair));
    struct pollfd p={pair[0],POLLIN,0};
    CHECK(!poll(&p,1,2));
    CHECK(write(pair[1],"X",1)==1 && poll(&p,1,0)==1 && p.revents==POLLIN);
    fd_set set;
    FD_ZERO(&set); FD_SET(pair[0],&set);
    struct timeval timeout={0,500};
    CHECK(select(pair[0]+1,&set,NULL,NULL,&timeout)==1 && FD_ISSET(pair[0],&set));
    CHECK(read(pair[0],data,1)==1 && data[0]=='X');
    close(pair[1]);
    CHECK(poll(&p,1,0)==1 && (p.revents&POLLHUP));
    close(pair[0]);
    CHECK(poll(&p,1,0)==1 && p.revents==POLLNVAL);
    FD_ZERO(&set); FD_SET(pair[0],&set);
    CHECK(select(pair[0]+1,&set,NULL,NULL,&timeout)==-1 && errno==EBADF);
    CHECK(poll((struct pollfd *)0x200000,1,0)==-1 && errno==EFAULT);
    puts("PASS poll and select");
    pid=getpid();
    CHECK(signal(SIGUSR1,handler)!=SIG_ERR);
    sigset_t mask=1u<<SIGUSR1;
    CHECK(!sigprocmask(SIG_BLOCK,&mask,NULL) && !kill(pid,SIGUSR1));
    CHECK(!poll(NULL,0,20) && !received);
    CHECK(!sigprocmask(SIG_UNBLOCK,&mask,NULL));
    for (volatile unsigned i=0;!received && i<100000000;i++) {}
    CHECK(received==SIGUSR1 && sigreturn()==-1 && errno==EINVAL);
    puts("PASS masked asynchronous sigreturn");
    struct timespec delay={0,2000000};
    CHECK(futex(&gate,FUTEX_WAIT,1,NULL,NULL,0)<0 && errno==EAGAIN);
    CHECK(futex(&gate,FUTEX_WAIT,0,&delay,NULL,0)<0 && errno==ETIMEDOUT);
    int target=1;
    CHECK(!futex(&gate,FUTEX_WAKE_OP,0,NULL,&target,FUTEX_OP(FUTEX_OP_ADD,2,FUTEX_OP_CMP_EQ,1)));
    CHECK(target==3);
    uintptr_t gs=0;
    CHECK(!arch_prctl(ARCH_SET_GS,(uintptr_t)&gate));
    CHECK(!arch_prctl(ARCH_GET_GS,(uintptr_t)&gs) && gs==(uintptr_t)&gate);
    CHECK(arch_prctl(ARCH_SET_GS,UINT64_MAX)==-1 && !arch_prctl(ARCH_SET_GS,0));
    char *stack=mmap(NULL,65536,RW,MAP_PRIVATE|MAP_ANON|MAP_STACK,-1,0);
    CHECK(stack!=MAP_FAILED);
    sharedFd=dup(1);
    CHECK(sharedFd>=0);
    int ptid=0;
    int flags=CLONE_VM|CLONE_FS|CLONE_FILES|CLONE_SIGHAND|CLONE_THREAD|
        CLONE_SETTLS|CLONE_PARENT_SETTID|CLONE_CHILD_SETTID|CLONE_CHILD_CLEARTID;
    int id=clone(worker,stack+65536,flags,&token,&ptid,&token,(int *)&tid);
    CHECK(id>0 && ptid==id && id!=pid);
    delay.tv_sec=2;
    if (!gate) CHECK(!futex(&gate,FUTEX_WAIT_PRIVATE,0,&delay,NULL,0) || errno==EAGAIN);
    while (tid) CHECK(!futex(&tid,FUTEX_WAIT,id,&delay,NULL,0) || errno==EAGAIN);
    uintptr_t tls=1;
    CHECK(result && !arch_prctl(ARCH_GET_FS,(uintptr_t)&tls) && !tls);
    CHECK(fcntl(sharedFd,F_GETFD)<0 && errno==EBADF);
    char cwd[256];
    CHECK(!efi64dos_syscall(SYS_GETCWD,0,(uintptr_t)cwd,sizeof cwd) && !strcmp(cwd,"/bin"));
    CHECK(!munmap(stack,65536));
    puts("PASS clone, TLS, futex and clear_child_tid");
    puts("NATIVE PASS");
    return 0;
}
