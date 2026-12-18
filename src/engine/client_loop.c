#include "client_loop.h"
#include "audio_voice.h"
#include "client_bootstrap.h"
#include "client_startup.h"
#include "frame.h"
#include "gl.h"
#include "hud_inventory.h"
#include "hud_prompts.h"
#include "hud_round.h"
#include "hud_status.h"
#include "math3d.h"
#include "menu.h"
#include "menu_draw.h"
#include "menu_screens.h"
#include "menu_servers.h"
#include "pause_input.h"
#include "render_frame.h"
#include "renderer.h"
#include "render_generated_text.h"
#include "render_scene_hud.h"
#include "render_scene_motion.h"
#include "render_targets.h"
#include "shader_bindings.h"
#include "text.h"
#include "texture_solid.h"
#include "world_assets.h"
#include <stdlib.h>
#include <string.h>

extern int64_t crt_chdir(uint8_t *);
extern void input_poll_events_candidate(void);
extern int64_t sr_ConnectMasterServer(void);
extern int64_t sub_14000C4C0(unsigned);
extern void sub_140017910(signed int);
extern int64_t sub_14002DB60(int, int);
extern void sub_14006BED0(void);
extern int64_t sub_140070200(unsigned __int8 *, int64_t, unsigned);
extern int64_t sub_140076770(char);
extern int64_t sub_14008EAD0(int);
extern void sub_140095FC0(int64_t, int64_t, int64_t);
extern void sub_14009E210(int);
extern int64_t sub_1400A4560(void);
extern void sub_1400E5F10(void);
extern int64_t sub_14011FD00(void);
extern void sub_14014FCF0(float *, unsigned *, unsigned *);
extern void sub_1401941F0(int, int);
extern void sub_140198820(int64_t *, int64_t, unsigned, unsigned);
extern int64_t sub_1401988C0(unsigned);
extern int64_t sub_140198A50(uint64_t *);
extern int64_t sub_140198AF0(int64_t);
extern int64_t sub_140198E40(void);
extern int64_t sub_140237448(int64_t *);
extern unsigned SDL_GetTicks(void);
extern void SDL_Delay(unsigned);
extern int64_t sub_140198EF3(void);
extern int64_t closesocket_sr(int64_t);
extern char slot_glBlitFramebuffer[] __asm__("glBlitFramebuffer");
#define blit SR_GL_SLOT(slot_glBlitFramebuffer, void (*)(GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, unsigned, GLenum))

#define word(a) SR_GLOBAL(int, a##ULL)
#define scalar(a) SR_GLOBAL(float, a##ULL)
#define player(a,p) SR_GLOBAL(int, a##ULL + 14388LL*(p))
#define human(a,h) SR_GLOBAL(int, a##ULL + 28664LL*(h))
#define item(a,i) SR_GLOBAL(int, a##ULL + 7040LL*(i))
#define live word(0x183EBFAA0)
#define page word(0x183EBFAA4)
#define exit_state word(0x183EBFAA8)
#define menu_active word(0x18329CC24)
#define chat_open word(0x183E93540)
#define camera_position (&scalar(0x183F7C544))
#define camera_axes (&scalar(0x183F7C550))
#define camera_pan (&scalar(0x183F7C578))
#define camera_zoom scalar(0x183F7C574)
#define watched word(0x183F79DE4)
#define watch_delay word(0x183F79DE8)
#define render_width word(0x182A7D55C)
#define render_height word(0x182A7D560)
#define window_width word(0x160FC47D8)
#define window_height word(0x160FC47DC)

static int local_human(void)
{
    return local_player == -1 ? -1 : player(0x151620CFC,local_player);
}

static int muted(int player_id)
{
    return SR_GLOBAL(int, 0x187BDE860ULL + 131604LL*player_id);
}

static void steam_profile(void)
{
    word(0x1829F8BC0) = sub_140198A50(&SR_GLOBAL(uint64_t,0x1829F8BC8ULL));
    if (!word(0x1829F8BC0)) return;
    char name[512];
    if ((unsigned)sub_140198AF0((intptr_t)name)) {
        name[63] = 0;
        strcpy((char *)&word(0x151E4594C),name);
        SR_GLOBAL(char,0x151E4596BULL) = 0;
    }
    word(0x1829F8FDC) = sub_1401988C0(4);
    for (int i = 0; i < word(0x1829F8FDC); ++i) {
        int64_t *id = &SR_GLOBAL(int64_t,0x1829F8FE0ULL+528LL*i);
        sub_140198820(id,(intptr_t)id+12,i,4);
    }
}

