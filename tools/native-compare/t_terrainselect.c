// NC_WRAPPERS: 1400D26A0
#include <math.h>
#include "memory.h"
#include "nc.h"
#include "terrain_geometry.h"

#define lod_capacity(lod) SR_GLOBAL(int32_t, 0x1810FF788ULL + 0x18018ULL * (lod))
#define lod_entries(lod) (&SR_GLOBAL(int32_t, 0x1810FF798ULL + 0x18018ULL * (lod)))
#define lod_usage (&SR_GLOBAL(int32_t, 0x180E6F600ULL))
#define selections (&SR_GLOBAL(uint32_t, 0x180E6F620ULL))
#define tile_origin(tile) (&SR_GLOBAL(float, 0x1811BF840ULL + 0x3420ULL * (tile)))
#define subdivision_xz(tile, sub) (&SR_GLOBAL(int32_t, 0x1811BF86CULL + 0x3420ULL * (tile) + 0x34ULL * (sub)))

#ifdef NC_NATIVE
#define select_terrain ((uint32_t *(*)(float *))NC_ADDR(0x1400D26A0))
#elif defined(NC_CLIENT_WRAPPERS)
unsigned int *sub_1400D26A0(float *);
#define select_terrain sub_1400D26A0
#else
#define select_terrain terrain_select_subdivisions
#endif

static double prepare_subdivision(int tile, int subdivision, int lod)
{
    nc_line("prepare %d %d %d %d", tile, subdivision, lod, lod_usage[lod]);
    return 0;
}

static void seed_tiles(int n)
{
    for (int tile = 0; tile < 64; tile++) {
        float *origin = tile_origin(tile);
        origin[0] = (tile % 8) * 2048.0f;
        origin[1] = (n % 5) * 4.0f;
        origin[2] = (tile / 8) * 2048.0f;
        if (n % 37 == 0 && (tile & 7) == 2)
            origin[1] = NAN;
        for (int sub = 0; sub < 256; sub++) {
            int32_t *xz = subdivision_xz(tile, sub);
            xz[0] = sub % 16;
            xz[1] = sub / 16;
        }
    }
}

static void seed_lods(int n)
{
    for (int lod = 0; lod < 7; lod++) {
        lod_usage[lod] = 99 - lod;
        lod_capacity(lod) = n % 16 == 3 ? -7 : (int)nc_rand_below(17);
        if (n == 18)
            lod_capacity(lod) = 256;
        for (int i = 0; i < 256; i++) {
            int32_t *record = lod_entries(lod) + 3 * i;
            record[0] = (int)nc_rand_below(10) - 2;
            record[1] = (int)nc_rand_below(256);
            record[2] = (int)nc_rand_below(9) - 3;
        }
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    nc_redirect(0x1400D0C10, (void *)prepare_subdivision);
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n);
        seed_tiles(n);
        seed_lods(n);
        for (int j = 0; j < 64 * 257; j++)
            selections[j] = (uint32_t)nc_rand();
        float camera[3] = {nc_float_plain(-1000, 17400), nc_float_plain(-1500, 1500),
                           nc_float_plain(-1000, 17400)};
        if (n % 16 == 0) {
            camera[0] = 64.0f + 512.0f;
            camera[1] = tile_origin(0)[1];
            camera[2] = 64.0f;
        } else if (n % 16 == 1) {
            camera[0] = 1024.0f - 4096.0f;
            camera[1] = tile_origin(0)[1];
            camera[2] = 1024.0f;
        } else if (n % 16 == 2) {
            camera[0] = NAN;
        }
        nc_line("case %d", n);
        nc_line("return %p", select_terrain(camera));
        nc_line("selection %016llx", (unsigned long long)nc_hash(selections, 64 * 257 * 4));
        nc_bytes("usage", lod_usage, 7 * 4);
        for (int lod = 0; lod < 7; lod++)
            nc_line("cache %d %016llx", lod, (unsigned long long)nc_hash(lod_entries(lod), 256 * 12));
    }
    return 0;
}
