// NC_WRAPPERS: 140124AF0 1400FBA50
#include "camera.h"
#include "gl.h"
#include "model_draw.h"
#include "nc.h"
#include "render_frame.h"
#include "scene_queue.h"
#include "texture_solid.h"

#ifdef NC_NATIVE
#define draw_scene(m, f) ((void (*)(int, int))NC_ADDR(0x140124AF0))(m, f)
#elif defined(NC_CLIENT_WRAPPERS)
double sub_140124AF0(int, int);
#define draw_scene sub_140124AF0
#else
#define draw_scene render_frame_draw_scene_models
#endif

static void int_uniform(GLint location, GLint value) { nc_line("int %d %d", location, value); }
static void uniform3(GLint location, GLsizei count, const float *v)
{
    nc_line("uniform3 %d %d", location, count);
    nc_floats("  values", v, 3);
}
static void matrix3(GLint location, GLsizei count, GLboolean transpose, const float *v)
{
    nc_line("mat3 %d %d %u", location, count, transpose);
    nc_floats("  values", v, 9);
}
static void matrix4(GLint location, GLsizei count, GLboolean transpose, const float *v)
{
    nc_line("mat4 %d %d %u", location, count, transpose);
    nc_floats("  values", v, 16);
}
static void enable(GLuint attrib) { nc_line("enable %u", attrib); }
static void disable(GLuint attrib) { nc_line("disable %u", attrib); }
static void active(GLenum unit) { nc_line("active %x", unit); }
static void bind_texture(GLenum type, GLuint id) { nc_line("texture %x %u", type, id); }
static void bind_buffer(GLenum type, GLuint id) { nc_line("buffer %x %u", type, id); }
static void attrib4(GLuint index, const float *values)
{
    nc_line("attrib4 %u", index);
    nc_floats("  values", values, 4);
}
static void attrib(GLuint id, GLint size, GLenum type, GLboolean norm, GLsizei stride, const void *offset)
{ nc_line("attrib %u %d %x %u %d %p", id, size, type, norm, stride, offset); }
static void draw(GLenum mode, GLint first, GLsizei count) { nc_line("draw %x %d %d", mode, first, count); }