static void startup(ClientLoopHooks hooks)
{
    static const float axes[] = {1,0,0,0,1,0,0,0,1};
    memset(camera_position,0,12);
    memcpy(camera_axes,axes,sizeof axes);
    camera_pan[0] = camera_pan[2] = 0;
    srand((unsigned)sub_140237448(NULL));
    menu_reset();
    client_loading_screen("generating");
    if (hooks.stage) hooks.stage("Startup: load world assets, entity types and audio (0x139E90)");
    world_assets_init(0);
    if (hooks.log) hooks.log("Initial asset loading returned");
    if (hooks.stage) hooks.stage("Startup: prepare client world (0x13CDF0)");
    client_reset_preview();
    client_loading_screen("connecting");
    if (hooks.stage) hooks.stage("Startup: connect to master server");
    if (!(unsigned)sr_ConnectMasterServer()) {
        word(0x18329C1E0) = 0x42e248e3; /* fallback master server address */
        SR_GLOBAL(uint16_t,0x18329C1E4ULL) = 27592;
    }
    sub_1400E5F10();
    steam_profile();
    word(0x1602E12E0) = 0;
    crt_chdir((unsigned char *)&word(0x182A7D340));
    crt_chdir((unsigned char *)&word(0x182A7D140));
    sub_14008EAD0(1);
    word(0x18539D3A0) = 1;
    unsigned now = SDL_GetTicks();
    live = exit_state = 0;
    word(0x16B165F44) = now-1000;
    word(0x150F610D4) = 2;
    SDL_GetTicks();
    if (hooks.stage && exit_state <= 1) hooks.stage("Startup complete: menu ready");
}

static void poll_frame(void)
{
    word(0x16B27DF80) = SDL_GetTicks();
    input_poll_events_candidate();
    sub_140076770(live && !menu_active ? 3 : 2);
    sub_140198E40();
    if (!live && word(0x183F7CB80)) {
        word(0x1AD04B1E0) = word(0x183F7CB80);
        word(0x183F7CB80) = word(0x1AD04B1D4) = game_connected = 0;
        memset(&game_unknown_1a4d2dce0,0,0x2270864);
        word(0x16B15FF3C) = 1;
        game_unknown_183ebfcc8 = -1;
        word(0x16B15FF24) = SDL_GetTicks()+200;
        page = 2;
    }
    sub_14006BED0();
    if (word(0x160FC4820)) {
        int max_width = 16*window_height/9;
        render_width = window_width <= max_width ? window_width : max_width;
        render_height = (9*render_width+8)/16;
        word(0x160FC47E8) = render_width;
        word(0x160FC47EC) = render_height;
        renderer_allocate_targets();
        renderer_cache_shader_bindings();
        word(0x160FC4820) = 0;
    }
}

static void edit_chat(void)
{
    if (!chat_open) return;
    char *chat = (char *)&word(0x183E93550);
    menu_layout->x = 60;
    menu_layout->y = 320;
    menu_layout->next_active = 1;
    unsigned submitted = sub_140070200((unsigned char *)"chat",(intptr_t)chat,60);
    if (submitted == 1 && local_player >= 0) {
        int length = strlen(chat);
        word(0x183E9354C) = length;
        int *tail = &player(0x151620E14,local_player);
        int *message = &player(0x151620E28,local_player)+21*(*tail);
        message[0] = 1;
        message[1] = length&63;
        message[2] = word(0x183E93544);
        memcpy(message+5,chat,length&63);
        *tail = (*tail+1)&63;
        word(0x183E93548) = (word(0x183E93548)+1)&7;
    }
    if (submitted) chat_open = 0;
}

static void appearance_menu(void)
{
    int *depth = &word(0x151042894);
    float *stack = &scalar(0x151042898);
    if (*depth < 16) {
        memcpy(stack+2*(*depth),&menu_layout->width,8);
        ++*depth;
    }
    menu_layout->width = 192;
    menu_layout->height = 24;
    menu_layout->next_shortcut = 41;
    if (menu_button((const unsigned char *)"Back")) page = 0;
    menu_layout->x = 32;
    menu_layout->y += 64;
    menu_selectable((const unsigned char *)"Female",&word(0x151E461E8),0);
    menu_selectable((const unsigned char *)"Male",&word(0x151E461E8),1);
    menu_slider((const unsigned char *)"Head",&word(0x151E461EC),0,4,1);
    menu_slider((const unsigned char *)"Eyes",&word(0x151E461FC),0,7,1);
    menu_slider((const unsigned char *)"Hair",&word(0x151E461F8),0,8,1);
    menu_slider((const unsigned char *)"Hair Color",&word(0x151E461F4),0,11,1);
    menu_slider((const unsigned char *)"Skin",&word(0x151E461F0),0,5,1);
    if (*depth > 0) {
        --*depth;
        memcpy(&menu_layout->width,stack+2*(*depth),8);
    }
}

