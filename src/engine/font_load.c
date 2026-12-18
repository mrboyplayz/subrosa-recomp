#include "font_load.h"
#include "camera.h"
#include "crt.h"
#include "gl.h"
#include "render_maps.h"
#include "texture_load.h"
#include "text_helpers.h"
#include <stdio.h>
#include <string.h>

#define parameter SR_GL_STATE_SLOT(0x144980D00ULL, void (*)(GLenum, GLenum, GLint))
#define upload SR_GL_STATE_SLOT(0x144980D18ULL, void (*)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *))

extern int64_t crt_fopen(const char *, const char *);
extern int64_t crt_fclose(int64_t);
extern int64_t sub_14020C4A8(int64_t, int, unsigned);
extern int ftell_sr(FILE *);
extern size_t fread_sr(void *, size_t, size_t, FILE *);
extern int64_t sub_14006EDD0(void);

typedef struct BakedGlyph {
    uint16_t x0, y0, x1, y1;
    float xoff, yoff, advance;
} BakedGlyph;
extern int64_t sub_140177E50(const void *, unsigned, float, void *, int, int, int, int, BakedGlyph *);

static void upload_rgba(unsigned texture, int width, int height, const void *pixels, int nearest)
{
    glBindTexture(GL_TEXTURE_2D, texture);
    parameter(GL_TEXTURE_2D, 0x2802, 0x812f);
    parameter(GL_TEXTURE_2D, 0x2803, 0x812f);
    parameter(GL_TEXTURE_2D, 0x2800, 0x2601);
    parameter(GL_TEXTURE_2D, 0x2801, 0x2601);
    if (nearest) {
        parameter(GL_TEXTURE_2D, 0x2800, 0x2600);
        parameter(GL_TEXTURE_2D, 0x2801, 0x2600);
    }
    upload(GL_TEXTURE_2D, 0, 6408, width, height, 0, 6408, 5121, pixels);
}

static void install_atlas(RendererFont *font, int nearest)
{
    int width = font->width = render_map_scratch_width;
    int height = font->height = render_map_scratch_height;
    crt_free(font->pixels);
    font->pixels = crt_malloc(4LL*width*height);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int i = x + y*width;
            font->pixels[i] = y < (height>>4) && x < (width>>4) ? UINT32_MAX : render_map_scratch_pixels[i];
        }
    }
    glGenTextures(1, &font->texture);
    upload_rgba(font->texture, width, height, font->pixels, nearest);
}

static void install_cursor(RendererFont *font)
{
    glGenTextures(1, &font->cursor_texture);
    if (texture_read_client_pixels("texture/mouse01.png"))
        upload_rgba(font->cursor_texture, render_map_scratch_width, render_map_scratch_height,
                    render_map_scratch_pixels, 0);
    font->loaded = 1;
}

static void coordinates(RendererFont *font, int i, float l, float t, float r, float b)
{
    float uv[8] = {l,t, r,t, r,b, l,b};
    memcpy(font->uv[i], uv, sizeof uv);
}

/* 0x140078610 */
int font_load_bitmap(unsigned index, const char *name, int flags)
{
    if (index >= 64)
        return 0;
    char path[1024];
    snprintf(path, sizeof path, "font/%s.png", name);
    if (!texture_read_client_pixels(path))
        return 0;
    RendererFont *font = renderer_fonts + index;
    install_atlas(font, flags & 1);
    snprintf(path, sizeof path, "font/%s.csv", name);
    text_scan->length = 0;
    int64_t handle = crt_fopen(path, "rb");
    if (handle) {
        sub_14020C4A8(handle, 0, SEEK_END);
        text_scan->length = ftell_sr((FILE *)handle);
        sub_14020C4A8(handle, 0, SEEK_SET);
        if (text_scan->length > 1048574)
            text_scan->length = 1048574;
        fread_sr(text_scan->data, text_scan->length, 1, (FILE *)handle);
        text_scan->data[text_scan->length] = 0;
        crt_fclose(handle);
    }
    float height = 64;
    text_scan->position = 0;
    if (text_scan_past((const unsigned char *)"Cell Height,"))
        height = (float)(int)sub_14006EDD0();
    for (int i = 0; i < 256; ++i) {
        char key[48];
        snprintf(key, sizeof key, "Char %d Base Width,", i);
        if (text_scan_past((const unsigned char *)key)) {
            float width = (float)(int)sub_14006EDD0();
            font->advance[i] = (width - (flags & 1 ? 0 : .5f)) / height;
        }
        float left = (i&15)/16.f, bottom = (15-(i>>4))/16.f;
        coordinates(font, i, left, bottom+1.f/16, left+font->advance[i]/16, bottom);
        font->box[i][0] = font->advance[i];
        font->box[i][1] = 1;
        font->box[i][2] = font->box[i][3] = 0;
    }
    if (flags & 2)
        memcpy(font->uv['a'], font->uv['A'], 26*sizeof font->uv[0]);
    install_cursor(font);
    return 1;
}

/* 0x140079140 */
void font_load_truetype(unsigned index, const char *name)
{
    if (index >= 64)
        return;
    char path[512];
    snprintf(path, sizeof path, "font/%s.ttf", name);
    int64_t handle = crt_fopen(path, "rb");
    if (!handle)
        return;
    unsigned char *file = &SR_GLOBAL(unsigned char, 0x18406CD00ULL);
    unsigned char *alpha = &SR_GLOBAL(unsigned char, 0x18402CCC0ULL);
    fread_sr(file, 1, 1048576, (FILE *)handle);
    crt_fclose(handle);
    BakedGlyph glyph[96];
    sub_140177E50(file, 0, 13, alpha, 512, 512, 32, 96, glyph);
    render_map_scratch_width = render_map_scratch_height = 512;
    for (int y = 0; y < 512; ++y)
        for (int x = 0; x < 512; ++x)
            render_map_scratch_pixels[y*512+x] = 0xffffffu | ((unsigned)alpha[(511-y)*512+x]<<24);
    RendererFont *font = renderer_fonts + index;
    install_atlas(font, 0);
    for (int i = 32; i < 128; ++i) {
        const BakedGlyph *g = &glyph[i-32];
        coordinates(font, i, g->x0/512.f, 1-g->y0/512.f, g->x1/512.f, 1-g->y1/512.f);
        font->advance[i] = g->advance*(1.f/13);
        font->box[i][0] = (g->x1-g->x0)*(1.f/13);
        font->box[i][1] = (g->y1-g->y0)*(1.f/13);
        font->box[i][2] = g->xoff*(1.f/13);
        font->box[i][3] = g->yoff*(1.f/13)+.75f;
    }
    install_cursor(font);
}
