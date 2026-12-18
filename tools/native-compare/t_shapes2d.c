// NC_WRAPPERS: 140187860 140187A40 140187C70
/* Direct RendererBatch tile and text builders. The final flush is redirected
   in both builds; the full vertex stream is hashed, including positions, texture coordinates
   and colors. */
#include <string.h>
#include <windows.h>
#include "nc.h"
#include "renderer.h"
#include "renderer_atlas.h"
#include "camera.h"
#include "text.h"

#ifdef NC_NATIVE
#define tile_block(a, x, y, s) \
    ((void (*)(int, float, float, float))NC_ADDR(0x140187860))(a, x, y, s)
#define atlas_text(t, u, x, y, s) \
    ((void (*)(const char *, int, float, float, float))NC_ADDR(0x140187A40))(t, u, x, y, s)
#define layered_text(t, k, x, y, s) \
    ((void (*)(const char *, const char *, float, float, float))NC_ADDR(0x140187C70))(t, k, x, y, s)
#elif defined(NC_CLIENT_WRAPPERS)
void sub_140187860(int, float, float, float);
void sub_140187A40(unsigned char *, int64_t, float, float, float);
void sub_140187C70(int64_t, int64_t, float, float, float);
#define tile_block sub_140187860
#define atlas_text(t, u, x, y, s) sub_140187A40((unsigned char *)(t), (int)(u), x, y, s)
#define layered_text(t, k, x, y, s) \
    sub_140187C70((int64_t)(t), (int64_t)(k), x, y, s)
#else
#define tile_block renderer_draw_tile_block
#define atlas_text renderer_draw_atlas_text
#define layered_text renderer_draw_layered_text
#endif

static void record_flush(void)
{
    RendererBatch *batch = renderer_batch;
    nc_line("flush primitive %d count %d fpv %d", batch->primitive, batch->vertex_count,
            batch->floats_per_vertex);
    size_t bytes = (size_t)batch->vertex_count * batch->floats_per_vertex * sizeof(float);
    nc_line("  vertices %016llx", (unsigned long long)nc_hash(batch->vertex_data, bytes));
    nc_floats("  color", batch->color, 4);
    nc_floats("  uv", batch->texcoord, 2);
    batch->vertex_count = 0;
}

static void make_text(char *text, char *keys, int length, int layered)
{
    for (int i = 0; i < length; i++) {
        text[i] = (char)nc_rand_below(256);
        keys[i] = (char)nc_rand_below(256);
    }
    if (length && nc_chance(35)) {
        int i = (int)nc_rand_below((uint32_t)length);
        text[i] = (char)('A' + (int)nc_rand_below(26));
    }
    if (length && nc_chance(35))
        text[nc_rand_below((uint32_t)length)] = (char)('a' + (int)nc_rand_below(26));
    if (layered && length && nc_chance(50)) {
        text[0] = (char)nc_rand_below(32);
        keys[0] = (char)nc_rand_below(32);
    }
    text[length] = 0;
    keys[length] = 0;
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    nc_redirect(0x14006E0D0, (void *)record_flush);
#ifndef NC_NATIVE
    DWORD old;
    VirtualProtect((void *)renderer_batch_flush, 16, PAGE_EXECUTE_READWRITE, &old);
    nc_redirect((uint64_t)(uintptr_t)renderer_batch_flush, (void *)record_flush);
#endif
    for (int index = 0; index < 3; index++) {
        uint8_t *font = (uint8_t *)&renderer_fonts[index];
        for (int code = 0; code < 256; code++) {
            float advance = (float)(code + index + 1) / 256.0f;
            memcpy(font + TEXT_FONT_ADVANCES + code * 4, &advance, sizeof advance);
            float uv[8];
            for (int coord = 0; coord < 8; coord++)
                uv[coord] = (float)(code * 8 + coord + 2 * index) / 2048.0f;
            memcpy(font + TEXT_FONT_TEXCOORDS + code * 32, uv, sizeof uv);
        }
    }
    for (int n = 0; n < nc_cases(3000); n++) {
        nc_seed((uint64_t)n);
        renderer_current_font = (int)nc_rand_below(3);
        float x = nc_float(-1000, 1000);
        float y = nc_float(-1000, 1000);
        float size = nc_float(-32, 64);
        int kind = n % 4;
        if (kind == 0) {
            int first = (int)(uint32_t)nc_rand();
            nc_line("case %d block first %d", n, first);
            tile_block(first, x, y, size);
        } else {
            char text[1002], keys[1002];
            int length = (int)nc_rand_below(10);
            if (n < 16 || n % 97 == 0) {
                length = 998 + (n / 4) % 4;
                memset(text, 'A' + (n % 26), length);
                memset(keys, 0x25, length);
                text[length] = keys[length] = 0;
            } else {
                make_text(text, keys, length, kind >= 2);
            }
            nc_line("case %d %s length %d", n, kind == 1 ? "atlas" : "layered", length);
            if (kind == 1)
                atlas_text(text, (int)(uint32_t)nc_rand(), x, y, size);
            else
                layered_text(text, keys, x, y, size);
        }
        nc_line("  tail primitive %d count %d fpv %d", renderer_batch->primitive,
                renderer_batch->vertex_count, renderer_batch->floats_per_vertex);
    }
    return 0;
}
