// NC_WRAPPERS: 140093E60
/* Compare all cubemap faces, sky and terrain draws, filter uploads and clip state. */
#include "camera.h"
#include "gl.h"
#include "nc.h"
#include "render_frame.h"
#include "renderer.h"
#include "terrain_render.h"
#include "texture_solid.h"

extern int32_t unk_14040488C;
#ifdef NC_NATIVE
#define update() ((void (*)(void))NC_ADDR(0x140093E60))()
#elif defined(NC_CLIENT_WRAPPERS)
long long sub_140093E60(void);
#define update() sub_140093E60()
#else
#define update render_frame_update_shading_cubemap
#endif

static void enum_call(unsigned operation, GLenum arg) { nc_line("%u %x", operation, arg); }
static void depth(GLenum func) { enum_call(1, func); }
static void depth_mask(GLboolean mask) { enum_call(2, mask); }
static void enable(GLenum cap) { enum_call(3, cap); }
static void disable(GLenum cap) { enum_call(4, cap); }
static void clear(GLenum bits) { enum_call(5, bits); }
static void clear_stencil(GLint stencil) { enum_call(6, stencil); }
static void stencil_mask(GLuint mask) { enum_call(7, mask); }
static void front_face(GLenum face) { enum_call(8, face); }
static void program(GLuint id) { enum_call(9, id); }
static void enable_attrib(GLuint index) { enum_call(10, index); }
static void disable_attrib(GLuint index) { enum_call(11, index); }
static void active_texture(GLenum unit) { enum_call(12, unit); }
static void fbo(GLenum type, GLuint id) { nc_line("fbo %x %u", type, id); }
static void color_mask(GLboolean r, GLboolean g, GLboolean b, GLboolean a)
{ nc_line("color mask %u %u %u %u", r, g, b, a); }
static void clear_color(GLfloat r, GLfloat g, GLfloat b, GLfloat a)
{ const float rgba[] = {r,g,b,a}; nc_floats("clear color", rgba, 4); }
static void blend(GLenum src, GLenum dst) { nc_line("blend %x %x", src, dst); }
static void fbo_texture(GLenum f, GLenum a, GLenum t, GLuint tex, GLint level)
{ nc_line("attachment %x %x %x %u %d", f, a, t, tex, level); }
static void viewport(GLint x, GLint y, GLsizei w, GLsizei h)
{ nc_line("viewport %d %d %d %d", x, y, w, h); }
static void uniform(GLint location, GLfloat value)
{ nc_line("uniform %d", location); nc_floats("  value", &value, 1); }
static void vector(GLint location, GLsizei count, const GLfloat *v)
{ nc_line("vec3 %d %d", location, count); nc_floats("  values", v, 3); }
static void matrix(GLint location, GLsizei count, GLboolean transpose, const GLfloat *v)
{ nc_line("matrix %d %d %u", location, count, transpose); nc_floats("  values", v, 16); }
static void texture(GLenum type, GLuint id) { nc_line("texture %x %u", type, id); }
static void buffer(GLenum type, GLuint id) { nc_line("buffer %x %u", type, id); }
static void buffer_sub(GLenum type, GLintptr offset, GLsizeiptr size, const void *data)
{
    nc_line("upload %x %lld %lld", type, (long long)offset, (long long)size);
    nc_floats("  values", data, size / sizeof(float));
}
static void attrib(GLuint id, GLint size, GLenum type, GLboolean norm, GLsizei stride, const void *offset)
{ nc_line("attribute %u %d %x %u %d %p", id, size, type, norm, stride, offset); }
static void attrib4(GLuint index, const GLfloat *value)
{ nc_line("attribute4 %u", index); nc_floats("  values", value, 4); }
static void draw(GLenum mode, GLint start, GLsizei count)
{ nc_line("draw %x %d %d", mode, start, count); }
static void draw_indexed(GLenum mode, GLsizei count, GLenum type, const void *offset)
{ nc_line("indexed %x %d %x %p", mode, count, type, offset); }
static void clip(GLenum origin, GLenum depth_mode) { nc_line("clip %x %x", origin, depth_mode); }

