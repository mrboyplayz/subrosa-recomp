// NC_WRAPPERS: 140094690 1401386C0 1400D3190 1400D2C90 1400D22E0 14011E730 140022DF0
/* Record render state, index uploads, selected terrain draws and skin feedback. */
#include <string.h>

#include "gl.h"
#include "model_draw.h"
#include "nc.h"
#include "renderer.h"
#include "renderer_state.h"
#include "terrain_render.h"
#include "texture_solid.h"

#define lod_words(lod) (&SR_GLOBAL(int32_t, 0x1810FF780ULL + 0x18018ULL * (lod)))
#define lod_index_slot(lod) SR_GLOBAL(int32_t, 0x183E98C4CULL + 4ULL * (lod))
#define lod_vertex_slot(lod) SR_GLOBAL(int32_t, 0x183E9908CULL + 4ULL * (lod))
#define terrain_flags(tile) (&SR_GLOBAL(int32_t, 0x180E6F620ULL + 1028ULL * (tile)))
#define section_slots(tile, section) (&SR_GLOBAL(int32_t, 0x1811BF874ULL + 0x3420ULL * (tile) + 52ULL * (section)))

#ifdef NC_NATIVE
#define reset_depth() ((void (*)(void))NC_ADDR(0x140094690))()
#define set_stencil(b, f, r, m, a, z) ((void (*)(unsigned, unsigned, int, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned))NC_ADDR(0x1401386C0))(b, f, r, m, a[0], a[1], a[2], z[0], z[1], z[2])
#define upload_indices() ((void (*)(void))NC_ADDR(0x1400D3190))()
#define draw_lod(i, l) ((int64_t (*)(int, int, int64_t))NC_ADDR(0x1400D2C90))(i, l, 0)
#define draw_main(mode) ((void (*)(int))NC_ADDR(0x1400D22E0))(mode)
#define skin(pose, model) ((void (*)(int, int))NC_ADDR(0x14011E730))(pose, model)
#elif defined(NC_CLIENT_WRAPPERS)
long long sub_140094690(void), sub_1400D3190(void);
long long sub_1401386C0(unsigned, unsigned, long long, long long, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned);
long long sub_1400D2C90(int, int, long long);
double sub_1400D22E0(int), sub_14011E730(int, int);
#define reset_depth() sub_140094690()
#define set_stencil(b, f, r, m, a, z) sub_1401386C0(b, f, r, m, a[0], a[1], a[2], z[0], z[1], z[2])
#define upload_indices() sub_1400D3190()
#define draw_lod(i, l) sub_1400D2C90(i, l, 0)
#define draw_main sub_1400D22E0
#define skin sub_14011E730
#else
#define reset_depth renderer_reset_cull_depth
#define set_stencil renderer_set_stencil_faces
#define upload_indices terrain_upload_lod_indices
#define draw_lod terrain_draw_lod_section
#define draw_main terrain_draw_main
#define skin model_skin_vertices
#endif

static uint64_t trace;
static unsigned call_count;
static void record_call(unsigned id, const uint64_t *args, size_t count)
{
    call_count++;
    trace = trace * 1000003u + id;
    for (size_t i = 0; i < count; i++)
        trace = trace * 1000003u + args[i];
}
#define RECORD(id, ...) record_call(id, (const uint64_t[]){__VA_ARGS__}, sizeof((const uint64_t[]){__VA_ARGS__}) / sizeof(uint64_t))

