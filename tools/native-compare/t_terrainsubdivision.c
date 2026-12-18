// NC_WRAPPERS: 1400D0C10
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
#define upload_subdivision ((void (*)(int,int,int))NC_ADDR(0x1400D0C10))
#elif defined(NC_CLIENT_WRAPPERS)
double sub_1400D0C10(int,int,int);
#define upload_subdivision sub_1400D0C10
#else
#define upload_subdivision terrain_upload_subdivision
#endif

static float sample_grids[4][grid_stride * grid_stride];

static void bind_buffer(GLenum target, GLuint buffer)
{
    nc_line("bind %x %u", target, buffer);
}

static void buffer_data(GLenum target, GLintptr offset, GLsizeiptr bytes, const void *data)
{
    const uint32_t *words = data;
    unsigned hash = 0;
    for (GLsizeiptr i = 0; i < bytes / 4; ++i) hash = hash*33+words[i];
    nc_line("upload %x %lld %lld %x",target,(long long)offset,(long long)bytes,hash);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    *(void **)slot_glBindBuffer = bind_buffer;
    *(void **)slot_glBufferSubData = buffer_data;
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

    for (int n = 0; n < nc_cases(160); ++n) {
        int tile = n%64, lod = n%7, sub = (n*59) & 255;
        int *sx = &SR_GLOBAL(int,0x1811BF86CULL+0x3420ULL*tile+52*sub);
        int *slot = sx+2+lod;
        sx[0] = sub&15;
        sx[1] = sub>>4;
        *slot = -1;
        int *level = &SR_GLOBAL(int,0x1810FF780ULL+0x18018ULL*lod);
        int *old = &SR_GLOBAL(int,0x1811BF874ULL+0x3420ULL*3+52*13+4*lod);
        *old = 77;
        level[2] = 8;
        int step = 128>>lod;
        level[4] = (step+3)*(step+3)*24;
        level[5] = n&7;
        for (int i = 0; i < 8; ++i) {
            level[6+3*i] = 3;
            level[7+3*i] = 13;
            level[8+3*i] = (i+n)%3==0;
        }
        SR_GLOBAL(int,0x183E9908CULL+4*lod)=lod+1;
        for (int i = 0; i < 3; ++i) tile_origin(tile)[i] = nc_float_plain(-500,500);
        nc_line("case %d %d %d %d",n,tile,sub,lod);
        upload_subdivision(tile,sub,lod);
        upload_subdivision(tile,sub,lod);
        nc_line("cache %d %d %d %d", *slot, level[5], level[8+3*level[5]], *old);
    }
    return 0;
}
