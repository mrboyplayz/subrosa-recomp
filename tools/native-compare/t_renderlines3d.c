// NC_WRAPPERS: 14007E9D0 14007E2A0
/* Record the cylinder batch and the camera after the model transform is reset. */
#include <string.h>
#include <windows.h>
#include "nc.h"
#include "camera.h"
#include "renderer.h"
#include "renderer_shapes.h"

#ifdef NC_NATIVE
#define cylinder_lines(p, r, radius, height) ((void (*)(const float *, const float *, float, float))NC_ADDR(0x14007E9D0))(p, r, radius, height)
#elif defined(NC_CLIENT_WRAPPERS)
long long sub_14007E9D0(unsigned *, unsigned *, double, float);
static void cylinder_lines(const float position[3], const float rotation[9], float radius, float height)
{
    double radius_lane = 0;
    memcpy(&radius_lane, &radius, sizeof radius);
    sub_14007E9D0((unsigned *)position, (unsigned *)rotation, radius_lane, height);
}
#else
#define cylinder_lines renderer_draw_cylinder_lines
#endif

static void record_flush(void)
{
    RendererBatch *batch = renderer_batch;
    nc_line("flush prim %d count %d fpv %d", batch->primitive, batch->vertex_count, batch->floats_per_vertex);
    nc_floats(" color", batch->color, 4);
    nc_floats(" uv", batch->texcoord, 2);
    int count = batch->vertex_count;
    if (count < 0) count = 0;
    if (count == 896) {
        nc_line("capsule %016llx", (unsigned long long)nc_hash(batch->vertex_data, 9 * count * sizeof(float)));
        count = 0;
    }
    if (count > 256) count = 256;
    for (int i = 0; i < count; i++)
        nc_floats(" v", &batch->vertex_data[9 * i], 9);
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
    nc_redirect((uint64_t)(uintptr_t)renderer_batch_flush, (void *)record_flush);
#endif
    nc_save(renderer_batch, offsetof(RendererBatch, vertex_data));
    nc_save(renderer_batch->color, 24);
    nc_save(renderer_camera, sizeof(RendererCamera));
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed((uint64_t)n);
        nc_restore();
        for (int k = 0; k < 96; k++)
            ((float *)renderer_camera)[k] = nc_float(-2, 2);
        float position[3], rotation[9], scale[3];
        for (int k = 0; k < 3; k++) {
            position[k] = nc_float(-50, 50);
            scale[k] = nc_float(-5, 5);
        }
        for (int k = 0; k < 9; k++) rotation[k] = nc_float(-1, 1);
        nc_line("case %d", n);
        cylinder_lines(position, rotation, scale[0], scale[1]);
        nc_floats("camera", (float *)renderer_camera, 96);
        for (int k = 0; k < 3; k++)
            position[k] = nc_float_plain(-50, 50);
        for (int k = 0; k < 9; k++)
            rotation[k] = nc_float_plain(-1, 1);
        float length = nc_float_plain(-8, 8);
        float radius = nc_float_plain(-8, 8);
#ifdef NC_NATIVE
        ((void (*)(float *, float *, int, float, float))NC_ADDR(0x14007E2A0))(position, rotation, n % 3, length, radius);
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_14007E2A0(float *, int64_t, int, float, float);
        sub_14007E2A0(position, (intptr_t)rotation, n % 3, length, radius);
#else
        renderer_draw_capsule_lines(position, rotation, n % 3, length, radius);
#endif
        nc_floats("capsule camera", (float *)renderer_camera, 96);
    }
    return 0;
}
