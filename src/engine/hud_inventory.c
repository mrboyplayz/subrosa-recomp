#include "hud_inventory.h"
#include "frame.h"
#include "gl.h"
#include "renderer.h"
#include "renderer_shapes.h"
#include "team_colors.h"
#include "text.h"

#define word(a) SR_GLOBAL(int, a##ULL)
#define human_int(a,h) SR_GLOBAL(int, a##ULL + 28664LL*(h))
#define player_int(a,p) SR_GLOBAL(int, a##ULL + 14388LL*(p))

typedef struct { float x, y; } Slot;
static const Slot slots[] = {
    {608,492}, {416,492}, {212,544}, {352,544}, {492,544}, {632,544}, {772,544}
};

static void item_icon(int kind, float x, float y, int red, int green)
{
    int sprite = (&word(0x18399EB70))[kind];
    if (sprite == -1) return;
    const RendererAtlasEntry *image = &renderer_atlases[0].entries[sprite];
    float scale = green ? .5625f : .5f;
    renderer_draw_atlas_sprite(0, sprite, x, y, image->width*scale, image->height*scale,
                               9, !green, !red, !green && !red, 1);
}

static void transfer_icon(const int *inventory, int human)
{
    int action = human_int(0x1832A50E8,human);
    if (action != 1 && action != 2) return;
    unsigned from = human_int(0x1832A50F4,human);
    if (from >= 7) return;
    unsigned to = from ^ 1;
    if (action == 2) {
        to = human_int(0x1832A50F8,human) + 2;
        if (!inventory[from*9]) {
            unsigned temp = from;
            from = to;
            to = temp;
        }
    }
    if (from >= 7 || to >= 7 || inventory[9*from] <= 0) return;
    float t = human_int(0x1832A50F0,human)*.01f;
    float x = (slots[to].x-slots[from].x)*t + slots[from].x;
    float y = (slots[to].y-slots[from].y)*t + slots[from].y;
    item_icon(inventory[9*from+1] & 255, x, y, 0, 0);
}

void hud_inventory(int player, int human)
{
    int held = human_int(0x1832A4DD8,human) > 0 ? human_int(0x1832A4DDC,human) : -1;
    int block = 0;
    if (held != -1) {
        int kind = SR_GLOBAL(int, 0x182BBB194ULL+7040LL*held);
        block = (kind == 25 || kind == 33) && SR_GLOBAL(int, 0x182BBB3FCULL+7040LL*held) == 1;
    }
    const int *inventory = &player_int(0x151622334,player);
    renderer_current_font = 1;
    transfer_icon(inventory, human);
    for (int i = 0; i < 7; ++i) {
        const int *slot = inventory + 9*i;
        float x = slots[i].x, y = slots[i].y;
        for (int row = 0; row < (i < 2 ? 1 : 2); ++row) {
            glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
            renderer_draw_textured_rect(x+8, y+32*row, 128, 32, 9, 0, 0, 0, .25f);
        }
        if (i >= 2) {
            int size = player_int(0x151620DB0,player) == i+1 ? 24 : 12;
            text_draw("/i", x, y-32, size, 8, 1, 1, 1, 1, (uint64_t[]){i-1});
        }
        for (int j = 0; j < slot[0]; ++j) {
            int kind = slot[j+1] & 255, state = slot[j+1] >> 8;
            if (i >= 2) {
                int highlight = !j && SR_GLOBAL(unsigned char, 0x183F7C97CULL+i) && !block;
                item_icon(kind, x+8, y+32*j, 0, highlight);
            } else {
                item_icon(kind, x+8, y, kind == 13 && state <= 0, 0);
                if (SR_GLOBAL(int, 0x182A7E1A4ULL+5072LL*kind) > 0)
                    text_draw("/i", x+16, y, 8, 8, 1, 1, 1, 1, (uint64_t[]){state});
                else if (state > 0 && kind != 16)
                    text_draw(state == 1 ? "+magazine" : "+empty magazine", x+8, y, 8, 8,
                              1, 1, 1, 1, NULL);
            }
        }
    }
    renderer_current_font = 2;
}

#define map_x SR_GLOBAL(float, 0x18399EB64ULL)
#define map_z SR_GLOBAL(float, 0x18399EB6CULL)
#define team_count(t) SR_GLOBAL(int, 0x183EBFDB4ULL+23492LL*(t))
extern char *off_1402B2890[17];

static void map_point(int id, float r, float g, float b)
{
    float *point = &SR_GLOBAL(float, 0x1B4657DBCULL+76LL*id);
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    renderer_draw_circle_outline((point[0]-map_x)*.25f, (point[2]-map_z)*.25f, 8, r, g, b, 1);
}

