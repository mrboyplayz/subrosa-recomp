// NC_WRAPPERS: 140092370
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include "frame.h"
#include "gl.h"
#include "nc.h"
#include "renderer.h"
#include "render_scene_hud.h"
#include "text.h"
#include "texture_solid.h"

static void bind(GLenum type, GLuint id) { nc_line("bind %x %u", type, id); }
static void disable(GLenum cap) { nc_line("disable %x", cap); }
static void rect(float x, float y, float w, float h, int flags, float r, float g, float b, float a)
{
    float v[] = {x,y,w,h,r,g,b,a};
    nc_line("rect %d", flags);
    nc_floats("args", v, 8);
}
static void label(const char *s, float x, float y, float size, int flags, float r, float g, float b, float a)
{
    float v[] = {x,y,size,r,g,b,a};
    nc_line("label %s %d", s, flags);
    nc_floats("args", v, 7);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    *(void **)slot_glBindTexture = bind;
    SR_GLOBAL(void *, 0x144980D60ULL) = disable;
#ifdef NC_NATIVE
    nc_redirect(0x14006CFF0, rect);
    nc_redirect(0x14006D930, label);
#else
    DWORD old;
    VirtualProtect(renderer_draw_textured_rect, 16, PAGE_EXECUTE_READWRITE, &old);
    VirtualProtect(text_draw, 16, PAGE_EXECUTE_READWRITE, &old);
    nc_redirect((uintptr_t)renderer_draw_textured_rect, rect);
    nc_redirect((uintptr_t)text_draw, label);
#endif
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n + 1);
        game_type = n % 3 ? 5 : 0;
        local_player = n % 11 ? 1 : -1;
        SR_GLOBAL(int, 0x151620CE4ULL + 14388) = n % 4;
        renderer_current_font = 0;
        renderer_fonts[2].loaded = n % 7;
        for (int i = 0; i < 128; i++)
            SR_GLOBAL(float, 0x1519A4080ULL + 2 * sizeof(RendererFont) + 4 * i) = nc_float_plain(0.1f, 1.0f);
        renderer_white_texture = nc_rand();
        SR_GLOBAL(int, 0x183EBF984ULL) = 2;
        texture_records[2].gl_name = nc_rand();
        for (int i = 0; i < 12; i++)
            SR_GLOBAL(float, 0x183F7C544ULL + i * 4) = nc_float_plain(-1, 1);
        SR_GLOBAL(float, 0x183F7C574ULL) = nc_float_plain(0.1f, 2.0f);
        for (int i = 0; i < 3; i++) {
            SR_GLOBAL(float, 0x183F7A570ULL + i * 4) = nc_float_plain(-1500, 1500);
            SR_GLOBAL(float, 0x18430A648ULL + i * 4) = nc_float_plain(-30, 30);
            SR_GLOBAL(float, 0x184386D30ULL + i * 4) = nc_float_plain(-5, 5);
        }
        int head = n % 256;
        SR_GLOBAL(int, 0x192E98E60ULL) = head;
        memset(&SR_GLOBAL(int, 0x192E8F660ULL), 0, 152 * 256);
        for (int i = 0; i < 8; i++) {
            int *entry = &SR_GLOBAL(int, 0x192E8F660ULL + 152 * (uint8_t)(head - i));
            entry[0] = i % 2 + 1;
            entry[2] = (int)nc_rand_below(250) - 10;
            entry[3] = i != 6;
            entry[4] = i == 7 ? -1 : 0;
            entry[5] = i % 3;
            strcpy((char *)(entry + 6), "Test line");
        }
        nc_line("case %d", n);
#ifdef NC_NATIVE
        unsigned result = ((unsigned (*)(void))NC_ADDR(0x140092370))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_140092370(void);
        unsigned result = sub_140092370();
#else
        unsigned result = render_scene_speech_labels();
#endif
        nc_line("end %u %d %d %d", result, renderer_current_font,
                SR_GLOBAL(int, 0x1832A5054ULL), SR_GLOBAL(int, 0x182BBB41CULL));
    }
    return 0;
}
