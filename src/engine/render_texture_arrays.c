/* Procedural paint and framebuffer-composited material texture arrays. */
#include <string.h>
#include "arith.h"
#include "camera.h"
#include "gl.h"
#include "math3d.h"
#include "render_maps.h"
#include "render_texture_arrays.h"
#include "renderer.h"

enum {
    MATERIAL_TEXTURE_SIZE = 128,
    PAINT_LAYERS = 11,
    GL_TEXTURE_MIN_FILTER = 0x2801,
    GL_TEXTURE_MAG_FILTER = 0x2800,
    GL_TEXTURE_WRAP_S = 0x2802,
    GL_TEXTURE_WRAP_T = 0x2803,
    GL_TEXTURE_MAX_ANISOTROPY = 0x84FE,
    MODEL_GROUP_BYTES = 0x3040,
    MODEL_SUBMESH_BYTES = 0x300,
};

typedef struct MaterialTextures {
    int32_t diffuse, auxiliary, paint, paint_detail;
} MaterialTextures;

typedef struct MaterialLayer {
    int32_t source_material;
    int32_t model_group;
    int32_t submesh;
} MaterialLayer;

typedef struct MaterialMaskRect {
    float x, width, y, height;
} MaterialMaskRect;

#define materials (&SR_GLOBAL(MaterialTextures, 0x183EBC404ULL))
#define material_layer_count SR_GLOBAL(int32_t, 0x1A4CF0940ULL)
#define material_layers (&SR_GLOBAL(MaterialLayer, 0x1A4CF0944ULL))
#define material_framebuffer_slot SR_GLOBAL(int32_t, 0x183E97790ULL)
#define material_framebuffer_names (&SR_GLOBAL(uint32_t, 0x183E990C0ULL))

extern __m128 noise_value_2d(float x, float y, int seed);
extern char texture_array_image_slot[] __asm__("glTexImage3D");
extern char texture_array_subimage_slot[] __asm__("glTexSubImage3D");
extern char texture_array_framebuffer_layer_slot[] __asm__("glFramebufferTextureLayer");
#define array_tex_image SR_GL_SLOT(texture_array_image_slot, \
    void (*)(GLenum, GLint, GLint, GLsizei, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *))
#define array_tex_subimage SR_GL_SLOT(texture_array_subimage_slot, \
    void (*)(GLenum, GLint, GLint, GLint, GLint, GLsizei, GLsizei, GLsizei, GLenum, GLenum, const void *))
#define array_framebuffer_layer SR_GL_SLOT(texture_array_framebuffer_layer_slot, \
    void (*)(GLenum, GLenum, GLuint, GLint, GLint))
#define array_tex_parameter SR_GL_STATE_SLOT(0x144980D00ULL, void (*)(GLenum, GLenum, GLint))
#define array_anisotropy SR_GL_STATE_SLOT(0x144980CF0ULL, void (*)(GLenum, GLenum, GLfloat))

static void allocate_texture_array(int layers, uint32_t wrap_s, uint32_t wrap_t, uint32_t mag, uint32_t min)
{
    array_tex_parameter(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, (int32_t)wrap_s);
    array_tex_parameter(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, (int32_t)wrap_t);
    array_tex_parameter(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, (int32_t)mag);
    array_tex_parameter(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, (int32_t)min);
    array_tex_image(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA, render_map_scratch_width, render_map_scratch_height,
                    layers, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
}

static int in_span(int position, int start, unsigned length)
{
    return (unsigned)(position - start) < length;
}

static uint32_t paint_pixel(int layer, int x, int y, int reverse_channels)
{
    int base = 0, shade = 0, mark = 0;
    switch (layer) {
    case 1: case 2: case 6: case 7:
        base = 255;
        shade = 32;
        if (layer == 1 || layer == 2)
            mark = in_span(y, layer == 1 ? 5 : 117, 6);
        else
            mark = in_span(x, layer == 6 ? 5 : 117, 6);
        break;
    case 3: case 8:
        base = shade = 255;
        mark = layer == 3 ? in_span(y, 16, 16) || in_span(y, 96, 16)
                          : in_span(x, 16, 16) || in_span(x, 96, 16);
        break;
    case 4: case 5: case 9: case 10:
        base = shade = 255;
        if (layer == 4 || layer == 5)
            mark = in_span(y, layer == 4 ? 5 : 117, 6) && in_span(x, 32, 64);
        else
            mark = in_span(x, layer == 9 ? 5 : 117, 6) && in_span(y, 32, 64);
        break;
    }
    uint32_t alpha = mark ? 255u : 0u;
    if (reverse_channels)
        return ((uint32_t)base << 24) | ((uint32_t)base << 16) | ((uint32_t)shade << 8) | alpha;
    return (alpha << 24) | ((uint32_t)shade << 16) | ((uint32_t)base << 8) | (uint32_t)base;
}

static void upload_paint_layer(int texture, int layer, uint32_t wrap_s, uint32_t wrap_t, uint32_t mag, uint32_t min)
{
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture_records[texture].gl_name);
    if (!layer)
        allocate_texture_array(PAINT_LAYERS, wrap_s, wrap_t, mag, min);
    array_tex_subimage(GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer, render_map_scratch_width,
                       render_map_scratch_height, 1, GL_RGBA, GL_UNSIGNED_BYTE, render_map_scratch_pixels);
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    array_anisotropy(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY, 16.0f);
}

