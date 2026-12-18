// NC_WRAPPERS: 1400D00F0
#include <math.h>
#include "gl.h"
#include "memory.h"
#include "model_draw.h"
#include "nc.h"
#include "terrain_geometry.h"
#include "terrain_render.h"

#define grid_stride 2049
#define tile_origin(tile) (&SR_GLOBAL(float, 0x1811BF840ULL + 0x3420ULL * (tile)))
#define tile_grid_xz(tile) (&SR_GLOBAL(int32_t, 0x1811BF84CULL + 0x3420ULL * (tile)))
#define tile_grid(tile) SR_GLOBAL(const float *, 0x1811BF858ULL + 0x3420ULL * (tile))
#define scratch (&SR_GLOBAL(float, 0x180E7F720ULL))

#ifdef NC_NATIVE
#define upload_tile ((void (*)(int))NC_ADDR(0x1400D00F0))
#elif defined(NC_CLIENT_WRAPPERS)
long long sub_1400D00F0(int);
#define upload_tile sub_1400D00F0
#else
#define upload_tile terrain_upload_tile_mesh
#endif

static float sample_grids[4][grid_stride * grid_stride];

static void bind_buffer(GLenum target, GLuint buffer)
{
    nc_line("bind %x %u", target, buffer);
}

static void buffer_data(GLenum target, GLsizeiptr bytes, const void *data, GLenum usage)
{
    nc_line("upload %x %lld %p %x", target, (long long)bytes, data, usage);
    const float *vertices = data;
    nc_floats("vertices", vertices, bytes / sizeof(float));
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    *(void **)slot_glBindBuffer = bind_buffer;
    *(void **)slot_glBufferData = buffer_data;
    for (int k = 0; k < 4; k++)
        for (int z = 0; z < grid_stride; z++)
            for (int x = 0; x < grid_stride; x++)
                sample_grids[k][z * grid_stride + x]
                    = (float)(k * 511 + (x * x - 13 * z * x + z * z) % 10133) * 0x1p-5f;

    for (int tile = 0; tile < 64; tile++) {
        tile_grid(tile) = sample_grids[(tile & 1) + 2 * ((tile >> 3) & 1)];
        tile_grid_xz(tile)[0] = tile % 8;
        tile_grid_xz(tile)[1] = tile / 8;
        terrain_tile_vertex_slots[tile] = tile + 1;
        model_buffers[2 * tile + 2] = 700 + tile;
        model_buffers[2 * tile + 3] = 900 + tile;
    }

    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n);
        int tile = n % 64;
        sample_grids[0][128] = n % 17 == 0 ? NAN : 120.0f;
        sample_grids[0][128 * grid_stride] = n % 17 == 1 ? INFINITY : -143.0f;
        sample_grids[3][2048 * grid_stride] = n % 17 == 2 ? -INFINITY : 83.0f;
        for (int k = 0; k < 3; k++)
            tile_origin(tile)[k] = nc_float_plain(-8500, 8500);
        nc_line("case %d tile %d", n, tile);
        upload_tile(tile);
        nc_floats("scratch", scratch, 19 * 19 * 6);
    }
    return 0;
}
