#include "menu_launch.h"
#include "menu.h"
#include "menu_screens.h"
#include "frame.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

extern int SDL_SetRelativeMouseMode(int);
extern unsigned SDL_GetRelativeMouseState(int *, int *);
extern unsigned SDL_GetTicks(void);
extern int64_t sub_140095B00(void);
extern int64_t sr_DrawMenuTextBox(unsigned char *, int64_t, unsigned, unsigned);
extern int64_t sub_140070200(unsigned char *, int64_t, unsigned);
extern int sub_140199037(char *, int);
typedef struct HostRecord {
    char *name;
    char **aliases;
    short type, length;
    char **addresses;
} HostRecord;
extern HostRecord *sub_140199031(char *);

#define page SR_GLOBAL(int, 0x183EBFAA4ULL)
#define requested_mode SR_GLOBAL(int, 0x151E461ACULL)
#define max_players SR_GLOBAL(int, 0x151E461A8ULL)
#define game_duration SR_GLOBAL(unsigned, 0x151E461B0ULL)
#define server_name (&SR_GLOBAL(char, 0x151E45B4CULL))
#define address_count SR_GLOBAL(int, 0x16B0A7EE4ULL)

static unsigned button(const char *label, unsigned key)
{
    if (key)
        menu_layout->next_shortcut = key;
    return menu_button((const unsigned char *)label);
}

static int64_t start_session(int practice)
{
    int dx, dy;
    SDL_SetRelativeMouseMode(1);
    unsigned buttons = SDL_GetRelativeMouseState(&dx, &dy);
    SR_GLOBAL(unsigned, 0x183F7C758ULL) = buttons;
    SR_GLOBAL(unsigned, 0x183F7C750ULL) = buttons & 1;
    SR_GLOBAL(unsigned, 0x183F7C754ULL) = (buttons >> 2) & 1;
    SR_GLOBAL(float, 0x183F7C6C0ULL) = 512;
    SR_GLOBAL(float, 0x183F7C6C4ULL) = 320;
    SR_GLOBAL(float, 0x183F7C6C8ULL) = (float)dx;
    SR_GLOBAL(float, 0x183F7C6CCULL) = (float)dy;
    game_type = practice ? 0 : requested_mode;
    strcpy(&SR_GLOBAL(char, 0x1AD04ADD4ULL), server_name);
    SR_GLOBAL(int, 0x1AD04B1F4ULL) = practice ? 1 : max_players;
    game_connected = 1;
    SR_GLOBAL(uint64_t, 0x151E4614CULL) = !practice;
    SR_GLOBAL(unsigned, 0x183EBFCE0ULL) = practice ? 25200 : game_duration*3600;
    if (practice) {
        const char *map = getenv("SUBROSA_PRACTICE_MAP");
        if (map && *map)
            snprintf(&SR_GLOBAL(char, 0x183EBFAB0ULL), 64, "%s", map);
    } else {
        SR_GLOBAL(int, 0x183EBFCDCULL) = 3600;
        SR_GLOBAL(int, 0x183EBFD30ULL) = 1260;
        SR_GLOBAL(int, 0x183EBFCC8ULL) = 0;
    }
    return sub_140095B00();
}

static void browse_servers(void)
{
    char host[512];
    game_connected = 0;
    memset(&SR_GLOBAL(char, 0x1A4D2DCE0ULL), 0, 0x2270864);
    SR_GLOBAL(int, 0x183EBFCC8ULL) = -1;
    SR_GLOBAL(unsigned, 0x16B15FF24ULL) = SDL_GetTicks();
    SR_GLOBAL(int, 0x16B15FF00ULL) = 0;
    SR_GLOBAL(int, 0x16B0A7EE0ULL) = address_count = 0;
    if (sub_140199037(host, sizeof host) != -1) {
        HostRecord *record = sub_140199031(host);
        if (record) {
            for (int i = 0; i < 16 && record->addresses[i]; ++i) {
                uint32_t ip;
                memcpy(&ip, record->addresses[i], 4);
                SR_GLOBAL(uint32_t, 0x16B097EE0ULL+8*i) = __builtin_bswap32(ip) | 255;
                SR_GLOBAL(uint16_t, 0x16B097EE4ULL+8*i) = SR_GLOBAL(uint16_t, 0x18539D3F8ULL);
                ++address_count;
            }
            SR_GLOBAL(int, 0x16B0A7EE0ULL) = address_count;
        }
    }
    SR_GLOBAL(int, 0x16B15FF2CULL) = 0;
    SR_GLOBAL(int, 0x16B15FF30ULL) = -1;
    SR_GLOBAL(int, 0x16B15FF38ULL) = 0;
    SR_GLOBAL(int, 0x16B15FF28ULL) = 0;
    page = 1;
}

/* 0x1400FE1B0 */
void menu_main(MenuAutostart start, MenuMode mode, MenuStage stage)
{
    menu_layout->x = 352;
    menu_layout->y = 336;
    menu_layout->width = 320;
    menu_layout->height = 32;
    if (button("Practice", 7) || (start && start("practice"))) {
        if (stage)
            stage("Practice selected: start local game setup");
        start_session(1);
    }
    if (button("Start Game", 22) || (mode && mode()))
        page = 4;
    if (button("Join Game", 13))
        browse_servers();
    if (button("Options", 18))
        page = 3;
    if (button("Credits", 0))
        page = 6;
    if (button("Exit", 41))
        SR_GLOBAL(int, 0x183EBFAA8ULL) = 2;
    menu_layout->x = 16;
    menu_layout->y = 464;
    menu_push_size(192, 24);
    if (button("Character", 6))
        page = 5;
    menu_pop_size();
}

/* 0x1400FCFF0 */
int64_t menu_host(MenuAutostart start, MenuMode mode)
{
    menu_back();
    menu_layout->width = 192;
    menu_layout->height = 24;
    menu_layout->y += 32;
    memcpy(&menu_layout->unknown_11c, &menu_layout->x, 8);
    menu_layout->row_height = 0;
    menu_layout->vertical = 0;
    menu_selectable((const unsigned char *)"World Mode", &requested_mode, 4);
    menu_selectable((const unsigned char *)"Round Mode", &requested_mode, 3);
    menu_selectable((const unsigned char *)"Eliminator Mode", &requested_mode, 5);
    if (!menu_layout->vertical) {
        memcpy(&menu_layout->x, &menu_layout->unknown_11c, 8);
        menu_layout->y += menu_layout->row_height;
        if (menu_grid_enabled) {
            ++menu_grid_row;
            menu_grid_column = 0;
        }
    }
    menu_layout->vertical = 1;
    menu_layout->y += 16;
    sr_DrawMenuTextBox((unsigned char *)"Max Players", (int64_t)&max_players, 1, 32);
    unsigned *duration = requested_mode == 3 ? &SR_GLOBAL(unsigned, 0x183F7A5ACULL)
        : requested_mode == 7 ? &SR_GLOBAL(unsigned, 0x183F7A600ULL) : &game_duration;
    sr_DrawMenuTextBox((unsigned char *)"Round Length", (int64_t)duration, 1, 30);
    sub_140070200((unsigned char *)"Server Name", (int64_t)server_name, 24);
    menu_layout->y += 32;
    unsigned hit = button("Start", 22);
    if (mode && mode() && start && start(mode() == 3 ? "round" : "world")) {
        requested_mode = mode(); if(getenv("SR_CRYPTIC")) max_players=1;
        hit = 1;
    }
    return hit ? start_session(0) : 0;
}