static void install_gl(void)
{
    glDepthFunc = depth;
    *(void **)slot_glBindFramebuffer = fbo;
    *(void **)slot_glFramebufferTexture2D = fbo_texture;
    *(void **)slot_glViewport = viewport;
    *(void **)slot_glUseProgram = program;
    *(void **)slot_glUniform1f = uniform;
    *(void **)slot_glUniform3fv = vector;
    *(void **)slot_glUniformMatrix4fv = matrix;
    *(void **)slot_glBindTexture = texture;
    *(void **)slot_glActiveTexture = active_texture;
    *(void **)slot_glBindBuffer = buffer;
    *(void **)slot_glBufferSubData = buffer_sub;
    *(void **)slot_glEnableVertexAttribArray = enable_attrib;
    *(void **)slot_glDisableVertexAttribArray = disable_attrib;
    *(void **)slot_glVertexAttribPointer = attrib;
    *(void **)slot_glVertexAttrib4fv = attrib4;
    *(void **)slot_glDrawArrays = draw;
    *(void **)&flt_140384000[131076] = draw_indexed;
    SR_GLOBAL(void *, 0x144980D28ULL) = clear;
    SR_GLOBAL(void *, 0x144980D30ULL) = clear_color;
    SR_GLOBAL(void *, 0x144980D38ULL) = clear_stencil;
    SR_GLOBAL(void *, 0x144980D48ULL) = stencil_mask;
    SR_GLOBAL(void *, 0x144980D50ULL) = color_mask;
    SR_GLOBAL(void *, 0x144980D58ULL) = depth_mask;
    SR_GLOBAL(void *, 0x144980D60ULL) = disable;
    SR_GLOBAL(void *, 0x144980D68ULL) = enable;
    SR_GLOBAL(void *, 0x144980D80ULL) = blend;
    SR_GLOBAL(void *, 0x144980CC0ULL) = front_face;
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    install_gl();
    for (int n = 0; n < nc_cases(96); n++) {
        nc_seed(n);
        unk_14040488C = n & 1;
        glClipControl = n & 2 ? clip : NULL;
        renderer_reverse_depth = (n >> 2) & 1;
        SR_GLOBAL(float, 0x184178D6CULL) = nc_float_plain(0.1f, 10.0f);
        SR_GLOBAL(float, 0x184178D70ULL) = nc_float_plain(16.0f, 2048.0f);
        for (int axis = 0; axis < 3; axis++) {
            terrain_light_direction[axis] = nc_float_plain(-1, 1);
            terrain_light_ambient[axis] = nc_float_plain(0, 1);
            terrain_light_diffuse[axis] = nc_float_plain(0, 1);
            SR_GLOBAL(float, 0x183F7C544ULL + 4 * axis) = nc_float_plain(-1000, 1000);
            SR_GLOBAL(float, 0x1841FA1C8ULL + 4 * axis) = nc_float_plain(-1000, 1000);
        }
        render_frame_shading_cubemap = 0;
        terrain_reflection_texture = 1;
        terrain_detail_texture = 2;
        terrain_mask_texture = 3;
        SR_GLOBAL(int32_t, 0x183EBF170ULL) = 4;
        for (int i = 0; i < 5; i++)
            texture_records[i].gl_name = nc_rand();
        renderer_white_texture = nc_rand();
        for (int i = 0; i < 16; i++) {
            SR_GLOBAL(uint32_t, 0x183E990C0ULL + 8 * i) = nc_rand();
            SR_GLOBAL(uint32_t, 0x183E9B0C0ULL + 4 * (2 * i)) = nc_rand();
            SR_GLOBAL(uint32_t, 0x183E9B0C0ULL + 4 * (2 * i + 1)) = nc_rand();
        }
        for (int i = 0; i < 9; i++)
            SR_GLOBAL(int32_t, 0x183E97754ULL + 4 * i) = nc_rand_below(16);
        for (int i = 0; i < 64; i++)
            terrain_tile_vertex_slots[i] = nc_rand_below(16);
        terrain_tile_index_slot = nc_rand_below(16);
        terrain_tile_triangle_count = nc_rand_below(1000);
        SR_GLOBAL(int32_t, 0x183E9774CULL) = nc_rand_below(16);
        SR_GLOBAL(int32_t, 0x183E98C44ULL) = nc_rand_below(16);
        *terrain_shader = (TerrainProgram){.program = 11, .light_direction = 21, .ambient = 22, .diffuse = 23,
                                           .model_view_projection = 24};
        SR_GLOBAL(uint32_t, 0x1515AD560ULL) = 25;
        SR_GLOBAL(int32_t, 0x1515AD57CULL) = 26;
        SR_GLOBAL(int32_t, 0x1515AD584ULL) = 27;
        SR_GLOBAL(int32_t, 0x1515AD588ULL) = 28;
        SR_GLOBAL(uint32_t, 0x1515AD920ULL) = 30;
        SR_GLOBAL(int32_t, 0x1515AD944ULL) = 31;
        SR_GLOBAL(int32_t, 0x1515AD954ULL) = 32;
        nc_line("case %d", n);
        update();
        nc_line("camera %016llx", (unsigned long long)nc_hash(renderer_camera, sizeof *renderer_camera));
    }
    return 0;
}
