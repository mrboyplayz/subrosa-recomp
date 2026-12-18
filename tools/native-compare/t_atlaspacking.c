// NC_WRAPPERS: 140068FC0
#include <string.h>
#include <windows.h>
#include "gl.h"
#include "nc.h"
#include "render_maps.h"
#include "texture_atlas_pack.h"
#include "texture_load.h"

#ifdef NC_NATIVE
#define add_image ((uint64_t (*)(int, const char *))NC_ADDR(0x140068FC0))
#elif defined(NC_CLIENT_WRAPPERS)
uint64_t sub_140068FC0(int, char *);
#define add_image(i, p) sub_140068FC0(i, (char *)(p))
#else
#define add_image texture_atlas_add_image
#endif

static uint32_t upload_buffer[2048];
static int source_width, source_height, read_ok;

static int record_read(const char *path)
{
    nc_line("read %s", path);
    if (read_ok) {
        render_map_scratch_width = source_width;
        render_map_scratch_height = source_height;
        for (int i = 0; i < source_width * source_height; ++i)
            render_map_scratch_pixels[i] = (uint32_t)nc_rand();
    }
    return read_ok;
}

static void record_bind(GLenum target, GLuint object)
{
    nc_line("bind %x %u", target, object);
}

static void record_upload(GLenum target, GLint level, GLint x, GLint y, GLsizei width, GLsizei height,
                           GLenum format, GLenum type, const void *pixels)
{
    size_t bytes = (size_t)width * height * sizeof(uint32_t);
    nc_line("upload %x %d %d %d %d %d %x %x %d %016llx", target, level, x, y, width, height, format,
            type, pixels == upload_buffer, (unsigned long long)nc_hash(pixels, bytes));
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    *(void **)slot_glBindTexture = record_bind;
    *(void **)NC_ADDR(0x140404048) = record_upload;
#ifdef NC_NATIVE
    nc_redirect(0x140079840, record_read);
#else
    DWORD old;
    VirtualProtect((void *)texture_read_client_pixels, 16, PAGE_EXECUTE_READWRITE, &old);
    nc_redirect((uintptr_t)texture_read_client_pixels, record_read);
#endif
    for (int n = 0; n < nc_cases(1000); ++n) {
        nc_seed((uint64_t)n + 1);
        const int atlas = n % 2;
        const int64_t offset = (int64_t)atlas * 0x30038;
        int32_t *size = &SR_GLOBAL(int32_t, 0x1A7971DA0ULL + offset);
        unsigned char *atlas_data = &SR_GLOBAL(unsigned char, 0x1A7971DC0ULL + offset);
        int32_t *count = (int32_t *)(atlas_data + 16);
        unsigned char *entries = atlas_data + 20;
        int initial_count = (int)nc_rand_below(7);
        size[0] = 11 + (int)nc_rand_below(20);
        size[1] = 4 + (int)nc_rand_below(27);
        *(uint32_t *)atlas_data = (uint32_t)nc_rand();
        *(uint32_t **)(atlas_data + 8) = upload_buffer;
        read_ok = n % 11 != 0;
        source_width = (int)nc_rand_below((uint32_t)(size[0] - 1));
        source_height = 1 + (int)nc_rand_below(11);
        memset(entries, 0xA5, 0x30 * 8);
        memset(upload_buffer, 0x6C, sizeof upload_buffer);
        for (int i = 0; i < initial_count; ++i) {
            int32_t *rect = (int32_t *)(entries + i * 0x30);
            rect[0] = (int)nc_rand_below((uint32_t)size[0]) - 2;
            rect[1] = (int)nc_rand_below((uint32_t)size[1]);
            rect[2] = 1 + (int)nc_rand_below(12);
            rect[3] = 1 + (int)nc_rand_below(6);
        }
        if (n % 8 == 1) {
            initial_count = 1;
            int32_t block[] = { 0, 0, size[0], size[1] };
            memcpy(entries, block, sizeof block);
        }
        *count = n % 17 == 0 ? 4096 : initial_count;
        nc_line("case %d atlas %d size %d %d count %d", n, atlas, size[0], size[1], *count);
        nc_line("result %llx", (unsigned long long)add_image(atlas, "texture/icon.png"));
        nc_line("count %d entries %016llx upload bytes %016llx", *count,
                (unsigned long long)nc_hash(entries, 0x30 * 8),
                (unsigned long long)nc_hash(upload_buffer, sizeof upload_buffer));
    }
    return 0;
}
