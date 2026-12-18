// NC_WRAPPERS: 14008D800
#include "debug_capture.h"

int main(void)
{
    setup();
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n + 1);
        nc_line("case %d", n);
        renderer_white_texture = nc_rand();
        WORD(0x189F0EEA4) = n % 5;
        for (int k = 0; k < 3; k++) {
            SR_GLOBAL(float, 0x189F0EEDCULL + 4*k) = nc_float_plain(-2000, 2000);
            SR_GLOBAL(float, 0x189F0EEE8ULL + 4*k) = n % 3 == k;
            WORD(0x189F0EEF4ULL + 4*k) = (int)nc_rand_below(100) - 50;
            int start = (int)nc_rand_below(10) - 5;
            WORD(0x189F0EF1CULL + 4*k) = start;
            WORD(0x189F0EF28ULL + 4*k) = start + (int)nc_rand_below(5) - 1;
            WORD(0x189F0EF54ULL + 4*k) = nc_rand_below(5);
        }
        WORD(0x189F0EF50) = n % 4;
        WORD(0x175EFB090) = nc_rand_below(5);
        WORD(0x16E486878) = 5;
        WORD(0x16E48987C) = nc_rand_below(6);
        WORD(0x1B4277C40) = nc_rand_below(6);
        for (int i = 0; i < 6; i++) {
            WORD(0x175FBB3E0ULL + 4*i) = nc_rand_below(8);
            for (int j = 0; j < 7; j++)
                WORD(0x175EFB0D8ULL + 96*i + 4*j) = nc_rand_below(j == 3 ? 4 : 10);
            for (int j = 0; j < 5; j++)
                WORD(0x16E489880ULL + 52*i + 4*j) = nc_rand_below(5);
            for (int j = 0; j < 3; j++)
                WORD(0x16E48687CULL + 12*i + 4*j) = (int)nc_rand_below(100) - 50;
            for (int j = 0; j < 4; j++)
                SR_GLOBAL(float, 0x1B4277C44ULL + 16*i + 4*j) = nc_float_plain(-3, 3);
        }
#ifdef NC_NATIVE
        ((void (*)(void))NC_ADDR(0x14008D800))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_14008D800(void);
        sub_14008D800();
#else
        render_editor_grid();
#endif
    }
    return 0;
}
