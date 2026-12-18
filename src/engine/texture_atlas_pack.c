/* Place a decoded RGBA image in a texture atlas using a column skyline. */
#include <stddef.h>
#include <string.h>
#include "gl.h"
#include "render_maps.h"
#include "renderer.h"
#include "texture_atlas_pack.h"
#include "texture_load.h"

enum { ATLAS_IMAGE_CAPACITY = 4096, ATLAS_COLUMN_CAPACITY = 8192 };

typedef struct PackedAtlasImage {
    int32_t x, y;
    int32_t width, height;
    float uv[4][2];
} PackedAtlasImage;

typedef struct AtlasPacking {
    uint32_t texture;
    int32_t reserved;
    uint32_t *upload_pixels;
    int32_t count;
    PackedAtlasImage images[ATLAS_IMAGE_CAPACITY];
} AtlasPacking;

_Static_assert(sizeof(RendererAtlas) == 0x30038, "atlas stride");
_Static_assert(sizeof(PackedAtlasImage) == 0x30, "atlas image stride");
_Static_assert(offsetof(AtlasPacking, images) == 0x14, "first atlas image");

extern float flt_140384000[];
#define atlas_tex_subimage_2d_slot ((char *)&flt_140384000[131090])

/* 0x140068FC0 */
uint32_t texture_atlas_add_image(int index, const char *path)
{
    const int64_t offset = (int64_t)index * sizeof(RendererAtlas);
    AtlasPacking *atlas = &SR_GLOBAL(AtlasPacking, 0x1A7971DC0ULL + offset);
    if (atlas->count >= ATLAS_IMAGE_CAPACITY || !texture_read_client_pixels(path))
        return UINT32_MAX;

    int32_t atlas_width = SR_GLOBAL(int32_t, 0x1A7971DA0ULL + offset);
    int32_t atlas_height = SR_GLOBAL(int32_t, 0x1A7971DA4ULL + offset);
    int32_t source_width = render_map_scratch_width;
    int32_t width = source_width + 2;
    int32_t height = render_map_scratch_height + 2;
    int32_t image_index = atlas->count;
    int32_t columns[ATLAS_COLUMN_CAPACITY];
    if (atlas_width > 0)
        memset(columns, 0, (size_t)atlas_width * sizeof *columns);
    for (int32_t i = 0; i < image_index; ++i) {
        const PackedAtlasImage *entry = &atlas->images[i];
        int32_t end = entry->x + entry->width;
        int32_t bottom = entry->y + entry->height;
        for (int32_t x = entry->x; x < end; ++x) {
            if (x >= 0 && x < atlas_width && columns[x] < bottom)
                columns[x] = bottom;
        }
    }

    for (int32_t y = 0; y <= atlas_height - height; ++y) {
        for (int32_t x = 0; x <= atlas_width - width; ++x) {
            int32_t column = x;
            while (column < x + width && y >= columns[column])
                ++column;
            if (column != x + width)
                continue;

            float left = (float)(x + 1) / (float)atlas_width;
            float right = (float)(x + width - 1) / (float)atlas_width;
            float top = (float)(y + 1) / (float)atlas_height;
            float bottom = (float)(y + height - 1) / (float)atlas_height;
            atlas->images[image_index] = (PackedAtlasImage){
                x, y, width, height, {{left, bottom}, {right, bottom}, {right, top}, {left, top}}
            };
            ++atlas->count;

            for (int32_t row = 0; row < height; ++row) {
                for (int32_t col = 0; col < width; ++col) {
                    uint32_t pixel = 0;
                    if (row > 0 && row < height - 1 && col > 0 && col < width - 1)
                        pixel = render_map_scratch_pixels[(row - 1) * source_width + col - 1];
                    atlas->upload_pixels[(int64_t)row * width + col] = pixel;
                }
            }
            glBindTexture(GL_TEXTURE_2D, atlas->texture);
            SR_GL_SLOT(atlas_tex_subimage_2d_slot,
                       void (*)(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *))(
                GL_TEXTURE_2D, 0, x, y, width, height, GL_RGBA, GL_UNSIGNED_BYTE, atlas->upload_pixels);
            return (uint32_t)image_index;
        }
    }
    return UINT32_MAX;
}