static void build_menu(ClientLoopHooks hooks)
{
    if (page == 3) client_options();
    else if (live) edit_chat();
    else {
        switch (page) {
        case 0: menu_main(hooks.autostart,hooks.mode,hooks.stage); break;
        case 1: menu_servers(); break;
        case 2: menu_connect(); break;
        case 4: menu_host(hooks.autostart,hooks.mode); break;
        case 5: appearance_menu(); break;
        case 6: menu_back(); break;
        default: page = 0; return;
        }
    }
    if (live) pause_input(local_player,0);
}

static void update_item_displays(void)
{
    const uint64_t display_types = 0x18420000000ULL;
    for (int i = 0; i < 1024; ++i) {
        int kind = item(0x182BBB194,i);
        if (!item(0x182BBB180,i) || (unsigned)kind > 40 || !(display_types & (1ULL<<kind))) continue;
        int *display = &item(0x182BBB4BC,i);
        if (display[0] != -1) continue;
        display[0] = sub_1400A4560();
        if (display[0] < 0) continue;
        display[1] = 0;
        int *entry = &word(0x182A7D580)+3*display[0];
        entry[0] = 1;
        entry[1] = i;
        entry[2] = kind;
    }
    for (int i = 0; i < 256; ++i) {
        int *entry = &word(0x182A7D580)+3*i;
        if (!entry[0]) continue;
        int id = entry[1], kind = entry[2];
        if (!item(0x182BBB180,id) || item(0x182BBB194,id) != kind) {
            if (item(0x182BBB4BC,id) == i) item(0x182BBB4BC,id) = -1;
            entry[0] = 0;
            continue;
        }
        if (item(0x182BBB4C0,id) && kind != 40) continue;
        int texture = (&word(0x183EBF180))[i];
        switch (kind) {
        case 39: render_editor_text(id,texture); break;
        case 40: render_tile_preview(id,texture); break;
        case 34: render_text_page(id,texture); break;
        case 29: render_readme_page(id,texture); break;
        }
        item(0x182BBB4C0,entry[1]) = 1;
    }
}

static void update_world_blocks(void)
{
    for (int i = 0; i < 4096; ++i) {
        int *block = &word(0x154161240)+6930*i;
        if (!block[0]) continue;
        if (block[6153]) {
            sub_14000C4C0(i);
            for (int j = 0; j < 4; ++j) {
                int id = block[6146+j];
                block[6146+j] = -1;
                if ((unsigned)id >= 1024) continue;
                (&word(0x151E46224))[8969*id] = -1;
                sub_1401941F0(0,id);
                sub_1401941F0(3,id);
                sub_1401941F0(5,id);
            }
            block[6153] = 0;
            if (i == 1008) ++word(0x18402CC00);
        }
        if (block[6154]) sub_140017910(i);
    }
}

static void camera_rotate(float yaw, float pitch)
{
    static const float identity[] = {1,0,0,0,1,0,0,0,1};
    memcpy(camera_axes,identity,sizeof identity);
    math_mat3_rotate_rows(camera_axes,camera_axes+3,yaw);
    math_mat3_rotate_rows(camera_axes,camera_axes,pitch);
}

static void camera_saved_view(int view)
{
    const float *saved = &scalar(0x183F7C360)+7*view;
    memcpy(camera_position,saved,12);
    camera_rotate(saved[3],saved[4]);
}

static void camera_free_view(void)
{
    float *eye = &scalar(0x183F7C37C);
    memcpy(camera_position,eye,12);
    camera_zoom = 1;
    camera_rotate(eye[3],eye[4]);
    for (int axis = 0; axis < 3; ++axis)
        camera_position[axis] += eye[5]*camera_axes[6+axis];
    camera_pan[0] = camera_pan[2] = 0;
}

