// NC_WRAPPERS: 140079840 140079AA0 1400E7410 1400E65F0
#include <stdarg.h>
#include <string.h>
#include <windows.h>

#include "gl.h"
#include "nc.h"
#include "render_maps.h"
#include "texture_load.h"
#include "texture_solid.h"

#define material(i) (&SR_GLOBAL(uint8_t, 0x1A4CFFCF8ULL + 0xB8ULL * (i)))
#define material_length(i, c) (*(int32_t *)(material(i) + 64 + 16 * (c)))
#define material_bytes(i, c) (*(uintptr_t *)(material(i) + 72 + 16 * (c)))
#define material_id(i, c) SR_GLOBAL(int32_t, 0x183EBC404ULL + 16 * (i) + 4 * (c))

#ifdef NC_NATIVE
#define read_pixels(p) ((int (*)(const char *))NC_ADDR(0x140079840))(p)
#define load_client(i, p, m, s, t, a, b, f) ((int (*)(int, const char *, int, uint32_t, uint32_t, uint32_t, uint32_t, int))NC_ADDR(0x140079AA0))(i, p, m, s, t, a, b, f)
#define upload_material(i) ((void (*)(int))NC_ADDR(0x1400E7410))(i)
#define load_materials() ((void (*)(void))NC_ADDR(0x1400E65F0))()
#elif defined(NC_CLIENT_WRAPPERS)
long long sr_texture_load_pixels(char *);
long long sub_140079AA0(int, char *, int, unsigned, unsigned, unsigned, unsigned, int);
double sub_1400E7410(int);
long long sub_1400E65F0(void);
#define read_pixels(p) ((int)sr_texture_load_pixels((char *)(p)))
#define load_client(i, p, m, s, t, a, b, f) ((int)sub_140079AA0(i, (char *)(p), m, s, t, a, b, f))
#define upload_material sub_1400E7410
#define load_materials sub_1400E65F0
#else
#define read_pixels texture_read_client_pixels
#define load_client texture_load_client
#define upload_material texture_upload_world_material
#define load_materials texture_load_world_materials
#endif

static uint8_t decoded[2049], allocations[8][2048];
static unsigned num_allocations;
static int decode_width, decode_height, decode_available, case_number, opens, file_size;
static unsigned decode_channels;
static int logging;

static int pointer_id(const void *pointer)
{
    if (!pointer) return 0;
    if (pointer == decoded) return 10;
    for (int i = 0; i < 8; i++)
        if (pointer == allocations[i]) return i + 1;
    uintptr_t value = (uintptr_t)pointer;
    return value >= 0x50000u && value < 0x50020u ? (int)(value - 0x50000u) + 20 : -1;
}

static long long decode(const char *path, int *width, int *height, unsigned *channels, unsigned desired)
{
    nc_line("decode %s %u", path, desired);
    *width = decode_width;
    *height = decode_height;
    *channels = decode_channels;
    return decode_available ? (intptr_t)decoded : 0;
}
static long long allocate(unsigned long long bytes)
{
    nc_line("allocate %u %llu", num_allocations, bytes);
    return (intptr_t)allocations[num_allocations++];
}
static void dispose(void *pointer)
{
    if (logging)
        nc_line("free %d", pointer_id(pointer));
}
static long long file_open(const char *path, const char *mode)
{
    int number = ++opens;
    nc_line("open %d %s %s", number, path, mode);
    return (number + case_number / 4) % 4 ? 0x110000LL + number : 0;
}
static long long file_seek(long long file, int offset, unsigned origin)
{
    nc_line("seek %llx %d %u", (unsigned long long)file, offset, origin);
    return 0;
}
static int file_tell(FILE *file)
{
    file_size = ((uintptr_t)file + case_number / 4) % 11 == 0 ? 0 : 3 + ((uintptr_t)file % 64);
    nc_line("tell %llx %d", (unsigned long long)(uintptr_t)file, file_size);
    return file_size;
}
static size_t file_read(void *buffer, size_t size, size_t count, FILE *file)
{
    nc_line("read %d %llu %llu %llx", pointer_id(buffer), (unsigned long long)size,
            (unsigned long long)count, (unsigned long long)(uintptr_t)file);
    memset(buffer, (int)(uintptr_t)file & 0xFF, count * size);
    return count;
}
static long long file_close(long long file)
{
    nc_line("close %llx", (unsigned long long)file);
    return 0;
}
static int format(char *buffer, const char *pattern, ...)
{
    va_list args;
    va_start(args, pattern);
    int count = vsnprintf(buffer, 512, pattern, args);
    va_end(args);
    return count;
}
static long long load_encoded(int slot, int length, long long data, int mip,
                              unsigned wrap_s, unsigned wrap_t, unsigned max, unsigned min, int flags)
{
    nc_line("encoded %d %d %d %d %x %x %x %x %d", slot, length, pointer_id((void *)(uintptr_t)data),
            mip, wrap_s, wrap_t, max, min, flags);
    return 0;
}
static int load_solid(int slot, int64_t unused, uint32_t s, uint32_t t, uint32_t m, uint32_t n,
                      int red, int green, int blue, int alpha)
{
    nc_line("solid %d %lld %x %x %x %x %d %d %d %d", slot, (long long)unused, s, t, m, n,
            red, green, blue, alpha);
    return 1;
}
#ifndef NC_NATIVE
long long sr_path_malloc(unsigned long long bytes) { return allocate(bytes); }
void free(void *pointer) { dispose(pointer); }
int ftell_sr(FILE *file) { return file_tell(file); }
size_t fread_sr(void *buffer, size_t size, size_t count, FILE *file) { return file_read(buffer, size, count, file); }
#endif

