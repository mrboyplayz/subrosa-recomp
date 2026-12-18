#include "hud_debug.h"
#include "frame.h"
#include "text.h"
#include <stdio.h>
#include <string.h>

#define word(addr) SR_GLOBAL(int, addr##ULL)
#define player_field(addr, i) SR_GLOBAL(int, addr##ULL + (i)*14388LL)

static int visible_player(int i)
{
    return player_field(0x151620C60, i) && !player_field(0x151623978, i);
}

static void label(const char *s, float x, float y, int flags, uint64_t value)
{
    text_draw(s, x, y, 16, flags, 1, 1, 1, 1, &value);
}

static void network_line(const char *s, float *y, int number)
{
    text_draw(s, 4, *y, 20, 0, 1, 1, 1, 1, (uint64_t[]){number});
    *y += 20;
}

void hud_debug(void)
{
    renderer_current_font = 2;
    int players = 0;
    for (int i = 0; i < 256; ++i)
        players += visible_player(i);
    word(0x16B27E19C) = players;

    int page = word(0x16B165F64);
    if (page > 0) {
        char s[64];
        snprintf(s, sizeof s, "%.2f", SR_GLOBAL(float, 0x16B27E090ULL));
        label(s, 0, 500, 0, 0);
        snprintf(s, sizeof s, "%.2f", frame_duration_average);
        label(s, 0, 516, 0, 0);
        uint64_t toggles[8] = {word(0x16B27ECFC)};
        for (int i = 0; i < 7; ++i)
            toggles[i+1] = (&word(0x16B27ECC8))[i];
        text_draw("Toggle:/i /i /i /i /i /i /i /i", 0, 532, 16, 0, 1, 1, 1, 1, toggles);
        label("Cheat:/i", 0, 548, 0, word(0x183E93528));
        for (int i = 0; i < 8; ++i)
            label("V:/i", 1020, 320+16*i, 2, (&word(0x189C1DC80))[96401*i]);
    }
    if (page == 1) {
        for (int i = 0; i < word(0x16B27EDC4); ++i) {
            int *entry = &word(0x16B27EDC8) + 35*i;
            float y = 32 + 16*i;
            label((char *)(entry+3), 0, y, 32, 0);
            if (entry[0] == 0)
                label("/i", 192, y, 32, entry[1]);
            if (entry[0] == 1) {
                double number = *(float *)(entry+2);
                uint64_t bits;
                memcpy(&bits, &number, sizeof bits);
                label("/f", 192, y, 32, bits);
            }
        }
    } else if (page == 2) {
        for (int i = 0; i < 16; ++i)
            label("/i", 0, 192+16*i, 32, (&word(0x16B27E1A0))[i]);
        float y = 64;
        for (int i = 0; i < 256; ++i) {
            if (!visible_player(i)) continue;
            label((char *)&player_field(0x151620C64, i), 512, y, 0, 0);
            y += 16;
        }
    } else if (page == 3 || page == 4) {
        int split = word(0x16B097E04);
        int first = page == 3 ? 64 : split;
        int end = page == 3 ? split : word(0x16B097E00);
        for (int i = first; i < end; ++i) {
            int *entry = &word(0x16B160740) + 22*i;
            float y = 128 + 16*(i-first);
            label((char *)entry, 4, y, 32, 0);
            label("/u", 164, y, 32, entry[20]);
            label("/u", 324, y, 32, entry[21]);
        }
    } else if (page == 5) {
        float y = 160;
        if (game_connected) {
            network_line("Numofconnections:/i", &y, word(0x1AD04ADA0));
        } else {
            network_line("Roundnum:/i", &y, word(0x183EBFCC8));
            network_line("ClientRoundnum:/i", &y, word(0x1A4D2DCE4));
        }
        network_line("Packetsize:/i", &y, word(0x1AD04ADCC));
        network_line("MaxPacketsize:/i", &y, word(0x1AD04ADD0));
        network_line("Numofevents:/i", &y, word(0x189C1DC64));
        network_line("objpacketsize:/i", &y, word(0x16B27E3A0));
        network_line("conn0bytes:/i", &y, word(0x1A8E3DA3C));
        network_line("players:/i", &y, players);
        network_line("playernum:/i", &y, local_player);
    }
    renderer_current_font = 0;
}
