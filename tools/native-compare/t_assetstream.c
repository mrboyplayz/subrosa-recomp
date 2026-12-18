// NC_WRAPPERS: 140029800 140196D60 14007C920
#include "nc.h"
#include "asset_stream.h"
#include "text.h"
#include <stdlib.h>
#include <string.h>

static char *asset;
static unsigned serial, test, digest, versions;
static const int counts[] = {64,68,72,47187628,47208112,47277748,47282872,47352508,47352512,47353540};

static size_t record(void *data, size_t size, size_t n, FILE *file, int saving)
{
    uintptr_t offset = (uintptr_t)data - (uintptr_t)asset;
    unsigned version = offset >= 47400000;
    if (version) {
        offset = 0xffffffff;
        ++versions;
    }
    if (!saving) {
        unsigned value = version ? 1 + (test%7 == versions) : (test + serial)%3;
        memset(data, serial, n*size);
        if (size == 4)
            memcpy(data, &value, 4);
    }
    ++serial;
    digest = digest*33 + (unsigned)offset + size*71 + n*311 + saving*877 + (unsigned)(uintptr_t)file;
    for (size_t i = 0; i < n*size; ++i)
        digest = digest*33 + ((unsigned char *)data)[i];
    return n;
}
static size_t read_field(void *data, size_t size, size_t n, FILE *f) { return record(data,size,n,f,0); }
static size_t write_field(void *data, size_t size, size_t n, FILE *f) { return record(data,size,n,f,1); }
#ifdef NC_NATIVE
#define ITEMS ((int (*)(char *, FILE *, int))NC_ADDR(0x140029800))
#define ASSET ((int (*)(char *, FILE *, int))NC_ADDR(0x140196D60))
#define FORMAT ((char *(*)(char *,char *,...))NC_ADDR(0x14007C920))
#else
size_t fread_sr(void *p, size_t s, size_t n, FILE *f) { return read_field(p,s,n,f); }
size_t crt_fread(void *p, size_t s, size_t n, FILE *f) { return write_field(p,s,n,f); }
#ifdef NC_CLIENT_WRAPPERS
extern int64_t sub_140029800(int64_t,int64_t,int);
extern int64_t sub_140196D60(char *,FILE *,int);
extern char *sub_14007C920(char *,char *,...);
#define ITEMS(a,f,m) sub_140029800((int64_t)a,(int64_t)f,m)
#define ASSET sub_140196D60
#define FORMAT sub_14007C920
#else
#define ITEMS asset_transfer_items
#define ASSET asset_transfer
#define FORMAT(a,b,c) text_format_buffer(a,b,(uint64_t[]){c})
#endif
#endif

int main(void)
{
    nc_map_image();
#ifdef NC_NATIVE
    nc_redirect(0x14020C0C8,read_field);
    nc_redirect(0x14020CE0C,write_field);
#endif
    asset = calloc(1,47400000);
    for (test = 0; test < nc_cases(1000); ++test) {
        serial = versions = digest = 0;
        for (int i = 0; i < 10; ++i)
            *(int *)(asset+counts[i]) = (test/4+i)%3;
        FILE *f = (FILE *)(uintptr_t)(test+1);
        int result = test&2 ? ITEMS(asset,f,test&1) : ASSET(asset,test%31 ? f : NULL,test&1);
        char buf[1024];
        char *out = FORMAT(buf,"index /i",test);
        nc_line("%s %d %u %u %x %d %d",buf,out==buf,serial,versions,digest,result,*(int *)(asset+64));
    }
    free(asset);
    return 0;
}
