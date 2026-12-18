// NC_WRAPPERS: 1400990A0 140099DD0
#include <string.h>
#include <windows.h>
#include "gl.h"
#include "nc.h"
#include "render_maps.h"
#include "render_texture_arrays.h"
#include "renderer.h"

#ifdef NC_NATIVE
#define replay_layer(i, l, s, t, a, b) \
    ((void (*)(int, int, int64_t, uint32_t, uint32_t, uint32_t, uint32_t))NC_ADDR(0x1400990A0))(i, l, 1, s, t, a, b)
#define replay_fbo ((void (*)(int, int, uint32_t, uint32_t, uint32_t, uint32_t))NC_ADDR(0x140099DD0))
#elif defined(NC_CLIENT_WRAPPERS)
double sub_1400990A0(int, int, int64_t, uint32_t, uint32_t, uint32_t, uint32_t);
double sub_140099DD0(int, int, uint32_t, uint32_t, uint32_t, uint32_t);
#define replay_layer(i, l, s, t, a, b) sub_1400990A0(i, l, 1, s, t, a, b)
#define replay_fbo sub_140099DD0
#else
#define replay_layer render_painted_material_layer
#define replay_fbo render_layered_material_textures
#endif

static void record_bind(GLenum target, GLuint name) { nc_line("bind %x %u", target, name); }
static void record_mipmap(GLenum target) { nc_line("mipmap %x", target); }
static void record_sampler(GLenum target, GLenum key, GLint value)
{
    nc_line("sampler %x %x %x", target, key, value);
}
static void record_sampler_float(GLenum target, GLenum key, GLfloat value)
{
    nc_line("sampler float %x %x", target, key);
    nc_floats("value", &value, 1);
}
static void record_image(GLenum target, GLint level, GLint internal, GLsizei w, GLsizei h, GLsizei d,
                         GLint border, GLenum format, GLenum type, const void *pixels)
{
    nc_line("image %x %d %x %d %d %d %d %x %x %d", target, level, internal, w, h, d, border,
            format, type, pixels == NULL);
}
static void record_subimage(GLenum target, GLint level, GLint x, GLint y, GLint z, GLsizei w, GLsizei h,
                            GLsizei d, GLenum format, GLenum type, const void *pixels)
{
    nc_line("subimage %x %d %d %d %d %d %d %d %x %x %d %016llx", target, level, x, y, z, w, h, d, format,
            type, pixels == render_map_scratch_pixels,
            (unsigned long long)nc_hash(pixels, (size_t)w * h * d * sizeof(uint32_t)));
}
static void record_framebuffer(GLenum target, GLuint name)
{
    nc_line("framebuffer %x %u", target, name);
}
static void record_layer(GLenum target, GLenum slot, GLuint name, GLint level, GLint layer)
{
    nc_line("layer %x %x %u %d %d", target, slot, name, level, layer);
}
static void record_viewport(GLint x, GLint y, GLsizei width, GLsizei height)
{
    nc_line("viewport %d %d %d %d", x, y, width, height);
}
static void record_disable(GLenum state) { nc_line("disable %x", state); }
static void record_blend(GLenum s, GLenum d) { nc_line("blend %x %x", s, d); }
static void record_depth(GLboolean write) { nc_line("depth %u", write); }
static void record_mask(GLboolean r, GLboolean g, GLboolean b, GLboolean a)
{
    nc_line("mask %u %u %u %u", r, g, b, a);
}
static void record_rect(float x, float y, float w, float h, int flags, float r, float g, float b, float a)
{
    const float values[] = { x, y, w, h, r, g, b, a };
    nc_line("rect flags %x", flags);
    nc_floats("rect geometry and rgba", values, 8);
}

