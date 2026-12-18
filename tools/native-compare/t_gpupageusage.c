// NC_WRAPPERS: 1400817C0
#include <windows.h>

#include "gl.h"
#include "gpu_buffers.h"
#include "nc.h"
#include "renderer.h"

#ifdef NC_NATIVE
#define draw_usage() ((void (*)(void))NC_ADDR(0x1400817C0))()
#elif defined(NC_CLIENT_WRAPPERS)
long long sub_1400817C0(void);
#define draw_usage() sub_1400817C0()
#else
#define draw_usage gpu_draw_page_usage
#endif

static void bind_texture(GLenum target, GLuint id) { nc_line("bind texture %x %u", target, id); }
static void rect(float x, float y, float width, float height, int flags,
                 float red, float green, float blue, float alpha)
{
    const float values[] = {x, y, width, height, red, green, blue, alpha};
    nc_line("rectangle flags %d", flags);
    nc_floats("  values", values, 8);
}

#define page_word(p, offset) SR_GLOBAL(int32_t, 0x18B7D2FC0ULL + 0x3008ULL * (p) + (offset))

int main(void)
{
    nc_map_image();
    *(void **)slot_glBindTexture = bind_texture;
#ifdef NC_NATIVE
    nc_redirect(0x14006CFF0, (void *)rect);
#else
    DWORD old;
    VirtualProtect((void *)renderer_draw_textured_rect, 16, PAGE_EXECUTE_READWRITE, &old);
    nc_redirect((uintptr_t)renderer_draw_textured_rect, (void *)rect);
#endif
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n);
        int page_count = (int)nc_rand_below(130) - 1;
        page_word(0, 8) = page_count;
        page_word(0, 12) = (int)nc_rand_below(4000) - 1000;
        renderer_white_texture = nc_rand();
        for (int page = 0; page < page_count; page++) {
            int entries = page % 3 == 0 ? (int)nc_rand_below(8) - 1 : 0;
            page_word(page, 0x18) = entries;
            for (int entry = 0; entry < entries; entry++) {
                page_word(page, 0x1C + 12 * entry) = (int32_t)nc_rand();
                page_word(page, 0x20 + 12 * entry) = (int32_t)nc_rand();
            }
        }
        nc_line("case %d", n);
        draw_usage();
    }
    return 0;
}
