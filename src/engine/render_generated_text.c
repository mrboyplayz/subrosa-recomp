/* Texture targets used for tile previews, editor text and generated signs. */
#include <string.h>
#include "camera.h"
#include "crt.h"
#include "gl.h"
#include "math3d.h"
#include "render_generated_text.h"
#include "render_maps.h"
#include "renderer.h"
#include "renderer_atlas.h"
#include "text.h"

enum {
    GL_LINEAR_FILTER = 0x2601,
    GL_TRILINEAR_FILTER = 0x2703,
    GL_REPEAT_WRAP = 0x2901,
    GL_TEXTURE_MAX_ANISOTROPY = 0x84FE,
    PAGE_RECORD_BYTES = 0x1B80,
    PAGE_LINE_BYTES = 64,
    PAGE_EDITOR_ROWS = 32,
    PAGE_VISIBLE_ROWS = 23,
    PAGE_TEXT_BYTES = 1024,
};

#define glTexParameterf SR_GL_STATE_SLOT(0x144980CF0ULL, void (*)(GLenum, GLenum, GLfloat))
#define page_framebuffer_slot SR_GLOBAL(int32_t, 0x183E97790ULL)
#define page_framebuffer_names (&SR_GLOBAL(uint32_t, 0x183E990C0ULL))
#define tile_atlas_slot SR_GLOBAL(int32_t, 0x183EBFA88ULL)
#define editor_atlas_object SR_GLOBAL(uint32_t, 0x1519AE8C4ULL)
#define editor_color_count SR_GLOBAL(int32_t, 0x1665C4B40ULL)
#define street_name_font SR_GLOBAL(int32_t, 0x182A7CFE8ULL)

typedef struct EditorColor {
    float rgb[3];
    float other_rgb[3];
} EditorColor;
#define editor_colors (&SR_GLOBAL(EditorColor, 0x1665C4B44ULL))

typedef struct EditorPage {
    int32_t x;
    int32_t top_row;
    int32_t cursor;
    char rows[PAGE_EDITOR_ROWS][PAGE_LINE_BYTES];
    char colors[PAGE_EDITOR_ROWS][PAGE_LINE_BYTES];
    uint8_t reserved[PAGE_RECORD_BYTES - 12 - 2 * PAGE_EDITOR_ROWS * PAGE_LINE_BYTES];
} EditorPage;
_Static_assert(sizeof(EditorPage) == PAGE_RECORD_BYTES, "editor page stride");
#define editor_pages (&SR_GLOBAL(EditorPage, 0x182BBB4E8ULL))

extern const char *off_1402B2C00[];
extern void sub_1401F8694(void) __attribute__((noreturn));

static void begin_page_target(int texture, int width, int height, int filter_min, int enable_texturing)
{
    static const float identity[16] = {
        1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1
    };
    TextureRecord *record = &texture_records[texture];
    render_map_scratch_width = width;
    render_map_scratch_height = height;
    record->width = width;
    record->height = height;
    record->levels = 1;
    record->pixel_format = GL_RGBA;
    record->internal_format = GL_RGBA;
    record->unknown_28 = 0;
    record->wrap_s = GL_REPEAT_WRAP;
    record->wrap_t = GL_REPEAT_WRAP;
    record->filter_mag = GL_LINEAR_FILTER;
    record->filter_min = filter_min;
    crt_free((void *)(uintptr_t)record->pixels[0]);
    record->pixels[0] = 0;
    texture_upload(texture, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, page_framebuffer_names[2 * (int64_t)page_framebuffer_slot]);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, record->gl_name, 0);
    if (enable_texturing)
        glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    camera_begin_orthographic(0, 0, width, height, (float)width, (float)height, (float)height);
    renderer_canvas_width = (float)width;
    renderer_canvas_height = (float)height;
    glViewport(0, 0, width, height);

    RendererCamera *camera = renderer_camera;
    math_mat4_ortho(camera->projection, 0.0f, renderer_canvas_width, renderer_canvas_height,
                    0.0f, -1.0f, 1.0f);
    memcpy(camera->view, identity, sizeof identity);
    memcpy(camera->model, identity, sizeof identity);
    math_mat4_multiply(camera->model_view, camera->model, camera->view);
    math_mat4_multiply(camera->view_projection, camera->view, camera->projection);
    math_mat4_multiply(camera->model_view_projection, camera->model_view, camera->projection);
}