static void attach(GLenum target, GLenum slot, GLenum type, GLuint id, GLint level)
{ nc_line("attach %x %x %x %u %d", target, slot, type, id, level); }
static void viewport(GLint x, GLint y, GLsizei width, GLsizei height)
{ nc_line("viewport %d %d %d %d", x, y, width, height); }
static void mask(GLboolean state) { nc_line("mask %u", state); }
static void clear_color(float r, float g, float b, float a)
{ float v[] = {r,g,b,a}; nc_floats("clear color", v, 4); }
static void preview(int n)
{
    renderer_canvas_width = 1024.0f;
    renderer_canvas_height = 640.0f;
    renderer_display->render_width = 960 + n;
    renderer_display->render_height = 540 + n;
    renderer_current_font = 0;
    renderer_fonts[0].loaded = n & 1;
    renderer_fonts[0].texture = 0;
    int32_t *style = &SR_GLOBAL(int32_t, 0x151E461E8ULL);
    style[0] = n & 1;
    style[1] = nc_rand_below(16);
    style[4] = nc_rand_below(16);
    style[2] = nc_rand();
    style[3] = nc_rand();
    style[5] = nc_rand();
    for (int i = 0; i < 64; i++)
        SR_GLOBAL(int32_t, 0x183EBC244ULL + i * 4) = nc_rand_below(9);
    SR_GLOBAL(int32_t, 0x183EBE404ULL) = 2;
    SR_GLOBAL(int32_t, 0x183EBE430ULL) = 3;
    SR_GLOBAL(int32_t, 0x183EBF170ULL) = 4;
    SR_GLOBAL(int32_t, 0x183EBF17CULL) = 5;
    SR_GLOBAL(int32_t, 0x183E97744ULL) = 0;
    SR_GLOBAL(GLuint, 0x183E990C0ULL) = nc_rand();
    SR_GLOBAL(GLuint, 0x1515AD290ULL) = nc_rand();
    SR_GLOBAL(GLuint, 0x1515ADA10ULL) = nc_rand();
    client_texture_records[2].gl_name = nc_rand();
    client_texture_records[3].gl_name = nc_rand();
#ifdef NC_NATIVE
    ((void (*)(void))NC_ADDR(0x1400FBA50))();
#elif defined(NC_CLIENT_WRAPPERS)
    extern int64_t sub_1400FBA50(void);
    sub_1400FBA50();
#else
    render_frame_character_preview();
#endif
    nc_floats("view", &SR_GLOBAL(float, 0x183F7C544ULL), 12);
    nc_floats("preview camera", (float *)renderer_camera, 96);
    nc_floats("lighting", &SR_GLOBAL(float, 0x184178D40ULL), 7);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    glDepthFunc = active;
    *(void **)slot_glUseProgram = active;
    *(void **)slot_glBindFramebuffer = bind_buffer;
    *(void **)slot_glFramebufferTexture2D = attach;
    *(void **)slot_glViewport = viewport;
    SR_GLOBAL(void *, 0x144980D68ULL) = enable;
    SR_GLOBAL(void *, 0x144980D60ULL) = disable;
    SR_GLOBAL(void *, 0x144980D58ULL) = mask;
    SR_GLOBAL(void *, 0x144980D28ULL) = active;
    SR_GLOBAL(void *, 0x144980D30ULL) = clear_color;
    SR_GLOBAL(void *, 0x144980D80ULL) = bind_texture;
    *(void **)slot_glUniform1i = int_uniform;
    *(void **)slot_glUniform3fv = uniform3;
    *(void **)slot_glUniformMatrix3fv = matrix3;
    *(void **)slot_glUniformMatrix4fv = matrix4;
    *(void **)slot_glEnableVertexAttribArray = enable;
    *(void **)slot_glDisableVertexAttribArray = disable;
    *(void **)slot_glActiveTexture = active;
    *(void **)slot_glBindTexture = bind_texture;
    *(void **)slot_glBindBuffer = bind_buffer;
    *(void **)slot_glVertexAttrib4fv = attrib4;
    *(void **)slot_glVertexAttribPointer = attrib;
    *(void **)slot_glDrawArrays = draw;
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n);
        SR_GLOBAL(int32_t, 0x16B165F68ULL) = n % 17 == 0;
        SR_GLOBAL(int32_t, 0x183EBE408ULL) = nc_rand_below(9);
        render_frame_shading_cubemap = nc_rand_below(9);
        for (int i = 0; i < 9; i++) {
            texture_records[i].gl_name = nc_rand();
            model_table[i] = nc_rand_below(9);
            model_buffers[2 * i] = nc_rand();
            model_meshes[i].stride = nc_rand_below(64);
            model_meshes[i].triangle_count = nc_rand();
            SR_GLOBAL(int32_t, 0x1515AD2A8ULL + 4 * i) = nc_rand();
        }
        SR_GLOBAL(int32_t, 0x1515AD2E0ULL) = nc_rand();
        SR_GLOBAL(int32_t, 0x1515AD484ULL) = nc_rand();
        SR_GLOBAL(int32_t, 0x1515AD488ULL) = nc_rand();
        static const uint64_t vectors[] = {0x183F7C544ULL, 0x183F7C568ULL, 0x18417DE78ULL,
                                            0x184178D40ULL, 0x184178D50ULL};
        for (int i = 0; i < 5; i++)
            for (int k = 0; k < 3; k++)
                SR_GLOBAL(float, vectors[i] + 4 * k) = nc_float(-2, 2);
        for (int i = 0; i < 16; i++) {
            renderer_camera->projection[i] = nc_float(-2, 2);
            renderer_camera->view[i] = nc_float(-2, 2);
            renderer_camera->model[i] = nc_float(-2, 2);
        }
        scene_queue_count = n % 10 - 1;
        for (int i = 0; i < 8; i++) {
            SR_GLOBAL(int32_t, 0x18417E1B8ULL + 4 * i) = nc_rand_below(8);
            SceneEntry *entry = &scene_queue[i];
            entry->model = nc_rand_below(9);
            entry->flags = nc_rand_below(4);
            entry->textures[0] = nc_rand_below(9);
            for (int k = 0; k < 3; k++)
                entry->position[k] = nc_float(-100, 100);
            for (int k = 0; k < 9; k++)
                entry->rotation[k] = nc_float(-2, 2);
            for (int k = 0; k < 4; k++)
                entry->unknown_68[k] = nc_float(-2, 2);
        }
        nc_line("case %d", n);
        draw_scene(n % 6 - 2, (n >> 1) & 1);
        nc_floats("model", renderer_camera->model, 16);
        nc_floats("model view", renderer_camera->model_view, 16);
        nc_floats("model view projection", renderer_camera->model_view_projection, 16);
        preview(n);
    }
    return 0;
}
