#include "team_colors.h"
#include "menu_servers.h"
#include <string.h>
#include "frame.h"
#include "menu_screens.h"
#include "menu.h"
#include "gl.h"
#include "renderer.h"
#include "text.h"
#include <stdio.h>

extern int dword_1402B231C, dword_1402B23DC;
extern char (*off_1402B2810)[7];
extern int64_t sub_1400707C0(unsigned char *, float, float, float, unsigned, unsigned,
                             unsigned *, int64_t, unsigned, unsigned);
extern void sub_140117820(unsigned player);

#define steam_ready SR_GLOBAL(unsigned, 0x1829F8BC0ULL)
#define auth_state SR_GLOBAL(unsigned, 0x16B165F40ULL)
#define steam_ticket SR_GLOBAL(unsigned, 0x1829F8FD8ULL)
#define auth_number SR_GLOBAL(unsigned, 0x1603612F0ULL)
#define connection_state SR_GLOBAL(unsigned, 0x16B15FF3CULL)
#define connection_message (&SR_GLOBAL(char, 0x16B160340ULL))
#define main_page SR_GLOBAL(unsigned, 0x183EBFAA4ULL)
#define mute_page SR_GLOBAL(unsigned, 0x183EBFCBCULL)
#define mute_selection SR_GLOBAL(unsigned, 0x18329C400ULL)
#define mute_count SR_GLOBAL(unsigned, 0x18329C404ULL)
#define mute_players (&SR_GLOBAL(int, 0x18329C408ULL))
#define muted (&SR_GLOBAL(int, 0x183F7AEF4ULL))
#define player_field(type, address, player) SR_GLOBAL(type, (address) + 14388LL*(player))

static void caption(const char *s, float x, float y, float size, int flags)
{
    text_draw(s, x, y, size, flags, 1, 1, 1, 1, NULL);
}

static void format_id(char *buf, unsigned number)
{
    snprintf(buf, 32, "%03d-%04d", (int)(number/10000), (int)(number%10000));
}

/* 0x14006BDC0 */
void menu_auth_status(void)
{
    const char *message;
    char buf[32];
    switch (auth_state) {
    case 0:
        message = !steam_ready ? "Steam Init Failed" : steam_ticket ? "Steam Auth..." : "Steam Ticket...";
        break;
    case 1: message = "CS Auth..."; break;
    case 2: format_id(buf, auth_number); message = buf; break;
    default: return;
    }
    caption(message, 16, 560, 12, 0);
}

/* 0x1400FCB50 */
void menu_connecting(void)
{
    if (connection_state == 1 || connection_state == 2)
        caption("Connecting", 512, 160, 20, 1);
    if (connection_state == 4)
        caption(connection_message, 512, 160, 20, 1);
}

/* 0x1400FCC30 */
unsigned menu_back(void)
{
    menu_layout->width = 160;
    menu_layout->height = 20;
    menu_layout->next_shortcut = 41;
    unsigned hit = menu_button((const unsigned char *)"Back");
    if (hit)
        main_page = 0;
    return hit;
}

/* 0x1400FCC90 */
void menu_credits(void)
{
    static const struct { const char *text; int y; float brightness; } lines[] = {
        {"Design//Programming", 64, .75f}, {"Alex Austin", 96, 1},
        {"Art", 144, .75f}, {"Sofia da Silva", 176, 1},
        {"Design//Art", 224, .75f}, {"Brendon Chung", 256, 1}, {"Luke Hetherington", 272, 1},
        {"Production", 320, .75f}, {"Justin Woodward", 352, 1},
        {"Community Manager", 400, .75f}, {"W1nters", 432, 1}
    };
    for (unsigned i = 0; i < sizeof lines/sizeof *lines; ++i) {
        float c = lines[i].brightness;
        text_draw(lines[i].text, 16, lines[i].y, 16, 0, c, c, c, 1, NULL);
    }
}

/* 0x1400FDD80 */
void menu_server_headings(void)
{
    caption("Name", 4, 32, 20, 0);
    caption("Ping", 480, 32, 20, 2);
    caption("Players", 560, 32, 20, 2);
    caption("Game Type", 672, 32, 20, 2);
    caption("Version", 784, 32, 20, 2);
    caption("Password", 878, 32, 20, 2);
    text_draw("/i", 4, 400, 12, 0, 1, 1, 1, 1, (uint64_t[]){SR_GLOBAL(unsigned, 0x16B0A7EE4ULL)});
    text_draw("/i", 4, 412, 12, 0, 1, 1, 1, 1, (uint64_t[]){SR_GLOBAL(unsigned, 0x16B15FF2CULL)});
}

