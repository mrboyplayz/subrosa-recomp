#include "world_images.h"
#include "arith.h"
#include "crt.h"
#include "gl.h"
#include "human.h"
#include "render_maps.h"
#include "texture_solid.h"
#include <string.h>
#include <math.h>
#include <stdlib.h>

extern long long sub_140170C30(const char *, int *, int *, unsigned *, unsigned);
extern void *sub_140166160(intptr_t, int *, int *, unsigned *, unsigned);

#define cached_path (&SR_GLOBAL(char, 0x18402CC20ULL))
#define reverse_components SR_GLOBAL(int, 0x1862AE010ULL)

enum { CLAMP_TO_EDGE = 0x812f, LINEAR = 0x2601 };

typedef struct ImageSampler {
    uint32_t wrap_s, wrap_t, mag, min;
} ImageSampler;

typedef struct ImageDecodeContext {
    uint8_t reserved[184];
    int32_t from_callbacks;
    uint32_t reserved_188;
    const uint8_t *original;
    const uint8_t *original_end;
    const uint8_t *cursor;
    const uint8_t *end;
} ImageDecodeContext;
_Static_assert(sizeof(ImageDecodeContext) == 224, "image decoder context");
_Static_assert(offsetof(ImageDecodeContext, cursor) == 208, "image decoder cursor");

static int stage_pixels(uint8_t *pixels, unsigned channels)
{
    if (!pixels) return 0;
    int width = render_map_scratch_width, height = render_map_scratch_height;
    if (width < 0 || width > 4096 || height < 0 || height > 4096 || channels-1 > 3) {
        crt_free(pixels);
        return 0;
    }
    int reverse = reverse_components != 0;
    for (int y = 0; y < height; ++y) {
        uint32_t *out = render_map_scratch_pixels + (size_t)(height-y-1)*width;
        const uint8_t *row = pixels + (size_t)y*width*channels;
        for (int x = 0; x < width; ++x) {
            const uint8_t *source = row + x*channels;
            /* The world loader reads three channel bytes even for short strides. */
            uint32_t r = source[0], g = source[1], b = source[2];
            uint32_t a = channels == 4 ? source[3] : 255;
            out[x] = reverse ? (r<<24) | (g<<16) | (b<<8) | a
                             : r | (g<<8) | (b<<16) | (a<<24);
        }
    }
    crt_free(pixels);
    return 1;
}

int world_image_decode_file(const char *path)
{
    unsigned channels = 0;
    uint8_t *pixels = (void *)(uintptr_t)sub_140170C30(
        path, &render_map_scratch_width, &render_map_scratch_height, &channels, 0);
    return stage_pixels(pixels, channels);
}

static uint32_t *allocate_level(int slot, int width, int height, ImageSampler sampler)
{
    TextureRecord *record = &texture_records[slot];
    record->width = width;
    record->height = height;
    record->levels = 1;
    record->pixel_format = record->internal_format = GL_RGBA;
    record->wrap_s = sampler.wrap_s;
    record->wrap_t = sampler.wrap_t;
    record->filter_mag = sampler.mag;
    record->filter_min = sampler.min;
    record->unknown_28 = 0;
    crt_free((void *)(uintptr_t)record->pixels[0]);
    record->pixels[0] = (uintptr_t)crt_malloc((int64_t)multiply_int(4, multiply_int(width,height)));
    return (uint32_t *)(uintptr_t)record->pixels[0];
}

static int power_of_two_size(void)
{
    unsigned width = render_map_scratch_width, height = render_map_scratch_height;
    return !(width & (width-1)) && !(height & (height-1));
}

static void upload_staged(int slot, int mipmaps, ImageSampler sampler, int override_alpha,
                          uint32_t alpha, int release)
{
    int width = render_map_scratch_width, height = render_map_scratch_height;
    uint32_t *pixels = allocate_level(slot, width, height, sampler);
    if (width > 0 && height > 0) {
        unsigned shift = reverse_components ? 0 : 24;
        if (override_alpha) {
            for (size_t i = 0; i < (size_t)width*height; ++i)
                render_map_scratch_pixels[i] = (render_map_scratch_pixels[i] & ~(255u<<shift)) | (alpha<<shift);
        }
        memcpy(pixels, render_map_scratch_pixels, (size_t)width*height*sizeof *pixels);
    }
    if (mipmaps) texture_build_mipmaps(slot);
    texture_upload(slot, release);
}

