#include "hud_status.h"
#include "frame.h"
#include "gl.h"
#include "hud_inventory.h"
#include "renderer.h"
#include "renderer_shapes.h"
#include "render_support.h"
#include "text.h"
#include <emmintrin.h>
#include <math.h>

extern char *off_1402B2890[17];
extern __m128d sub_1401F8A50(double, long long, double);
#define word(a) SR_GLOBAL(int, a##ULL)
#define player(a,p) SR_GLOBAL(int, a##ULL+14388LL*(p))
#define axis(a,p) SR_GLOBAL(float, a##ULL+14388LL*(p))
#define human(a,h) SR_GLOBAL(int, a##ULL+28664LL*(h))
#define menu_open word(0x18329CC24)

static void caption(const char *s, float x, float y, float size, int flags)
{
    text_draw(s, x, y, size, flags, 1, 1, 1, 1, NULL);
}

static void phone(int item)
{
    int state = SR_GLOBAL(int, 0x182BBB3FCULL+7040LL*item);
    int number = SR_GLOBAL(int, 0x182BBB2E8ULL+7040LL*item);
    float y = 288;
    switch (state) {
    case 0: caption("Left-click to dial", 512, 384, 16, 1); break;
    case 1:
        caption("Use Numpad or number keys", 512, 384, 16, 1);
        caption("1111 - Goldmen", 512, 400, 16, 1);
        caption("2222 - Monsota", 512, 416, 16, 1);
        caption("3333 - OXS", 512, 432, 16, 1);
        y = 448;
        if (game_type == 4) {
            static const char *lines[] = {"4444 - /s", "5555 - /s", "6666 - /s"};
            for (int i = 0; i < 3; ++i, y += 16)
                text_draw(lines[i], 512, y, 16, 1, 1, 1, 1, 1,
                          (uint64_t[]){(uintptr_t)off_1402B2890[3+i]});
        }
        break;
    case 2:
        caption(number > 0 ? "Left-click to answer" : "Left-click to hang up", 512, 400, 16, 1);
        break;
    case 3: text_draw("In Use", 640, y, 24, 1, 0, 1, 0, 1, NULL); break;
    case 4: caption("Busy", 512, 400, 16, 1); break;
    }
    if ((state == 1 || state == 2) && number > 0)
        text_draw("Number:/i", 640, y+24, 24, 1, 1, 1, 1, 1, (uint64_t[]){number});
}

static void money(int p)
{
    unsigned action = player(0x151620DC4,p);
    if (!action) return;
    if (!menu_open) caption("Press Tab for Menu", 4, 24, 24, 0);
    else if (game_type != 4) {
        text_draw("$/I", 4, 4, 24, 0, 1, 1, 1, 1, (uint64_t[]){player(0x151620CAC,local_player)});
        if ((unsigned)player(0x151620CE4,local_player) <= 5)
            text_draw("$/I", 192, 4, 24, 0, 1, 1, 1, 1, (uint64_t[]){player(0x151620CEC,local_player)});
    }
    if (game_type == 4 && action-14 <= 12) {
        if (player(0x151620CE4,p) != -1)
            text_draw("$/I", 196, 4, 24, 0, 1, 1, 1, 1, (uint64_t[]){player(0x151620CB0,p)});
        text_draw("Budget: $/I", 512, 4, 24, 0, 1, 1, 1, 1, (uint64_t[]){player(0x151620CB4,p)});
    }
}

static void lines(void)
{
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    renderer_batch->primitive = RENDERER_BATCH_LINES;
    renderer_batch->vertex_count = 0;
    renderer_batch->floats_per_vertex = 9;
    for (int i = 0; i < 3; ++i) renderer_batch->color[i] = 1;
    renderer_batch->color[3] = .5f;
}

static void line(float x, float y, float x2, float y2)
{
    renderer_batch_vertex3f(x, y, 0);
    renderer_batch_vertex3f(x2, y2, 0);
}

static void arc(float angle)
{
    lines();
    line(608,352,578.43585f,327.50827f);
    line(608,352,578.43585f,376.49173f);
    renderer_batch->color[2] = 0;
    renderer_batch->color[3] = .75f;
    float x = 608, y = 352;
    for (int i = 0; i < 3; ++i) {
        __m128d pair = sub_1401F8A50(angle*(15-.9375f*i), 0, 0);
        float next_x = 608-(float)(_mm_cvtsd_f64(_mm_unpackhi_pd(pair,pair))*32);
        float next_y = 352+(float)(_mm_cvtsd_f64(pair)*64);
        line(x, y, next_x, next_y);
        renderer_batch->color[3] = .5f;
        x = next_x;
        y = next_y;
    }
    renderer_batch_flush();
}

