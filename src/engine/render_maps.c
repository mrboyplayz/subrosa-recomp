/* Procedural map and terrain texture generators. */
#include <xmmintrin.h>
#include "render_maps.h"
#include "arith.h"
#include "crt.h"
#include "gl.h"

extern __m128 noise_value_2d(float x, float y, int seed);
extern void sub_14009A370(int texture);
extern __m128 sub_1400384F0(float x, float y, int mask);

/* Fill a texture record from the scratch image, then replace its level-zero
 * pixel allocation. The dimensions are signed 32-bit throughout, including
 * the allocation size. */
static void render_map_allocate_pixels(int texture)
{
    TextureRecord *record = &texture_records[texture];
    int32_t size = (int32_t)(((uint32_t)record->height * (uint32_t)record->width) << 2);
    crt_free((void *)(uintptr_t)record->pixels[0]);
    record->pixels[0] = (uintptr_t)crt_malloc((unsigned long long)(int64_t)size);

    for (int32_t y = 0; y < record->height; y++) {
        for (int32_t x = 0; x < record->width; x++) {
            int32_t source = x + render_map_scratch_width * y;
            int32_t destination = x + record->width * y;
            ((uint32_t *)(uintptr_t)record->pixels[0])[destination] = render_map_scratch_pixels[source];
        }
    }
}

static void upload_scratch(int texture, int mipmaps, uint32_t wrap_s, uint32_t wrap_t,
                           uint32_t mag, uint32_t min)
{
    TextureRecord *record = &texture_records[texture];
    record->width = render_map_scratch_width;
    record->height = render_map_scratch_height;
    record->wrap_s = (int32_t)wrap_s;
    record->wrap_t = (int32_t)wrap_t;
    record->filter_mag = (int32_t)mag;
    record->filter_min = (int32_t)min;
    record->levels = 1;
    record->pixel_format = GL_RGBA;
    record->internal_format = GL_RGBA;
    record->unknown_28 = 0;
    render_map_allocate_pixels(texture);
    if (mipmaps)
        sub_14009A370(texture);
    texture_upload(texture, 1);
}

/* 0x1400D4360 */
void render_map_terrain_texture(int texture, int mipmaps, uint32_t wrap_s, uint32_t wrap_t,
                                uint32_t filter_mag, uint32_t filter_min)
{
    int32_t red = (int32_t)wrap_s;
    int32_t green = red;
    int32_t blue = red;
    int32_t alpha = red;
    int32_t row_seed = 0;
    int32_t width = 1024;
    int32_t height = 1024;
    render_map_scratch_width = width;
    render_map_scratch_height = height;

    for (int32_t y = 0; y < height; y++) {
        for (int32_t x = 0; x < width; x++) {
            if (texture == render_map_terrain || texture == render_map_reflection) {
                blue = 64;
                green = blue - 26;
                if (texture == render_map_reflection && (uint32_t)(y - 576) <= 0xBF &&
                    (uint32_t)(x - 256) <= 0xBF) {
                    blue = 84;
                    green = blue;
                }
                alpha = 255;
                red = 84;
            }
            if (texture == render_map_terrain_detail) {
                uint32_t lattice = (uint32_t)row_seed + (uint32_t)x;
                lattice ^= lattice << 13;
                lattice *= lattice;
                uint32_t random = lattice * 15731u + 789221u;
                random = random * random - 771171059u;
                float detail = 16.0f - (float)(int32_t)(random & 0x7FFFFFFFu) * 0x1p-26f;
                blue = truncate_float(detail + 192.0f);
                green = blue;
                red = blue;
                alpha = 0;
                float noise = _mm_cvtss_f32(noise_value_2d((float)x, (float)y, 1023));
                if (noise > 0.25f)
                    alpha = truncate_float((noise - 0.25f) * 128.0f);
            }

            uint32_t pixel;
            if (render_map_channel_order) {
                pixel = (uint32_t)alpha + ((uint32_t)red << 16) + ((uint32_t)green << 8) +
                        ((uint32_t)blue << 24);
            } else {
                pixel = (uint32_t)blue + ((uint32_t)green << 16) + ((uint32_t)red << 8) +
                        ((uint32_t)alpha << 24);
            }
            render_map_scratch_pixels[x + width * y] = pixel;
            width = render_map_scratch_width;
        }
        height = render_map_scratch_height;
        row_seed += 57;
    }

    upload_scratch(texture, mipmaps, wrap_s, wrap_t, filter_mag, filter_min);
}

typedef struct Pixel {
    uint32_t r, g, b, a;
} Pixel;

static uint32_t pack_pixel(Pixel p)
{
    if (render_map_channel_order)
        return (p.r << 24) + (p.g << 16) + (p.b << 8) + p.a;
    return p.r + (p.g << 8) + (p.b << 16) + (p.a << 24);
}

#define material_pairs (&SR_GLOBAL(int32_t, 0x183EBC404ULL))
#define texture_anisotropy SR_GL_STATE_SLOT(0x144980CF0ULL, void (*)(GLenum, GLenum, GLfloat))