static void map_markers(float scale)
{
    int team = local_player == -1 ? -1 : player_int(0x151620CE4,local_player);
    int bases = game_type == 4 ? 6 : game_type == 3 || game_type == 5 ? 3 : 0;
    for (int i = 0; i < bases; ++i) {
        float *bounds = &SR_GLOBAL(float, 0x183EBFD60ULL+23492LL*i);
        float zoom = game_type == 4 ? scale : .25f;
        float x = ((bounds[3]+bounds[0])*.5f-map_x)*zoom;
        float y = ((bounds[5]+bounds[2])*.5f-map_z)*zoom;
        glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
        const float *c = team_colors[i];
        if (game_type == 5) {
            renderer_draw_circle_outline(x, y, 16, 1, 1, 1, 1);
        } else {
            renderer_draw_circle_outline(x, y, 16, c[0], c[1], c[2], 1);
            if (team == i)
                renderer_draw_circle_outline(x, y, game_type == 4 ? 8 : 14, c[0], c[1], c[2], 1);
            if (game_type == 4 && team_count(i) > 0)
                renderer_draw_circle_outline(x, y, 12, c[0], c[1], c[2], 1);
        }
    }
    if (game_type == 3 && team != -1) {
        int *mission = &SR_GLOBAL(int, 0x183EBFF08ULL+23492LL*team);
        for (int i = 0; i < 16; ++i, mission += 279)
            if (mission[-3] && mission[0] == 2 && mission[15] != -1)
                map_point(mission[15], 0, 1, 0);
    } else if (game_type == 5) {
        for (int i = 0; i < word(0x1B4657DB8); ++i)
            map_point(i, .75f, .75f, .75f);
    }
}

static void map_labels(float scale)
{
    for (int i = 0; i < word(0x175FF3464); ++i) {
        int *street = &word(0x175FF348C) + 396*i;
        int *a = &word(0x175FD1464) + 34*street[0];
        int *b = &word(0x175FD1464) + 34*street[1];
        if (street[2] == 1 && (unsigned)(a[2]-320) > 3) continue;
        if (!street[2] && a[8] != -1) continue;
        float x = ((a[0]+b[0])*2.f-map_x)*scale;
        float y = ((a[2]+b[2])*2.f-map_z)*scale;
        if (street[2] == 1) y += ((a[0]-256)/56 & 1)*16;
        text_draw((char *)(street-9), x, y, 6, 5, 1, 1, 1, 1, NULL);
    }
    for (int i = 0; i < word(0x1760C55F4); ++i) {
        int *block = &word(0x1760C5684) + 14019*i;
        float *bounds = (float *)block;
        float x = ((bounds[-3]+bounds[0])*.5f-map_x)*scale;
        float y = ((bounds[2]+bounds[-1])*.5f-map_z)*scale;
        if (block[-19] == 1)
            text_draw(off_1402B2890[block[103]], x, y, 6, 5, .875f, .875f, .875f, 1, NULL);
        if (block[-19] == 6)
            text_draw("$", x, y, 9, 5, .25f, .75f, .25f, 1, NULL);
    }
}

void hud_map(int human)
{
    int large = word(0x183F79DF0);
    int zoom = word(0x183F7CB60);
    float center = zoom ? 128 : 120;
    float scale = zoom ? .25f : .125f;
    int size = large ? 512 : 256;
    camera_begin_orthographic(large ? 0 : 768, 0, size, size, 128, 128, 512);
    camera_set_view((float[]){center,center,0}, (float[]){1,0,0,-0.f,-1,-0.f,0,0,1});
    glDisable(GL_CULL_FACE);
    for (int i = 0; i < 8; ++i) team_count(i) = 0;
    for (int i = 0; i < 256; ++i) {
        unsigned team = player_int(0x151620CE4,i);
        if (player_int(0x151620C60,i) && team < 6) ++team_count(team);
    }
    glBindTexture(GL_TEXTURE_2D, (&word(0x183F7CC2C))[44*word(0x183EBF11C)]);
    renderer_draw_textured_rect(0, 0, 256, 256, 0, 1, 1, 1, .75f);
    glEnable(2848); /* GL_LINE_SMOOTH */
    glLineWidth(2);
    map_markers(scale);
    glLineWidth(1);
    glDisable(2848);
    if (!zoom) map_labels(scale);
    if (human != -1) {
        float *pos = &SR_GLOBAL(float, 0x18329E388ULL+28664LL*human);
        renderer_draw_spiked_circle((pos[0]-map_x)*scale, (pos[2]-map_z)*scale, 4,
                                     1, 1, 1, .75f, pos[6]);
    }
    camera_begin_2d();
    if (large) text_draw("Press C to toggle map", 512, 0, 20, 1, 1, 1, 1, 1, NULL);
}
