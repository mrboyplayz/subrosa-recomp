// NC_WRAPPERS: 14007DDF0 14008D280 14008D560
/* Wireframe boxes: 0x14007DDF0 (two corners, white), 0x14008D280 (corner
 * and three sizes, coloured) and 0x14008D560 (corner and one size). Each
 * builds a line batch and flushes it. The flush (0x14006E0D0) is
 * redirected to a recorder in both builds, which prints the batch header,
 * colour, texcoord and every vertex, so the order of all 24 vertices and
 * the float adds that make the far corner are compared exactly. The batch
 * starts with junk vertex counts below the capacity and junk payload. */
#include <string.h>
#include <windows.h>
#include "nc.h"
#include "renderer.h"
#include "renderer_boxes.h"

#ifdef NC_NATIVE
#define wire_box(a, b) ((void (*)(const float *, const float *))NC_ADDR(0x14007DDF0))(a, b)
#define wire_sized(c, x, y, z, r, g, b) \
    ((void (*)(const float *, float, float, float, float, float, float))NC_ADDR(0x14008D280))(c, x, y, z, r, g, b)
#define wire_cube(c, s, r, g, b) \
    ((void (*)(const float *, float, float, float, float))NC_ADDR(0x14008D560))(c, s, r, g, b)
#elif defined(NC_CLIENT_WRAPPERS)
void sr_renderer_draw_wire_box(float *, float *);
void sub_14008D280(float *, float, float, float, float, float, float);
void sub_14008D560(float *, float, float, float, float);
#define wire_box(a, b) sr_renderer_draw_wire_box((float *)(a), (float *)(b))
#define wire_sized(c, x, y, z, r, g, b) sub_14008D280((float *)(c), x, y, z, r, g, b)
#define wire_cube(c, s, r, g, b) sub_14008D560((float *)(c), s, r, g, b)
#else
#define wire_box renderer_draw_wire_box
#define wire_sized renderer_draw_wire_box_sized
#define wire_cube renderer_draw_wire_cube
#endif

static void print_floats(const char *label, const float *values, int count)
{
    /* NaN payloads may differ by operand order; every NaN prints alike. */
    nc_floats(label, values, (size_t)count);
}

static void record_flush(void)
{
    RendererBatch *batch = renderer_batch;
    nc_line("flush prim %d count %d fpv %d", batch->primitive, batch->vertex_count, batch->floats_per_vertex);
    print_floats("  color", batch->color, 4);
    print_floats("  uv", batch->texcoord, 2);
    int count = batch->vertex_count;
    if (count < 0) count = 0;
    if (count > 64) count = 64;
    for (int i = 0; i < count; i++)
        print_floats("  v", &batch->vertex_data[9 * i], 9);
    batch->vertex_count = 0;
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    nc_redirect(0x14006E0D0, (void *)record_flush);
#ifndef NC_NATIVE
    /* The port's boxes call the engine flush, not the original's: patch
       its entry the same way. */
    DWORD old;
    VirtualProtect((void *)renderer_batch_flush, 16, PAGE_EXECUTE_READWRITE, &old);
    nc_redirect((uint64_t)(uintptr_t)renderer_batch_flush, (void *)record_flush);
#endif
    for (int n = 0; n < nc_cases(3000); n++) {
        nc_seed((uint64_t)n);
        RendererBatch *batch = renderer_batch;
        batch->primitive = (int32_t)nc_rand();
        batch->floats_per_vertex = (int32_t)nc_rand();
        batch->vertex_count = (int32_t)nc_rand_below(8);
        for (int k = 0; k < 4; k++) batch->color[k] = nc_float(-2, 2);
        batch->texcoord[0] = nc_float(-2, 2);
        batch->texcoord[1] = nc_float(-2, 2);
        float a[3], b[3];
        for (int k = 0; k < 3; k++) {
            a[k] = nc_float(-1000, 1000);
            b[k] = nc_float(-1000, 1000);
        }
        float r = nc_float(0, 1), g = nc_float(0, 1), bl = nc_float(0, 1);
        switch (n % 3) {
        case 0:
            nc_line("case %d box", n);
            wire_box(a, b);
            break;
        case 1:
            nc_line("case %d sized", n);
            wire_sized(a, b[0], b[1], b[2], r, g, bl);
            break;
        default:
            nc_line("case %d cube", n);
            wire_cube(a, b[0], r, g, bl);
            break;
        }
    }
    return 0;
}
