/* Batched 2D tiles and bitmap text. See renderer_atlas.h. */
#include "renderer_atlas.h"
#include <string.h>
#include "renderer.h"
#include "text.h"
#include "arith.h"

/* 0x1402B2550: rgb for each of the sixteen atlas rows in layered text. */
extern const float dword_1402B2550[];

static void begin_quads(void)
{
    renderer_batch->primitive = RENDERER_BATCH_QUADS;
    renderer_batch->vertex_count = 0;
    renderer_batch->floats_per_vertex = RENDERER_BATCH_FLOATS_PER_VERTEX;
}

static int atlas_cell(unsigned char c)
{
    int cell = 39;
    if ((unsigned char)(c - 'A') <= 25)
        cell = c - 52;
    return cell;
}

static void atlas_vertex(const float position[2], float u, float v)
{
    renderer_batch->texcoord[0] = u;
    renderer_batch->texcoord[1] = v;
    renderer_batch_vertex2fv(position);
}

/* 0x140187860 */
void renderer_draw_tile_block(int first_tile, float x, float y, float size)
{
    begin_quads();

    for (int i = 0; i < 4; i++) {
        int cell = add_int(first_tile, i);
        float top = (float)(cell >> 4) * 0.0625f;
        float left = (float)(cell & 15) * 0.0625f;
        float bottom = top + 0.0625f;
        float right = left + 0.0625f;
        float position[2];
        float bottom_y = y + size;
        float right_x = x + size;

        renderer_batch->color[0] = 1.0f;
        renderer_batch->color[1] = 1.0f;
        renderer_batch->color[2] = 1.0f;
        renderer_batch->color[3] = 1.0f;

        position[0] = x;
        position[1] = bottom_y;
        atlas_vertex(position, left, bottom);
        position[0] = right_x;
        atlas_vertex(position, right, bottom);
        position[1] = y;
        atlas_vertex(position, right, top);
        position[0] = x;
        atlas_vertex(position, left, top);

        if ((i & ~2) != 0) {
            x -= size;
            y = bottom_y;
        } else {
            x = right_x;
        }
    }
    renderer_batch_flush();
}

/* 0x140187A40 */
void renderer_draw_atlas_text(const char *text, int unused, float x, float y, float size)
{
    const char *p = text;
    float pen = 0.0f;
    (void)unused;

    begin_quads();
    if (*p != '\0') {
        do {
            if (p - text >= 1000)
                break;
            int cell = atlas_cell((unsigned char)*p);
            float top = (float)(cell >> 4) * 0.0625f;
            float left = (float)(cell & 15) * 0.0625f;
            float bottom = top + 0.0625f;
            float right = left + 0.0625f;
            float position[2];
            float glyph_x = pen + x;
            float glyph_y = y + size;
            float glyph_right = glyph_x + size;

            renderer_batch->color[0] = 1.0f;
            renderer_batch->color[1] = 1.0f;
            renderer_batch->color[2] = 1.0f;
            renderer_batch->color[3] = 1.0f;

            position[0] = glyph_x;
            position[1] = glyph_y;
            atlas_vertex(position, left, bottom);
            position[0] = glyph_right;
            atlas_vertex(position, right, bottom);
            position[1] = y;
            atlas_vertex(position, right, top);
            position[0] = glyph_x;
            atlas_vertex(position, left, top);

            p++;
            pen += size;
        } while (*p != '\0');
    }
    renderer_batch_flush();
}

static float glyph_advance(unsigned char c, float size)
{
    const uint8_t *font = text_font_bytes(renderer_current_font);
    float advance;
    memcpy(&advance, font + TEXT_FONT_ADVANCES + (int)c * 4, sizeof advance);
    return size * advance;
}

/* 0x140187C70 */
void renderer_draw_layered_text(const char *text, const char *color_keys,
                                float x, float y, float size)
{
    const char *p = text;
    float pen = 0.0f;

    begin_quads();
    if (*p != '\0') {
        do {
            if (p - text >= 1000)
                break;
            unsigned char key = (unsigned char)color_keys[p - text];
            unsigned char c = (unsigned char)*p;
            unsigned row = key >> 4;
            unsigned column = key & 15;
            float position[2];
            float glyph_x = pen + x;
            float right_x = glyph_advance(c, size) + glyph_x;
            float bottom_y = y + size;

            /* The background quad samples the atlas origin. */
            renderer_batch->color[0] = dword_1402B2550[3 * row];
            renderer_batch->color[1] = dword_1402B2550[3 * row + 1];
            renderer_batch->color[2] = dword_1402B2550[3 * row + 2];
            renderer_batch->color[3] = 1.0f;
            position[0] = glyph_x;
            position[1] = y;
            renderer_batch->texcoord[0] = 0.0f;
            renderer_batch->texcoord[1] = 0.0f;
            renderer_batch_vertex2fv(position);
            position[0] = right_x;
            renderer_batch_vertex2fv(position);
            position[1] = bottom_y;
            renderer_batch_vertex2fv(position);
            position[0] = glyph_x;
            renderer_batch_vertex2fv(position);

            renderer_batch->color[0] = dword_1402B2550[3 * column];
            renderer_batch->color[1] = dword_1402B2550[3 * column + 1];
            renderer_batch->color[2] = dword_1402B2550[3 * column + 2];
            renderer_batch->color[3] = 1.0f;
            const uint8_t *font = text_font_bytes(renderer_current_font);
            float uv[2];
            memcpy(uv, font + TEXT_FONT_TEXCOORDS + (int)c * 32, 8);
            renderer_batch->texcoord[0] = uv[0];
            renderer_batch->texcoord[1] = uv[1];
            position[1] = y;
            renderer_batch_vertex2fv(position);
            position[0] = right_x;
            memcpy(uv, font + TEXT_FONT_TEXCOORDS + (int)c * 32 + 8, 8);
            renderer_batch->texcoord[0] = uv[0];
            renderer_batch->texcoord[1] = uv[1];
            renderer_batch_vertex2fv(position);
            position[1] = bottom_y;
            memcpy(uv, font + TEXT_FONT_TEXCOORDS + (int)c * 32 + 16, 8);
            renderer_batch->texcoord[0] = uv[0];
            renderer_batch->texcoord[1] = uv[1];
            renderer_batch_vertex2fv(position);
            position[0] = glyph_x;
            memcpy(uv, font + TEXT_FONT_TEXCOORDS + (int)c * 32 + 24, 8);
            renderer_batch->texcoord[0] = uv[0];
            renderer_batch->texcoord[1] = uv[1];
            renderer_batch_vertex2fv(position);

            pen += glyph_advance(c, size);
            p++;
        } while (*p != '\0');
    }
    renderer_batch_flush();
}