int world_image_load(int slot, const char *path, int mipmaps,
                     uint32_t wrap_s, uint32_t wrap_t, uint32_t mag, uint32_t min)
{
    if (!world_image_decode_file(path)) return 0;
    strcpy(cached_path, path);
    upload_staged(slot, mipmaps, (ImageSampler){wrap_s,wrap_t,mag,min}, 0, 0, 1);
    return 1;
}

int world_image_load_copy(int slot, const char *path, int mipmaps,
                          uint32_t wrap_s, uint32_t wrap_t, uint32_t mag, uint32_t min)
{
    return world_image_load(slot, path, mipmaps, wrap_s, wrap_t, mag, min);
}

void world_image_load_crop(int slot, const char *path, int x, int y,
                           uint32_t width, uint32_t height)
{
    if (strcmp(cached_path, path)) {
        if (!world_image_decode_file(path)) return;
        strcpy(cached_path, path);
    }
    int source_width = render_map_scratch_width, source_height = render_map_scratch_height;
    uint32_t *pixels = allocate_level(slot, width, height,
                                      (ImageSampler){CLAMP_TO_EDGE,CLAMP_TO_EDGE,LINEAR,LINEAR});
    int columns = (int)width < source_width ? (int)width : source_width;
    int rows = (int)height < source_height ? (int)height : source_height;
    if (columns > 0) {
        for (int row = 0; row < rows; ++row)
            memcpy(pixels + (size_t)width*row, render_map_scratch_pixels + x + (ptrdiff_t)(row+y)*source_width,
                   (size_t)columns*sizeof *pixels);
    }
    texture_upload(slot, 0);
}

int world_image_load_with_alpha(int slot, const char *path, int mipmaps,
                               uint32_t wrap_s, uint32_t wrap_t, uint32_t mag, uint32_t min,
                               uint32_t alpha)
{
    if (!world_image_decode_file(path) || !power_of_two_size()) return 0;
    strcpy(cached_path, path);
    upload_staged(slot, mipmaps, (ImageSampler){wrap_s,wrap_t,mag,min}, 1, alpha, 0);
    return 1;
}

int world_image_decode_encoded(int length, const void *data)
{
    if (length <= 0) return 0;
    const uint8_t *begin = data, *end = begin+length;
    ImageDecodeContext context = {.original=begin,.original_end=end,.cursor=begin,.end=end};
    unsigned channels = 0;
    uint8_t *pixels = sub_140166160((intptr_t)&context, &render_map_scratch_width,
                                    &render_map_scratch_height, &channels, 0);
    return stage_pixels(pixels, channels);
}

int world_image_load_encoded(int slot, int length, const void *data, int mipmaps,
                             uint32_t wrap_s, uint32_t wrap_t, uint32_t mag, uint32_t min,
                             uint32_t alpha)
{
    if (world_image_decode_encoded(length, data) && power_of_two_size()) {
        cached_path[0] = 0;
        upload_staged(slot, mipmaps, (ImageSampler){wrap_s,wrap_t,mag,min}, 1, alpha, 0);
        return 1;
    }
    return 0;
}

static uint32_t pack_pixel(unsigned r, unsigned g, unsigned b, unsigned a)
{
    return reverse_components ? (r<<24) + (g<<16) + (b<<8) + a
                              : r + (g<<8) + (b<<16) + (a<<24);
}

void world_image_build_terminal_atlas(int slot)
{
    extern unsigned char unk_1402B2410[320];
    int symbol[16][16];
    for (int y = 0; y < 16; ++y) {
        for (int x = 0; x < 16; ++x) {
            float dx = x-7.5f, dy = y-7.5f;
            float angle = crt_atan2f(dy, x-5.f);
            symbol[y][x] = dx*dx+dy*dy <= 36 &&
                !(angle > -0.5890486225480862 && angle < 0.5890486225480862);
        }
    }
    render_map_scratch_width = render_map_scratch_height = 128;
    for (int tile = 0; tile < 256; ++tile) {
        uint32_t *top = render_map_scratch_pixels+8*((tile/16)*128+(tile%16));
        for (int y = 0; y < 8; ++y)
            for (int x = 0; x < 8; ++x) {
                int on = 0;
                if (tile < 40) on = (unk_1402B2410[8*tile+y] >> (7-x)) & 1;
                else if (tile < 44) on = symbol[y+8*((tile>>1)&1)][x+8*(tile&1)];
                top[128*y+x] = on ? UINT32_MAX : 0;
            }
    }
    upload_staged(slot, 0, (ImageSampler){0x2901,0x2901,0x2600,0x2600}, 0,0,0);
}

