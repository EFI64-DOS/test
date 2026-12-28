// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
// Exercise the EDOS LLP64 port with either the SDK or guest TinyCC.
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <string.h>
#include <stdlib.h>
#include <uchar.h>
#include <errno.h>
#include <math.h>
#include <unistd.h>
#define CHECK(x) do { if (!(x)) { printf("FAIL %d errno %d\n",__LINE__,errno); return 1; } } while (0)

int main(void) {
    size_t n=0;
    uint64_t u=0;
    char text[96];
    CHECK(sizeof(long)==4 && sizeof(void *)==8 && sizeof(wchar_t)==2);
    CHECK(snprintf(text,sizeof text,"%zu %" PRIu64,(size_t)5000000000ULL,UINT64_MAX)>0);
    CHECK(sscanf(text,"%zu %" SCNu64,&n,&u)==2 && n==5000000000ULL && u==UINT64_MAX);
    volatile double value=9;
    CHECK(sqrt(value)==3);
    char16_t surrogate;
    mbstate_t st={0};
    CHECK(mbrtoc16(&surrogate,"\xf0\x9f\x98\x80",4,&st)==4 && surrogate==0xd83d);
    CHECK(mbrtoc16(&surrogate,"",1,&st)==(size_t)-3 && surrogate==0xde00);
    char *p=malloc(300000);
    CHECK(p);
    memset(p,42,300000);
    p=realloc(p,400000);
    CHECK(p && p[299999]==42);
    free(p);
    char path[64];
    snprintf(path,sizeof path,"/tmp/musl-%d",getpid());
    FILE *f=fopen(path,"w+bx");
    CHECK(f && fwrite(text,1,strlen(text),f)==strlen(text));
    CHECK(!fseek(f,0,SEEK_SET));
    char copy[96]={0};
    CHECK(fread(copy,1,sizeof copy,f)==strlen(text) && !strcmp(text,copy));
    CHECK(!fclose(f) && !unlink(path));
    puts("MUSL PASS");
    return 0;
}