/* 0x1400FE5D0. Both version arguments occupy stack slots after alpha. */
void menu_version(void)
{
    caption("Sub Rosa", 512, 160, 16, 1);
    text_draw("ALPHA /i/c", 512, 176, 16, 1, 1, 1, 1, 1,
              (uint64_t[]){dword_1402B231C, dword_1402B23DC + 'a'});
    caption(*off_1402B2810, 512, 192, 14, 65);
    if (steam_ready)
        caption("Steam", 16, 548, 12, 0);
}

/* 0x1400FE760 */
void menu_mute_list(void)
{
    menu_layout->x = menu_layout->y = 16;
    menu_layout->width = 192;
    menu_layout->height = 28;
    menu_layout->next_shortcut = 41;
    if (menu_button((const unsigned char *)"Back"))
        mute_page = 0;
    menu_layout->next_attachment = (uintptr_t)menu_mute_row;
    menu_layout->next_unknown_108 = menu_layout->next_unknown_10c = 0;
    menu_layout->x = menu_layout->width = 192;
    menu_layout->y = 64;
    menu_layout->height = 28;
    if (sub_1400707C0((unsigned char *)"mutelist", 640, 384, 160, 0x42400000, 0,
                      &mute_selection, 0, 0, mute_count)
        && (int)mute_selection >= 0 && (int)mute_selection < (int)mute_count)
        sub_140117820(mute_players[mute_selection]);
}

/* 0x1400FE870 */
void menu_mute_row(unsigned id, int row, float x, float y, float width, float height, unsigned flags)
{
    (void)id;
    char buf[32];
    float shade = flags & 1 ? .5f : .25f;
    renderer_draw_flat_rect(x, y, width, height, 0, .75f, .75f, .75f, 1);
    renderer_draw_flat_rect(x+2, y+2, width-4, height-4, 0, shade, shade, shade, 1);
    int player = mute_players[row];
    float center = width*.5f + x;
    int large = player_field(int, 0x151620CA4ULL, player) && !muted[player];
    caption(&player_field(char, 0x151620C64ULL, player), center, y+2, large ? 16 : 12, 1);
    format_id(buf, player_field(unsigned, 0x151620C90ULL, mute_players[row]));
    caption(buf, center, y+18, 12, 1);
    if (muted[mute_players[row]])
        caption("MUTED", center, y+30, 16, 1);
}


/* 0x1400CFC80. The first callback argument selects the server record. */
void menu_server_row(int index, unsigned row, float x, float y, float width, float height, unsigned flags)
{
    (void)row;
    float edge = flags & 8 ? .25f : .625f;
    float fill = (flags & 9) == 1 ? .5f : 0;
    renderer_draw_flat_rect(x, y, width, height, 0, edge, edge, edge, 1);
    renderer_draw_flat_rect(x+2, y+2, width-4, height-4, 0, fill, fill, fill, 1);
    ServerRow *server = &SR_GLOBAL(ServerRow, 0x16B0A7F00ULL + 92LL*index);
    float middle = height*.5f+y;
    caption(server->name, x+4, middle, 16, 68);
    text_draw("/i", 480, middle, 16, 6, 1, 1, 1, 1, (uint64_t[]){server->ping});
    text_draw("/i///i", 560, middle, 16, 6, 1, 1, 1, 1, (uint64_t[]){server->players,server->capacity});
    const char *mode = NULL;
    switch (server->mode) {
    case 3: mode = "Round"; break;
    case 4: mode = "World"; break;
    case 5: mode = "Eliminator"; break;
    case 7: mode = "Versus"; break;
    }
    if (mode)
        caption(mode, 672, middle, 16, 6);
    text_draw("Alpha /i/c", 784, middle, 16, 6, 1, 1, 1, 1,
              (uint64_t[]){server->major,server->minor+'a'});
    if (server->password)
        caption("Yes", 878, middle, 16, 6);
}

static void select_option(const char *label, int *field, unsigned value)
{
    menu_selectable((const unsigned char *)label, field, value);
}

