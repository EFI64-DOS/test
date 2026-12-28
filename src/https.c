// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
// Live SDK smoke test. Requires a configured network and a TLS service.
#include <edos_tls.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>

static char data[65536];
int main(void) {
    static const char request[]="GET / HTTP/1.1\r\nHost: example.com\r\nConnection: close\r\n\r\n";
    int status;
    ssize_t n=edos_tls_exchange("example.com",443,request,sizeof request-1,data,sizeof data-1);
    printf("raw TLS %d errno %d\n",(int)n,n<0?errno:0);
    if (n<12 || memcmp(data,"HTTP/1.1 200",12)) return 1;
    n=edos_https_get("https://example.com/",data,sizeof data-1,&status);
    printf("HTTPS %d bytes %d errno %d\n",status,(int)n,n<0?errno:0);
    if (n<=0 || status!=200) return 2;
    data[n]=0;
    if (!strstr(data,"Example Domain")) return 3;
    if (edos_https_get("http://example.com/",data,sizeof data,&status)!=-1 ||
        errno!=EPROTONOSUPPORT) return 4;
    if (edos_https_get("https://example.com/",data,8,&status)!=-1 ||
        errno!=EMSGSIZE) return 5;
    if (edos_https_get("https://expired.badssl.com/",data,sizeof data,&status)!=-1 ||
        errno!=EACCES) return 6;
    puts("HTTPS PASS");
    return 0;
}
