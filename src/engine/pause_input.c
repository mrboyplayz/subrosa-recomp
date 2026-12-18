#include "pause_input.h"
#include "controller_poll.h"
#include "frame.h"
#include "menu.h"
#include "menu_screens.h"
#include <stdio.h>
#include <string.h>

extern int SDL_SetRelativeMouseMode(int);
extern unsigned SDL_GetRelativeMouseState(int *, int *);
extern void sub_140118B70(int);
extern void sub_140095FC0(int64_t, int64_t, int64_t);
extern int64_t sub_1401988C0(unsigned);
extern void sub_140198820(int64_t *, int64_t, unsigned, unsigned);
extern int64_t sub_140198A10(int64_t);
extern void sub_140198C10(int64_t);
extern int64_t sr_DrawMenuTextBox(unsigned char *, int64_t, unsigned, unsigned);
extern void sub_1400A1640(int, unsigned);
extern int64_t sub_1400A3970(int64_t, int64_t, double);
extern void sub_1400A3770(int);
extern int64_t sub_140105180(int, int64_t, double);
extern void sub_1400A21B0(int);
extern int64_t sub_1400A1D20(int);

#define word(a) SR_GLOBAL(int, a##ULL)
#define player_field(a,p) SR_GLOBAL(int, a##ULL + 14388LL*(p))
#define human_field(a,h) SR_GLOBAL(int, a##ULL + 28664LL*(h))
#define menu_active word(0x18329CC24)
#define pause_open word(0x183EBFAA8)
#define page word(0x183EBFCBC)
#define friend_count word(0x1829F8FDC)
#define friends (&SR_GLOBAL(Friend, 0x1829F8FE0ULL))
#define invited (&word(0x18329CED0))
#define selected_friend word(0x18329CC34)
#define admin_target word(0x1A8E3C9E0)
#define event_count word(0x18329CC4C)
#define events (&SR_GLOBAL(KeyEvent, 0x18329CC50ULL))
#define keys (&SR_GLOBAL(unsigned char, 0x183F7C960ULL))
#define previous (&SR_GLOBAL(unsigned char, 0x183F7C760ULL))

typedef struct { int64_t id; int status; char name[516]; } Friend;
typedef struct { int type, consumed, code, data, flags; } KeyEvent;

static int button(const char *label, int key)
{
    menu_layout->next_shortcut = key;
    return menu_button((const unsigned char *)label);
}

static void layout(float x, float y, float w, float h)
{
    menu_layout->x = x;
    menu_layout->y = y;
    menu_layout->width = w;
    menu_layout->height = h;
}

static int pause_buttons(int player)
{
    layout(392, 192, 240, 32);
    if (button("Return to Game", 41)) {
        pause_open = menu_active = 0;
        SDL_SetRelativeMouseMode(1);
        word(0x183EBFD5C) = 1;
        return 1;
    }
    if (game_connected && word(0x151E4614C) && word(0x1829F8BC0) && button("Invite", 12)) {
        friend_count = sub_1401988C0(4);
        for (int i = 0; i < friend_count; ++i)
            sub_140198820(&friends[i].id, (intptr_t)friends[i].name, i, 4);
        for (int i = 0; i < friend_count; ++i) {
            friends[i].status = sub_140198A10(friends[i].id);
            invited[i] = 0;
        }
        page = 1;
    }
    menu_layout->next_shortcut = 16;
    if (player != -1 && button("Mute Player", 16)) {
        word(0x18329C404) = 0;
        for (int i = 0; i < 256; ++i)
            if (i != player && player_field(0x151620C60,i) && !player_field(0x151623978,i))
                (&word(0x18329C408))[word(0x18329C404)++] = i;
        page = 3;
    }
    if (local_player != -1 && player_field(0x151620C94,local_player) && button("Admin", 4)) {
        admin_target = -1;
        page = 2;
    }
    if (button("Options", 18)) {
        word(0x183EBFAA4) = 3;
        menu_active = 1;
    }
    if (button("Exit Game", 8)) {
        sub_140095FC0(0, 0, 0);
        word(0x183EBFAA4) = 0;
    }
    return 0;
}

