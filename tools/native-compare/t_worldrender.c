// NC_WRAPPERS: 14007A8C0 1400D2B90 140123F80 1401241B0 140124FE0
/* Compare the render-target camera, the terrain passes through their real
 * tile draw, and the shadow-volume draw with separate mesh selectors. */
#include <string.h>
#include "camera.h"
#include "gl.h"
#include "model_draw.h"
#include "nc.h"
#include "renderer.h"
#include "terrain_render.h"
#include "texture_solid.h"

#ifdef NC_NATIVE
#define target_perspective ((void (*)(int, int, int, int, float, float, float))NC_ADDR(0x14007A8C0))
#define draw_tile ((void (*)(int))NC_ADDR(0x1400D2B90))
#define draw_reflection ((void (*)(int))NC_ADDR(0x140123F80))
#define offset_state ((void (*)(int))NC_ADDR(0x1401241B0))
#define shadow_volume ((void (*)(int, int, const float *, const float *))NC_ADDR(0x140124FE0))
#elif defined(NC_CLIENT_WRAPPERS)
long long sub_14007A8C0(int, int, int, int, float, float, float);
long long sub_1400D2B90(int);
long long sub_140123F80(int);
double sub_1401241B0(int);
long long sub_140124FE0(int, int, unsigned *, long long);
#define target_perspective sub_14007A8C0
#define draw_tile sub_1400D2B90
#define draw_reflection sub_140123F80
#define offset_state sub_1401241B0
#define shadow_volume(v, i, p, r) sub_140124FE0(v, i, (unsigned *)(p), (long long)(uintptr_t)(r))
#else
#define target_perspective camera_begin_target_perspective
#define draw_tile terrain_draw_tile
#define draw_reflection terrain_draw_reflection
#define offset_state terrain_polygon_offset_state
#define shadow_volume model_draw_shadow_volume
#endif

static void viewport(GLint x, GLint y, GLsizei w, GLsizei h) { nc_line("viewport %d %d %d %d", x, y, w, h); }
static void scissor(GLint x, GLint y, GLsizei w, GLsizei h) { nc_line("scissor %d %d %d %d", x, y, w, h); }
static void enable(GLenum cap) { nc_line("enable %x", cap); }
static void disable(GLenum cap) { nc_line("disable %x", cap); }
static void enable_attrib(GLuint i) { nc_line("enable attrib %u", i); }
static void disable_attrib(GLuint i) { nc_line("disable attrib %u", i); }
static void bind_buffer(GLenum target, GLuint buffer) { nc_line("bind buffer %x %u", target, buffer); }
static void bind_texture(GLenum target, GLuint texture) { nc_line("bind texture %x %u", target, texture); }
static void active_texture(GLenum unit) { nc_line("active texture %x", unit); }
static void use_program(GLuint program) { nc_line("program %u", program); }
static void polygon_offset(GLfloat factor, GLfloat units)
{
    const float values[] = {factor, units};
    nc_floats("polygon offset", values, 2);
}
static void uniform1f(GLint location, GLfloat v)
{
    nc_line("uniform1f %d", location);
    nc_floats(" value", &v, 1);
}
static void uniform3fv(GLint location, GLsizei count, const GLfloat *v)
{
    nc_line("uniform3fv %d %d", location, count);
    nc_floats(" vector", v, 3);
}
static void uniform_matrix(GLint location, GLsizei count, GLboolean transpose, const GLfloat *matrix)
{
    nc_line("uniform matrix %d %d %u", location, count, transpose);
    nc_floats(" matrix", matrix, 16);
}
static void attrib4fv(GLuint attribute, const GLfloat *v)
{
    nc_line("attrib4fv %u", attribute);
    nc_floats(" attrib", v, 4);
}
static void attrib_pointer(GLuint index, GLint size, GLenum type, GLboolean normalized,
                           GLsizei stride, const void *offset)
{
    nc_line("attrib pointer %u %d %x %u %d %p", index, size, type, normalized, stride, offset);
}
static void draw_elements(GLenum mode, GLsizei count, GLenum type, const void *indices)
{
    nc_line("draw elements %x %d %x %p", mode, count, type, indices);
}