static void disable(GLenum cap) { RECORD(1, cap); }
static void enable(GLenum cap) { RECORD(2, cap); }
static void stencil_func(GLenum face, GLenum op, GLint ref, GLuint mask) { RECORD(3, face, op, ref, mask); }
static void stencil_mask(GLenum face, GLuint mask) { RECORD(4, face, mask); }
static void stencil_op(GLenum face, GLenum sfail, GLenum depth_fail, GLenum pass) { RECORD(5, face, sfail, depth_fail, pass); }
static void bind_buffer(GLenum target, GLuint buffer) { RECORD(6, target, buffer); }
static void buffer_data(GLenum target, GLsizeiptr bytes, const void *data, GLenum usage)
{
    RECORD(7, target, bytes, nc_hash(data, bytes), usage);
}
static void attrib(GLuint id, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void *offset)
{
    RECORD(8, id, size, type, normalized, stride, (uintptr_t)offset);
}
static void draw_base(GLenum mode, GLsizei count, GLenum type, const void *indices, GLint base)
{
    RECORD(9, mode, count, type, (uintptr_t)indices, base);
}
static void draw_elements(GLenum mode, GLsizei count, GLenum type, const void *indices)
{
    RECORD(10, mode, count, type, (uintptr_t)indices);
}
static void use_program(GLuint name) { RECORD(11, name); }
static void uniform3(GLint location, GLsizei count, const GLfloat *values)
{
    RECORD(12, location, count, nc_hash(values, count * sizeof(float[3])));
}
static void mat4(GLint location, GLsizei count, GLboolean transpose, const GLfloat *values)
{
    RECORD(13, location, count, transpose, nc_hash(values, count * sizeof(float[16])));
}
static void mat3(GLint location, GLsizei count, GLboolean transpose, const GLfloat *values)
{
    RECORD(14, location, count, transpose, nc_hash(values, count * sizeof(float[9])));
}
static void uniform1(GLint location, GLint value) { RECORD(15, location, value); }
static void bind_texture(GLenum target, GLuint texture) { RECORD(16, target, texture); }
static void active_texture(GLenum unit) { RECORD(17, unit); }
static void enable_attrib(GLuint id) { RECORD(18, id); }
static void disable_attrib(GLuint id) { RECORD(19, id); }
static void attrib4fv(GLuint id, const GLfloat *values) { RECORD(20, id, nc_hash(values, sizeof(float[4]))); }
static void attrib_int(GLuint id, GLint count, GLenum type, GLsizei stride, const void *offset)
{
    RECORD(21, id, count, type, stride, (uintptr_t)offset);
}
static void start_feedback(GLenum mode) { RECORD(22, mode); }
static void end_feedback(void) { RECORD(23, 0); }
static void draw_arrays(GLenum mode, GLint first, GLsizei count) { RECORD(24, mode, first, count); }

static void install_gl(void)
{
    SR_GLOBAL(void *, 0x144980D60ULL) = disable;
    SR_GLOBAL(void *, 0x144980D68ULL) = enable;
    glStencilFuncSeparate = stencil_func;
    glStencilMaskSeparate = stencil_mask;
    glStencilOpSeparate = stencil_op;
    *(void **)slot_glBindBuffer = bind_buffer;
    *(void **)slot_glBufferData = buffer_data;
    *(void **)slot_glVertexAttribPointer = attrib;
    *(void **)slot_glDrawElementsBaseVertex = draw_base;
    *(void **)&flt_140384000[131076] = draw_elements;
    *(void **)slot_glUseProgram = use_program;
    *(void **)slot_glUniform3fv = uniform3;
    *(void **)slot_glUniformMatrix4fv = mat4;
    *(void **)slot_glUniformMatrix3fv = mat3;
    *(void **)slot_glUniform1i = uniform1;
    *(void **)slot_glBindTexture = bind_texture;
    *(void **)slot_glActiveTexture = active_texture;
    *(void **)slot_glEnableVertexAttribArray = enable_attrib;
    *(void **)slot_glDisableVertexAttribArray = disable_attrib;
    *(void **)slot_glVertexAttrib4fv = attrib4fv;
    *(void **)slot_glVertexAttribIPointer = attrib_int;
    *(void **)slot_glBeginTransformFeedback = start_feedback;
    *(void **)slot_glEndTransformFeedback = end_feedback;
    *(void **)slot_glDrawArrays = draw_arrays;
}

