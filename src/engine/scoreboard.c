#include "scoreboard.h"
#include "frame.h"
#include "gl.h"
#include "renderer.h"
#include "team_colors.h"
#include "text.h"
#include <stdio.h>

extern char *off_1402B2890[17], *off_1402B2920[8];
extern void sub_140117820(unsigned player);

#define field(addr, player) SR_GLOBAL(int, addr##ULL + 14388LL*(player))
#define name_of(player) ((char *)&field(0x151620C64, player))
#define current_price(team) SR_GLOBAL(int, 0x19021F0CCULL + 24LL*(team))
#define previous_price(team) SR_GLOBAL(int, 0x19021F0D0ULL + 24LL*(team))
#define bonus(team) SR_GLOBAL(int, 0x183EBFDB0ULL + 23492LL*(team))
#define total(team) SR_GLOBAL(int, 0x183F7AE14ULL + 4LL*(team))
#define count SR_GLOBAL(int, 0x192E8EC40ULL)
#define roster (&SR_GLOBAL(ScoreRow, 0x192E8EC44ULL))
#define pressed SR_GLOBAL(int, 0x183F7C750ULL)
#define was_pressed SR_GLOBAL(int, 0x192E8F450ULL)
#define mode SR_GLOBAL(int, 0x183EBFCC4ULL)

typedef struct { int player, value; } ScoreRow;
typedef enum { ELIMINATOR, STANDINGS, STOCKS, TOTALS } Board;
static const float white[] = {1,1,1};
static const float blue[] = {.75f,.75f,1};

static void draw(const char *s, float x, float y, float size, int flags,
                 const float *rgb, float scale, const uint64_t *args)
{
    text_draw(s, x, y, size, flags, rgb[0]*scale, rgb[1]*scale, rgb[2]*scale, 1, args);
}

static int visible(int p)
{
    return field(0x151620C60,p) && !field(0x151623978,p);
}

static void player_row(Board board, int p, float x, float y, const float *color)
{
    if (game_state != 2 && (board != ELIMINATOR || p != local_player)) {
        int *muted = &SR_GLOBAL(int, 0x183F7AEF4ULL+4*p);
        int icon = *muted ? 2 : !!field(0x151620CA4,p);
        renderer_draw_atlas_sprite(0, SR_GLOBAL(int, 0x192E8F444ULL+4*icon),
                                   x, y, 24, 24, 0, 1, 1, 1, 1);
        float mx = SR_GLOBAL(float, 0x183F7C6C0ULL);
        float my = SR_GLOBAL(float, 0x183F7C6C4ULL);
        if (p != local_player && pressed && !was_pressed &&
            mx >= x && mx < x+24 && my >= y && my < y+24) {
            if (board == STOCKS) sub_140117820(p);
            else *muted ^= 1;
        }
    }
    float scale = game_state == 1 && !field(0x151620CA8,p) ? .5f : 1;
    draw(name_of(p), x+24, y, 17.5f, 96, color, scale, NULL);
    unsigned id = field(0x151620C90,p);
    char number[32];
    snprintf(number, sizeof number, "%03u-%04u", id/10000, id%10000);
    draw(number, x+24, y+18, 10, 96, color, scale, NULL);
    if (board != ELIMINATOR)
        draw("$/I", x+240, y, 17.5f, 34, color, 1, (uint64_t[]){field(0x151620CC4,p)});
}

static void role_list(int role, float y, const char *one, const char *many)
{
    int n = SR_GLOBAL(int, 0x183F7A320ULL);
    draw(n == 1 ? one : many, 4, y, 20, 32, blue, 1, NULL);
    char names[1024] = {0};
    size_t used = 0;
    for (int i = 0; i < n; ++i) {
        int p = SR_GLOBAL(int, 0x183F7A324ULL + 36*i + 4*role);
        int len = snprintf(names+used, sizeof names-used, "%s%s", i ? ", " : "", name_of(p));
        if (len < 0 || (size_t)len >= sizeof names-used) break;
        used += len;
    }
    draw(names, 4, y+20, 20, 32, blue, 1, NULL);
}

