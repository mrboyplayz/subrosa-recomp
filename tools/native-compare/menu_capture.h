#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include "nc.h"
#include "menu_widgets.h"
#include "menu_draw.h"
#include "renderer.h"
#include "text.h"
#include "gl.h"

#ifdef NC_NATIVE
#define REPLACE(address, function, capture) nc_redirect(address, capture)
#else
static void replace_entry(uintptr_t address, void *replacement)
{
    DWORD old;
    VirtualProtect((void *)address, 16, PAGE_EXECUTE_READWRITE, &old);
    nc_redirect(address, replacement);
    VirtualProtect((void *)address, 16, old, &old);
}
#define REPLACE(address, function, capture) replace_entry((uintptr_t)function, capture)
#endif

static void record_rect(float x, float y, float w, float h, int flags, float r, float g, float b, float a)
{
    nc_line("rect %d", flags);
    nc_floats("data", (float[]){x,y,w,h,r,g,b,a}, 8);
}

static void record_text(const char *s, float x, float y, float size, int flags,
                        float r, float g, float b, float a, ...)
{
    nc_line("text %s %d %d", s, flags, renderer_current_font);
    nc_floats("style", (float[]){x,y,size,r,g,b,a}, 7);
    if (!strcmp(s, "ALPHA /i/c") || !strcmp(s, "Alpha /i/c") || !strcmp(s, "/i///i")) {
        va_list ap;
        va_start(ap, a);
#ifdef NC_NATIVE
        unsigned major = va_arg(ap, unsigned);
        unsigned suffix = va_arg(ap, unsigned);
#else
        const uint64_t *args = va_arg(ap, const uint64_t *);
        unsigned major = args[0], suffix = args[1];
#endif
        va_end(ap);
        nc_line("version %u %u", major, suffix);
    }
    else if (strstr(s, "/i") || strstr(s, "/I") || !strcmp(s, "/u") || !strcmp(s, "/f")) {
        va_list ap;
        va_start(ap, a);
#ifdef NC_NATIVE
        uint64_t arg = va_arg(ap, uint64_t);
#else
        uint64_t arg = *va_arg(ap, const uint64_t *);
#endif
        va_end(ap);
        nc_line("arg %llx", (unsigned long long)(strcmp(s, "/f") ? (uint32_t)arg : arg));
    }
}
static void record_bind(unsigned type, unsigned texture) { nc_line("bind %x %u", type, texture); }
static void begin(void) { nc_line("begin"); }
static int accept;
static unsigned push(float x, float y, float width, float height)
{
    nc_floats("clip", (float[]){x,y,width,height}, 4);
    return accept;
}
static void pop(void) { nc_line("pop"); }
static void disable(unsigned type) { nc_line("disable %x", type); }
static void capture_menu(void)
{
    nc_map_image();
    REPLACE(0x14006D660, renderer_draw_flat_rect, record_rect);
    REPLACE(0x14006CFF0, renderer_draw_textured_rect, record_rect);
    REPLACE(0x14006D930, text_draw, record_text);
    REPLACE(0x14007BB00, camera_begin_2d, begin);
    REPLACE(0x140075460, menu_push_clip, push);
    *(void **)slot_glBindTexture = record_bind;
    SR_GLOBAL(void *, 0x144980D60ULL) = disable;
}
