#include "hud_prompts.h"
#include "frame.h"
#include "text.h"
#include <stdio.h>

#define player_at(type, addr, player) SR_GLOBAL(type, (addr) + 14388LL*(player))
#define human_at(type, addr, human) SR_GLOBAL(type, (addr) + 28664LL*(human))
#define item_at(type, addr, item) SR_GLOBAL(type, (addr) + 7040LL*(item))
#define type_at(type, addr, kind) SR_GLOBAL(type, (addr) + 5072LL*(kind))
#define action_menu SR_GLOBAL(int, 0x18329CC24ULL)

static void help_line(float *y, const char *s)
{
    text_draw(s, 4, *y, 20, 32, 1, 1, 1, 1, NULL);
    *y += 20;
}

/* 0x140085AA0 */
void hud_context_help(void)
{
    int player = local_player;
    if (player == -1 || action_menu)
        return;
    int human = player_at(int, 0x151620CFCULL, player);
    float y = 96;
    help_line(&y, "Press F1 to toggle help");
    if (human == -1)
        return;
    y = 136;
    int *left = &human_at(int, 0x1832A4E00ULL, human);
    int *right = &human_at(int, 0x1832A4DD8ULL, human);
    int other = left[0] > 0 ? item_at(int, 0x182BBB194ULL, left[1]) : -1;
    if (left[0] > 0 && type_at(int, 0x182A7E190ULL, other))
        help_line(&y, "Press F to swap your weapon to your right hand");
    if (right[0] > 0) {
        int kind = item_at(int, 0x182BBB194ULL, right[1]);
        int state = player_at(int, 0x151622338ULL, player) >> 8;
        if (kind == 13) {
            help_line(&y, "Press R to arm grenade");
            help_line(&y, "Hold Q, move mouse up and release Q to throw");
        }
        if (type_at(int, 0x182A7E190ULL, kind)) {
            if (left[0] <= 0) {
                if (state == 0 || state == 3)
                    help_line(&y, "Press 2-5 to put a magazine in your left hand");
            } else if (other-1 == kind) {
                int count = player_at(int, 0x15162235CULL, player) >> 8;
                help_line(&y, count <= 0 ? "Press Q to drop empty magazine" : "Press R to load magazine");
            }
        }
        if (kind == 15 || kind == 16) {
            extern char *off_1402B29C0[2];
            char label[512];
            snprintf(label, sizeof label, kind == 15 ? "%s to open briefcase" : "%s to close briefcase", off_1402B29C0[0]);
            help_line(&y, label);
            if (kind == 16 && (left[0] > 0 || state == 1))
                help_line(&y, left[0] > 0 ? "Press R to load item into briefcase" : "Press R to unload item from briefcase");
        }
    }
    if (human_at(float, 0x18329E56CULL, human) < .7f)
        help_line(&y, "Hold CTRL to stand up");
}
