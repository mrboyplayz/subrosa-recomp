#include "hud_round.h"
#include "frame.h"
#include "gl.h"
#include "renderer.h"
#include "scoreboard.h"
#include "text.h"
#include <math.h>
#include <stdio.h>

extern char *off_1402B2890[17];
#define word(a) SR_GLOBAL(int, a##ULL)
#define player(a,p) SR_GLOBAL(int, a##ULL + 14388LL*(p))
#define name_of(p) ((char *)&player(0x151620C64,p))
#define round_ticks word(0x183EBFCD4)
#define large_map word(0x183F79DF0)
#define team_name(t) ((uintptr_t)off_1402B2890[t])

static const char *roles[] = {"You are a Civilian", "You are the Eliminator", "You are the Protector"};

static uintptr_t savior(void)
{
    unsigned p = word(0x183F7A564);
    return (uintptr_t)name_of(p < 256 ? p : 0);
}

static void panel(const char *s, float x, float y, uint64_t a, uint64_t b)
{
    text_draw(s, x, y, 16, 0, 0, 0, 0, 1, (uint64_t[]){a,b});
}

static void mission(int *m, float *y)
{
    int type = m[-15], location = m[0], bonus = m[-2];
    uintptr_t item = (uintptr_t)&SR_GLOBAL(char, 0x182A7E1B0ULL+5072LL*m[-3]);
#define LINE(s,a,b) do { panel(s, 520, *y, a, b); *y += 16; } while (0)
    if (type == 0 || type == 1) {
        LINE("Acquisition:",0,0);
        LINE("We have received reports that Megacorp has disks containing",0,0);
        LINE("information that will be beneficial to one of our subsidiaries.",0,0);
        if (type == 1) {
            LINE("The /s is in a town car driving around the city.",item,0);
        } else if (location == -1) {
            LINE("We do not know where the disk is located.",0,0);
            *y += 16;
        } else {
            LINE("The /s is in a building near the",item,0);
            int *street = &SR_GLOBAL(int, 0x1760C5810ULL+56076LL*location);
            if (street[0] != -1 && street[1] != -1)
                panel("/s and /s intersection", 520, *y,
                      (uintptr_t)&SR_GLOBAL(char, 0x175FF3468ULL+1584LL*street[0]),
                      (uintptr_t)&SR_GLOBAL(char, 0x175FF3468ULL+1584LL*street[1]));
            *y += 16;
        }
        LINE("Value:               $/i Bonus",bonus,0);
        if (!type) LINE("Estimated stock increase:         /i%",(int)((bonus+1)*.0025f),0);
        return;
    }
    switch (type) {
    case 2:
        LINE("Transaction:",0,0);
        if (location == -1) {
            LINE("We have acquired a disk that has information that can be",0,0);
            LINE("traded for money with another corporation.",0,0);
        } else {
            LINE("One of our agents has acquired a disk that has information",0,0);
            LINE("wanted by another corporation.  The disk is in a briefcase.",0,0);
            LINE("Dead drop location: /s",(uintptr_t)&SR_GLOBAL(char, 0x1B4657DC8ULL+76LL*location),0);
            *y += 16;
        }
        LINE("Negotiate the best terms and execute the deal.",0,0);
        break;
    case 3: case 4: case 5: case 6:
        LINE(type < 5 ? "Transaction:" : "Three-way Deal:",0,0);
        LINE("We have received reports that /s has acquired a disk",team_name(m[-11]),0);
        LINE("containing information that will be beneficial to one of our",0,0);
        if (type == 3) {
            LINE("subsidiaries.  Negotiate the best terms and execute the deal.",0,0);
            LINE("You have been provided with $/i.",m[1],0);
        } else if (type == 5) {
            LINE("subsidiaries.  We have a disk to trade with another",0,0);
            LINE("corporation.  Execute the deal.",0,0);
        } else {
            LINE("subsidiaries.  Acquire the disk by any means neccessary.",0,0);
        }
        break;
    case 7:
        LINE("Double Disk:",0,0);
        LINE("We have acquired a disk that contains some of the data",0,0);
        LINE("that /s is seeking.",team_name(m[-11]),0);
        *y += 16;
        LINE("Negotiate the best terms and execute the deal.",0,0);
        break;
    case 8: case 9:
        LINE("Double Disk:",0,0);
        LINE("We have received reports that /s and",team_name(m[-11]),0);
        LINE("/s have each acquired a disk containing",team_name(m[-10]),0);
        LINE("part of the data for a new technology we need.",0,0);
        LINE("We require both disks, one alone is worthless.",0,0);
        *y += 16;
        if (type == 8) {
            LINE("Negotiate the best terms and execute the deal.",0,0);
            LINE("You have been provided with $/i.",m[1],0);
        } else {
            LINE("Acquire the disks by any means neccessary.",0,0);
        }
        break;
    default: return;
    }
    LINE(type >= 7 ? "/ss value:               $/i Bonus" : "/s value:               $/i Bonus",item,bonus);
#undef LINE
}