static void install_recorders(void)
{
    *(void **)slot_glViewport = record_viewport;
    *(void **)slot_glBindFramebuffer = record_framebuffer;
    *(void **)slot_glBindTexture = record_bind;
    *(void **)slot_glGenerateMipmap = record_mipmap;
    *(void **)NC_ADDR(0x140404078) = record_image;
    *(void **)NC_ADDR(0x140404080) = record_subimage;
    *(void **)NC_ADDR(0x140404750) = record_layer;
    SR_GLOBAL(void *, 0x144980D60ULL) = record_disable;
    SR_GLOBAL(void *, 0x144980D58ULL) = record_depth;
    SR_GLOBAL(void *, 0x144980D50ULL) = record_mask;
    SR_GLOBAL(void *, 0x144980D80ULL) = record_blend;
    SR_GLOBAL(void *, 0x144980D00ULL) = record_sampler;
    SR_GLOBAL(void *, 0x144980CF0ULL) = record_sampler_float;
#ifdef NC_NATIVE
    nc_redirect(0x14006CFF0, record_rect);
#else
    DWORD old;
    VirtualProtect((void *)renderer_draw_textured_rect, 16, PAGE_EXECUTE_READWRITE, &old);
    nc_redirect((uintptr_t)renderer_draw_textured_rect, record_rect);
#endif
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    install_recorders();
    for (int n = 0; n < nc_cases(2000); ++n) {
        nc_seed((uint64_t)n + 1);
        int kind = n % 2;
        int variant = n / 2;
        int material = (int)nc_rand_below(3);
        uint32_t wrap_s = (uint32_t)nc_rand(), wrap_t = (uint32_t)nc_rand();
        uint32_t mag = (uint32_t)nc_rand(), min = (uint32_t)nc_rand();
        int32_t *textures = &SR_GLOBAL(int32_t, 0x183EBC404ULL);
        for (int i = 0; i < 12; ++i) {
            textures[i] = 10 + i;
            texture_records[10 + i].gl_name = (uint32_t)nc_rand();
        }
        int32_t *fb_slot = &SR_GLOBAL(int32_t, 0x183E97790ULL);
        uint32_t *fb_names = &SR_GLOBAL(uint32_t, 0x183E990C0ULL);
        *fb_slot = variant % 7;
        fb_names[2 * *fb_slot] = (uint32_t)nc_rand();
        renderer_white_texture = (uint32_t)nc_rand();
        memset(renderer_camera, 0xA5, sizeof(RendererCamera));
        render_map_channel_order = kind ? variant % 2 : (variant / 13) % 2;
        memset(render_map_scratch_pixels, 0x5A, 128 * 128 * sizeof(uint32_t));
        if (!kind) {
            int layer = variant % 13 - 1;
            nc_line("case %d material %d layer %d order %d", n, material, layer, render_map_channel_order);
            replay_layer(material, layer, wrap_s, wrap_t, mag, min);
        } else {
            int layers = variant % 5 - 1;
            int mipmaps = variant % 2;
            SR_GLOBAL(int32_t, 0x1A4CF0940ULL) = layers;
            for (int layer = 0; layer < layers; ++layer) {
                int source = (int)nc_rand_below(3), group = (int)nc_rand_below(3), shape = (int)nc_rand_below(4);
                int32_t *entry = &SR_GLOBAL(int32_t, 0x1A4CF0944ULL + 12 * layer);
                entry[0] = source;
                entry[1] = group;
                entry[2] = shape;
                float *mask = &SR_GLOBAL(float, 0x1ABC89C44ULL + 0x3040 * group + 0x300 * shape);
                for (int i = 0; i < 4; ++i)
                    mask[i] = nc_float_plain(-2.0f, 4.0f);
            }
            nc_line("case %d material %d layer count %d mipmaps %d", n, material, layers, mipmaps);
            replay_fbo(material, mipmaps, wrap_s, wrap_t, mag, min);
        }
        nc_line("camera %016llx scratch %d %d %016llx",
                (unsigned long long)nc_hash(renderer_camera, sizeof(RendererCamera)),
                render_map_scratch_width, render_map_scratch_height,
                (unsigned long long)nc_hash(render_map_scratch_pixels, 128 * 128 * sizeof(uint32_t)));
    }
    return 0;
}
