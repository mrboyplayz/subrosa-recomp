// NC_WRAPPERS: 14011FD00
#include "scene_capture.h"
#include "effect.h"
#include "frame.h"
#include "human.h"
#include "render_debug.h"
#include "render_scene_hud.h"
#include "renderer_light.h"
#include "scene_queue.h"
#include "terrain_geometry.h"
#include "text.h"
#include "world.h"

static void clip(unsigned origin, unsigned mode) { nc_line("clip %x %x", origin, mode); }
static void polygon(unsigned face, unsigned mode) { nc_line("polygon %x %x", face, mode); }
static void blend(unsigned a, unsigned b) { nc_line("blend %x %x", a, b); }
static void width(float w) { nc_floats("width", &w, 1); }
static void rgba(unsigned i, float r, float g, float b, float a) { attr4(i, (float[]){r,g,b,a}); }
static void queue(void) { nc_line("queue"); }
static uint32_t *terrain(const float *eye) { nc_floats("terrain eye", eye, 3); return NULL; }
static void reflection(void) { nc_line("reflection"); }
static void shading(void) { nc_line("shading"); }
static void prepare(int mode) { nc_line("prepare %d", mode); }
static void mask(void) { nc_line("land mask"); }
static void levels(void) { nc_line("levels"); }
static void light(float *out) { nc_line("light %p", out); }
static void sky(float aspect) { nc_floats("sky", &aspect, 1); }
static void water(void) { nc_line("water"); }
static void marks(int block) { nc_line("marks %d", block); }
static void effects(void) { nc_line("effects"); }
static void highlights(void) { nc_line("highlights"); }
static void debug_world(void) { nc_line("world debug"); }
static void editor(void) { nc_line("editor"); }
static void voices(void) { nc_line("voices"); }
static void piece(int mesh, const float *pos, const float *rot, int mode, const int *texture, const float *color)
{
    nc_line("piece %d %d %d %d", mesh, mode, texture[0], texture[1]);
    nc_floats("pos", pos, 3);
    nc_floats("rot", rot, 9);
    nc_floats("color", color, 4);
}
static void label(const char *name, float x, float y, float size, int flags,
                  float r, float g, float b, float a, const uint64_t *args)
{
    nc_line("label %s %d", name, flags);
    nc_floats("style", (float[]){x,y,size,r,g,b,a}, 7);
    nc_floats("label matrix", renderer_ui_matrix, 16);
}
static int64_t phone(char *out, const char *pattern, int a, int b)
{
    return snprintf(out, 32, pattern, a, b);
}
void sr_observe_world_frame(void) {}

#ifdef NC_NATIVE
#define HOOK(address, function, callback) replace_draw(address, callback)
#else
#define HOOK(address, function, callback) replace_draw((uintptr_t)function, callback)
#endif
extern void world_draw_particle_piece(int, const float *, const float *, int, const int *, const float *);

static void install_frame(void)
{
    install_gl();
    install_draws();
    SLOT(0x140404A60, clip);
    SLOT(0x144980CE0, polygon);
    SLOT(0x144980D80, blend);
    SLOT(0x144980CD0, width);
    SLOT(0x140404468, rgba);
    replace_draw(0x140158AB0, phone);
    HOOK(0x1400212E0, scene_build_world_queue, queue);
    HOOK(0x1400D26A0, terrain_select_subdivisions, terrain);
    HOOK(0x140094A90, render_scene_reflection, reflection);
    HOOK(0x140093E60, render_frame_update_shading_cubemap, shading);
    HOOK(0x14011CC30, render_world_prepare_stream, prepare);
    HOOK(0x140123190, render_scene_land_mask, mask);
    HOOK(0x1400A5D30, renderer_compute_light_levels, levels);
    HOOK(0x1400A5890, renderer_compute_light_color, light);
    HOOK(0x140124840, world_draw_particle_piece, piece);
    HOOK(0x140122690, render_frame_draw_sky, sky);
    HOOK(0x1401945F0, render_frame_draw_water, water);
    HOOK(0x14011DA50, gpu_queue_block_marks, marks);
    HOOK(0x140125DB0, world_draw_effects, effects);
    HOOK(0x1401253C0, render_frame_draw_item_highlights, highlights);
    HOOK(0x14011E9B0, render_world_debug, debug_world);
    HOOK(0x14008D800, render_editor_grid, editor);
    HOOK(0x14006D930, text_draw, label);
    HOOK(0x140092D70, render_scene_voice_indicators, voices);
}