static void install_gl(void)
{
    *(void **)slot_glViewport = (void *)viewport;
    SR_GLOBAL(void *, 0x144980CE8ULL) = (void *)scissor;
    SR_GLOBAL(void *, 0x144980D68ULL) = (void *)enable;
    SR_GLOBAL(void *, 0x144980D60ULL) = (void *)disable;
    *(void **)slot_glEnableVertexAttribArray = (void *)enable_attrib;
    *(void **)slot_glDisableVertexAttribArray = (void *)disable_attrib;
    *(void **)slot_glBindBuffer = (void *)bind_buffer;
    *(void **)slot_glBindTexture = (void *)bind_texture;
    *(void **)slot_glActiveTexture = (void *)active_texture;
    *(void **)slot_glUseProgram = (void *)use_program;
    *(void **)slot_glUniform1f = (void *)uniform1f;
    *(void **)slot_glUniform3fv = (void *)uniform3fv;
    *(void **)slot_glUniformMatrix4fv = (void *)uniform_matrix;
    *(void **)slot_glVertexAttrib4fv = (void *)attrib4fv;
    *(void **)slot_glVertexAttribPointer = (void *)attrib_pointer;
    *(void **)&flt_140384000[131076] = (void *)draw_elements;
    *(void **)&flt_140384000[131078] = (void *)polygon_offset;
}

static void seed_render_state(void)
{
    float words[sizeof(RendererCamera) / sizeof(float)];
    for (size_t i = 0; i < sizeof words / sizeof *words; i++)
        words[i] = nc_float(-2, 2);
    memcpy(renderer_camera, words, sizeof words);
    *terrain_shader = (TerrainProgram){.program = nc_rand_below(99), .light_direction = 12,
        .ambient = 13, .diffuse = 17, .view_position = 20, .model_view_projection = 25};
    *shadow_volume_program = (ShadowProgram){.program = nc_rand_below(99), .model = 2,
        .model_view_projection = 3, .light_direction = 5, .length = 6, .projection = 8, .view = 10};
    for (int i = 0; i < 3; i++) {
        terrain_light_direction[i] = nc_float(-1, 1);
        terrain_light_ambient[i] = nc_float(-2, 2);
        terrain_light_diffuse[i] = nc_float(-2, 2);
    }
    terrain_normal_texture = 2;
    terrain_detail_texture = 4;
    terrain_color_texture = 6;
    terrain_reflection_texture = 8;
    terrain_mask_texture = 10;
    renderer_white_texture = nc_rand_below(1000);
    for (int i = 0; i < 12; i++)
        texture_records[i].gl_name = 1024 + nc_rand_below(4000);
    for (int i = 0; i < 32; i++)
        model_buffers[i] = 32 + nc_rand_below(2000);
    for (int i = 0; i < 4; i++) {
        model_table[i] = 4 + i;
        model_meshes[i].stride = 3 + i * 2;
        model_meshes[i].triangle_count = 15 + i * 5;
        model_meshes[i].adjacency_triangle_count = 16 + i * 5;
    }
    for (int i = 0; i < 64; i++)
        terrain_tile_vertex_slots[i] = nc_rand_below(16);
    terrain_tile_index_slot = nc_rand_below(16);
    terrain_tile_triangle_count = nc_rand_below(4096);
}

int main(void)
{
    nc_map_image();
    install_gl();
    for (int n = 0; n < nc_cases(1200); n++) {
        nc_set_mxcsr(0x1F80);
        nc_seed((uint64_t)n);
        seed_render_state();
        nc_line("case %d", n);
        switch (n % 10) {
        case 0: case 1: case 2: case 3: case 4: {
            renderer_target_width = 1 + nc_rand_below(4000);
            renderer_target_height = 1 + nc_rand_below(4000);
            renderer_canvas_width = nc_float(10, 1920);
            renderer_canvas_height = nc_float(10, 1080);
            renderer_reverse_depth = (n % 2) ? 0 : 0x80000000u;
            int x = (int)nc_rand_below(1800) - 50;
            int y = (int)nc_rand_below(1000) - 50;
            int width = (int)nc_rand_below(1500);
            int height = (int)nc_rand_below(850);
            float near = nc_float(0.01, 0.8), far = nc_float(20, 10000), fov = nc_float(0.2, 2.0);
            nc_set_mxcsr(0x1F80 | ((unsigned)(n / 10) % 4 << 13));
            target_perspective(x, y, width, height, near, far, fov);
            break;
        }
        case 5: case 6: {
            float position[3], rotation[9];
            for (int k = 0; k < 3; k++)
                position[k] = nc_float(-30, 30);
            for (int k = 0; k < 9; k++)
                rotation[k] = nc_float(-1, 1);
            int vertex_model = (int)nc_rand_below(4);
            int index_model = (vertex_model + 1) % 4;
            shadow_volume(vertex_model, index_model, n % 3 ? position : NULL, rotation);
            break;
        }
        case 7: draw_reflection((n / 10) % 2 ? -1 : 0); break;
        case 8: offset_state((n / 10) % 2 ? 5 : 0); break;
        case 9: draw_tile(nc_rand_below(64)); break;
        }
        float words[sizeof(RendererCamera) / sizeof(float)];
        memcpy(words, renderer_camera, sizeof words);
        nc_floats("camera", words, sizeof words / sizeof *words);
    }
    return 0;
}