static Pixel noise_pixel(int x, int y)
{
    float a = _mm_cvtss_f32(sub_1400384F0(x * 0.5f, y * 0.25f, 31));
    float b = _mm_cvtss_f32(sub_1400384F0(x * 0.25f, y * 0.125f, 15));
    float c = _mm_cvtss_f32(sub_1400384F0((float)x, y * 0.5f, 63));
    float d = _mm_cvtss_f32(sub_1400384F0(2.0f * x + 1235.0f, y + 123.0f, 127));
    int blue = truncate_float(((a + b) + (c + d)) * 1.75f + 167.0f);
    int red = truncate_float((((d + d) + c) + (b + c)) + ((a + a) + (b + 168.0f)));
    return (Pixel){red, red, blue, 32};
}

/* 0x140099730 */
void render_material_textures(int material, int mipmaps, uint32_t wrap_s, uint32_t wrap_t,
                              uint32_t mag, uint32_t min)
{
    int texture = material_pairs[4 * material];
    render_map_scratch_width = material == 1 ? texture_records[texture].width : 128;
    render_map_scratch_height = material == 1 ? texture_records[texture].height : 128;
    Pixel color = material == 2 ? (Pixel){16,16,16,32} : (Pixel){255,0,255,32};
    for (int y = 0; y < render_map_scratch_height; y++) {
        for (int x = 0; x < render_map_scratch_width; x++) {
            if (!material)
                color = noise_pixel(x, y);
            render_map_scratch_pixels[y * render_map_scratch_width + x] = pack_pixel(color);
        }
    }
    upload_scratch(texture, mipmaps, wrap_s, wrap_t, mag, min);
    texture_anisotropy(GL_TEXTURE_2D, 0x84FE, 16.0f);
    int auxiliary = material_pairs[4 * material + 1];
    if (material == 1) {
        for (int y = 0; y < render_map_scratch_height; y++)
            for (int x = 0; x < render_map_scratch_width; x++)
                render_map_scratch_pixels[y * render_map_scratch_width + x] = pack_pixel((Pixel){255,0,255,32});
        upload_scratch(auxiliary, mipmaps, wrap_s, wrap_t, mag, min);
        texture_anisotropy(GL_TEXTURE_2D, 0x84FE, 16.0f);
    } else if (material == 0 || material == 2) {
        texture_make_solid(auxiliary, 1, 0x2901, 0x2901, 0x2601, 0x2703,
                           material == 0 ? 96 : 224, material == 0 ? 192 : 32, 0, 0);
    }
}

#define team_textures (&SR_GLOBAL(int32_t, 0x183EBE440ULL))
#define palette_textures (&SR_GLOBAL(int32_t, 0x183EBF050ULL))
#define signal_textures (&SR_GLOBAL(int32_t, 0x183EBF074ULL))
#define panel_textures (&SR_GLOBAL(int32_t, 0x183EBF0F4ULL))
#define circular_texture SR_GLOBAL(int32_t, 0x183EBF0F0ULL)
#define effect_stamp SR_GLOBAL(int32_t, 0x183EBE43CULL)
#define white_disk SR_GLOBAL(int32_t, 0x183EBE438ULL)
#define resting_stamp SR_GLOBAL(int32_t, 0x183EBF118ULL)

static Pixel palette_pixel(int x, int y)
{
    static const Pixel swatches[] = {
        {32,32,32,192}, {128,16,16,192}, {32,32,96,192}, {128,128,128,192},
        {224,224,224,192}, {219,192,89,192}, {0,0,0,192},
    };
    if (!y)
        return swatches[x <= 6 ? x : 0];
    if (y == 1)
        return x == 1 ? (Pixel){192,16,16,192} : (Pixel){255,255,255,32};
    if (y == 15 && x >= 8)
        return (Pixel){96,96,96,32};
    return (Pixel){32,32,32,32};
}

static Pixel team_pixel(int texture, int x, int y, Pixel accent)
{
    if (x >= 64) {
        if (y < 64)
            return (Pixel){253,180,159,32};
        if (y < 96)
            return (Pixel){160,128,32,32};
        float dx = 79.5f - x, dy = 111.5f - y;
        float distance = sqrt_float(dy * dy + dx * dx);
        if (distance < 3.5f)
            return (Pixel){64,64,64,32};
        return distance < 6.0f ? (Pixel){56,64,253,32} : (Pixel){253,253,253,32};
    }
    int first_pair = texture <= team_textures[1];
    if (first_pair && y >= 96 && y < 100 && x >= 42 && x < 48)
        return accent;
    int offset = x >= 32 ? x - 32 : 31 - x;
    if (offset >= ((y - 80) >> 2))
        return (Pixel){96,96,96,32};
    if (texture == team_textures[2] && ((y < 126 && offset == 0) || (y < 124 && offset < 2)))
        return accent;
    if (first_pair && y < 126 && (offset < ((y - 112) >> 1) || offset < ((120 - y) >> 2)))
        return accent;
    return (Pixel){192,192,192,0};
}