static void update_player_camera(void)
{
    int h = local_human();
    if (!game_unknown_189f0eea0) {
        int follow = h >= 0 && (human(0x18329E344,h) > 0 || watch_delay > 0);
        if (h >= 0 && human(0x18329E344,h) > 0) watch_delay = 180;
        else if (watch_delay > 0) {
            if (h >= 0) watched = h;
            --watch_delay;
        }
        if (follow) {
            const float *view = &SR_GLOBAL(float,0x18430A648ULL+1376LL*h);
            memcpy(camera_position,view,12);
            camera_zoom = 1-SR_GLOBAL(float,0x151620D9CULL+14388LL*local_player);
            memcpy(camera_axes,word(0x183EBFD44) ? &scalar(0x183F7C5A4) : view+3,36);
            for (int axis = 0; axis < 3; ++axis) {
                float offset = camera_axes[3+axis]*.0625f;
                camera_position[axis] = (camera_position[axis]-offset)+offset;
            }
            memcpy(camera_pan,&human(0x18329E8EC,h),12);
            return;
        }
        if (watch_delay) return;
    }
    if (game_unknown_189f0eea0 || (local_player == -1 && !replay_active)) {
        camera_saved_view(game_unknown_189f0eea0 ? 2 : 0);
        camera_zoom = 1;
        memset(camera_pan,0,12);
        return;
    }
    camera_free_view();
    if (watched != -1 && !human(0x18329E308,watched)) watched = -1;
    int view = word(0x144CBFAC4);
    if (replay_active && view != 1) {
        camera_saved_view(view);
        camera_zoom = 1-(&scalar(0x183F7C360))[7*view+5];
        return;
    }
    int can_watch = replay_active || game_type == 3 || (unsigned)(game_type-5) <= 2 ||
        (game_type == 4 && local_player >= 0 && player(0x151620C94,local_player));
    if (!can_watch || watched < 0) return;
    memcpy(&scalar(0x183F7C37C),&SR_GLOBAL(float,0x18430A54CULL+1376LL*watched),12);
    camera_free_view();
    memcpy(camera_pan,&human(0x18329E394,watched),12);
}

static void render_world(void)
{
    update_item_displays();
    update_world_blocks();
    render_scene_interpolate();
    update_player_camera();
    if (word(0x16B165F6C)) {
        camera_saved_view(0);
        camera_zoom = 1;
        memset(camera_pan,0,12);
    }
    sub_14011FD00(); /* Client wrapper retains the debug frame capture hook. */
}

static void route_local_voice(void)
{
    word(0x1ABC2D9DC) = watched;
    sub_14002DB60(255,local_player);
    for (int i = 0; i < 8; ++i) {
        const int *route = &word(0x1ABC2D89C)+10*i;
        int *peer = &word(0x189C1DC80)+96401*i;
        int *lengths = &word(0x189C3BCC0)+96401*i;
        peer[0] = route[0];
        if (!route[0]) {
            memset(lengths,0,64*sizeof(int));
            continue;
        }
        int source = route[1];
        peer[2] = source;
        peer[4] = route[2];
        peer[5] = route[3];
        int *codec = &word(0x187BDE860)+32901*source;
        (&word(0x189C3BCB8))[96401*i] = codec[3];
        unsigned char *packets = (unsigned char *)(&word(0x189C3BEC0)+96401*i);
        for (int packet = 0; packet < 64; ++packet) {
            unsigned size = codec[69+packet];
            lengths[packet] = size;
            lengths[64+packet] = codec[5+packet];
            if (size <= 2048) memcpy(packets+2048*packet,(unsigned char *)(codec+133)+2048*packet,size);
        }
    }
}

static unsigned canvas_framebuffer(void)
{
    return (&word(0x183E990C0))[2*word(0x183E97744)];
}

static void draw_chat(void)
{
    if (!chat_open) return;
    static const char *modes[] = {"Whisper:","Say:","Yell:"};
    unsigned mode = word(0x183E93544);
    const char *label = local_player < 0 ? "Chat:" : mode < 3 ? modes[mode] : NULL;
    if (label) text_draw(label,4,320,16,0,1,1,1,1,NULL);
}