void scoreboard_eliminator(void)
{
    if (game_state == 3) {
        const char *winner = bonus(0) > 0 ? "Humans Win!" :
            SR_GLOBAL(int, 0x183F7A320ULL) == 1 ? "Eliminator Wins!" : "Eliminators Wins!";
        float other = bonus(0) > 0 ? 1 : 0;
        text_draw(winner, 256, 64, 32, 32, 1, other, other, 1, NULL);
        role_list(1, 128, "The Eliminator", "The Eliminators");
        role_list(0, 188, "The Savior", "The Saviors");
        role_list(2, 248, "The Protector", "The Protectors");
    } else if (game_state == 1) {
        renderer_current_font = 2;
        draw("THE ELIMINATOR", 256, 16, 32, 32, blue, 1, NULL);
        draw("It is the present, the year 1985.", 4, 64, 20, 32, blue, 1, NULL);
        draw("A robot from the year 2019 has been sent back in time", 4, 84, 20, 32, blue, 1, NULL);
        draw("to eliminate the future resistance leader.  The future people", 4, 104, 20, 32, blue, 1, NULL);
        draw("also sent someone back to stop the robot.", 4, 124, 20, 32, blue, 1, NULL);
        draw("The Eliminator", 4, 164, 24, 32, blue, 1, NULL);
        draw("You must kill the future resistance leader.", 4, 188, 20, 32, blue, 1, NULL);
        draw("A red box will appear in the HUD showing their last known location.", 4, 208, 20, 32, blue, 1, NULL);
        draw("The Protector", 4, 248, 24, 32, blue, 1, NULL);
        draw("You must stop The Eliminator, the only way to destroy it is with grenades.", 4, 272, 20, 32, blue, 1, NULL);
        draw("Civilian//The Savior", 4, 312, 24, 32, blue, 1, NULL);
        draw("Your goal is to survive, one of you is the future savior of mankind.", 4, 336, 20, 32, blue, 1, NULL);
        count = 0;
        for (int p = 0; p < 256; ++p)
            if (visible(p)) roster[count++].player = p;
        draw("The Players", 776, 98, 17.5f, 96, white, 1, NULL);
        for (int i = 0; i < count; ++i)
            player_row(ELIMINATOR, roster[i].player, 752, 128+24*i, blue);
    }
    renderer_current_font = 0;
}

static int portfolio(int p, int team, Board board)
{
    int cash = field(0x151620CAC,p);
    if (team == -1 || (board != STANDINGS && team >= 6))
        return cash;
    return (int)((float)current_price(team)*.1f * field(0x151620CEC,p) + cash);
}

static void column(Board board, int team, float x, const float *rgb)
{
    count = 0;
    for (int p = 0; p < 256; ++p) {
        if (!visible(p)) continue;
        int t = field(0x151620CE4,p);
        if (t != team && !(team == 3 && t == (board == TOTALS ? 7 : 17))) continue;
        int value = portfolio(p, t, board);
        if (board != STANDINGS) field(0x151620CC4,p) = value;
        roster[count++] = (ScoreRow){p,value};
    }
    renderer_sort_count = count;
    for (int i = 0; i < count; ++i)
        renderer_sort_keys[i] = 0x8fffffffU - roster[i].value;
    renderer_sort();
    if (board != STANDINGS) renderer_current_font = 2;
    for (int i = 0; i < count; ++i) {
        int p = roster[renderer_sort_order[i]].player;
        float y = (board == TOTALS ? 152 : 128) + i*24;
        if (board == STANDINGS) {
            float scale = field(0x151620CA8,p) ? 1 : .5f;
            draw(name_of(p), x, y, 24, 96, rgb, scale, NULL);
            int value = portfolio(p, field(0x151620CE4,p), board);
            field(0x151620CC4,p) = value;
            draw("$/I", x+240, y, 24, 34, rgb, 1, (uint64_t[]){value});
        } else {
            player_row(board, p, x, y, rgb);
        }
    }
    if (board != STANDINGS) renderer_current_font = 0;
}