static Pixel material_pixel(int texture, int x, int y, Pixel accent)
{
    Pixel pixel = {255,0,255,32};
    if (texture >= signal_textures[0] && texture <= signal_textures[2]) {
        pixel = (Pixel){32,32,32,32};
        if (x >= 40 && x < 88) {
            if (texture == signal_textures[0] && y >= 84 && y < 108)
                pixel = (Pixel){255,32,32,255};
            else if (texture == signal_textures[1] && y >= 52 && y < 76)
                pixel = (Pixel){255,255,32,255};
            else if (texture == signal_textures[2] && y >= 20 && y < 44)
                pixel = (Pixel){32,255,32,255};
        }
    }
    if (texture >= panel_textures[0] && texture <= panel_textures[5]) {
        static const Pixel colors[] = {
            {32,32,32,32}, {32,80,32,32}, {32,32,128,32},
            {192,192,192,32}, {247,181,25,32}, {64,16,16,32},
        };
        for (int i = 0; i < 6; i++)
            if (texture == panel_textures[i])
                pixel = colors[i];
        pixel.a = 32;
        if (y >= 88 && x >= 32 && x < 96 && (y < 92 || y >= 120 || x < 40 || x >= 56))
            pixel = (Pixel){96,96,96,192};
    }
    if (texture == SR_GLOBAL(int32_t, 0x183EBE434ULL))
        pixel = (Pixel){16,64,16,32};
    if (texture == SR_GLOBAL(int32_t, 0x183EBF10CULL))
        pixel = x >= 64 ? (Pixel){32,32,32,32} : (Pixel){128,120,112,1};
    if (texture == SR_GLOBAL(int32_t, 0x183EBF114ULL))
        pixel = x >= 64 ? (Pixel){64,24,12,32} : (Pixel){16,16,16,192};
    if (texture == resting_stamp)
        pixel = (Pixel){160,96,32,192};
    int distance_squared = (x - 64) * (x - 64) + (y - 64) * (y - 64);
    if (texture == circular_texture) {
        pixel = distance_squared < 2304 ? (Pixel){110,110,112,192} : (Pixel){32,32,32,4};
        if (y >= 120 && y < 124 && x >= 56 && x < 72)
            pixel = (Pixel){64,64,64,4};
    }
    if (texture == white_disk)
        pixel = (Pixel){255,255,255, distance_squared < 2304 ? 192 : 0};
    if (texture == effect_stamp) {
        float noise = _mm_cvtss_f32(sub_1400384F0(x * 0.0625f, y * 0.0625f, -1));
        pixel = (Pixel){255,255,255, noise * 6.0f + 48.0f > sqrt_float(distance_squared) ? 192 : 0};
    }
    if (texture >= palette_textures[0] && texture <= palette_textures[7]) {
        pixel = texture == palette_textures[1] ? (Pixel){128,16,16,128} : (Pixel){32,32,32,128};
        if (texture == palette_textures[2]) pixel = (Pixel){32,32,96,128};
        if (texture == palette_textures[3]) pixel = (Pixel){128,128,128,128};
        if (texture == palette_textures[4]) pixel = (Pixel){224,224,224,128};
        if (texture == palette_textures[5]) pixel = (Pixel){219,192,89,128};
        if (x >= 64) pixel = (Pixel){64,64,64,128};
    }
    if (texture >= team_textures[0] && texture <= team_textures[3])
        pixel = team_pixel(texture, x, y, accent);
    return pixel;
}

/* 0x14009A5F0 */
void render_procedural_texture(int texture, int mipmaps, uint32_t wrap_s, uint32_t wrap_t,
                               uint32_t mag, uint32_t min)
{
    extern float dword_1402B2830[], dword_1402B2834[], dword_1402B2838[];
    extern float dword_1402B283C, dword_1402B2840, dword_1402B2844;
    extern float dword_1402B2848, dword_1402B284C, dword_1402B2850;
    const float colors[3][3] = {
        {*dword_1402B2830, *dword_1402B2834, *dword_1402B2838},
        {dword_1402B283C, dword_1402B2840, dword_1402B2844},
        {dword_1402B2848, dword_1402B284C, dword_1402B2850},
    };
    Pixel accent = {0,0,0,192};
    for (int team = 0; team < 3; team++) {
        if (texture == team_textures[team]) {
            accent.r = truncate_float(colors[team][0] * 255.0f);
            accent.g = truncate_float(colors[team][1] * 255.0f);
            accent.b = truncate_float(colors[team][2] * 255.0f);
            break;
        }
    }
    int palette = texture == palette_textures[0];
    int size = palette ? 16 : 128;
    render_map_scratch_width = render_map_scratch_height = size;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            Pixel color = palette ? palette_pixel(x, y) : material_pixel(texture, x, y, accent);
            render_map_scratch_pixels[y * size + x] = pack_pixel(color);
        }
    }
    upload_scratch(texture, mipmaps, wrap_s, wrap_t, mag, min);
}