static void draw_hud(void)
{
    glBindFramebuffer(GL_FRAMEBUFFER,canvas_framebuffer());
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,
                           client_texture_records[word(0x183EBE430)].gl_name,0);
    if (!live || page == 3) {
        glClearColor(9.f/255,16.f/255,21.f/255,0);
        glClear(0x4000);
    }
    camera_begin_2d();
    if (live && page != 3) {
        extern float cryptic[180]; if (!cryptic[0] && !toggle_183f7aee0 && game_state && local_player != -1) hud_status(local_player);
        if (!toggle_183f7aee0) render_scene_voice_indicators();
        if (!word(0x183F7AEE4)) render_scene_speech_labels();
    }
    camera_begin_2d();
    if (live && page != 3 && !toggle_183f7aee0) hud_round();
    renderer_current_font = 2;
    draw_chat();
    camera_begin_2d();
    if (live && page != 3) {
        if (game_state == 2 && effect_183f7aed8 > 0) {
            glBindTexture(GL_TEXTURE_2D,renderer_white_texture);
            renderer_draw_textured_rect(0,0,1024,576,0,0,0,0,effect_183f7aed8);
        }
        if (replay_active && game_state == 3)
            text_draw("Replay End",512,240,16,1,1,1,1,1,NULL);
    }
    camera_begin_2d();
    if (live && page != 3 && local_player >= 0 &&
        (game_type == 3 || (unsigned)(game_type-5) <= 2) && game_state == 2 &&
        local_human() == -1 && !toggle_183f7aee0)
        menu_spectator();
    if (toggle_151e461d4) menu_network_stats();
    text_draw("Mic:/i",4,64,12,32,1,1,1,effect_183f7aedc,(uint64_t[]){word(0x151E461DC)});
    if (live || page == 3) menu_waveform(local_player < 0 ? 0 : local_player);
    if (!live) {
        switch (page) {
        case 0: menu_version(); break;
        case 1: menu_server_headings(); break;
        case 2: menu_connecting(); break;
        case 5: render_frame_character_preview(); break;
        case 6: menu_credits(); break;
        }
        menu_auth_status();
    } else if (page != 3 && toggle_151e461d0) hud_context_help();
    menu_present(live && !menu_active);
}

static void measure_frame(void)
{
    int *history = &word(0x16B27DF8C);
    int *cursor = &word(0x16B27DF88);
    int elapsed = SDL_GetTicks()-word(0x16B27DF80);
    history[*cursor] = elapsed;
    if (elapsed > word(0x16B27E08C)) word(0x16B27E08C) = elapsed;
    *cursor = (*cursor+1)&31;
    float even[4] = {0}, odd[4] = {0};
    for (int i = 0; i < 32; i += 8) {
        for (int j = 0; j < 4; ++j) {
            even[j] += history[i+j];
            odd[j] += history[i+j+4];
        }
    }
    float sum[4];
    for (int i = 0; i < 4; ++i) sum[i] = even[i]+odd[i];
    scalar(0x16B27E090) = ((sum[0]+sum[2])+(sum[1]+sum[3]))*.03125f;
}

static void advance_frame(void)
{
    word(0x1A4D2DD04) = 0;
    if (!live) return;
    int wait = !game_connected && (replay_active || !word(0x151E46204));
    int stepped = game_frame(1);
    for (int tries = 0; !stepped && tries < 20; ++tries) {
        if (wait) SDL_Delay(1);
        stepped = game_frame(1);
    }
    int extra = 4;
    if (!game_connected && replay_active) {
        if (SR_GLOBAL(unsigned char,0x183F7C969ULL)) extra = 16;
        if (SR_GLOBAL(unsigned char,0x183F7C96AULL)) extra = 64;
    }
    for (int i = 0; i < extra; ++i) game_frame(1);
    if (!game_connected && !replay_active && !word(0x151E46204)) {
        for (int i = 0; !word(0x1A4D2DD04) && i < 50; ++i) {
            game_frame(1);
            SDL_Delay(1);
        }
    }
}

static void present(void)
{
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    glClearColor(0,0,0,0);
    glClear(0x4000);
    int x = window_width > render_width ? (window_width-render_width)/2 : 0;
    int y = window_height > render_height ? (window_height-render_height)/2 : 0;
    glBindFramebuffer(0x8CA8,canvas_framebuffer()); /* read framebuffer */
    glBindFramebuffer(0x8CA9,0); /* draw framebuffer */
    blit(0,0,render_width,render_height,x,y,x+render_width,y+render_height,0x4000,0x2600);
    glBindFramebuffer(0x8CA8,0);
    sub_140198EF3();
}

void client_run(ClientLoopHooks hooks)
{
    startup(hooks);
    while (exit_state <= 1 && !word(0x160FC47C0)) {
        poll_frame();
        build_menu(hooks);
        if (live && page != 3) render_world();
        word(0x1A4D2DD04) = 0;
        if (live && game_connected) route_local_voice();
        sub_14014FCF0(camera_position,(unsigned *)camera_axes,(unsigned *)camera_pan);
        sub_14009E210(local_player == -1 ? 0 : local_player);
        if (local_player != -1) player(0x151620CA4,local_player) = !muted(local_player);

        draw_hud();
        measure_frame();
        advance_frame();
        present();
    }
    if (live) sub_140095FC0(0,0,0);
    closesocket_sr(word(0x18539D3C8));
    word(0x18539D3A8) = 0;
    audio_voice_shutdown();
}