/* 0x1400FB870 */
uint64_t menu_appearance(void)
{
    int *appearance = &SR_GLOBAL(int, 0x151E461E8ULL);
    menu_push_size(192, 24);
    menu_layout->next_shortcut = 41;
    if (menu_button((const unsigned char *)"Back"))
        main_page = 0;
    menu_layout->x = 32;
    menu_layout->y += 64;
    select_option("Female", appearance, 0);
    select_option("Male", appearance, 1);
    menu_slider((const unsigned char *)"Head", appearance+1, 0, 4, 1);
    menu_slider((const unsigned char *)"Eyes", appearance+5, 0, 7, 1);
    menu_slider((const unsigned char *)"Hair", appearance+4, 0, 8, 1);
    menu_slider((const unsigned char *)"Hair Color", appearance+3, 0, 11, 1);
    menu_slider((const unsigned char *)"Skin", appearance+2, 0, 5, 1);
    return menu_pop_size();
}

static int *start_actions(int player)
{
    menu_layout->x = 4;
    menu_layout->y = 128;
    menu_push_size(252, 32);
    return &player_field(int, 0x151620DD0ULL, player);
}

static uint64_t end_actions(int *back)
{
    menu_layout->y += 32;
    if (back)
        select_option("Back", back, 16);
    else
        select_option("Done", &SR_GLOBAL(int, 0x18329CC24ULL), 0);
    return menu_pop_size();
}

/* 0x140119050. The labels also feed the widget ID hash. */
uint64_t menu_bank(int player)
{
    static const char *labels[] = {
        "Withdrawl $5", "Withdrawl $10", "Withdrawl $20",
        "Withdrawl $50", "Withdrawl $100", "Withdrawl $1000"
    };
    int *action = start_actions(player);
    select_option("Deposit", action, 7);
    for (int i = 0; i < 6; i++)
        select_option(labels[i], action, i+1);
    return end_actions(player_field(int, 0x151620DC4ULL, player) == 12 ? action : NULL);
}

/* 0x14011AA20 */
uint64_t menu_trade(int player)
{
    int *action = start_actions(player);
    select_option("Buy", action, 1);
    select_option("Sell", action, 2);
    return end_actions(NULL);
}

/* 0x14011AB60 */
void menu_car_sale(int player)
{
    if (player == -1)
        return;
    int location = player_field(int, 0x151620DC8ULL, player);
    if (location == -1)
        return;
    int *action = start_actions(player);
    int *kind = &SR_GLOBAL(int, 0x1760C5638ULL + 56076LL*location);
    if (*kind == 3)
        select_option("Sell Car", action, 1);
    end_actions(*kind == 3 ? action : NULL);
}

static void editor_number(const char *label, float y, unsigned value)
{
    text_draw(label, 4, y, 16, 0, 1, 1, 1, 1, (uint64_t[]){value});
}

/* 0x140084950 */
void menu_editor_legend(void)
{
    switch (SR_GLOBAL(int, 0x189F0EEA4ULL)) {
    case 0: {
        int building = SR_GLOBAL(int, 0x189F0EF4CULL);
        int selection = SR_GLOBAL(int, 0x189F0EF44ULL);
        caption("Place Building", 512, 4, 24, 1);
        caption(&SR_GLOBAL(char, 0x175FBB3A0ULL + 88LL*building), 4, 400, 20, 0);
        if (selection != -1) {
            caption(&SR_GLOBAL(char, 0x175EFB098ULL + 96LL*selection), 4, 440, 16, 0);
            editor_number("/i", 456, SR_GLOBAL(unsigned, 0x175EFB094ULL + 96LL*selection));
        }
        break;
    }
    case 1:
        caption("Select Area", 512, 4, 24, 1);
        editor_number("sectors:/i", 400, SR_GLOBAL(unsigned, 0x1726DA088ULL));
        editor_number("type:/i", 420, SR_GLOBAL(unsigned, 0x189F0EF60ULL));
        editor_number("x:/i", 256, SR_GLOBAL(unsigned, 0x189F0EF10ULL));
        editor_number("y:/i", 272, SR_GLOBAL(unsigned, 0x189F0EF14ULL));
        editor_number("z:/i", 288, SR_GLOBAL(unsigned, 0x189F0EF18ULL));
        break;
    case 2:
        caption("Street", 512, 4, 24, 1);
        editor_number("intersectionnum:/i", 400, SR_GLOBAL(unsigned, 0x189F0EF54ULL));
        editor_number("streetnum:/i", 420, SR_GLOBAL(unsigned, 0x189F0EF5CULL));
        break;
    case 3:
        caption("Mission", 512, 4, 24, 1);
        editor_number("numofguards:/i", 400, SR_GLOBAL(unsigned, 0x1B4277C40ULL));
        break;
    }
}

