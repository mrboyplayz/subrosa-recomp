// NC_WRAPPERS: 14009C040 14009C680 14009CD10 14009D210 14009DA10
#include <string.h>
#include <windows.h>
#include "gl.h"
#include "nc.h"
#include "render_generated_text.h"
#include "render_maps.h"
#include "renderer.h"
#include "text.h"

#ifdef NC_NATIVE
#define tile_preview ((void (*)(int, int))NC_ADDR(0x14009C040))
#define editor_text ((void (*)(int, int))NC_ADDR(0x14009C680))
#define text_page ((void (*)(int, int))NC_ADDR(0x14009CD10))
#define readme_page ((void (*)(int, int))NC_ADDR(0x14009D210))
#define street_name ((void (*)(int, int))NC_ADDR(0x14009DA10))
#elif defined(NC_CLIENT_WRAPPERS)
double sub_14009C040(int, int);
long long sub_14009C680(int, int);
long long sub_14009CD10(int, int);
long long sub_14009D210(int, int);
double sub_14009DA10(int, int);
#define tile_preview sub_14009C040
#define editor_text sub_14009C680
#define text_page sub_14009CD10
#define readme_page sub_14009D210
#define street_name sub_14009DA10
#else
#define tile_preview render_tile_preview
#define editor_text render_editor_text
#define text_page render_text_page
#define readme_page render_readme_page
#define street_name render_street_name_texture
#endif

static int logging;

static void record_free(void *pointer)
{
    if (logging)
        nc_line("free %llx", (unsigned long long)(uintptr_t)pointer);
}

#ifndef NC_NATIVE
void free(void *pointer)
{
    record_free(pointer);
}
#endif

static void record_viewport(GLint x, GLint y, GLsizei w, GLsizei h)
{
    nc_line("viewport %d %d %d %d", x, y, w, h);
}
static void record_framebuffer(GLenum target, GLuint name)
{
    nc_line("framebuffer %x %u", target, name);
}
static void record_attachment(GLenum target, GLenum slot, GLenum texture, GLuint name, GLint level)
{
    nc_line("attachment %x %x %x %u %d", target, slot, texture, name, level);
}
static void record_enable(GLenum state) { nc_line("enable %x", state); }
static void record_disable(GLenum state) { nc_line("disable %x", state); }
static void record_blend(GLenum s, GLenum d) { nc_line("blend %x %x", s, d); }
static void record_depth(GLboolean write) { nc_line("depth %u", write); }
static void record_mask(GLboolean r, GLboolean g, GLboolean b, GLboolean a)
{
    nc_line("mask %u %u %u %u", r, g, b, a);
}
static void record_clear(GLenum mask) { nc_line("clear %x", mask); }
static void record_clear_color(GLfloat r, GLfloat g, GLfloat b, GLfloat a)
{
    const float values[] = {r, g, b, a};
    nc_floats("clear rgba", values, 4);
}
static void record_bind(GLenum target, GLuint name) { nc_line("bind %x %u", target, name); }
static void record_sampler(GLenum target, GLenum key, GLint value)
{
    nc_line("sampler %x %x %x", target, key, value);
}
static void record_sampler_float(GLenum target, GLenum key, GLfloat value)
{
    nc_line("sampler float %x %x", target, key);
    nc_floats("value", &value, 1);
}
static void record_mipmap(GLenum target) { nc_line("mipmap %x", target); }
static void record_image(GLenum target, GLint level, GLint internal, GLsizei w, GLsizei h,
                         GLint border, GLenum format, GLenum type, const void *pixels)
{
    nc_line("image %x %d %x %d %d %d %x %x %llx", target, level, internal, w, h, border,
            format, type, (unsigned long long)(uintptr_t)pixels);
}
static void record_flush(void)
{
    const RendererBatch *batch = renderer_batch;
    int count = batch->vertex_count;
    nc_line("flush %d %d %d %016llx", batch->primitive, count, batch->floats_per_vertex,
            (unsigned long long)nc_hash(batch->vertex_data, (size_t)count * batch->floats_per_vertex * sizeof(float)));
    nc_floats("batch rgba", batch->color, 4);
    nc_floats("batch uv", batch->texcoord, 2);
    renderer_batch->vertex_count = 0;
}
static void record_text(const char *text, float x, float y, float size, int flags, float r, float g,
                        float b, float opacity, const uint64_t *args)
{
    (void)args;
    const float values[] = { x, y, size, r, g, b, opacity };
    nc_line("text %u font %d %016llx", flags, renderer_current_font,
            (unsigned long long)nc_hash(text, strlen(text)));
    nc_floats("text geometry and rgba", values, 7);
}

#ifdef NC_NATIVE
static void record_native_text(const char *text, uint32_t x, uint32_t y, uint32_t size, int flags,
                               float r, float g, float b, float opacity)
{
    float lanes[3];
    uint32_t bits[] = { x, y, size };
    memcpy(lanes, bits, sizeof lanes);
    record_text(text, lanes[0], lanes[1], lanes[2], flags, r, g, b, opacity, NULL);
}
#endif

