// NC_WRAPPERS: 1401253C0
/* Records GL state changes and the full per-item highlight vertex batch. */
#include <stddef.h>
#include <string.h>
#include <windows.h>

#include "gl.h"
#include "item.h"
#include "nc.h"
#include "render_frame.h"
#include "renderer.h"

#define VERTICES SR_GLOBAL(const float *, 0x1665C4A10ULL)
#define TRIANGLES SR_GLOBAL(int32_t, 0x1665C4A18ULL)
#define INDICES SR_GLOBAL(const int32_t *, 0x1665C4A20ULL)
#define TYPE_OFFSET(t) SR_GLOBAL(float, 0x182A7E1F8ULL + 0x13D0ULL * (t))

#ifdef NC_NATIVE
#define draw() ((void (*)(void))NC_ADDR(0x1401253C0))()
#elif defined(NC_CLIENT_WRAPPERS)
double sub_1401253C0(void);
#define draw() (void)sub_1401253C0()
#else
#define draw() render_frame_draw_item_highlights()
#endif

static void record_depth(GLboolean enabled) { nc_line("depth %u", enabled); }
static void record_texture(GLenum target, GLuint name) { nc_line("texture %#x %u", target, name); }
static void record_blend(GLenum src, GLenum dst) { nc_line("blend %#x %#x", src, dst); }

static void record_flush(void)
{
    RendererBatch *batch = renderer_batch;
    nc_line("batch %d %d %d", batch->primitive, batch->vertex_count, batch->floats_per_vertex);
    nc_floats("color", batch->color, 4);
    nc_floats("vertices", batch->vertex_data, batch->vertex_count * batch->floats_per_vertex);
    batch->vertex_count = 0;
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    nc_redirect(0x14006E0D0, (void *)record_flush);
#ifndef NC_NATIVE
    DWORD old;
    VirtualProtect((void *)renderer_batch_flush, 16, PAGE_EXECUTE_READWRITE, &old);
    nc_redirect((uintptr_t)renderer_batch_flush, (void *)record_flush);
#endif
    SR_GLOBAL(void *, 0x144980D58ULL) = record_depth;
    SR_GLOBAL(void *, 0x144980D80ULL) = record_blend;
    *(void **)slot_glBindTexture = record_texture;

    for (int item = 0; item < WORLD_ITEM_CAPACITY; item++)
        world_items[item].active = 0;
    const int sample_items[] = {0, 17, 1023};
    float vertices[12];
    int32_t indices[9];
    VERTICES = vertices;
    INDICES = indices;

    for (int n = 0; n < nc_cases(1200); n++) {
        nc_seed((uint64_t)n);
        nc_line("case %d", n);
        TRIANGLES = n % 5 - 1;
        renderer_white_texture = nc_rand_below(1000);
        renderer_batch->texcoord[0] = nc_float_plain(-2.0f, 2.0f);
        renderer_batch->texcoord[1] = nc_float_plain(-2.0f, 2.0f);
        renderer_batch->vertex_count = 1;

        for (int i = 0; i < 12; i++)
            vertices[i] = nc_float_plain(-32.0f, 32.0f);
        for (int i = 0; i < 9; i++)
            indices[i] = (int32_t)nc_rand_below(4);
        for (int i = 0; i < 3; i++) {
            int id = sample_items[i];
            WorldItem *item = &world_items[id];
            item->active = n % (i + 2);
            item->type = i;
            item_unknown_158(id) = n % 7 == 0 ? 0 : (int32_t)nc_rand_below(132) - 4;
            TYPE_OFFSET(i) = nc_float_plain(-5.0f, 5.0f);
            for (int k = 0; k < 3; k++)
                item->position[k] = nc_float_plain(-100.0f, 100.0f);
            for (int k = 0; k < 9; k++)
                item->rotation[k] = nc_float_plain(-1.0f, 1.0f);
        }
        draw();
        nc_line("tail %d %d %d", renderer_batch->primitive, renderer_batch->vertex_count,
                renderer_batch->floats_per_vertex);
    }
    return 0;
}