static void seed_frame(int n)
{
    fill_case(n);
    I32(0x14040488C) = n % 3;
    I32(0x16B165F60) = n % 5 == 0;
    I32(0x16B165F68) = n % 3 == 1;
    I32(0x183EBE404) = 6;
    I32(0x183EBE430) = 7;
    client_texture_records[6].gl_name = nc_rand();
    client_texture_records[7].gl_name = nc_rand();
    I32(0x183E97744) = 1;
    I32(0x149F54C20) = 2;
    I32(0x149F55020) = 7;
    I32(0x149F55024) = 13;
    I32(0x183EBC404) = 2;
    I32(0x183EBC414) = 3;
    I32(0x183EBF118) = 4;
    I32(0x1A4CFF820) = n % 2;
    *FLOATS(0x183F7C574) = nc_float_plain(0.1f, 2);
    game_sun_angle = nc_float_plain(-3, 3);
    scene_mark_count = n % 7;
    for (int i = 0; i < scene_mark_count; i++) {
        fill_floats(scene_marks[i].corners[0], 15);
        scene_marks[i].distance = nc_float_plain(0, 100);
    }
    nearest_item = n % 3 ? 0 : -1;
    world_items[0].type = n % 7 == 1 ? 42 : 0;
    I32(0x183EBB6C4) = 2;
    fill_floats(FLOATS(0x184386D30), 12);
    toggle_183f7aee0 = n % 4 == 0;
    game_unknown_189f0eea0 = n % 7 == 0;
    local_player = n % 6 ? 0 : -1;
    game_type = n % 4 ? 5 : 0;
    I32(0x151620CFC) = n % 7 ? 0 : -1;
    I32(0x151620CE4) = n % 3;
    I32(0x18329CC44) = n % 4 == 3;
    I32(0x183F7A564) = 1;
    I32(0x183F7A568) = 2;
    fill_floats(FLOATS(0x183F7A570), 3);
    for (int i = 0; i < 4; i++) {
        WorldHuman *h = &world_humans[i];
        h->active = 1;
        h->vehicle = i % 2;
        h->player = i;
        snprintf(&SR_GLOBAL(char, 0x151620C64ULL + 14388*i), 32, "player%d", i);
        SR_GLOBAL(int, 0x151620C90ULL + 14388*i) = nc_rand_below(10000000);
        SR_GLOBAL(int, 0x1832A52B4ULL + 28664*i) = (n + i) % 4;
        fill_floats(h->bones[0].position, 3);
        for (int k = 0; k < 3; k++) {
            float p = FLOATS(0x183F7C544)[k] + i * (n % 8);
            SR_GLOBAL(float, 0x18430A54CULL + 1376*i + 4*k) = p;
            SR_GLOBAL(float, 0x18329E388ULL + 28664*i + 4*k) = p;
        }
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    install_frame();
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n + 1);
        seed_frame(n);
        nc_line("case %d", n);
#ifdef NC_NATIVE
        ((void (*)(void))NC_ADDR(0x14011FD00))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_14011FD00(void);
        sub_14011FD00();
#else
        render_scene_world_frame(NULL);
#endif
        nc_floats("camera", (const float *)renderer_camera, sizeof(RendererCamera) / 4);
        nc_floats("target", FLOATS(0x184178D00), 4);
        nc_floats("sun", FLOATS(0x18417DE78), 4);
        nc_floats("axes", FLOATS(0x184178E38), 6);
        nc_floats("sky", FLOATS(0x1841FA1C8), 3);
        nc_line("font %d", renderer_current_font);
    }
    return 0;
}
