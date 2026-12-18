// NC_WRAPPERS: 1400E3AB0
/* SDL display enumeration: duplicate widths,
   zero heights, the 512-entry cutoff, and the unconditional fallback. */
#include <string.h>
#include "nc.h"
#include "memory.h"
#include "render_display.h"

#define MODES ((int32_t *)&SR_GLOBAL(int32_t, 0x18416CD00ULL))
#define COUNT SR_GLOBAL(int32_t, 0x184393D30ULL)
#define CAPACITY 520

static int scripted_count;
static int widths[520], heights[520];
static int num_calls, mode_calls;

static int num_modes(int display)
{
    nc_line("SDL_GetNumDisplayModes %d", display);
    ++num_calls;
    return scripted_count;
}

static int get_mode(int display, int mode, void *buffer)
{
    int32_t *out = buffer;
    nc_line("SDL_GetDisplayMode %d %d", display, mode);
    ++mode_calls;
    out[0] = 0x11111111;
    out[1] = widths[mode];
    out[2] = heights[mode];
    out[3] = 24;
    void *driver_data = (void *)(uintptr_t)0x123456789ULL;
    memcpy(out + 4, &driver_data, sizeof driver_data);
    return 0;
}

#ifndef NC_NATIVE
int SDL_GetNumDisplayModes(int display) { return num_modes(display); }
int SDL_GetDisplayMode(int display, int mode, void *out) { return get_mode(display, mode, out); }
#endif

#ifdef NC_NATIVE
#define call_init() ((uint32_t (*)(void))NC_ADDR(0x1400E3AB0))()
#elif defined(NC_CLIENT_WRAPPERS)
long long sub_1400E3AB0(void);
#define call_init() ((uint32_t)sub_1400E3AB0())
#else
#define call_init() render_display_modes_init()
#endif

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
#ifdef NC_NATIVE
    nc_bind_import("SDL2.dll", "SDL_GetNumDisplayModes", num_modes);
    nc_bind_import("SDL2.dll", "SDL_GetDisplayMode", get_mode);
#endif
    nc_map_image();
    nc_save(MODES, CAPACITY * 12);
    nc_save(&COUNT, 4);
    for (int n = 0; n < nc_cases(1500); n++) {
        nc_seed((uint64_t)n * 19 + 7);
        nc_restore();
        COUNT = (int32_t)nc_rand_below(2);
        for (int i = 0; i < CAPACITY * 3; ++i)
            MODES[i] = (int32_t)nc_rand();
        scripted_count = n % 11 == 0 ? -1 - (int)nc_rand_below(3) :
                         n % 7 == 0 ? 0 : (int)nc_rand_below(15);
        if (n % 13 == 0)
            scripted_count = 520;
        for (int i = 0; i < 520; ++i) {
            widths[i] = nc_chance(60) ? (int)nc_rand_below(4) : (int)nc_rand_below(2049);
            heights[i] = nc_chance(12) ? 0 : 1 + (int)nc_rand_below(1200);
        }
        num_calls = mode_calls = 0;
        uint32_t result = call_init();
        nc_line("case %d count %d calls %d %d ret %08x final %08x", n,
                scripted_count, num_calls, mode_calls, result, (uint32_t)COUNT);
        nc_line("modes %016llx", (unsigned long long)nc_hash(MODES, CAPACITY * 12));
    }
    return 0;
}
