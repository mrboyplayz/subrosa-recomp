// NC_WRAPPERS: 1400A5890 1400A5D30
/* Record the sky color and both light vectors with shared expf inputs. */
#include "nc.h"
#include <math.h>

#include "renderer_light.h"
#include "memory.h"

#define direction (&SR_GLOBAL(float, 0x18417DE78ULL))
#define colors ((float *)NC_ADDR(0x1402B23D0ULL))
#define fixed_directions ((float *)NC_ADDR(0x1402F6178ULL))
#define levels (&SR_GLOBAL(float, 0x184178D40ULL))

#ifdef NC_NATIVE
#define light_color(out) ((void (*)(float *))NC_ADDR(0x1400A5890))(out)
#define light_levels() ((void (*)(void))NC_ADDR(0x1400A5D30))()
#elif defined(NC_CLIENT_WRAPPERS)
void sub_1400A5890(float *);
void sub_1400A5D30(void);
#define light_color sub_1400A5890
#define light_levels sub_1400A5D30
#else
#define light_color renderer_compute_light_color
#define light_levels renderer_compute_light_levels
#endif

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
#ifdef NC_NATIVE
    nc_redirect(0x1402406F0, (void *)expf);
#endif
    nc_save(direction, 12);
    nc_save(colors, 12);
    nc_save(fixed_directions, 48);
    nc_save(levels, 28);
    for (int n = 0; n < nc_cases(2000); n++) {
        nc_seed((uint64_t)n);
        nc_restore();
        if (n % 5 == 0) {
            direction[0] = nc_float_plain(-1, 1);
            direction[1] = nc_float_plain(-1, 1);
            direction[2] = nc_float_plain(-1, 1);
        } else {
            for (int k = 0; k < 3; k++) direction[k] = nc_float_plain(-2, 2);
        }
        for (int k = 0; k < 3; k++) colors[k] = nc_float_plain(0, 2);
        if (n % 11 == 0) {
            direction[0] = 0.0f;
            direction[1] = 0.0f;
            direction[2] = 0.0f;
        }
        if (n % 7 == 0) {
            for (int k = 0; k < 12; k++) fixed_directions[k] = nc_float_plain(-1, 1);
        }
        float out[3] = {123.0f, 456.0f, 789.0f};
        if (n % 2 == 0) {
            light_color(out);
            nc_line("case %d color", n);
            nc_floats("  out", out, 3);
        } else {
            light_levels();
            nc_line("case %d levels", n);
            nc_floats("  levels", levels, 7);
        }
    }
    return 0;
}