static void invite_list(void)
{
    int shown = 0;
    for (int i = 0; i < friend_count; ++i) {
        menu_layout->x = 128+192*(shown%4);
        menu_layout->y = 64+28*(shown/4);
        if (friends[i].status <= 0) continue;
        char label[544];
        snprintf(label, sizeof label, "%s%s", invited[i] ? "Invited " : "", friends[i].name);
        if (invited[i]) menu_layout->next_disabled = 1;
        menu_selectable((unsigned char *)label, &selected_friend, i);
        ++shown;
    }
    if (selected_friend != -1) {
        sub_140198C10(friends[selected_friend].id);
        invited[selected_friend] = 1;
        selected_friend = -1;
    }
}

static int *queue_action(int p, int type, int id, int value)
{
    int *tail = &player_field(0x151620E14,p);
    int *entry = &player_field(0x151620E28,p) + 21*(*tail);
    entry[0] = type;
    entry[1] = id;
    entry[2] = value;
    *tail = (*tail+1)&63;
    return entry;
}

static void admin_list(void)
{
    int *rows = &word(0x1A8E379E8);
    char label[128];
    if (admin_target == -1) {
        menu_layout->x = 128;
        menu_layout->y = 64;
        for (int i = 0; i < 256; ++i) {
            int *row = rows + 20*i;
            if (!row[-2]) continue;
            unsigned id = row[17];
            snprintf(label, sizeof label, "%s %03u-%04u", (char *)(row+1), id/10000, id%10000);
            menu_selectable((unsigned char *)label, &admin_target, i);
        }
        return;
    }
    int *target = rows + 20*admin_target;
    int selected[2] = {0};
    for (int i = 0; i < 2; ++i) {
        layout(32, 128+48*i, 192, 28);
        sr_DrawMenuTextBox((unsigned char *)(i ? "Rating" : "Time"),
                           (intptr_t)(&word(0x1A8E3C9E4)+i), 0, i ? 10000 : 100000000);
        menu_layout->x = 320;
        menu_layout->y = 128+48*i;
        snprintf(label, sizeof label, "%s %s", i ? "Set Rating" : "Ban", (char *)(target+1));
        menu_selectable((unsigned char *)label, &selected[i], 1);
    }
    for (int i = 0; i < 2; ++i) {
        if (selected[i] && local_player != -1) {
            page = 0;
            queue_action(local_player, 4+i, target[0], (&word(0x1A8E3C9E4))[i]);
        }
    }
}

static void read_mouse(void)
{
    int x, y;
    unsigned buttons = SDL_GetRelativeMouseState(&x, &y);
    word(0x183F7C758) = buttons;
    SR_GLOBAL(float, 0x183F7C6C0ULL) = 512;
    SR_GLOBAL(float, 0x183F7C6C4ULL) = 320;
    word(0x183F7C750) = buttons & 1;
    word(0x183F7C754) = (buttons >> 2) & 1;
    SR_GLOBAL(float, 0x183F7C6C8ULL) = x;
    SR_GLOBAL(float, 0x183F7C6CCULL) = y;
}

static void read_events(int p)
{
    int head = word(0x1B0032404), end = word(0x1B0032400);
    event_count = 0;
    while (head != end) {
        if (event_count < 32) {
            int *src = &word(0x1B0032408) + 5*head;
            events[event_count++] = (KeyEvent){src[0],src[4],src[1],src[2],src[3]};
        }
        head = (head+1)&1023;
    }
    word(0x1B0032404) = head;
    if (p != -1) {
        int h = player_field(0x151620CFC,p);
        if (h != -1 && human_field(0x18329E344,h) > 0 && human_field(0x1832A4DD8,h) > 0) {
            int item = human_field(0x1832A4DDC,h);
            if (item != -1 && SR_GLOBAL(int, 0x182BBB194ULL+7040LL*item) == 39)
                sub_1400A1640(p, item);
        }
    }
    memcpy(previous, keys, 323);
    for (int i = 0; i < event_count; ++i) {
        KeyEvent e = events[i];
        if (!e.consumed && e.code > 0 && e.code <= 255 && (unsigned)e.type <= 1)
            keys[e.code] = e.type == 0;
    }
    if (keys[41]) {
        keys[41] = 0;
        pause_open = menu_active = 1;
        word(0x183EBFD5C) = 0;
        SDL_SetRelativeMouseMode(0);
    }
}

