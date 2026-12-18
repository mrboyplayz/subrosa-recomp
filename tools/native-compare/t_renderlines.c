// NC_WRAPPERS: 1400891B0
/* Record the complete triangle fan and its white texture binding. */
#include <string.h>
#include <windows.h>
#include "nc.h"
#include "renderer.h"
#include "renderer_shapes.h"
#include "gl.h"

#ifdef NC_NATIVE
#define draw(x, y, r, c, a) ((void (*)(float, float, float, float, float, float, float, float))NC_ADDR(0x1400891B0))(x, y, r, c[0], c[1], c[2], c[3], a)
#elif defined(NC_CLIENT_WRAPPERS)
void sub_1400891B0(float, float, double, float, unsigned, unsigned, unsigned, float);
static void draw(float x, float y, float radius, const float color[4], float angle)
{
    double radius_lane = 0;
    uint32_t packed[3];
    memcpy(&radius_lane, &radius, sizeof radius);
    memcpy(packed, color + 1, sizeof packed);
    sub_1400891B0(x, y, radius_lane, color[0], packed[0], packed[1], packed[2], angle);
}
#else
#define draw(x, y, r, c, a) renderer_draw_spiked_circle(x, y, r, c[0], c[1], c[2], c[3], a)
#endif

static void record_flush(void)
{
    RendererBatch *batch = renderer_batch;
    nc_line("flush prim %d count %d fpv %d", batch->primitive, batch->vertex_count, batch->floats_per_vertex);
    nc_floats(" color", batch->color, 4);
    nc_floats(" uv", batch->texcoord, 2);
    int count = batch->vertex_count;
    if (count < 0) count = 0;
    if (count > 512) count = 512;
    for (int i = 0; i < count; i++)
        nc_floats(" v", &batch->vertex_data[9 * i], 9);
    batch->vertex_count = 0;
}

static void record_bind_texture(GLenum target, GLuint texture)
{
    nc_line("glBindTexture %#x %u", target, texture);
}

static void install_gl(void)
{
    *(void **)slot_glBindTexture = (void *)record_bind_texture;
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
    install_gl();
    nc_save(renderer_batch, offsetof(RendererBatch, vertex_data));
    nc_save(renderer_batch->color, 24);
    nc_save(&renderer_white_texture, 4);
    for (int n = 0; n < nc_cases(1200); n++) {
        nc_seed((uint64_t)n);
        nc_restore();
        install_gl();
        renderer_white_texture = nc_rand_below(20);
        float x = nc_float(-100, 100), y = nc_float(-100, 100);
        float radius = nc_float(-10, 10), angle = nc_float(-20, 20);
        float color[4];
        for (int k = 0; k < 4; k++) color[k] = nc_float(-1, 2);
        nc_line("case %d", n);
        draw(x, y, radius, color, angle);
    }
    return 0;
}