static void map_panel(int p, int team)
{
    if (team == -1) return;
    if (game_type == 5 && (unsigned)team < 3) {
        panel(roles[team], 520, 80, 0, 0);
        if (team == 2) panel("The Savior is /s", 520, 112, savior(), 0);
    } else if (game_type == 4) {
        char id[32];
        unsigned number = player(0x151620C90,p);
        panel(name_of(p), 520, 48, 0, 0);
        snprintf(id, sizeof id, "%03u-%04u", number/10000, number%10000);
        panel(id, 520, 64, 0, 0);
        panel("Corporate rating: /i", 520, 80, player(0x151620CB8,p), 0);
        if ((unsigned)team < 6) {
            panel(off_1402B2890[team], 520, 112, 0, 0);
            panel("$/I", 520, 128, player(0x151620CB0,p), 0);
            panel("Budget: $/I", 680, 128, player(0x151620CB4,p), 0);
        }
    } else if (game_type == 3 && (unsigned)team < 3) {
        panel("/s", 520, 96, team_name(team), 0);
        panel("Missions:", 520, 128, 0, 0);
        float y = 160;
        int shown = 0;
        for (int i = 0; i < 16; ++i) {
            int *m = &SR_GLOBAL(int, 0x183EBFF44ULL+23492LL*team+1116LL*i);
            if (m[-18]) {
                mission(m, &y);
                ++shown;
            }
        }
        if (!shown) panel((unsigned)(game_day_time-2592000) < 216000 ?
                          "Lunch break" : "No current missions", 520, y, 0, 0);
    }
}

static void messages(int p, int centered)
{
    int head = word(0x192E98E60)&255;
    float y = centered ? 80 : 400;
    char *buf = &SR_GLOBAL(char, 0x144AFA0A0ULL);
    for (int i = (head+1)&255; i != head; i = (i+1)&255) {
        int *m = &word(0x192E8F660) + 38*i;
        int type = m[0], sender = m[4];
        if (m[2] <= 0 || m[3] <= 0) continue;
        const char *s = (char *)(m+6);
        int author = -1;
        if (centered) {
            if (type != 3) continue;
        } else if (type == 6) {
            if (sender != p) continue;
        } else {
            if (type != 0 && type != 4) continue;
            int h = player(0x151620CFC,p);
            if (game_state != 3 && h != -1 && SR_GLOBAL(int, 0x18329E344ULL+28664LL*h) > 0 &&
                sender != -1) continue;
            if (type == 0 && sender != -1) {
                if ((&word(0x183F7AEF4))[sender]) continue;
                author = sender;
            }
        }
        if (author == -1) snprintf(buf, 256, "%s", s);
        else snprintf(buf, 256, "%s: %s", name_of(author), s);
        float alpha = m[2]*.005f;
        if (centered) {
            text_draw(buf, 512, y, 24, 97, .75f, .75f, 1, alpha, NULL);
            y += 24;
        } else {
            text_draw(buf, 4, y, 20, 96, 1, type != 6, type != 6, alpha, NULL);
            y += 20;
        }
    }
}

static void timer(const char *format, int ticks)
{
    int seconds = ticks/60;
    text_draw(format, 1020, 4, 24, 2, 1, 1, 1, 1,
              (uint64_t[]){seconds/60,seconds/10%6,seconds%10,ticks/6%10});
}