extern float noise_value_2d(float x, float y, int mask);
#define anisotropy SR_GL_STATE_SLOT(0x144980CF0ULL, void (*)(GLenum, GLenum, float))

void world_image_build_pavement(int material)
{
    int slot = SR_GLOBAL(int, 0x183EBC404ULL+16LL*material);
    render_map_scratch_width = render_map_scratch_height = 128;
    for (int y = 0; y < 128; ++y) {
        for (int x = 0; x < 128; ++x) {
            float n = fabsf(noise_value_2d(x*.125f,y*.125f,15))*.5f;
            n += fabsf(noise_value_2d(x*.25f,y*.25f,31));
            n += fabsf(noise_value_2d(x*.0625f,y*.0625f,7))*.25f;
            n += fabsf(noise_value_2d(x*.03125f,y*.03125f,3))*.125f;
            float phase = .015625f/n;
            double wave = crt_sin((phase+phase)*3.14159265359)*32;
            float r, g, b;
            if (abs(32-(x&63))+abs(32-(y&63)) >= 32) {
                float accent = wave*.25;
                r = accent+64;
                g = (float)(wave*.125)+56;
                b = accent+48;
            } else {
                r = g = b = wave+112;
            }
            render_map_scratch_pixels[128*y+x] = pack_pixel((int)r,(int)g,(int)b,32);
        }
    }
    upload_staged(slot, 1, (ImageSampler){0x2901,0x2901,0x2601,0x2703}, 0,0,1);
    anisotropy(GL_TEXTURE_2D, 0x84fe, 16);
}

void world_image_build_water(int slot, int mipmaps, uint32_t wrap_s, uint32_t wrap_t,
                             uint32_t mag, uint32_t min)
{
    render_map_scratch_width = render_map_scratch_height = 128;
    int reverse = reverse_components != 0;
    for (int i = 0; i < 128*128; ++i)
        render_map_scratch_pixels[i] = reverse ? (uint32_t)-16711904 : 553582847;
    render_map_scratch_pixels[0] = reverse ? 1612720160 : 539500640;
    render_map_scratch_pixels[1] = reverse ? (uint32_t)-425767648 : 541958118;
    upload_staged(slot, mipmaps, (ImageSampler){wrap_s,wrap_t,mag,min}, 0,0,1);
}

void world_image_build_direction_texture(int slot)
{
    render_map_scratch_width = 64;
    render_map_scratch_height = 8;
    for (int i = 0; i < 64*8; ++i) {
        float direction[3];
        human_random_direction(direction, 0, 1);
        render_map_scratch_pixels[i] = pack_pixel((int)(direction[0]*127+128),
            (int)(direction[1]*127+128), (int)(direction[2]*127+128), 255);
    }
    upload_staged(slot, 0, (ImageSampler){0x2901,0x2901,0x2600,0x2600}, 0,0,1);
}

void world_image_build_terrain_normals(void)
{
    int slot = SR_GLOBAL(int,0x183EBF154ULL);
    TextureRecord *r = &texture_records[slot];
    r->width = r->height = 2048;
    r->levels = 1;
    r->pixel_format = r->internal_format = GL_RGBA;
    r->wrap_s = r->wrap_t = CLAMP_TO_EDGE;
    r->filter_mag = LINEAR;
    r->filter_min = 0x2703;
    r->unknown_28 = 0;
    if (!r->pixels[0]) r->pixels[0] = (uintptr_t)crt_malloc(0x1000000);
    uint32_t *pixels = (void *)(uintptr_t)r->pixels[0];
    if (!pixels) return;
    const float *height = &SR_GLOBAL(float,0x16D48282CULL);
    for (int y = 0; y < 2048; ++y) {
        for (int x = 0; x < 2048; ++x) {
            const float *sample = height+2049*y+x;
            float dx = x > 0 ? (sample[-1]-sample[1])*.5f : 0;
            float dz = y > 0 ? (sample[2049]-sample[-2049])*.5f : 0;
            float length = sqrtf((dx*dx+1)+dz*dz);
            float inverse = length == 0 ? 0 : 1/length;
            uint32_t red = (int)(dx*inverse*127+128);
            uint32_t green = (int)(inverse*127+128);
            uint32_t blue = -(uint32_t)(int)(dz*inverse*127-128);
            pixels[(2047-y)*2048+x] = red + (green<<8) + (blue<<16) + 0xff000000;
        }
    }
    texture_upload(slot, 0);
    glGenerateMipmap(GL_TEXTURE_2D);
}