static void seed_terrain(void)
{
    *terrain_shader = (TerrainProgram){.program = nc_rand_below(997), .light_direction = 12,
                                      .ambient = 13, .diffuse = 17, .view_position = 20, .model_view_projection = 25};
    SR_GLOBAL(int32_t, 0x1515AD7E0ULL) = nc_rand_below(999);
    SR_GLOBAL(int32_t, 0x183EBE408ULL) = 5;
    terrain_color_texture = 1;
    terrain_detail_texture = 2;
    terrain_mask_texture = 3;
    for (int i = 0; i < 6; i++)
        texture_records[i].gl_name = nc_rand_below(983);
    for (int i = 0; i < 3; i++) {
        terrain_light_direction[i] = nc_float_plain(-1, 1);
        terrain_light_ambient[i] = nc_float_plain(-1, 1);
        terrain_light_diffuse[i] = nc_float_plain(-1, 1);
        SR_GLOBAL(float, 0x183F7C544ULL + 4 * i) = nc_float_plain(-60, 60);
    }
    for (int i = 0; i < 16; i++)
        renderer_ui_matrix[i] = nc_float_plain(-3, 3);
    for (int i = 0; i < 32; i++)
        model_buffers[i] = nc_rand_below(9371);
    for (int i = 0; i < 7; i++) {
        lod_index_slot(i) = nc_rand_below(16);
        lod_vertex_slot(i) = nc_rand_below(16);
        lod_words(i)[0] = nc_rand_below(33);
        lod_words(i)[1] = nc_rand_below(279);
        lod_words(i)[3] = nc_rand_below(593);
        for (int j = 0; j < 48; j++)
            lod_words(i)[8 + 3 * j] = 0xA0 + j;
    }
    terrain_tile_index_slot = nc_rand_below(16);
    for (int tile = 0; tile < 64; tile++) {
        terrain_tile_vertex_slots[tile] = nc_rand_below(16);
        int32_t *flags = terrain_flags(tile);
        flags[0] = tile % 9 == 0 ? (int)nc_rand_below(3) : 0;
        if (!flags[0]) continue;
        for (int section = 0; section < 256; section++) {
            int lod = (int)nc_rand_below(7);
            flags[1 + section] = lod;
            section_slots(tile, section)[lod] = section % 17 == 0 ? (int)nc_rand_below(48) : -1;
        }
    }
}

static void feedback_base(GLenum type, GLuint slot, GLuint buffer) { RECORD(41, type, slot, buffer); }
static void feedback_range(GLenum type, GLuint slot, GLuint buffer, GLintptr offset, GLsizeiptr size)
{ RECORD(42, type, slot, buffer, offset, size); }

static void exercise_character(int n)
{
    int human = n % 8;
    uint64_t offset = 0x6FF8ULL * human;
    SR_GLOBAL(int, 0x1832A5288ULL + offset) = n & 1;
    SR_GLOBAL(int, 0x1832A52A0ULL + offset) = (n / 2) % 6 - 1;
    SR_GLOBAL(int, 0x1832A52A8ULL + offset) = (n / 12) % 3 - 1;
    SR_GLOBAL(int, 0x1832A52B0ULL + offset) = (n / 36) % 4 - 1;
    for (int i = 0; i < 16; i++) {
        SR_GLOBAL(int, 0x18399DEE0ULL + 100 * i) = i ? nc_rand_below(i) : 0;
        for (int k = 0; k < 6; k++)
            SR_GLOBAL(float, 0x18399DEE4ULL + 100 * i + 4 * k) = nc_float_plain(-1, 1);
        for (int k = 0; k < 12; k++)
            SR_GLOBAL(float, 0x18430A54CULL + 1376 * human + 84 * i + 4 * k) = nc_float_plain(-8, 8);
    }
    for (int i = 0; i < 28; i++) {
        SR_GLOBAL(int, 0x183EBC144ULL + 4 * i) = i;
        SR_GLOBAL(int, 0x183E987C4ULL + 4 * i) = i;
        SR_GLOBAL(int, 0x1669A49C0ULL + 0xC018CULL * i) = nc_rand_below(1024);
        SR_GLOBAL(int, 0x1669A49C4ULL + 0xC018CULL * i) = 16;
        for (int k = 0; k < 96; k++)
            SR_GLOBAL(float, 0x166A649CCULL + 0xC018CULL * i + 4 * k) = nc_float_plain(-1, 1);
        model_meshes[i].triangle_count = n % 7 ? nc_rand_below(100) : 0;
        model_buffers[2 * i] = nc_rand();
    }
    model_table[31] = 5;
    memset(&model_meshes[31], 0x23, sizeof(ModelMesh));
    model_meshes[31].triangle_count = 0;
    *(void **)NC_ADDR(0x140404530) = feedback_base;
    *(void **)NC_ADDR(0x140404528) = feedback_range;
#ifdef NC_NATIVE
    ((void (*)(int, int))NC_ADDR(0x140022DF0))(human, 31);
#elif defined(NC_CLIENT_WRAPPERS)
    extern double sub_140022DF0(int, int);
    sub_140022DF0(human, 31);
#else
    model_skin_character(human, 31);
#endif
    nc_line("model %016llx", (unsigned long long)nc_hash(&model_meshes[31], sizeof(ModelMesh)));
    nc_line("bones %016llx", (unsigned long long)nc_hash(&SR_GLOBAL(float, 0x145F18C00ULL + 960 * human), 960));
    nc_line("human %016llx", (unsigned long long)nc_hash(&SR_GLOBAL(float, 0x18329E308ULL + offset), 0x6FF8));
}

