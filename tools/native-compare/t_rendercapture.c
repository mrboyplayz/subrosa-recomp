// NC_WRAPPERS: 1400FB4D0
#include <string.h>

#include "gl.h"
#include "nc.h"
#include "render_display.h"

#ifdef NC_NATIVE
#define screenshot() ((void (*)(void))NC_ADDR(0x1400FB4D0))()
#elif defined(NC_CLIENT_WRAPPERS)
long long sub_1400FB4D0(void);
#define screenshot() sub_1400FB4D0()
#else
#define screenshot render_display_capture_tga
#endif

static uint64_t bytes_written, pixel_hash;
static int case_number;
static const long long fake_file = 0x3142;

long long crt_fopen(const char *path, const char *mode)
{
    nc_line("open %s %s", path, mode);
    return case_number % 3 ? fake_file : 0;
}
long long crt_fclose(long long file)
{
    nc_line("close %lld bytes %llu hash %016llx", file, (unsigned long long)bytes_written,
            (unsigned long long)pixel_hash);
    return 0;
}
unsigned long long crt_fread(const void *data, long long size, long long count, long long file)
{
    nc_line("header %lld %lld %lld %016llx", file, size, count,
            (unsigned long long)nc_hash(data, (size_t)(size * count)));
    bytes_written += size * count;
    return (unsigned long long)count;
}
long long sub_14020BCA8(int byte, long long file)
{
    bytes_written++;
    pixel_hash = 31 * pixel_hash + (uint8_t)byte + 257 * (uint64_t)file;
    return (uint8_t)byte;
}
static void read_buffer(GLenum buffer) { nc_line("read buffer %x", buffer); }
static void read_pixels(GLint x, GLint y, GLsizei width, GLsizei height,
                        GLenum format, GLenum type, void *destination)
{
    nc_line("read pixels %d %d %d %d %x %x %d", x, y, width, height, format, type,
            destination == NC_ADDR(0x1839A3100));
    uint32_t *pixels = destination;
    for (int i = 0; i < width * height; i++)
        pixels[i] = nc_rand();
}

int main(void)
{
    nc_map_image();
#ifdef NC_NATIVE
    nc_redirect(0x14020B8D8, (void *)crt_fopen);
    nc_redirect(0x14020B9E8, (void *)crt_fclose);
    nc_redirect(0x14020CE0C, (void *)crt_fread);
    nc_redirect(0x14020BCA8, (void *)sub_14020BCA8);
#endif
    glReadBuffer = read_buffer;
    glReadPixels = read_pixels;
    for (int n = 0; n < nc_cases(96); n++) {
        case_number = n;
        nc_seed(n);
        nc_line("case %d", n);
        bytes_written = pixel_hash = 0;
        screenshot();
    }
    return 0;
}