static void install_recorders(void)
{
    *(void **)slot_glViewport = record_viewport;
    *(void **)slot_glBindFramebuffer = record_framebuffer;
    *(void **)slot_glFramebufferTexture2D = record_attachment;
    *(void **)slot_glBindTexture = record_bind;
    *(void **)slot_glGenerateMipmap = record_mipmap;
    SR_GLOBAL(void *, 0x144980D68ULL) = record_enable;
    SR_GLOBAL(void *, 0x144980D60ULL) = record_disable;
    SR_GLOBAL(void *, 0x144980D58ULL) = record_depth;
    SR_GLOBAL(void *, 0x144980D50ULL) = record_mask;
    SR_GLOBAL(void *, 0x144980D30ULL) = record_clear_color;
    SR_GLOBAL(void *, 0x144980D28ULL) = record_clear;
    SR_GLOBAL(void *, 0x144980D80ULL) = record_blend;
    SR_GLOBAL(void *, 0x144980D00ULL) = record_sampler;
    SR_GLOBAL(void *, 0x144980CF0ULL) = record_sampler_float;
    SR_GLOBAL(void *, 0x144980D18ULL) = record_image;
#ifdef NC_NATIVE
    nc_redirect(0x14023ACE4, record_free);
    nc_redirect(0x14006E0D0, record_flush);
    nc_redirect(0x14006D930, record_native_text);
#else
    DWORD old;
    VirtualProtect((void *)renderer_batch_flush, 16, PAGE_EXECUTE_READWRITE, &old);
    nc_redirect((uintptr_t)renderer_batch_flush, record_flush);
    VirtualProtect((void *)text_draw, 16, PAGE_EXECUTE_READWRITE, &old);
    nc_redirect((uintptr_t)text_draw, record_text);
#endif
}

static void write_page(int kind, int source, int n)
{
    char *page = &SR_GLOBAL(char, 0x182BBB4E8ULL) + (int64_t)source * 0x1B80;
    memset(page, 0, 0x1B80);
    if (kind == 0 || kind == 1) {
        int32_t coordinates[] = { (int32_t)nc_rand(), n % 32, n % 3 ? (int32_t)nc_rand() : -1 };
        memcpy(page, coordinates, sizeof coordinates);
        for (int i = 0; i < 32; ++i) {
            if ((i + n) % 3)
                memcpy(page + 12 + i * 64, "TEXT+123", 9);
            memset(page + 12 + 2048 + i * 64, 33 + i, 8);
        }
        return;
    }
    switch (n % 6) {
    case 0: break;
    case 1: memcpy(page, "One\nTwo\nThree", 14); break;
    case 2: memcpy(page, "\n\nABC\n\nXYZ\n", 12); break;
    case 3: memset(page, 'n', 1023); break;
    case 4:
        memset(page, 'x', 1024);
        page[900] = '\n';
        page[1024] = 'y';
        break;
    default:
        for (int i = 0, count = (int)nc_rand_below(1023); i < count; ++i)
            page[i] = nc_chance(40) ? '\n' : (char)('A' + nc_rand_below(26));
        break;
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    install_recorders();
    logging = 1;
    for (int n = 0; n < nc_cases(5000); ++n) {
        nc_seed((uint64_t)n + 1);
        int kind = n % 5, variant = n / 5;
        int texture = 10 + (int)nc_rand_below(4);
        int source = (int)nc_rand_below(2);
        int camera_case = variant % 3;
        int32_t *fb_slot = &SR_GLOBAL(int32_t, 0x183E97790ULL);
        uint32_t *fb_names = &SR_GLOBAL(uint32_t, 0x183E990C0ULL);
        *fb_slot = variant % 7;
        fb_names[2 * *fb_slot] = (uint32_t)nc_rand();
        renderer_white_texture = (uint32_t)nc_rand();
        renderer_current_font = variant % 3;
        SR_GLOBAL(int32_t, 0x182A7CFE8ULL) = variant % 4;
        SR_GLOBAL(int32_t, 0x183EBFA88ULL) = 14;
        SR_GLOBAL(uint32_t, 0x1519AE8C4ULL) = (uint32_t)nc_rand();
        texture_records[14].gl_name = (uint32_t)nc_rand();
        SR_GLOBAL(int32_t, 0x1665C4B40ULL) = variant % 33 - 1;
        float *colors = &SR_GLOBAL(float, 0x1665C4B44ULL);
        for (int i = 0; i < 32 * 6; ++i)
            colors[i] = nc_float_plain(-2.0f, 4.0f);
        memset(&texture_records[texture], 0xa5, sizeof(TextureRecord));
        texture_records[texture].gl_name = (uint32_t)nc_rand();
        texture_records[texture].pixels[0] = variant % 2 ? 0x12340 : 0;
        renderer_display->letterboxed = camera_case != 0;
        renderer_display->window_width = 1080 + variant % 341;
        renderer_display->window_height = 768 + (variant % 273);
        renderer_display->letterbox_width = 800;
        renderer_display->letterbox_height = 450;
        renderer_canvas_width = variant % 2 ? 1024.0f : 1200.0f;
        renderer_canvas_height = variant % 2 ? 576.0f : 700.0f;
        renderer_batch->color[0] = 0.25f;
        renderer_batch->color[1] = 0.375f;
        renderer_batch->color[2] = 0.625f;
        renderer_batch->color[3] = 0.75f;
        renderer_batch->texcoord[0] = 0.125f;
        renderer_batch->texcoord[1] = 0.5f;
        write_page(kind, source, variant);
        if ((kind == 0 || kind == 1) && variant % 7 == 0)
            source = -1;
        nc_line("case %d %d %d", kind, source, texture);
        switch (kind) {
        case 0: tile_preview(source, texture); break;
        case 1: editor_text(source, texture); break;
        case 2: text_page(source, texture); break;
        case 3: readme_page(source, texture); break;
        case 4: street_name(texture, variant % 17); break;
        }
        nc_line("record %016llx", (unsigned long long)nc_hash(&texture_records[texture], sizeof(TextureRecord)));
        nc_line("camera %016llx", (unsigned long long)nc_hash(renderer_camera, sizeof(RendererCamera)));
        nc_line("scratch %d %d font %d", render_map_scratch_width, render_map_scratch_height, renderer_current_font);
        nc_floats("width", &renderer_canvas_width, 1);
        nc_floats("height", &renderer_canvas_height, 1);
    }
    return 0;
}