/* 0x1400990A0 */
void render_painted_material_layer(int material, int layer, uint32_t wrap_s, uint32_t wrap_t,
                                   uint32_t mag, uint32_t min)
{
    int reverse_channels = render_map_channel_order;
    render_map_scratch_width = MATERIAL_TEXTURE_SIZE;
    render_map_scratch_height = MATERIAL_TEXTURE_SIZE;
    for (int y = 0; y < render_map_scratch_height; ++y) {
        for (int x = 0; x < render_map_scratch_width; ++x)
            render_map_scratch_pixels[y * render_map_scratch_width + x] = paint_pixel(layer, x, y, reverse_channels);
    }
    upload_paint_layer(materials[material].paint, layer, wrap_s, wrap_t, mag, min);

    reverse_channels = render_map_channel_order;
    for (int y = 0; y < render_map_scratch_height; ++y) {
        for (int x = 0; x < render_map_scratch_width; ++x) {
            uint32_t pixel = 0;
            if ((unsigned)((uint32_t)layer - 1u) < PAINT_LAYERS - 1) {
                float noise = _mm_cvtss_f32(noise_value_2d((float)x, (float)y, 1023));
                unsigned detail = (unsigned)truncate_float((noise + noise) + 130.0f);
                pixel = reverse_channels ? (128u << 24) + (detail << 16) : 128u + (detail << 8);
            }
            render_map_scratch_pixels[y * render_map_scratch_width + x] = pixel;
        }
    }
    upload_paint_layer(materials[material].paint_detail, layer, wrap_s, wrap_t, mag, min);
}

static void begin_material_array_render(void)
{
    static const float identity[16] = {
        1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1
    };
    glBindFramebuffer(GL_FRAMEBUFFER, material_framebuffer_names[2 * (int64_t)material_framebuffer_slot]);
    glViewport(0, 0, render_map_scratch_width, render_map_scratch_height);

    RendererCamera *camera = renderer_camera;
    float width = (float)render_map_scratch_width;
    float height = (float)render_map_scratch_height;
    float inverse_width = 1.0f / width;
    float inverse_height = 1.0f / height;
    float projection[16] = {
        inverse_width + inverse_width, 0, 0, 0,
        0, inverse_height + inverse_height, 0, 0,
        0, 0, -1.0f, 0,
        -(inverse_width * width), -(inverse_height * height), -0.0f, 1.0f
    };
    memcpy(camera->projection, projection, sizeof projection);
    memcpy(camera->view, identity, sizeof identity);
    memcpy(camera->model, identity, sizeof identity);
    math_mat4_multiply(camera->model_view, camera->model, camera->view);
    math_mat4_multiply(camera->view_projection, camera->view, camera->projection);
    math_mat4_multiply(camera->model_view_projection, camera->model_view, camera->projection);
    glDisable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_CULL_FACE);
}

/* 0x140099DD0 */
void render_layered_material_textures(int material, int mipmaps, uint32_t wrap_s, uint32_t wrap_t,
                                      uint32_t mag, uint32_t min)
{
    for (int pass = 0; pass < 2; ++pass) {
        int texture = pass ? materials[material].auxiliary : materials[material].diffuse;
        render_map_scratch_width = MATERIAL_TEXTURE_SIZE;
        render_map_scratch_height = MATERIAL_TEXTURE_SIZE;
        glBindTexture(GL_TEXTURE_2D_ARRAY, texture_records[texture].gl_name);
        allocate_texture_array(material_layer_count, wrap_s, wrap_t, mag, min);
        begin_material_array_render();

        for (int layer = 0; layer < material_layer_count; ++layer) {
            array_framebuffer_layer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, texture_records[texture].gl_name, 0, layer);
            const MaterialLayer *entry = &material_layers[layer];
            const MaterialTextures *source = &materials[entry->source_material];
            int source_texture = pass ? source->auxiliary : source->diffuse;
            int64_t offset = (int64_t)entry->model_group * MODEL_GROUP_BYTES + (int64_t)entry->submesh * MODEL_SUBMESH_BYTES;
            MaterialMaskRect mask = SR_GLOBAL(MaterialMaskRect, 0x1ABC89C44ULL + offset);
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glBindTexture(GL_TEXTURE_2D, texture_records[source_texture].gl_name);
            renderer_draw_textured_rect(0.0f, 0.0f, 128.0f, 128.0f, RENDERER_RECT_FLIP_V,
                                        1.0f, 1.0f, 1.0f, 1.0f);
            if (!pass) {
                glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_TRUE);
                glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
                renderer_draw_textured_rect(mask.x * 128.0f, mask.y * 128.0f, mask.width * 128.0f,
                                            mask.height * 128.0f, RENDERER_RECT_FLIP_V, 0.0f, 0.0f, 0.0f, 1.0f);
            }
        }
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
        glBindTexture(GL_TEXTURE_2D_ARRAY, texture_records[texture].gl_name);
        if (mipmaps)
            glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
        array_anisotropy(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY, 16.0f);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}
