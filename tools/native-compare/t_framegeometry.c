// NC_WRAPPERS: 140122690 140122CA0 140189E80
/* Record sky uploads and static world draws in each shader mode. */
#include "camera.h"
#include "gl.h"
#include "nc.h"
#include "render_frame.h"
#include "renderer.h"
#include "texture_solid.h"

#ifdef NC_NATIVE
#define sky(a) ((void (*)(float))NC_ADDR(0x140122690))(a)
#define sky_face(a, m) ((void (*)(float, const float *))NC_ADDR(0x140122CA0))(a, m)
#define world(m) ((void (*)(int))NC_ADDR(0x140189E80))(m)
#elif defined(NC_CLIENT_WRAPPERS)
long long sub_140122690(float, long long, long long);
double sub_140122CA0(float, float *, long long);
double sub_140189E80(int, long long, long long);
#define sky(a) sub_140122690(a, 0, 0)
#define sky_face(a, m) sub_140122CA0(a, m, 0)
#define world(m) sub_140189E80(m, 0, 0)
#else
#define world render_frame_draw_world_geometry
#define sky render_frame_draw_sky
#define sky_face render_frame_draw_sky_face
#endif

static void color_mask(GLboolean r, GLboolean g, GLboolean b, GLboolean a)
{ nc_line("color mask %u %u %u %u", r, g, b, a); }
static void depth_mask(GLboolean write) { nc_line("depth mask %u", write); }
static void disable(GLenum cap) { nc_line("disable %x", cap); }
static void enable(GLenum cap) { nc_line("enable %x", cap); }
static void blend(GLenum from, GLenum to) { nc_line("blend %x %x", from, to); }
static void viewport(GLint x, GLint y, GLint w, GLint h) { nc_line("viewport %d %d %d %d", x, y, w, h); }
static void program(GLuint id) { nc_line("program %u", id); }
static void uniform3(GLint location, GLsizei count, const GLfloat *v)
{ nc_line("uniform3 %d %d", location, count); nc_floats("  values", v, 3); }
static void uniform_matrix(GLint location, GLsizei count, GLboolean transpose, const GLfloat *v)
{ nc_line("matrix %d %d %u", location, count, transpose); nc_floats("  values", v, 16); }
static void uniform_int(GLint location, GLint value) { nc_line("uniform int %d %d", location, value); }
static void active_texture(GLenum texture) { nc_line("active texture %x", texture); }
static void bind_texture(GLenum target, GLuint id) { nc_line("bind texture %x %u", target, id); }
static void bind_buffer(GLenum target, GLuint id) { nc_line("bind buffer %x %u", target, id); }
static void buffer_sub(GLenum type, GLintptr offset, GLsizeiptr size, const void *data)
{
    nc_line("buffer sub %x %lld %lld", type, (long long)offset, (long long)size);
    nc_floats("  values", data, (size_t)size / sizeof(float));
}
static void attrib2(GLuint id, GLfloat a, GLfloat b)
{ const float v[] = {a, b}; nc_line("attrib2 %u", id); nc_floats("  values", v, 2); }
static void enable_attrib(GLuint id) { nc_line("enable attrib %u", id); }
static void disable_attrib(GLuint id) { nc_line("disable attrib %u", id); }
static void attrib(GLuint id, GLint size, GLenum type, GLboolean norm, GLsizei stride, const void *offset)
{ nc_line("attrib %u %d %x %u %d %p", id, size, type, norm, stride, offset); }
static void draw(GLenum mode, GLint first, GLsizei count) { nc_line("draw %x %d %d", mode, first, count); }
static void depth_func(GLenum func) { nc_line("depth func %x", func); }
static void front_face(GLenum face) { nc_line("front face %x", face); }

static void install_gl(void)
{
    SR_GLOBAL(void *, 0x144980D50ULL) = color_mask;
    SR_GLOBAL(void *, 0x144980D58ULL) = depth_mask;
    SR_GLOBAL(void *, 0x144980D60ULL) = disable;
    SR_GLOBAL(void *, 0x144980D68ULL) = enable;
    SR_GLOBAL(void *, 0x144980D80ULL) = blend;
    *(void **)slot_glViewport = viewport;
    *(void **)slot_glUseProgram = program;
    *(void **)slot_glUniform3fv = uniform3;
    *(void **)slot_glUniformMatrix4fv = uniform_matrix;
    *(void **)slot_glUniform1i = uniform_int;
    *(void **)slot_glActiveTexture = active_texture;
    *(void **)slot_glBindTexture = bind_texture;
    *(void **)slot_glBindBuffer = bind_buffer;
    *(void **)slot_glBufferSubData = buffer_sub;
    *(void **)slot_glVertexAttrib2f = attrib2;
    *(void **)slot_glEnableVertexAttribArray = enable_attrib;
    *(void **)slot_glDisableVertexAttribArray = disable_attrib;
    *(void **)slot_glVertexAttribPointer = attrib;
    *(void **)slot_glDrawArrays = draw;
    glDepthFunc = depth_func;
    SR_GLOBAL(void *, 0x144980CC0ULL) = front_face;
}

