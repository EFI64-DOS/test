// SPDX-License-Identifier: MIT
#define _GNU_SOURCE
#include <stdio.h>
#include <errno.h>
#include <pthread.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <time.h>
#include <string.h>
#include <sys/wait.h>
#define CHECK(x) do { if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);fflush(stdout);_exit(1);} } while(0)
static _Thread_local int local=17;
static pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t ready=PTHREAD_COND_INITIALIZER;
static pthread_once_t once=PTHREAD_ONCE_INIT;
static pthread_barrier_t barrier;
static pthread_key_t key;
static unsigned cpus;
static int count,done,started,destroyed,initialized,tids[3];
static void init(void) { initialized++; }
static void destructor(void *p) {__atomic_fetch_add(&destroyed,1,__ATOMIC_SEQ_CST);}
static void *work(void *p) {
    int n=(uintptr_t)p;
    CHECK(local==17);
    local=n;
    errno=100+n;
    tids[n]=gettid();
    CHECK(!pthread_setspecific(key,p));
    CHECK(!pthread_once(&once,init));
    pthread_barrier_wait(&barrier);
    CHECK(errno==100+n && local==n && pthread_getspecific(key)==p);
    __atomic_fetch_or(&started,1<<n,__ATOMIC_SEQ_CST);
    while(__atomic_load_n(&started,__ATOMIC_SEQ_CST)!=6) {}
    for(int j=0;j<3000000;j++) {
        unsigned a=1,b,c,d;
        __asm__ volatile("cpuid":"+a"(a),"=b"(b),"=c"(c),"=d"(d));
        if((b>>24)<32) __atomic_fetch_or(&cpus,1u<<(b>>24),__ATOMIC_RELAXED);
    }
    for(int j=0;j<200;j++) {
        unsigned *buf=malloc(1024+j);
        CHECK(buf);
        *buf=local;
        CHECK(!pthread_mutex_lock(&mutex));
        count+=*buf;
        CHECK(!pthread_mutex_unlock(&mutex));
        free(buf);
    }
    pthread_mutex_lock(&mutex);
    done++;
    pthread_cond_signal(&ready);
    pthread_mutex_unlock(&mutex);
    return p;
}
static void cleanup(void *p) { CHECK(!pthread_mutex_unlock(p)); }
static void *cancel_wait(void *p) {
    CHECK(!pthread_mutex_lock(&mutex));
    pthread_cleanup_push(cleanup,&mutex);
    while(1) CHECK(!pthread_cond_wait(&ready,&mutex));
    pthread_cleanup_pop(1);
    return NULL;
}
static pthread_mutex_t robust;
static void *abandon(void *p) {
    CHECK(!pthread_mutex_lock(&robust));
    return NULL;
}
static int stage;
static void prepare(void) { stage=1; }
static void parent(void) { stage+=2; }
static void child(void) { stage+=3; }
static void *fault_probe(void *unused) {
    for(int j=0;j<3000000;j++) {
        unsigned a=1,b,c,d;
        __asm__ volatile("cpuid":"+a"(a),"=b"(b),"=c"(c),"=d"(d));
        if(b>>24) *(volatile unsigned *)0xffff800000000000ull=0;
    }
    return NULL;
}
int main(void) {
    puts("starting heap test");
    unsigned char *p=malloc(48u<<20);
    CHECK(p);
    for(size_t i=0;i<(48u<<20);i+=4096) p[i]=(i>>12)%253;
    p=realloc(p,68u<<20);
    CHECK(p);
    for(size_t i=0;i<(48u<<20);i+=4096) CHECK(p[i]==(i>>12)%253);
    p[(68u<<20)-1]=99;
    free(p);
    puts("PASS heap 68 MiB");
    CHECK(local==17);
    local=77;
    CHECK(!pthread_barrier_init(&barrier,NULL,3));
    CHECK(!pthread_key_create(&key,destructor));
    pthread_attr_t attr;
    clockid_t clock;
    struct timespec ticks;
    CHECK(!pthread_getcpuclockid(pthread_self(),&clock));
    CHECK(!clock_gettime(clock,&ticks));
    cpu_set_t set;
    CHECK(!pthread_getaffinity_np(pthread_self(),sizeof set,&set));
    CHECK(CPU_ISSET(0,&set));
    CHECK(!pthread_setaffinity_np(pthread_self(),sizeof set,&set));
    CHECK(!pthread_getattr_np(pthread_self(),&attr));
    void *base;
    size_t size;
    CHECK(!pthread_attr_getstack(&attr,&base,&size));
    CHECK((uintptr_t)&attr-(uintptr_t)base<size);
    CHECK(!pthread_attr_init(&attr));
    CHECK(!pthread_attr_setstacksize(&attr,256*1024));
    pthread_t t[2];
    for(int i=0;i<2;i++) CHECK(!pthread_create(&t[i],&attr,work,(void *)(uintptr_t)(i+1)));
    pthread_barrier_wait(&barrier);
    CHECK(!pthread_mutex_lock(&mutex));
    while(done!=2) CHECK(!pthread_cond_wait(&ready,&mutex));
    CHECK(!pthread_mutex_unlock(&mutex));
    for(int i=0;i<2;i++) {
        void *result;
        CHECK(!pthread_join(t[i],&result) && result==(void *)(uintptr_t)(i+1));
    }
    CHECK(local==77 && count==600 && destroyed==2 && initialized==1 && tids[1]!=tids[2]);
    CHECK(!pthread_key_delete(key));
    printf("Worker APIC ID mask: %x\n",cpus);
    puts("PASS preemption, pthreads, TLS, errno, locks, joins");
    struct timespec end;
    CHECK(!clock_gettime(CLOCK_REALTIME,&end));
    end.tv_nsec+=80000000;
    if(end.tv_nsec>=1000000000) {end.tv_nsec-=1000000000;end.tv_sec++;}
    CHECK(!pthread_mutex_lock(&mutex));
    CHECK(pthread_cond_timedwait(&ready,&mutex,&end)==ETIMEDOUT);
    CHECK(!pthread_mutex_unlock(&mutex));
    CHECK(!pthread_create(t,NULL,cancel_wait,NULL));
    CHECK(!pthread_cancel(t[0]));
    void *result;
    CHECK(!pthread_join(t[0],&result) && result==PTHREAD_CANCELED);
    CHECK(!pthread_mutex_trylock(&mutex));
    CHECK(!pthread_mutex_unlock(&mutex));
    pthread_rwlock_t rw=PTHREAD_RWLOCK_INITIALIZER;
    CHECK(!pthread_rwlock_rdlock(&rw));
    CHECK(pthread_rwlock_trywrlock(&rw)==EBUSY);
    CHECK(!pthread_rwlock_unlock(&rw));
    CHECK(!pthread_rwlock_wrlock(&rw));
    CHECK(!pthread_rwlock_unlock(&rw));
    puts("PASS timeout, cancellation, cleanup, rwlock");
    pthread_mutexattr_t ma;
    CHECK(!pthread_mutexattr_init(&ma));
    CHECK(!pthread_mutexattr_setrobust(&ma,PTHREAD_MUTEX_ROBUST));
    CHECK(!pthread_mutex_init(&robust,&ma));
    CHECK(!pthread_create(t,NULL,abandon,NULL));
    CHECK(!pthread_join(t[0],NULL));
    CHECK(pthread_mutex_lock(&robust)==EOWNERDEAD);
    CHECK(!pthread_mutex_consistent(&robust));
    CHECK(!pthread_mutex_unlock(&robust));
    CHECK(!pthread_mutex_destroy(&robust));
    CHECK(!pthread_setname_np(pthread_self(),"main"));
    char name[16];
    CHECK(!pthread_getname_np(pthread_self(),name,sizeof name) && !strcmp(name,"main"));
    CHECK(!pthread_atfork(prepare,parent,child));
    pid_t pid=fork();
    CHECK(pid>=0);
    if(!pid) _exit(stage==4 && local==77?0:1);
    int status;
    CHECK(stage==3 && waitpid(pid,&status,0)==pid && status==0);
    puts("PASS robust recovery, names, atfork");
    if(cpus&2) {
        pid=fork();
        CHECK(pid>=0);
        if(!pid) {
            CHECK(!pthread_create(t,NULL,fault_probe,NULL));
            fault_probe(NULL);
            pthread_join(t[0],NULL);
            _exit(2);
        }
        CHECK(waitpid(pid,&status,0)==pid && WIFSIGNALED(status) && WTERMSIG(status)==SIGSEGV);
        puts("PASS secondary CPU fault contained");
    }
    return 0;
}
