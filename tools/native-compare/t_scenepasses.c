// NC_WRAPPERS: 140094A90 140123190
#include "scene_capture.h"

#ifdef NC_NATIVE
#define reflect ((void (*)(void))NC_ADDR(0x140094A90))
#define land_mask ((void (*)(void))NC_ADDR(0x140123190))
#elif defined(NC_CLIENT_WRAPPERS)
long long sub_140094A90(void);
long long sub_140123190(void);
#define reflect sub_140094A90
#define land_mask sub_140123190
#else
#define reflect render_scene_reflection
#define land_mask render_scene_land_mask
#endif

static void print_draws(void)
{
    int32_t *counts = &I32(0x149F54C20);
    for (int bucket = 0; bucket < 256; bucket++) {
        if (!counts[bucket])
            continue;
        nc_line("bucket %d count %d", bucket, counts[bucket]);
        for (int i = 0; i < counts[bucket]; i++) {
            int entry = bucket * 0x4000 + i;
            nc_line("  draw %d %d %lld %llu %d",
                    (&I32(0x149F55020))[entry], (&I32(0x14CF55020))[entry],
                    (long long)(&SR_GLOBAL(int64_t, 0x14AF55020ULL))[entry],
                    (unsigned long long)(&SR_GLOBAL(uint64_t, 0x14DF55020ULL))[entry],
                    (&I32(0x14FF55020))[entry]);
        }
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    install_gl();
    install_draws();
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n + 1);
        fill_case(n);
        nc_line("case %d reflection", n);
        reflect();
        print_draws();
        nc_line("case %d land mask", n);
        land_mask();
        nc_floats("final camera", (float *)renderer_camera, sizeof(RendererCamera) / sizeof(float));
    }
    return 0;
}
