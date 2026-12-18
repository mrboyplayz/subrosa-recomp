#include <stdio.h>
#include <string.h>

#include "arith.h"
#include "crt.h"
#include "gl.h"
#include "render_maps.h"
#include "texture_load.h"
#include "texture_solid.h"

extern long long sub_140170C30(const char *path, int *width, int *height, unsigned *channels, unsigned desired);
extern long long sub_1400EE0A0(int slot, int bytes, long long pixels, int mipmaps,
                              unsigned wrap_s, unsigned wrap_t, unsigned mag, unsigned min, int flags);

/* 0x140079840. Decode to the shared RGBA scratch image, flipping rows. */
int texture_read_client_pixels(const char *path)
{
    unsigned channels = 0;
    const uint8_t *pixels = (const uint8_t *)(uintptr_t)sub_140170C30(
        path, &render_map_scratch_width, &render_map_scratch_height, &channels, 0);
    if (!pixels)
        return 0;

    int width = render_map_scratch_width;
    int height = render_map_scratch_height;
    if (width > 4096 || height > 4096 || channels - 1 > 3) {
        crt_free((void *)pixels);
        return 0;
    }
    for (int y = 0; y < height; y++) {
        const uint8_t *source = pixels + (ptrdiff_t)y * width * channels;
        uint32_t *dest = render_map_scratch_pixels + (ptrdiff_t)(height - 1 - y) * width;
        for (int x = 0; x < width; x++, source += channels) {
            uint32_t red = source[0];
            uint32_t green = channels == 1 ? red : source[1];
            /* With two source components the next byte supplies blue. */
            uint32_t blue = channels == 1 ? red : source[2];
            uint32_t alpha = channels == 4 ? source[3] : 255u;
            dest[x] = red | (green << 8) | (blue << 16) | (alpha << 24);
        }
    }
    crt_free((void *)pixels);
    return 1;
}

/* 0x140079AA0. Copy the scratch image into a client record and upload it. */
int texture_load_client(int slot, const char *path, int mipmaps, uint32_t wrap_s,
                        uint32_t wrap_t, uint32_t mag, uint32_t min, int free_pixels)
{
    if (!texture_read_client_pixels(path))
        return 0;

    ClientTextureRecord *record = &client_texture_records[slot];
    record->width = render_map_scratch_width;
    record->height = render_map_scratch_height;
    record->levels = 1;
    record->pixel_format = GL_RGBA;
    record->internal_format = GL_RGBA;
    record->wrap_s = (int32_t)wrap_s;
    record->wrap_t = (int32_t)wrap_t;
    record->filter_mag = (int32_t)mag;
    record->filter_min = (int32_t)min;
    crt_free((void *)(uintptr_t)record->pixels[0]);
    int width = record->width, height = record->height;
    int bytes = multiply_int(4, multiply_int(width, height));
    uint32_t *image = crt_malloc((unsigned long long)(int64_t)bytes);
    record->pixels[0] = (uintptr_t)image;
    if (width > 0 && height > 0)
        memcpy(image, render_map_scratch_pixels, (size_t)width * height * sizeof *image);
    texture_upload_with_mipmaps(slot, mipmaps, free_pixels);
    return 1;
}

typedef struct MaterialImage {
    int32_t length;
    uint32_t reserved;
    uint8_t *bytes;
} MaterialImage;

typedef struct WorldMaterial {
    char name[64];
    MaterialImage image[2];
    uint8_t reserved[0xB8 - 0x60];
} WorldMaterial;
_Static_assert(sizeof(WorldMaterial) == 0xB8, "world material stride");

#define world_materials (&SR_GLOBAL(WorldMaterial, 0x1A4CFFCF8ULL))
#define world_material_texture_ids (&SR_GLOBAL(int32_t, 0x183EBC404ULL))
#define world_material_count SR_GLOBAL(int32_t, 0x1A4CFF8D4ULL)
#define world_material_indices (&SR_GLOBAL(int32_t, 0x1A4CFF8D8ULL))
#define glTexParameterf SR_GL_STATE_SLOT(0x144980CF0ULL, void (*)(GLenum, GLenum, GLfloat))

enum {
    GL_LINEAR = 0x2601,
    GL_LINEAR_MIPMAP_LINEAR = 0x2703,
    GL_REPEAT = 0x2901,
    GL_TEXTURE_MAX_ANISOTROPY = 0x84FE,
};

static void upload_material_image(int material, int channel)
{
    static const int colors[2][3] = {{255, 64, 128}, {32, 192, 0}};
    int slot = world_material_texture_ids[4 * (int64_t)material + channel];
    const MaterialImage *source = &world_materials[material].image[channel];
    if (source->length > 0) {
        sub_1400EE0A0(slot, source->length, (long long)(uintptr_t)source->bytes, 1,
                     GL_REPEAT, GL_REPEAT, GL_LINEAR, GL_LINEAR_MIPMAP_LINEAR, 0);
    } else {
        texture_make_solid(slot, 0, GL_REPEAT, GL_REPEAT, GL_LINEAR, GL_LINEAR,
                           colors[channel][0], colors[channel][1], colors[channel][2], 0);
    }
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY, 16.0f);
}

/* 0x1400E7410. Upload both already loaded images of a world material. */
void texture_upload_world_material(int material)
{
    upload_material_image(material, 0);
    upload_material_image(material, 1);
}

extern long long crt_fopen(const char *path, const char *mode);
extern long long crt_fclose(long long file);
extern long long sub_14020C4A8(long long file, int offset, unsigned origin);
extern int ftell_sr(FILE *file);
extern size_t fread_sr(void *destination, size_t element_size, size_t count, FILE *file);

static void load_material_image(MaterialImage *image, const char *directory, const char *name)
{
    char path[512];
    snprintf(path, sizeof path, "%s/%s.png", directory, name);
    long long handle = crt_fopen(path, "rb");
    if (!handle) {
        image->length = 0;
        return;
    }
    FILE *file = (FILE *)(uintptr_t)handle;
    sub_14020C4A8(handle, 0, SEEK_END);
    image->length = ftell_sr(file);
    sub_14020C4A8(handle, 0, SEEK_SET);
    image->bytes = crt_malloc((unsigned long long)(int64_t)image->length);
    fread_sr(image->bytes, 1, (size_t)(int64_t)image->length, file);
    crt_fclose(handle);
}

/* 0x1400E65F0. Load and upload each world material's color and material files. */
void texture_load_world_materials(void)
{
    for (int i = 0; i < world_material_count; i++) {
        int index = world_material_indices[i];
        WorldMaterial *material = &world_materials[index];
        load_material_image(&material->image[0], "texture", material->name);
        upload_material_image(index, 0);
        load_material_image(&material->image[1], "texturematerial", material->name);
        upload_material_image(index, 1);
    }
}