static void clear_page(float red, float green, float blue, int enable_alpha)
{
    if (enable_alpha)
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
    glClearColor(red, green, blue, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

static void finish_page(int previous_font)
{
    renderer_current_font = previous_font;
    glEnable(GL_BLEND);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    renderer_canvas_width = 1024.0f;
    renderer_canvas_height = 576.0f;
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY, 16.0f);
}

static void begin_page_quads(void)
{
    renderer_batch->primitive = RENDERER_BATCH_QUADS;
    renderer_batch->vertex_count = 0;
    renderer_batch->floats_per_vertex = RENDERER_BATCH_FLOATS_PER_VERTEX;
}

static void page_quad(float x0, float x1, float y0, float y1)
{
    renderer_batch_vertex3f(x0, y0, 0.0f);
    renderer_batch_vertex3f(x1, y0, 0.0f);
    renderer_batch_vertex3f(x1, y1, 0.0f);
    renderer_batch_vertex3f(x0, y1, 0.0f);
}

/* 0x14009C040 */
void render_tile_preview(int source, int texture)
{
    begin_page_target(texture, 512, 512, GL_LINEAR_FILTER, 0);
    clear_page(0.5f, 0.5f, 0.5f, 1);
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    memset(renderer_batch->color, 0, sizeof renderer_batch->color);
    begin_page_quads();
    page_quad(0.0f, 512.0f, 384.0f, 0.0f);
    renderer_batch_flush();
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    glEnable(GL_BLEND);

    int previous_font = renderer_current_font;
    renderer_current_font = 3;
    if (source != -1) {
        glBindTexture(GL_TEXTURE_2D, texture_records[tile_atlas_slot].gl_name);
        renderer_draw_atlas_text("HELLO WORLD", 0, 16.0f, 16.0f, 16.0f);
        renderer_draw_tile_block(40, 320.0f, 16.0f, 16.0f);
        const EditorPage *page = &editor_pages[source];
        float x = (float)page->x, y = (float)page->top_row;
        renderer_draw_tile_block(40, x + x, y + y, 16.0f);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    finish_page(previous_font);
}

/* 0x14009C680 */
void render_editor_text(int source, int texture)
{
    begin_page_target(texture, 512, 512, GL_LINEAR_FILTER, 0);
    clear_page(0.5f, 0.5f, 0.5f, 1);
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    begin_page_quads();
    for (int i = 0; i < editor_color_count; ++i) {
        memcpy(renderer_batch->color, editor_colors[i].rgb, sizeof editor_colors[i].rgb);
        renderer_batch->color[3] = 0.0f;
        page_quad((float)i * 16.0f, ((float)i + 1.0f) * 16.0f, 496.0f, 512.0f);
    }
    renderer_batch_flush();
    memset(renderer_batch->color, 0, sizeof renderer_batch->color);
    renderer_batch->color[3] = 1.0f;
    begin_page_quads();
    page_quad(0.0f, 512.0f, 384.0f, 0.0f);
    renderer_batch_flush();
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    glEnable(GL_BLEND);

    int previous_font = renderer_current_font;
    renderer_current_font = 3;
    if (source != -1) {
        const EditorPage *page = &editor_pages[source];
        int row = page->top_row;
        glBindTexture(GL_TEXTURE_2D, editor_atlas_object);
        for (int visible = 0; visible < PAGE_VISIBLE_ROWS; ++visible) {
            renderer_draw_layered_text((const char *)page->rows + (int64_t)row * PAGE_LINE_BYTES,
                                       (const char *)page->colors + (int64_t)row * PAGE_LINE_BYTES,
                                       8.0f, (float)(visible + 1) * 16.0f, 16.0f);
            row = (row + 1u) & (PAGE_EDITOR_ROWS - 1);
        }
        int cursor = page->cursor;
        if (cursor != -1) {
            unsigned cursor_row = ((unsigned)(cursor >> 6) - (unsigned)page->top_row) & (PAGE_EDITOR_ROWS - 1);
            text_draw("\x7f", ((float)(cursor & 63) + 1.0f) * 8.0f,
                      ((float)cursor_row + 1.0f) * 16.0f, 16.0f, TEXT_UNFORMATTED,
                      1.0f, 1.0f, 1.0f, 1.0f, NULL);
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    finish_page(previous_font);
}

static void draw_page_lines(const char *source, float y, int draw_empty)
{
    size_t offset = 0;
    while (offset < PAGE_TEXT_BYTES && source[offset]) {
        char line[PAGE_TEXT_BYTES];
        size_t length = 0;
        while (length < sizeof line && source[offset + length] && source[offset + length] != '\n') {
            line[length] = source[offset + length];
            ++length;
        }
        if (length == sizeof line)
            sub_1401F8694();
        line[length] = '\0';
        if (length != 0 || draw_empty)
            text_draw(line, 8.0f, y, 32.0f, TEXT_UNFORMATTED, 0.0f, 0.0f, 0.0f, 1.0f, NULL);
        offset += length;
        if (source[offset] != '\n')
            break;
        ++offset;
        y += 32.0f;
    }
}

/* 0x14009CD10 */
void render_text_page(int source, int texture)
{
    begin_page_target(texture, 1024, 1024, GL_LINEAR_FILTER, 1);
    clear_page(0.5f, 0.5f, 0.5f, 0);
    glEnable(GL_BLEND);
    int previous_font = renderer_current_font;
    renderer_current_font = 3;
    draw_page_lines((const char *)&editor_pages[source], 16.0f, 1);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    finish_page(previous_font);
}

/* 0x14009D210 */
void render_readme_page(int source, int texture)
{
    begin_page_target(texture, 1024, 1024, GL_LINEAR_FILTER, 1);
    clear_page(0.5f, 0.5f, 0.5f, 0);
    glEnable(GL_BLEND);
    int previous_font = renderer_current_font;
    renderer_current_font = 2;
    text_draw("The Readme", 512.0f, 16.0f, 48.0f, TEXT_UNFORMATTED | TEXT_CENTER_X,
              0.0f, 0.0f, 0.0f, 1.0f, NULL);
    draw_page_lines((const char *)&editor_pages[source], 96.0f, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    finish_page(previous_font);
}

/* 0x14009DA10 */
void render_street_name_texture(int texture, int name)
{
    begin_page_target(texture, 256, 64, GL_TRILINEAR_FILTER, 0);
    clear_page(0.0f, 0.25f, 0.0f, 1);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    glEnable(GL_BLEND);
    int previous_font = renderer_current_font;
    renderer_current_font = street_name_font;
    text_draw(off_1402B2C00[name], (float)render_map_scratch_width * 0.5f,
              (float)render_map_scratch_height * 0.5f, 52.0f, TEXT_CENTER_X | TEXT_CENTER_Y,
              1.0f, 1.0f, 1.0f, 1.0f, NULL);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, texture_records[texture].gl_name);
    glGenerateMipmap(GL_TEXTURE_2D);
    finish_page(previous_font);
}