static void exercise_skinning(int pose, int model)
{
    SR_GLOBAL(uint32_t, 0x1515AD380ULL) = nc_rand_below(127);
    SR_GLOBAL(int32_t, 0x1515AD3B4ULL) = nc_rand_below(999);
    SR_GLOBAL(int32_t, 0x1515AD3B8ULL) = nc_rand_below(999);
    SR_GLOBAL(int32_t, 0x1515AD3BCULL) = nc_rand_below(999);
    SR_GLOBAL(int32_t, 0x183E987C4ULL + 4 * model) = nc_rand_below(16);
    SR_GLOBAL(int32_t, 0x1669A49C0ULL + 0xC018CULL * model) = nc_rand_below(16);
    SR_GLOBAL(int32_t, 0x1669A49C4ULL + 0xC018CULL * model) = nc_rand_below(16);
    for (int i = 0; i < 16 * 2; i++)
        model_buffers[i] = nc_rand_below(1200);
    for (int i = 0; i < 240; i++)
        SR_GLOBAL(float, 0x145F18C00ULL + 960 * pose + 4 * i) = nc_float_plain(-8, 8);
    skin(pose, model);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    install_gl();
    for (int n = 0; n < nc_cases(500); n++) {
        nc_seed(31u * n + 1);
        trace = 0;
        call_count = 0;
        int kind = n % 6;
        nc_line("case %d kind %d", n, kind);
        if (kind == 0) {
            reset_depth();
        } else if (kind == 1) {
            unsigned back[3], front[3];
            for (int i = 0; i < 3; i++) {
                back[i] = (unsigned)nc_rand();
                front[i] = (unsigned)nc_rand();
            }
            set_stencil(0x202u + n, 0x205u + n, -(3 * n), 0xF0F0u ^ n, back, front);
        } else if (kind == 5) {
            exercise_skinning(n % 7, n % 9);
        } else {
            seed_terrain();
            if (kind == 2) {
                upload_indices();
                nc_line("triangles %d", SR_GLOBAL(int32_t, 0x180FFF760ULL));
            } else if (kind == 3) {
                int entry = n % 5 ? (int)nc_rand_below(48) : -1;
                int lod = nc_rand_below(7);
                int64_t result = draw_lod(entry, lod);
                if (entry != -1)
                    nc_line("section %lld", (long long)result);
            } else {
                draw_main((n / 6) % 3 ? 0 : -1);
            }
            for (int lod = 0; lod < 7; lod++)
                nc_line("lod %d %016llx", lod, (unsigned long long)nc_hash(lod_words(lod), 608));
        }
        exercise_character(n);
        nc_line("calls %u trace %016llx", call_count, (unsigned long long)trace);
    }
    return 0;
}