static void test_world(int mode)
{
    static const uint64_t texture_slots[] = {
        0x183EBC404ULL, 0x183EBE408ULL, 0x183EBC408ULL, 0x183EBE42CULL, 0x183EBC41CULL,
        0x183EBC420ULL, 0x183EBC424ULL, 0x183EBC414ULL, 0x183EBC418ULL,
    };
    for (size_t i = 0; i < sizeof texture_slots / sizeof texture_slots[0]; i++) {
        texture_records[i].gl_name = nc_rand();
        SR_GLOBAL(int32_t, texture_slots[i]) = (int32_t)i;
    }
    for (int i = 0; i < 3; i++)
        SR_GLOBAL(int32_t, 0x183E977A4ULL + 4ULL * i) = nc_rand_below(8);
    for (int i = 0; i < 6; i++)
        SR_GLOBAL(int32_t, 0x195AD08C0ULL + 4ULL * i) = nc_rand_below(1000);
    for (int i = 0; i < 17; i++) {
        SR_GLOBAL(int32_t, 0x1515ACFC0ULL + 4ULL * i) = nc_rand();
        SR_GLOBAL(float, 0x1A724E6C0ULL + 4ULL * i) = nc_float(-2, 2);
    }
    SR_GLOBAL(int32_t, 0x1515AD484ULL) = nc_rand();
    for (int i = 0; i < 3; i++) {
        SR_GLOBAL(float, 0x183F7C544ULL + 4ULL * i) = nc_float(-200, 200);
        SR_GLOBAL(float, 0x184178D40ULL + 4ULL * i) = nc_float(0, 2);
        SR_GLOBAL(float, 0x184178D50ULL + 4ULL * i) = nc_float(0, 2);
    }
    world(mode);
}

int main(void)
{
    nc_map_image();
    install_gl();
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n);
        float rotation[9];
        for (int i = 0; i < 9; i++)
            rotation[i] = nc_float(-2, 2);
        float *vectors = &SR_GLOBAL(float, 0x183F7C550ULL);
        for (int i = 0; i < 10; i++)
            vectors[i] = nc_float(-2048, 2048);
        float *size = &SR_GLOBAL(float, 0x184178D08ULL);
        size[0] = nc_float(0, 4096);
        size[1] = nc_float(0, 2160);
        for (int i = 0; i < 3; i++) {
            (&SR_GLOBAL(float, 0x18417DE78ULL))[i] = nc_float(-1, 1);
            (&SR_GLOBAL(float, 0x1841FA1C8ULL))[i] = nc_float(-2048, 2048);
        }
        for (int i = 0; i < 8; i++) {
            texture_records[i].gl_name = nc_rand();
            SR_GLOBAL(uint32_t, 0x183E9B0C0ULL + 8ULL * i) = nc_rand();
        }
        SR_GLOBAL(uint32_t, 0x1515AD560ULL) = nc_rand();
        SR_GLOBAL(int32_t, 0x1515AD57CULL) = nc_rand();
        SR_GLOBAL(int32_t, 0x1515AD584ULL) = nc_rand();
        SR_GLOBAL(int32_t, 0x1515AD588ULL) = nc_rand();
        SR_GLOBAL(int32_t, 0x1515AD604ULL) = nc_rand();
        SR_GLOBAL(int32_t, 0x183E98C44ULL) = nc_rand_below(8);
        SR_GLOBAL(int32_t, 0x183EBE414ULL) = nc_rand_below(8);
        SR_GLOBAL(int32_t, 0x183EBF170ULL) = nc_rand_below(8);
        renderer_reverse_depth = (n >> 1) & 1;
        for (int i = 0; i < 24; i++)
            renderer_batch->vertex_data[i] = nc_float(-1, 1);
        float aspect = (n % 8 < 2) ? 0.0f : nc_float(-2, 2);
        nc_line("case %d", n);
        if (n & 1)
            sky_face(aspect, rotation);
        else
            sky(aspect);
        nc_line("batch %d %d camera %016llx", renderer_batch->vertex_count, renderer_batch->floats_per_vertex,
                (unsigned long long)nc_hash(renderer_camera, sizeof *renderer_camera));
        test_world(n % 4 - 1);
    }
    return 0;
}
