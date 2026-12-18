// NC_WRAPPERS: 1400E5EB0 14012C450
#include "nc.h"
#include "client_bootstrap.h"
#include <string.h>

static int64_t results[2];
static unsigned calls;
static uint32_t *count;

int64_t crt_chdir(unsigned char *path)
{
    nc_line("dir %llx count %x", (unsigned long long)(uintptr_t)path, *count);
    return results[calls++ & 1];
}

int64_t crt_sprintf(char *out, const char *format, ...)
{
    nc_line("format %s count %x", format, *count);
    strcpy(out, format);
    return strlen(format);
}

int main(void)
{
    nc_map_image();
    count = NC_ADDR(0x1602E12E0);
#ifdef NC_NATIVE
    nc_redirect(0x14024C22C, crt_chdir);
    nc_redirect(0x140158AB0, crt_sprintf);
    int64_t (*entries[])(void) = {NC_ADDR(0x1400E5EB0), NC_ADDR(0x14012C450)};
#elif defined(NC_CLIENT_WRAPPERS)
    extern int64_t sub_1400E5EB0(void), sub_14012C450(void);
    int64_t (*entries[])(void) = {sub_1400E5EB0, sub_14012C450};
#else
    int64_t (*entries[])(void) = {client_reset_record_count, client_visit_profile};
#endif
    int cases = nc_cases(2000);
    for (int i = 0; i < cases; ++i) {
        nc_seed(i);
        results[0] = i & 1 ? -1 : 0;
        results[1] = i < 4 ? -(i >> 1) : (int64_t)nc_rand();
        uint32_t initial = i == 0 ? 0 : i == 1 ? UINT32_MAX : (uint32_t)nc_rand();
        for (int j = 0; j < 2; ++j) {
            calls = 0;
            count[-1] = count[1] = 0xdeadbeef;
            *count = initial;
            int64_t result = entries[j]();
            nc_line("%d %lld %u", j, (long long)result, calls);
            nc_bytes("state", count - 1, 12);
        }
    }
    return 0;
}
