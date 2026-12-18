#include "arith.h"
#include "crt.h"
#include "gl.h"
#include "texture_solid.h"

/* The sampler and image calls live in the state region (OpenGL 1.0). */
#define glTexParameteri SR_GL_STATE_SLOT(0x144980D00ULL, void (*)(GLenum, GLenum, GLint))
#define glTexImage2D \
    SR_GL_STATE_SLOT(0x144980D18ULL, void (*)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *))

#define GL_TEXTURE_2D 0x0DE1
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803

void texture_upload(int index, int free_pixels)
{
    TextureRecord *record = &texture_records[index];
    glBindTexture(GL_TEXTURE_2D, record->gl_name);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, record->wrap_s);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, record->wrap_t);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, record->filter_mag);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, record->filter_min);
    /* The level count and the pixel pointers are read again for every level,
       as the original does; the shift counts are the low five bits of the
       level, as SAR takes them. */
    for (int32_t level = 0; level < record->levels; level++) {
        glTexImage2D(GL_TEXTURE_2D, level, record->internal_format, record->width >> (level & 31),
                     record->height >> (level & 31), 0, (GLenum)record->pixel_format, GL_UNSIGNED_BYTE,
                     (const void *)(uintptr_t)record->pixels[level]);
    }
    if (!free_pixels)
        return;
    for (int32_t level = 0; level < record->levels; level++) {
        if (record->pixels[level]) {
            crt_free((void *)(uintptr_t)record->pixels[level]);
            record->pixels[level] = 0;
        }
    }
}

void texture_upload_with_mipmaps(int index, int generate_mipmaps, int free_pixels)
{
    ClientTextureRecord *record = &client_texture_records[index];
    glBindTexture(GL_TEXTURE_2D, record->gl_name);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, record->wrap_s);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, record->wrap_t);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, record->filter_mag);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, record->filter_min);
    for (int32_t level = 0; level < record->levels; level++) {
        glTexImage2D(GL_TEXTURE_2D, level, record->internal_format, record->width >> (level & 31),
                     record->height >> (level & 31), 0, (GLenum)record->pixel_format, GL_UNSIGNED_BYTE,
                     (const void *)(uintptr_t)record->pixels[level]);
    }
    if (generate_mipmaps)
        glGenerateMipmap(GL_TEXTURE_2D);
    if (!free_pixels)
        return;
    for (int32_t level = 0; level < record->levels; level++) {
        if (record->pixels[level]) {
            crt_free((void *)(uintptr_t)record->pixels[level]);
            record->pixels[level] = 0;
        }
    }
}

/* 0x14009A370. Average four stored bytes per pixel for every 2 by 2 block.
   The width controls the mip count even when the height reaches zero first. */
uint32_t texture_build_mipmaps(int index)
{
    TextureRecord *record = &texture_records[index];
    uint32_t format_offset = (uint32_t)record->pixel_format - GL_RGB;
    if (format_offset > 1)
        return format_offset;

    int levels = 1;
    while ((record->width >> levels) != 0)
        levels++;
    record->levels = levels;

    uint32_t result = record->width > 1 ? 0 : format_offset;
    for (int level = 1; level < levels; level++) {
        crt_free((void *)(uintptr_t)record->pixels[level]);
        int stride = record->width >> (level - 1);
        int width = stride >> 1;
        int height = record->height >> level;
        int bytes = multiply_int(4, multiply_int(width, height));
        uint8_t *dest = crt_malloc((unsigned long long)(int64_t)bytes);
        record->pixels[level] = (uintptr_t)dest;

        const uint8_t *source = (const uint8_t *)(uintptr_t)record->pixels[level - 1];
        for (int y = 0; y < height; y++) {
            const uint8_t *top = source + (size_t)8 * y * stride;
            const uint8_t *bottom = top + (size_t)4 * stride;
            for (int x = 0; x < width; x++) {
                for (int channel = 0; channel < 4; channel++) {
                    size_t sample = (size_t)8 * x + channel;
                    unsigned sum = top[sample] + top[sample + 4] + bottom[sample] + bottom[sample + 4];
                    *dest++ = (uint8_t)(sum >> 2);
                }
            }
        }
        result = (uint32_t)height;
    }
    return result;
}