/* 0x140088F80. The native SIMD reduction truncates the received percentage first. */
void menu_network_stats(void)
{
    caption("Ping:", 0, 300, 16, 0);
    text_draw("/i", 112, 300, 16, 2, 1, 1, 1, 1, (uint64_t[]){SR_GLOBAL(unsigned, 0x1A6F9E138ULL)});
    unsigned received = 0;
    const unsigned *history = &SR_GLOBAL(unsigned, 0x1A6F9E144ULL);
    for (int i = 0; i < 256; ++i)
        received += history[i] != 0;
    caption("Packetloss:", 0, 316, 16, 0);
    text_draw("/i%", 112, 316, 16, 2, 1, 1, 1, 1, (uint64_t[]){100-received*100/256});
}

extern char *off_1402B2890[17];

/* 0x1400814D0 */
void menu_player_card(int player, int team)
{
    if (player == -1 || team == -1)
        return;
    char buf[32];
    text_draw(&player_field(char, 0x151620C64ULL, player), 520, 48, 16, 0, 0, 0, 0, 1, NULL);
    format_id(buf, player_field(unsigned, 0x151620C90ULL, player));
    text_draw(buf, 520, 64, 16, 0, 0, 0, 0, 1, NULL);
    text_draw("Corporate rating: /i", 520, 80, 16, 0, 0, 0, 0, 1,
              (uint64_t[]){player_field(unsigned, 0x151620CB8ULL, player)});
    if ((unsigned)team <= 5) {
        text_draw(off_1402B2890[team], 520, 112, 16, 0, 0, 0, 0, 1, NULL);
        text_draw("$/I", 520, 128, 16, 0, 0, 0, 0, 1,
                  (uint64_t[]){player_field(unsigned, 0x151620CB0ULL, player)});
        text_draw("Budget: $/I", 680, 128, 16, 0, 0, 0, 0, 1,
                  (uint64_t[]){player_field(unsigned, 0x151620CB4ULL, player)});
    }
}

static void spectator_name(int player, float x, float y, int flags, int fallback)
{
    unsigned team = player_field(unsigned, 0x151620CE4ULL, player);
    const float *rgb = team_colors[team < 8 ? team : fallback];
    text_draw(&player_field(char, 0x151620C64ULL, player), x, y, 20, flags,
              rgb[0], rgb[1], rgb[2], 1, NULL);
}

/* 0x140088C00 */
void menu_spectator(void)
{
    caption("Spectating", 512, 512, 16, 33);
    int target = SR_GLOBAL(int, 0x183F79DE4ULL);
    if (target != -1) {
        int player = SR_GLOBAL(int, 0x18329E310ULL + 28664LL*target);
        if (player != -1)
            spectator_name(player, 512, 528, 33, 2);
    }
    caption("Press Space to switch player", 512, 548, 16, 33);
    caption("Press 1 for freecam", 512, 564, 16, 33);
    float y = 64;
    for (int i = 0; i < 256; ++i) {
        if (!player_field(int, 0x151620C60ULL, i) || player_field(int, 0x151623978ULL, i)
            || player_field(int, 0x151620CFCULL, i) != -1)
            continue;
        spectator_name(i, 772, y, 96, 6);
        int icon = muted[i] ? 2 : !!player_field(int, 0x151620CA4ULL, i);
        renderer_draw_atlas_sprite(0, SR_GLOBAL(int, 0x192E8F444ULL + 4*icon),
                                   752, y, 20, 20, 0, 1, 1, 1, 1);
        y += 20;
    }
}

