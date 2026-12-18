#include "client_startup.h"
#include "menu.h"
#include "render_support.h"
#include "../rebuild/client_window_mode.h"
#include <stdio.h>

typedef struct DeviceSpec {
    int frequency;
    uint16_t format;
    uint8_t channels, silence;
    uint16_t samples, padding;
    unsigned size;
    void (*callback)(void *, unsigned char *, int);
    void *userdata;
} DeviceSpec;

extern unsigned SDL_OpenAudioDevice(const char *, int, const DeviceSpec *, DeviceSpec *, int);
extern void SDL_CloseAudioDevice(unsigned);
extern void SDL_PauseAudioDevice(unsigned, int);
extern int SDL_GL_SetSwapInterval(int);
extern void sr_audio_output_callback(void *, unsigned char *, int);
extern void sr_audio_capture_write(void *, unsigned char *, int);
extern int64_t sr_DrawMenuTextBox(unsigned char *, int64_t, unsigned, unsigned);
extern int64_t sr_DrawMenuList(unsigned char *,float,float,float,unsigned,int,unsigned *,int64_t,unsigned,unsigned);
extern char Parameters[7];

#define key_capture SR_GLOBAL(int, 0x1449815C4ULL)
#define talk_key SR_GLOBAL(int, 0x151E461C8ULL)
#define talk_button SR_GLOBAL(unsigned, 0x151E461CCULL)
#define key_name(i) (&SR_GLOBAL(char, 0x15414F240ULL + 16LL*(i)))
#define event_read SR_GLOBAL(unsigned, 0x1B0032404ULL)
#define event_write SR_GLOBAL(unsigned, 0x1B0032400ULL)

typedef struct DeviceList {
    unsigned current, selected, count;
    char names[64][512];
} DeviceList;

static void choose_device(const char *title, DeviceList *list)
{
    sr_DrawMenuList((unsigned char *)title, 240, 256, 240, 0x42000000, 0, &list->selected,
                    (int64_t)list->names, 512, list->count);
    menu_label((const unsigned char *)Parameters);
}

static void apply_device(DeviceList *list, unsigned *device, int capture)
{
    if (list->current == list->selected)
        return;
    if (*device) {
        SDL_PauseAudioDevice(*device, 1);
        SDL_CloseAudioDevice(*device);
    }
    DeviceSpec desired = {0}, obtained;
    desired.frequency = 48000;
    desired.samples = 1024;
    desired.format = capture ? 0x8010 : 0x8120;
    desired.channels = capture ? 1 : 2;
    desired.callback = capture ? sr_audio_capture_write : sr_audio_output_callback;
    const char *name = list->selected ? list->names[list->selected] : NULL;
    *device = SDL_OpenAudioDevice(name, capture, &desired, &obtained, 0);
    if (*device)
        SDL_PauseAudioDevice(*device, 0);
    list->current = list->selected;
}

static void choose_talk_key(void)
{
    char mouse[32];
    const char *label = "";
    if (key_capture)
        label = "Press a key or mouse button";
    else if (talk_key)
        label = key_name(talk_key);
    else if (talk_button) {
        int button = 0;
        for (int i = 0; i < 8; ++i)
            if (talk_button == (1u << i))
                button = i+1;
        snprintf(mouse, sizeof mouse, "Mouse %d", button);
        label = mouse;
    }
    menu_selectable((const unsigned char *)label, &key_capture, 1);
    if (!key_capture)
        return;
    while (event_read != event_write) {
        const int *event = &SR_GLOBAL(int, 0x1B0032408ULL + 20*event_read);
        int key = event[1];
        if (event[0]) {
            if (key >= 0 && key < 323 && *key_name(key))
                talk_key = key;
            key_capture = 0;
        } else if (key == 41) {
            key_capture = 0;
        }
        event_read = (event_read+1)&1023;
    }
    for (unsigned bit = 1; bit <= 0x8000; bit <<= 1) {
        if (SR_GLOBAL(unsigned, 0x1B00323F8ULL) & bit) {
            if (bit >= 8) {
                talk_key = 0;
                talk_button = bit;
            }
            key_capture = 0;
        }
    }
}

