// NC_WRAPPERS: 140089430 14008A110 14008B050
/* Compare the final corporation headings, winner banners, and player rows.
   Use the shipped team palette and exercise all three screens in sequence. */
#include "menu_capture.h"
#include "scoreboard.h"

#ifdef NC_NATIVE
#define STANDINGS() ((void (*)(void))NC_ADDR(0x140089430))()
#define STOCKS() ((void (*)(void))NC_ADDR(0x14008A110))()
#define TOTALS() ((void (*)(void))NC_ADDR(0x14008B050))()
#else
char *off_1402B2890[17], *off_1402B2920[8];
void sub_140117820(unsigned player) { (void)player; }
#ifdef NC_CLIENT_WRAPPERS
extern void sub_140089430(void);
extern int64_t sub_14008A110(void), sub_14008B050(void);
#define STANDINGS() sub_140089430()
#define STOCKS() sub_14008A110()
#define TOTALS() sub_14008B050()
#else
#define STANDINGS() scoreboard_standings()
#define STOCKS() scoreboard_stocks()
#define TOTALS() scoreboard_totals()
#endif
#endif

static void icon(int atlas, int entry, float x, float y, float w, float h, int flags,
                 float r, float g, float b, float a)
{
    nc_line("icon %d %d",atlas,entry);
    record_rect(x,y,w,h,flags,r,g,b,a);
}

int main(void)
{
    capture_menu();
    REPLACE(0x14006D300,renderer_draw_atlas_sprite,icon);
#ifdef NC_NATIVE
    nc_redirect(0x140158AB0,sprintf);
#else
    memcpy(off_1402B2890,&SR_GLOBAL(char,0x1402B2890ULL),sizeof off_1402B2890);
    memcpy(off_1402B2920,&SR_GLOBAL(char,0x1402B2920ULL),sizeof off_1402B2920);
#endif
    SR_GLOBAL(int32_t, 0x183EBFAACULL) = 3;   /* game_type = round */
    SR_GLOBAL(int32_t, 0x183EBFCCCULL) = 3;   /* game_state = round over */
    SR_GLOBAL(int32_t, 0x183EBFCB0ULL) = 1;
    SR_GLOBAL(int32_t, 0x183EBFCC4ULL) = 5;   /* the round's last phase */
    SR_GLOBAL(int32_t, 0x19021F0CCULL) = 30;
    SR_GLOBAL(int32_t, 0x19021F0E4ULL) = 10;
    SR_GLOBAL(int32_t, 0x19021F0FCULL) = 5;
    SR_GLOBAL(int32_t, 0x183F7AE14ULL) = 7;
    SR_GLOBAL(int32_t, 0x183F7AE18ULL) = 3;
    /* Players, so the row loops run. */
    for (int player = 0; player < 6; player++) {
        unsigned char *record = &SR_GLOBAL(unsigned char, 0x151620C64ULL) + (size_t)0x3834 * player;
        int32_t active = 1, linked = 0, team = player % 3, cash = 100 + 7 * player;
        int32_t total = 1000 + 11 * player, dim = player & 1;
        memcpy(record - 0x4, &active, 4);
        memcpy(record + 0x2D14, &linked, 4);   /* the scan takes linked == 0 */
        memcpy(record + 0x80, &team, 4);
        int32_t badge = 12345;
        memcpy(record + 0x2C, &badge, 4);
        memcpy(record + 0x48, &cash, 4);
        memcpy(record + 0x60, &total, 4);
        memcpy(record + 0x44, &dim, 4);
        for (int k = 0; k < 8; k++) record[k] = (unsigned char)('A' + player);
        record[8] = 0;
    }
    /* Each corporation's share divisor, so the money readout runs. */
    for (int team = 0; team < 3; team++) {
        int32_t divisor = 2;
        memcpy(&SR_GLOBAL(int32_t, 0x19021F0CCULL + 24ULL * team + 4), &divisor, 4);
    }
    nc_line("standings");
    STANDINGS();
    nc_line("stocks");
    STOCKS();
    nc_line("totals");
    TOTALS();
    return 0;
}