/* 0x140081B60. A line list duplicates every interior point. */
void menu_waveform(int index)
{
    int dim = SR_GLOBAL(int, 0x187BDE860ULL + 131604LL*index);
    if (dim && main_page != 3)
        return;
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    renderer_batch->primitive = 2;
    renderer_batch->vertex_count = 0;
    renderer_batch->floats_per_vertex = 9;
    for (int c = 0; c < 3; c++)
        renderer_batch->color[c] = dim ? .5f : 1;
    renderer_batch->color[3] = 1;
    float x = main_page == 3 ? 768 : 16;
    float y = main_page == 3 ? 288 : 64;
    const int16_t *samples = &SR_GLOBAL(int16_t, 0x189BFFC60ULL);
    for (int i = 0; i < 239; i++) {
        renderer_batch_vertex3f(x+i, y+samples[8*i]/256.f, 0);
        renderer_batch_vertex3f(x+i+1, y+samples[8*(i+1)]/256.f, 0);
    }
    renderer_batch_flush();
}

extern void sub_1401F8694(void) __attribute__((noreturn));

/* 0x14008BE70 */
float menu_multiline(const char *s, float x, float y, float size)
{
    char *line = &SR_GLOBAL(char, 0x144AFA1A0ULL);
    float height = 0;
    for (int offset = 0; offset < 1024 && s[offset]; ) {
        int n = 0;
        while (n < 1024 && s[offset+n] && s[offset+n] != '\n') {
            line[n] = s[offset+n];
            n++;
        }
        if (n == 1024)
            sub_1401F8694();
        line[n] = 0;
        offset += n;
        if (s[offset] == '\n')
            ++offset;
        text_draw(line, x, y, size, 64, 0, 0, 0, 1, NULL);
        height += size;
        y += size;
    }
    return height;
}

/* 0x14011ACC0 */
uint64_t menu_team_choices(int player)
{
    static const char *labels[] = {"Join Goldmen", "Join Monsota", "Join OXS"};
    int *action = &player_field(int, 0x151620DD0ULL, player);
    int *team = &player_field(int, 0x151620CE4ULL, player);
    if (game_type != 2 && game_type != 5) {
        memcpy(&menu_layout->unknown_11c, &menu_layout->x, 8);
        menu_layout->row_height = 0;
        menu_layout->vertical = 0;
        menu_push_size(248, 32);
        menu_layout->x = 4;
        menu_layout->y = 96;
        for (int i = 0; i < 3; ++i) {
            if (*team != 17 || (i == 2 && game_type == 7))
                continue;
            menu_layout->next_shortcut = 30+i;
            select_option(labels[i], action, i+1);
        }
        if (*team != 17) {
            menu_layout->x = 748;
            menu_layout->next_shortcut = 33;
            select_option("Observer", action, 4);
        }
        menu_pop_size();
        if (!menu_layout->vertical && menu_grid_enabled) {
            ++menu_grid_row;
            menu_grid_column = 0;
        }
        menu_layout->vertical = 1;
    }
    menu_layout->x = 828;
    menu_layout->y = 32;
    menu_push_size(192, 32);
    menu_layout->next_shortcut = 21;
    select_option("Ready", action, 5);
    return menu_pop_size();
}

typedef struct MenuAction {
    unsigned code;
    char label[64];
    int price;
} MenuAction;
_Static_assert(sizeof(MenuAction) == 72, "action stride");

/* 0x140119F70 */
void menu_world_actions(int player)
{
    int *count = &player_field(int, 0x151622774ULL, player);
    MenuAction *actions = &player_field(MenuAction, 0x151622778ULL, player);
    int *selection = &player_field(int, 0x151620DD0ULL, player);
    menu_layout->x = 16;
    menu_layout->y = 64;
    memcpy(&menu_layout->unknown_11c, &menu_layout->x, 8);
    menu_layout->row_height = 0;
    menu_layout->vertical = 0;
    menu_push_size(160, 24);
    for (int i = 0; i < *count; ++i)
        if (actions[i].code & 0x1000000)
            select_option(actions[i].label, selection, actions[i].code);
    menu_pop_size();
    if (!menu_layout->vertical && menu_grid_enabled) {
        ++menu_grid_row;
        menu_grid_column = 0;
    }
    menu_layout->vertical = 1;
    menu_layout->x = 16;
    menu_layout->y = 128;
    menu_push_size(252, 36);
    int rows = 0;
    for (int i = 0; i < *count; ++i) {
        unsigned code = actions[i].code;
        if (code & 0x1000000)
            continue;
        if (code & 0x100)
            menu_layout->next_disabled = 1;
        select_option(actions[i].label, selection, code);
        if (++rows % 8 == 0) {
            menu_layout->y = 128;
            menu_layout->x += 284;
        }
    }
    menu_layout->x = 16;
    menu_layout->y = 480;
    select_option("Done", &SR_GLOBAL(int, 0x18329CC24ULL), 0);
    menu_pop_size();
}


