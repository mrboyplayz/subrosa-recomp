// NC_WRAPPERS: 1400932D0
#include <string.h>
#include "frame.h"
#include "nc.h"
#include "render_scene_motion.h"

static uint32_t clock_ms;
static uint32_t ticks(void) { return clock_ms++; }

static void seed_pose(float *pose, int count)
{
    for (int i = 0; i < count; i++)
        pose[i] = nc_float_plain(-4, 4);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    nc_redirect(0x140198F9B, ticks);
    nc_seed(999);
    for (int i = 0; i < 15; i++) {
        SR_GLOBAL(int32_t, 0x18399DF44ULL + 100 * i) = nc_rand_below(i + 1);
        seed_pose(&SR_GLOBAL(float, 0x18399DF48ULL + 100 * i), 6);
    }
    for (int i = 0; i < 64; i++) {
        uint64_t offset = 0x89880ULL * i;
        seed_pose(&SR_GLOBAL(float, 0x1A4D3BD38ULL + offset), 344);
        seed_pose(&SR_GLOBAL(float, 0x1A4D91D38ULL + offset), 77);
        seed_pose(&SR_GLOBAL(float, 0x1A4DB853CULL + offset), 13);
        seed_pose(&SR_GLOBAL(float, 0x1A4DC553CULL + offset), 15);
    }
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n + 3);
        clock_ms = nc_rand();
        frame_slow_pacing = n & 1;
        replay_active = n & 2;
        game_tick = (int32_t)nc_rand_below(1600) - 40;
        int step = frame_slow_pacing ? 100 : 16;
        SR_GLOBAL(uint32_t, 0x1A4D3BD20ULL) = clock_ms + step - nc_rand_below(7 * step);
        SR_GLOBAL(int32_t, 0x1A4D3BD24ULL) = game_tick * step + step - (int32_t)nc_rand_below(28 * step);
        SR_GLOBAL(float, 0x1A4D3BD28ULL) = nc_float_plain(0, 14);
        SR_GLOBAL(int32_t, 0x151E46204ULL) = n % 5 != 0;
        SR_GLOBAL(int32_t, 0x16B165F68ULL) = n % 11 == 0;
        SR_GLOBAL(int32_t, 0x18329E308ULL) = n & 4;
        SR_GLOBAL(int32_t, 0x15F2D9200ULL) = n & 8;
        SR_GLOBAL(int32_t, 0x182BBB180ULL) = n & 16;
        float *human = &SR_GLOBAL(float, 0x18430A52CULL);
        float *vehicle = &SR_GLOBAL(float, 0x18436052CULL);
        float *object = &SR_GLOBAL(float, 0x184386D30ULL);
        memset(human, 0xA5, 344 * sizeof(float));
        memset(vehicle, 0xA5, 77 * sizeof(float));
        memset(object, 0xA5, 13 * sizeof(float));
        nc_line("case %d", n);
#ifdef NC_NATIVE
        /* Tail call to nlerp leaves an incidental stack pointer in RAX.
           The existing client adapter returns the destination instead. */
        ((void (*)(void))NC_ADDR(0x1400932D0))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern void **sub_1400932D0(void);
        void *result = sub_1400932D0();
#else
        void *result = render_scene_interpolate();
#endif
#ifndef NC_NATIVE
        if (result != &SR_GLOBAL(float, 0x183F7C5A4ULL))
            return 2;
#endif
        nc_line("clock %u %d", SR_GLOBAL(uint32_t, 0x1A4D3BD20ULL),
                SR_GLOBAL(int32_t, 0x1A4D3BD24ULL));
        nc_floats("view", &SR_GLOBAL(float, 0x183F7C58CULL), 15);
        nc_floats("object", object, 13);
        nc_floats("vehicle", vehicle, 77);
        for (int bone = 0; bone < 16; bone++)
            nc_floats("bone", human + 8 + bone * 21, 21);
        nc_floats("human", human, 8);
    }
    return 0;
}