static void vehicle_panel(int p, int vehicle)
{
    if (player(0x151620DB8,p) == 3) {
        glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
        renderer_draw_textured_rect(818, 448, 16, 80, 5, 0, 0, 0, .5f);
        renderer_draw_textured_rect(818, 448-axis(0x151620D0C,p)*32, 16, 16, 5, 1, 1, 1, .5f);
    } else if (player(0x151620DB8,p) == 2) {
        const float *v = &SR_GLOBAL(float, 0x15F2D928CULL+20840LL*vehicle);
        float speed = sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);
        int rpm = SR_GLOBAL(int, 0x15F2DCB30ULL+20840LL*vehicle);
        renderer_draw_direction_circle(548,480,36,(float)(speed*0x1.7dc5400000000p-1f*6.28318530718)-2.3561944901925003);
        renderer_draw_direction_circle(480,480,32,(float)(rpm*0x1.a36e2e0000000p-13f*3.14159265359)-2.3561944901925003);
        glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
        for (int i = 0; i < 3; ++i)
            renderer_draw_textured_rect(818+32*i, 448, 8, 68, 5, 0, 0, 0, .75f);
        renderer_draw_textured_rect(850, 448, 72, 8, 5, 0, 0, 0, .75f);
        static const char *gears[] = {"1","2","3","4","A","R"};
        for (int i = 0; i < 6; ++i)
            text_draw(gears[i], 818+32*(i/2), 420+56*(i%2), 16, 5, 1, 1, 1, .75f, NULL);
        glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
        renderer_draw_circle_filled(818+axis(0x151620D00,p)*32, 448+axis(0x151620D08,p)*32,
                                    12, 1, 1, 1, .75f);
    }
}

static void reticle(int p, int vehicle)
{
    int kind = player(0x151622334,p) > 0 ? player(0x151622338,p)&255 : -1;
    if (kind == 28) {
        __m128d pair = sub_1401F8A50(axis(0x151620D00,p)-axis(0x151620D10,p), 0, 0);
        lines();
        line(512, 336, 512+(float)(_mm_cvtsd_f64(_mm_unpackhi_pd(pair,pair))*64),
             336+(float)(_mm_cvtsd_f64(pair)*64));
        renderer_batch_flush();
    }
    if (!(player(0x151620D80,p)&16) && kind >= 0 && SR_GLOBAL(int, 0x182A7E190ULL+5072LL*kind)) {
        float s = 8/SR_GLOBAL(float, 0x183F7C574ULL);
        lines();
        line(512, 288-2*s, 512, 288-s);
        line(512, 288+s, 512, 288+2*s);
        line(512-2*s, 288, 512-s, 288);
        line(512+s, 288, 512+2*s, 288);
        renderer_batch_flush();
    } else if (kind != 39) {
        glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
        if (vehicle == -1) renderer_draw_textured_rect(512, 288, 4, 4, 5, 1, 1, 1, .5f);
    }
}

void hud_status(int p)
{
    if (p == -1) return;
    int h = player(0x151620CFC,p);
    if (h != -1) hud_inventory(p, h);
    float y = 256;
    int head = word(0x18399EF70)&31;
    for (int i = (head+1)&31; i != head; i = (i+1)&31) {
        int *message = &word(0x18399EF78)+131*i;
        if (message[0] <= 0) continue;
        text_draw((char *)(message+2), 512, y, 24, 97, 1, 1, 1, message[0]*.005f, NULL);
        y += 24;
    }
    if (game_state == 3 || h == -1) return;
    if (word(0x183F79DF4) || (word(0x183F79DF0) && !menu_open)) hud_map(h);
    int progress = human(0x1832A50E4,h);
    if (progress > 0) {
        glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
        renderer_draw_textured_rect(384, 288, 256, 32, 0, 1, 1, 1, .125f);
        renderer_draw_textured_rect(384, 288, progress, 32, 0, 1, 1, 1, .875f);
    }
    int held = human(0x1832A4DD8,h) > 0;
    if (word(0x18329CC38) && (held || human(0x1832A4E00,h) > 0))
        arc(axis(0x151620D1C,p));
    int item = held ? human(0x1832A4DDC,h) : -1;
    int kind = item == -1 ? -1 : SR_GLOBAL(int, 0x182BBB194ULL+7040LL*item);
    if (kind == 25 || kind == 33) phone(item);
    if (kind != 39) render_health(h, 512, 444);
    int amount = human(0x18329E324,h);
    int limit = human(0x18329E328,h);
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    renderer_draw_textured_rect(24,540,24,127,8,1,1,1,.125f);
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    renderer_draw_textured_rect(24,540,24,amount,8,1,1,1,.5f);
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    renderer_draw_textured_rect(24,540-(limit>127?127:limit),24,8,4,1,1,1,.875f);
    int vehicle = human(0x18329E330,h);
    unsigned movement = player(0x151620D94,p);
    static const char *modes[] = {"Run", "Walk", "Aim"};
    if (vehicle == -1 && movement < 3) caption(modes[movement], 64, 572, 24, 8);
    int voice = word(0x183E93544);
    if (voice == 0 || voice == 2) caption(voice ? "Yell" : "Whisper", 4, 524, 18, 8);
    money(p);
    if (vehicle != -1 && !human(0x18329E334,h)) vehicle_panel(p, vehicle);
    reticle(p, vehicle);
}