/* 0x140118B70 */
void menu_player_actions(int player)
{
    extern float cryptic[180]; if(cryptic[0])return;
    unsigned *kind = &player_field(unsigned, 0x151620DC4ULL, player);
    int *active = &SR_GLOBAL(int, 0x18329CC24ULL);
    if (*kind == 1 || *kind == 2)
        *active = 1;
    if (!*kind)
        *active = 0;
    if (!*active)
        return;
    if (*kind == 1) {
        int *result = &player_field(int, 0x151620DD0ULL, player);
        int *delay = &player_field(int, 0x151620CF8ULL, player);
        menu_push_size(240, 32);
        menu_layout->x = 392;
        menu_layout->y = 304;
        if (player_field(unsigned, 0x151620CE4ULL, player) <= 5) {
            if (*delay > 0)
                menu_layout->next_disabled = 1;
            if (menu_button((const unsigned char *)"Respawn at Base"))
                *result = 2;
        }
        menu_layout->next_shortcut = 30;
        if (*delay > 0)
            menu_layout->next_disabled = 1;
        if (menu_button((const unsigned char *)"Enter City"))
            *result = 1;
        menu_pop_size();
    }
    switch (*kind) {
    case 2: menu_team_choices(player); break;
    case 9: menu_trade(player); break;
    case 10: menu_shop(player); break;
    case 11: menu_car_sale(player); break;
    case 12: case 13: menu_bank(player); break;
    default:
        if (*kind >= 14 && *kind <= 26) {
            if (game_type == 4)
                menu_world_actions(player);
            else
                menu_catalog(player);
        }
    }
}

static void price_label(int price)
{
    char label[32];
    snprintf(label, sizeof label, "$%d", price);
    menu_label_at((const unsigned char *)label, menu_layout->width + menu_layout->x - 2,
                  menu_layout->height + menu_layout->y - 2, 12, 10);
}

typedef struct CatalogEntry {
    int page;
    const char *name;
    unsigned code;
    uint64_t price;
} CatalogEntry;

static const CatalogEntry catalog[] = {
    {14, "9mm", 0, 0x182A8BB74ULL},
    {14, "MP5", 1, 0x182A86C34ULL},
    {14, "AK-47", 2, 0x182A7F554ULL},
    {14, "M-16", 3, 0x182A81CF4ULL},
    {14, "Uzi", 4, 0x182A893D4ULL},
    {15, "9mm Magazine", 0, 0x182A8CF44ULL},
    {15, "MP5 Magazine", 1, 0x182A88004ULL},
    {15, "AK-47 Magazine", 2, 0x182A80924ULL},
    {15, "M-16 Magazine", 3, 0x182A830C4ULL},
    {15, "Uzi Magazine", 4, 0x182A8A7A4ULL},
    {16, "Bandage", 0, 0x182A8F6E4ULL},
    {16, "Briefcase", 7, 0x182A90AB4ULL},
    {16, "Grenade", 6, 0x182A8E314ULL},
};