static void clocks(int p)
{
    if (game_type == 4) {
        int minutes = game_day_time/3600;
        int hour = minutes/60%12;
        text_draw("/i:/i/i", 1020, 4, 24, 2, 1, 1, 1, 1,
                  (uint64_t[]){hour ? hour : 12,minutes/10%6,minutes%10});
        text_draw("$/I", 4, 4, 24, 0, 1, 1, 1, 1, (uint64_t[]){player(0x151620CAC,p)});
        int wanted = player(0x151620CBC,p);
        if (wanted > 0)
            text_draw("Wanted Level:/i", 768, 4, 24, 0, 1, 0, 0, 1, (uint64_t[]){wanted});
        int respawn = player(0x151620CF8,p);
        if (player(0x151620DC4,p) == 1 && respawn > 0)
            text_draw("Respawn in /i", 512, 240, 24, 1, 1, 1, 1, 1, (uint64_t[]){respawn/60});
    } else if (game_type == 2) {
        if (game_state == 1) timer("Start: /i:/i/i", round_ticks);
        if (game_state == 2) {
            int remaining = word(0x183F79F84);
            if (remaining > 0) timer("/i:/i/i./i", remaining);
            else text_draw("Get Ready", 1020, 4, 24, 2, 1, 1, 1, 1, NULL);
        }
    } else if (game_type == 3 || game_type == 5 || game_type == 7) {
        static const char *formats[] = {"Start: /i:/i/i","Start: /i:/i/i","/i:/i/i","Restart: /i:/i/i"};
        renderer_current_font = 1;
        if (game_state < 4) timer(formats[game_state], round_ticks);
        renderer_current_font = 0;
    }
}

static void dim(float alpha)
{
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    renderer_draw_textured_rect(0, 0, 1024, 576, 0, .0625f, .0625f, .0625f, alpha);
}

void hud_round(void)
{
    int p = local_player;
    if (p == -1) return;
    int team = player(0x151620CE4,p);
    int action = player(0x151620DC4,p);
    int delay = word(0x183F7A604);
    if (game_type == 7 && game_state == 2 && game_state_time < 60*delay)
        text_draw("Start in /i", 512, 16, 24, 33, 1, 1, 1, 1,
                  (uint64_t[]){delay-game_state_time/60});
    if (game_type == 6 && game_state == 2 && word(0x183F7C34C)) {
        int result = word(0x183F7C34C);
        dim(1-round_ticks*.0033333334f);
        if (result == 1 || result == 2)
            text_draw(result == 1 ? "Success" : "Failed", 512, 320, 40, 1, 1, 1, 1, 1, NULL);
    }
    if (action == 2 || game_state == 3) dim(1);
    int show_map = large_map && (game_type != 5 || game_state == 2);
    if (show_map) {
        glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
        renderer_draw_textured_rect(512, 32, 512, 512, 0, .75f, .75f, .75f, 1);
    }
    if (game_type == 5 && game_state == 2) {
        if (game_state_time < 600 && (unsigned)team < 3) {
            float alpha = fminf((600-game_state_time)*.0055555557f, 1);
            text_draw(roles[team], 512, 272, 32, 33, .75f, team == 1 ? 0 : .75f,
                      team == 1 ? 0 : team == 2 ? 1 : .75f, alpha, NULL);
            if (team == 2)
                text_draw("The Savior is /s", 512, 304, 32, 33, .75f, .75f, 1, alpha,
                          (uint64_t[]){savior()});
        }
        messages(p, 1);
    }
    if (show_map) map_panel(p, team);
    clocks(p);
    if ((game_state == 1 && action == 2) || game_state == 3 ||
        ((game_type == 3 || game_type == 7) && !word(0x18329B180) && SR_GLOBAL(char, 0x183F7C96BULL))) {
        if (game_type == 5) scoreboard_eliminator();
        else if (game_type == 7) scoreboard_totals();
        else scoreboard_stocks();
    }
    renderer_current_font = 2;
    messages(p, 0);
}