static void price_label(Board board, int team, float x, const float *rgb)
{
    int price = current_price(team)/10;
    int change = 0;
    int compare = game_state == 3 && previous_price(team);
    if (compare) {
        float percent = price*100.0f/previous_price(team)-100;
        change = (int)(percent + (percent > 0 ? .5f : -.5f));
    }
    if (board == STANDINGS) {
        const char *fmt = !compare ? "$/i" : change < -50 ? "$/i(Split)" :
                          change > 0 ? "$/i(+/i%)" : "$/i(/i%)";
        draw(fmt, x, 104, 24, 34, rgb, 1, (uint64_t[]){price,change});
    } else {
        char s[64];
        const char *fmt = !compare ? "$%d" : change < -50 ? "$%d(Split)" :
                          change > 0 ? "$%d(+%d%%)" : "$%d(%d%%)";
        snprintf(s, sizeof s, fmt, price, change);
        draw(s, x, 104, 17.5f, 34, rgb, 1, NULL);
    }
}

void scoreboard_standings(void)
{
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    renderer_draw_textured_rect(2, 126, 1020, 480, 0, 0, 0, 0, .5f);
    if (game_type != 3) return;
    for (int team = 0; team < 4; ++team) {
        float x = 252*team+4;
        const float *rgb = team == 3 ? white : team_colors[team];
        draw(team == 3 ? "" : off_1402B2890[team], x+4, 104, 24, 96, rgb, 1, NULL);
        if (team < 3) price_label(STANDINGS, team, x+232, rgb);
        if (!game_state) draw("/i.", x, 104, 24, 32, rgb, 1, (uint64_t[]){team+1});
        column(STANDINGS, team, x, rgb);
    }
}

static void winner_banner(Board board)
{
    if (board == STOCKS && SR_GLOBAL(int, 0x183EBFCB0ULL) != 1) return;
    if ((unsigned)mode < 7) draw(off_1402B2920[mode], 8, 16, 20, 32, white, 1, NULL);
    if (game_state != 3 || mode != 5) return;
    int winner;
    if (board == STOCKS) {
        winner = current_price(1) > current_price(0);
        if (current_price(2) > current_price(winner)) winner = 2;
    } else {
        winner = total(0) == total(1) ? 3 : total(1) > total(0);
    }
    static const char *titles[] = {"Goldmen Wins!", "Monsota Wins!", "OXS Wins!", "Tie"};
    draw(titles[winner], 512, 16, 30, 33, winner == 3 ? white : team_colors[winner], 1, NULL);
}

static void team_board(Board board)
{
    winner_banner(board);
    for (int team = 0; team < 4; ++team) {
        if (team == 2 && board == TOTALS) continue;
        const float *rgb = team == 3 ? white : team_colors[team];
        float bright[3];
        if (team == 2) {
            for (int c = 0; c < 3; ++c) bright[c] = rgb[c]*1.5f;
            rgb = bright;
        }
        float x = 8 + 248*team;
        if (team < 3 && (board == TOTALS || game_type == 3)) {
            draw(off_1402B2890[team], x, 80, 20, 96, rgb, 1, NULL);
            if (board == STOCKS) price_label(board, team, x+240, rgb);
            if (game_state == 3)
                draw("Bonus:$/i", x, 104, 17.5f, 32, rgb, 1, (uint64_t[]){bonus(team)});
            if (board == TOTALS)
                draw("Total:$/i", x, 124, 17.5f, 32, rgb, 1, (uint64_t[]){total(team)});
        }
        column(board, team, x, rgb);
    }
    was_pressed = pressed;
}

void scoreboard_stocks(void) { team_board(STOCKS); }
void scoreboard_totals(void) { team_board(TOTALS); }