static int tapped(int key)
{
    return keys[key] && !previous[key];
}

static void shortcuts(int p)
{
    if (!word(0x183E93540)) {
        if (tapped(40)) {
            SR_GLOBAL(char, 0x183E93550ULL) = 0;
            word(0x183E93540) = 1;
        }
        if (tapped(23) && ++word(0x183E93544) > 2) word(0x183E93544) = 0;
    }
    int action = player_field(0x151620DC4,p);
    int value = player_field(0x151620DD0,p);
    if (value >= 0) {
        int *entry = queue_action(p, 0, action, value);
        memcpy(entry+5, &player_field(0x151620DD4,p), 16);
        player_field(0x151620DD0,p) = -1;
        *(char *)&player_field(0x151620DD4,p) = 0;
        player_field(0x151622774,p) = 0;
    }
    if (tapped(43)) menu_active = !menu_active && action;
    if (tapped(6)) word(0x183F79DF0) ^= 1;
    if (tapped(16)) word(0x183F79DF4) ^= 1;
    int key = word(0x18329DEE0);
    word(0x18329CC3C) = word(0x18329CC38);
    word(0x18329CC40) = word(0x18329CC44) = 0;
    if (!keys[key]) word(0x18329CC38) = 0;
    if (!word(0x18329B180)) {
        word(0x18329CC44) = keys[word(0x18329DEE8)] != 0;
        if (tapped(key)) word(0x18329CC38) = 1;
        else if (!word(0x18329CC38)) word(0x18329CC40) = word(0x183F7C754) != 0;
    }
}

static void dispatch_input(int p, double context)
{
    int h = player_field(0x151620CFC,p);
    int *control = &player_field(0x151620DB8,p);
    *control = 0;
    if (h == -1 || human_field(0x18329E344,h) <= 0) {
        memset(&player_field(0x151620D00,p), 0, 16);
        player_field(0x151620D80,p) = 0;
        memset(&player_field(0x151620D98,p), 0, 8);
        if (!menu_active && ((game_type == 0 && game_connected) || game_type == 3 ||
            (unsigned)(game_type-5) <= 2 || (game_type == 4 && player_field(0x151620C94,p))))
            sub_140105180(1, game_type, context);
    } else {
        int vehicle = human_field(0x18329E330,h);
        *control = 1;
        if (vehicle != -1) {
            int kind = SR_GLOBAL(int, 0x15F2D9204ULL+20840LL*vehicle);
            *control = SR_GLOBAL(int, 0x192E9A688ULL+99776LL*kind) == 1 ||
                       human_field(0x18329E334,h) ? 2 : 3;
        }
    }
    switch (*control) {
    case 1: sub_1400A21B0(p); break;
    case 2: controller_vehicle_input(p); break;
    case 3: sub_1400A1D20(p); break;
    }
    control[1] = *control;
}

void pause_input(int player, double context)
{
    controller_poll();
    if (word(0x183EBFAA4) == 3) return;
    if (!pause_open && player != -1) sub_140118B70(player);
    if (pause_open == 1) {
        menu_active = 1;
        switch (page) {
        case 0:
            if (pause_buttons(player)) return;
            break;
        case 1:
        case 2: {
            int current = page;
            layout(16, 16, 240, 32);
            if (button("Back", 41)) page = 0;
            menu_layout->width = 192;
            menu_layout->height = 28;
            if (current == 1) invite_list();
            else admin_list();
            break;
        }
        case 3: menu_mute_list(); break;
        }
    }
    if (!menu_active) {
        memcpy(&word(0x183F7C620), &word(0x183F7C6C0), 156);
        read_mouse();
        if (word(0x18329CC28)) read_mouse();
    }
    word(0x18329CC28) = menu_active;
    read_events(player);
    if (replay_active) sub_1400A3970(0, 0, context);
    if (player != -1) {
        sub_1400A3770(player);
        shortcuts(player);
        dispatch_input(player, context);
    }
}