static void bind_texture(GLenum target, GLuint object) { nc_line("bind %x %u", target, object); }
static void mipmap(GLenum target) { nc_line("mipmap %x", target); }
static void parameter_i(GLenum target, GLenum param, GLint value) { nc_line("param %x %x %d", target, param, value); }
static void parameter_f(GLenum target, GLenum param, GLfloat value)
{
    nc_line("paramf %x %x", target, param);
    nc_floats(" value", &value, 1);
}
static void image2d(GLenum target, GLint level, GLint internal, GLsizei w, GLsizei h, GLint border,
                    GLenum pixel_format, GLenum element, const void *source)
{
    nc_line("image %x %d %d %d %d %d %x %x %d", target, level, internal, w, h, border,
            pixel_format, element, pointer_id(source));
    if (w > 0 && h > 0)
        nc_line(" data %016llx", (unsigned long long)nc_hash(source, w * h * 4));
}

static void test_client(int n)
{
    char name[32];
    snprintf(name, sizeof name, "fixture-%d.png", n);
    decode_width = n % 11 == 0 ? 4097 : (int)nc_rand_below(18) - 1;
    decode_height = n % 13 == 0 ? 4100 : (int)nc_rand_below(18) - 1;
    if (decode_width < 0 || decode_height < 0)
        decode_width = decode_height = 0;
    decode_channels = nc_rand_below(6);
    decode_available = n % 7 != 0;
    for (size_t i = 0; i < sizeof decoded; i++)
        decoded[i] = (uint8_t)nc_rand();
    memset(render_map_scratch_pixels, 0x78, 2048);
    ClientTextureRecord *record = &client_texture_records[n % 5];
    memset(record, 0x4A, sizeof *record);
    record->pixels[0] = 0x50003;
    int result;
    if (n % 4)
        result = load_client(n % 5, name, n % 3, n, n * 3, n + 1, n - 1, n % 5);
    else
        result = read_pixels(name);
    nc_line("result %d %d %d pixels %016llx", result, render_map_scratch_width,
            render_map_scratch_height, (unsigned long long)nc_hash(render_map_scratch_pixels, 2048));
    record->pixels[0] = pointer_id((void *)(uintptr_t)record->pixels[0]);
    nc_line("record %016llx", (unsigned long long)nc_hash(record, sizeof *record));
}

static void test_world(int n)
{
    int32_t *list = &SR_GLOBAL(int32_t, 0x1A4CFF8D4ULL);
    list[0] = (int32_t)nc_rand_below(5) - 1;
    for (int i = 0; i < 4; i++) {
        list[1 + i] = 3 - i;
        snprintf((char *)material(i), 64, "mat-%d", i + n);
        for (int c = 0; c < 2; c++) {
            material_length(i, c) = (int32_t)nc_rand_below(12) - 4;
            material_bytes(i, c) = 0x50010 + 2 * i + c;
            material_id(i, c) = nc_rand_below(1200);
        }
    }
    if (n % 4 == 2)
        upload_material((n / 4) % 4);
    else
        load_materials();
    for (int i = 0; i < 4; i++)
        nc_line(" material %d %d %d %d %d", i, material_length(i, 0), material_length(i, 1),
                pointer_id((void *)material_bytes(i, 0)), pointer_id((void *)material_bytes(i, 1)));
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    nc_redirect(0x140170C30, (void *)decode);
    nc_redirect(0x1400EE0A0, (void *)load_encoded);
    nc_redirect(0x14020B8D8, (void *)file_open);
    nc_redirect(0x14020B9E8, (void *)file_close);
    nc_redirect(0x14020C4A8, (void *)file_seek);
#ifdef NC_NATIVE
    nc_redirect(0x140158AB0, (void *)format);
    nc_redirect(0x140253F60, (void *)allocate);
    nc_redirect(0x14023ACE4, (void *)dispose);
    nc_redirect(0x14020CB20, (void *)file_tell);
    nc_redirect(0x14020C0C8, (void *)file_read);
    nc_redirect(0x140138590, (void *)load_solid);
#else
    DWORD old;
    VirtualProtect((void *)texture_make_solid, 16, PAGE_EXECUTE_READWRITE, &old);
    nc_redirect((uintptr_t)texture_make_solid, (void *)load_solid);
#endif
    SR_GLOBAL(void *, 0x144980CF0ULL) = parameter_f;
    SR_GLOBAL(void *, 0x144980D00ULL) = parameter_i;
    SR_GLOBAL(void *, 0x144980D18ULL) = image2d;
    *(void **)slot_glBindTexture = bind_texture;
    *(void **)slot_glGenerateMipmap = mipmap;
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed((uint64_t)n * 71 + 4);
        nc_line("case %d", n);
        case_number = n;
        opens = 0;
        num_allocations = 0;
        logging = 1;
        memset(allocations, 0x69, sizeof allocations);
        if (n % 4 < 2)
            test_client(n);
        else
            test_world(n);
        logging = 0;
        nc_line("allocated %016llx", (unsigned long long)nc_hash(allocations, sizeof allocations));
    }
    return 0;
}