static void mode_toggle(const char *name, unsigned *selected, unsigned mode)
{
    *selected = sr_recomp_window_mode == mode;
    if (menu_toggle((const unsigned char *)name, selected)) {
        sr_recomp_window_set(SR_GLOBAL(void *, 0x160FC47C8ULL), *selected ? mode : 0, 1);
        SR_GLOBAL(unsigned, 0x160FC4804ULL) = sr_recomp_window_mode != 0;
    }
}

/* 0x1400FEB50. Includes the checkout's borderless and fullscreen extension. */
void client_options(void)
{
    DeviceList *out = &SR_GLOBAL(DeviceList, 0x144970C98ULL);
    DeviceList *in = &SR_GLOBAL(DeviceList, 0x144978CA4ULL);
    if (!key_capture)
        menu_layout->next_shortcut = 41;
    menu_layout->width = 160;
    menu_layout->height = 20;
    if (menu_button((const unsigned char *)"Back"))
        SR_GLOBAL(int, 0x183EBFAA4ULL) = 0;
    menu_layout->x = 4;
    menu_layout->y = 64;
    menu_layout->width = 240;
    menu_layout->height = 32;
    mode_toggle("Borderless", &sr_borderless_selected, 1);
    mode_toggle("Fullscreen", &sr_fullscreen_selected, 2);
    unsigned *vsync = &SR_GLOBAL(unsigned, 0x151E461D8ULL);
    if (menu_toggle((const unsigned char *)"V-Sync", vsync))
        SDL_GL_SetSwapInterval(*vsync);
    menu_toggle((const unsigned char *)"Frame Smoothing", &SR_GLOBAL(unsigned, 0x151E46204ULL));
    menu_toggle((const unsigned char *)"Sprite Models", &SR_GLOBAL(unsigned, 0x151E46208ULL));
    menu_label((const unsigned char *)Parameters);
    menu_label((const unsigned char *)Parameters);
    menu_toggle((const unsigned char *)"Invert Mouse", &SR_GLOBAL(unsigned, 0x151E46198ULL));
    menu_toggle((const unsigned char *)"Use advanced inventory", &SR_GLOBAL(unsigned, 0x151E46200ULL));
    menu_layout->x = 512;
    menu_layout->y = 64;
    menu_slider((const unsigned char *)"Sound Volume", &SR_GLOBAL(int, 0x151E4615CULL), 0, 100, 10);
    choose_device("Audio Output", out);
    choose_device("Audio Input", in);
    unsigned *push = &SR_GLOBAL(unsigned, 0x151E461C4ULL);
    menu_toggle((const unsigned char *)"Use Push to Talk", push);
    if (!*push)
        sr_DrawMenuTextBox((unsigned char *)"Voice Min", (int64_t)&SR_GLOBAL(int, 0x151E461BCULL), 16, 16384);
    choose_talk_key();
    menu_label((const unsigned char *)Parameters);
    menu_label((const unsigned char *)Parameters);
    sr_DrawMenuTextBox((unsigned char *)"Port", (int64_t)&SR_GLOBAL(int, 0x151E45940ULL), 0, 65535);
    sr_DrawMenuTextBox((unsigned char *)"Bandwidth", (int64_t)&SR_GLOBAL(int, 0x151E45944ULL), 10000, 1000000000);
    menu_label((const unsigned char *)Parameters);
    if (menu_button((const unsigned char *)"Copy System Info"))
        render_copy_diagnostics();
    apply_device(out, &SR_GLOBAL(unsigned, 0x140404A88ULL), 0);
    apply_device(in, &SR_GLOBAL(unsigned, 0x1404C4A98ULL), 1);
}
