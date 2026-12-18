// NC_WRAPPERS: 14002FA00
#include <string.h>
#include "frame.h"
#include "nc.h"
#include "render_scene_motion.h"

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    static const float identity[9] = {1,0,0, 0,1,0, 0,0,1};
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n + 1);
        int player = n % 16, human = n % 23;
        local_player = n % 31 ? player : -1;
        SR_GLOBAL(int32_t, 0x151620CFCULL + 14388 * player) = n % 29 ? human : -1;
        SR_GLOBAL(int32_t, 0x18329E330ULL + 0x6FF8 * human) = n & 1 ? -1 : 7;
        float *input = &SR_GLOBAL(float, 0x151620D10ULL + 14388 * player);
        float *pose = &SR_GLOBAL(float, 0x18430A52CULL + 1376 * human);
        float *view = &SR_GLOBAL(float, 0x183F7C58CULL);
        SR_GLOBAL(int32_t, 0x183F7C588ULL) = n % 3 ? human : -1;
        for (int i = 0; i < 5; i++)
            input[i] = nc_float_plain(-6, 6);
        for (int i = 0; i < 83; i++)
            pose[i] = nc_float_plain(-4, 4);
        for (int i = 0; i < 18; i++)
            view[i] = nc_float_plain(-1, 1);
        if (n % 5 == 0)
            memset(view + 6, 0, sizeof identity);
        if (n % 7 == 0)
            memcpy(pose + 74, identity, sizeof identity);
        if (n % 11 == 0)
            memcpy(view + 6, identity, sizeof identity);
        nc_line("case %d", n);
#ifdef NC_NATIVE
        ((void (*)(void))NC_ADDR(0x14002FA00))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_14002FA00(void);
        sub_14002FA00();
#else
        render_scene_follow_view();
#endif
        nc_line("target %d", SR_GLOBAL(int32_t, 0x183F7C588ULL));
        nc_floats("pose", view, 18);
    }
    return 0;
}