/* 0x140119220 */
void menu_catalog(int player)
{
    static const char *tabs[] = {"Weapons", "Ammo", "Equipment", "Vehicles", "Stocks", "Manager"};
    static const char *shares[] = {
        "Buy 1 Share", "Buy 10 Shares", "Buy 100 Shares", "Buy 1000 Shares",
        "Sell 1 Share", "Sell 10 Shares", "Sell 100 Shares", "Sell 1000 Shares"
    };
    int *action = &player_field(int, 0x151620DD0ULL, player);
    int *kind = &player_field(int, 0x151620DC4ULL, player);
    int *count = &player_field(int, 0x151622774ULL, player);
    MenuAction *rows = &player_field(MenuAction, 0x151622778ULL, player);
    menu_layout->x = 4;
    menu_layout->y = 64;
    menu_push_size(160, 24);
    memcpy(&menu_layout->unknown_11c, &menu_layout->x, 8);
    menu_layout->row_height = 0;
    menu_layout->vertical = 0;
    for (int i = 0; i < 6; ++i) {
        if ((i == 3 || i == 4) && game_type == 7)
            continue;
        if (i == 5 && !player_field(int, 0x151620CF0ULL, player))
            continue;
        select_option(tabs[i], action, 128+i);
    }
    if (!menu_layout->vertical && menu_grid_enabled) {
        ++menu_grid_row;
        menu_grid_column = 0;
    }
    menu_layout->vertical = 1;
    menu_pop_size();
    menu_layout->x = 32;
    menu_layout->y = 128;
    menu_push_size(252, 40);
    for (unsigned i = 0; i < sizeof catalog / sizeof *catalog; ++i) {
        const CatalogEntry *entry = catalog+i;
        if (entry->page == *kind) {
            price_label(SR_GLOBAL(int, entry->price));
            select_option(entry->name, action, entry->code);
        }
    }
    if (*kind == 17) {
        for (int i = 0; i < *count; ++i) {
            menu_layout->x = i < 4 ? 32 : 512;
            menu_layout->y = 128+44*(i < 4 ? i : i-4);
            price_label(rows[i].price);
            if (rows[i].price > player_field(int, 0x151620CACULL, player))
                menu_layout->next_disabled = 1;
            select_option(rows[i].label, action, rows[i].code);
        }
    }
    if (*kind == 18) {
        for (int i = 0; i < 8; ++i) {
            if (i == 4) {
                menu_layout->x = 512;
                menu_layout->y = 128;
            }
            select_option(shares[i], action, i);
        }
    }
    if (*kind == 19) {
        menu_push_size(252, 22);
        for (int i = 0; i < *count; ++i) {
            if (i == 10) {
                menu_layout->x = 512;
                menu_layout->y = 128;
            }
            select_option(rows[i].label, action, rows[i].code);
        }
        menu_pop_size();
    }
    menu_pop_size();
    menu_layout->x = 32;
    menu_layout->y = 440;
    menu_push_size(252, 40);
    select_option("Done", &SR_GLOBAL(int, 0x18329CC24ULL), 0);
    menu_pop_size();
}

/* 0x14011A330 */
void menu_shop(int player)
{
    static const char *colors[] = {"Black","Red","Blue","Silver","White","Gold"};
    static const char *clothing[] = {"Blue Suit","Red Suit","White Suit","Necklace","Cash Necklace"};
    static const int equipped[] = {3,8,7,1,2};
    if (player == -1)
        return;
    int location = player_field(int, 0x151620DC8ULL, player);
    if (location == -1)
        return;
    int *kind = &SR_GLOBAL(int, 0x1760C5638ULL + 56076LL*location);
    int *count = &SR_GLOBAL(int, 0x1760D202CULL + 56076LL*location);
    int *action = &player_field(int, 0x151620DD0ULL, player);
    menu_layout->x = 4;
    menu_layout->y = 64;
    menu_push_size(252, 28);
    char label[512] = "";
    for (int i = 0; i < *count; ++i) {
        int *row = count + 1 + 3*i;
        const char *name = label;
        switch (*kind) {
        case 3:
            snprintf(label, sizeof label, "%s %s", (unsigned)row[2] < 6 ? colors[row[2]] : "",
                     &SR_GLOBAL(char, 0x192E9A694ULL + 99776LL*row[0]));
            break;
        case 5:
            if (i < 5)
                strcpy(label, clothing[i]);
            break;
        case 8: name = &SR_GLOBAL(char, 0x182A7E1B0ULL + 5072LL*row[0]); break;
        case 9: name = "Burger"; break;
        default: continue;
        }
        price_label(row[1]);
        if (player_field(int, 0x151620CACULL, player) < row[1])
            menu_layout->next_disabled = 1;
        if (*kind == 5 && i < 5) {
            int worn = i < 3 ? player_field(int, 0x151624424ULL, player)
                             : player_field(int, 0x151624434ULL, player);
            if (worn == equipped[i])
                menu_layout->next_disabled = 1;
        }
        select_option(name, action, i+1);
    }
    menu_layout->y += 28;
    if (*kind == 3)
        select_option("Back", action, 16);
    else
        select_option("Done", &SR_GLOBAL(int, 0x18329CC24ULL), 0);
    menu_pop_size();
}
