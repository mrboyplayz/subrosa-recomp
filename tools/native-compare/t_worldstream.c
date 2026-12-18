// NC_WRAPPERS: 14011E210
#include "gl.h"
#include "model_draw.h"
#include "nc.h"
#include "render_world_stream.h"
#include "renderer.h"
#include "terrain_render.h"
#include "texture_solid.h"

extern char slot_glVertexAttrib4f[] __asm__("glVertexAttrib4f");
extern void *unk_140404808;

#ifdef NC_NATIVE
#define draw_stream ((void (*)(int))NC_ADDR(0x14011E210))
#elif defined(NC_CLIENT_WRAPPERS)
void sub_14011E210(int, long long, long long);
#define draw_stream(mode) sub_14011E210(mode, 42, 97)
#else
#define draw_stream render_world_draw_stream
#endif

static void bind_buffer(GLenum target, GLuint buffer) { nc_line("buffer %x %u", target, buffer); }
static void enable_attrib(GLuint attrib) { nc_line("enable %u", attrib); }
static void disable_attrib(GLuint attrib) { nc_line("disable %u", attrib); }
static void active_texture(GLenum texture) { nc_line("active %x", texture); }
static void bind_texture(GLenum target, GLuint texture) { nc_line("texture %x %u", target, texture); }
static void use_program(GLuint program) { nc_line("program %u", program); }
static void uniform1i(GLint uniform, GLint value) { nc_line("uniform1i %d %d", uniform, value); }

static void uniform3fv(GLint uniform, GLsizei count, const GLfloat *values)
{
    nc_line("uniform3fv %d %d %p", uniform, count, values);
    nc_floats("vector", values, 3);
}

static void uniform_matrix(GLint uniform, GLsizei count, GLboolean transpose, const GLfloat *values)
{
    nc_line("uniformMatrix4fv %d %d %u %p", uniform, count, transpose, values);
    nc_floats("matrix", values, 16);
}

static void attrib4f(GLuint attrib, GLfloat x, GLfloat y, GLfloat z, GLfloat w)
{
    const float values[4] = {x, y, z, w};
    nc_line("attrib4f %u", attrib);
    nc_floats("color", values, 4);
}

static void attrib_pointer(GLuint attrib, GLint size, GLenum type, GLboolean normalized,
                           GLsizei stride, const void *offset)
{
    nc_line("attrib pointer %u %d %x %u %d %p", attrib, size, type, normalized, stride, offset);
}

static void draw(GLenum mode, const GLsizei *counts, GLenum type, const void *const *offsets,
                 GLsizei draws, const GLint *vertices)
{
    nc_line("draw %x %x %d %p %p %p", mode, type, draws, counts, offsets, vertices);
    for (int i = 0; i < draws; i++)
        nc_line("draw entry %d %p %d", counts[i], offsets[i], vertices[i]);
}

static void seed_state(int n)
{
    int32_t *counts = &SR_GLOBAL(int32_t, 0x149F54C20ULL);
    int32_t *materials = &SR_GLOBAL(int32_t, 0x183EBC404ULL);
    for (int i = 0; i < 256; i++) {
        counts[i] = i % 2 ? 0 : -1;
        materials[4 * i] = 10 + i % 19;
        materials[4 * i + 1] = 30 + i % 19;
    }
    int active[] = {0, (n % 253) + 1, 254, 255};
    for (size_t i = 0; i < sizeof active / sizeof *active; i++) {
        int material = active[i];
        counts[material] = 1 + nc_rand_below(5);
        for (int draw_index = 0; draw_index < counts[material]; draw_index++) {
            size_t index = (size_t)material * 16384 + draw_index;
            SR_GLOBAL(GLsizei, 0x149F55020ULL + 4 * index) = (GLsizei)nc_rand_below(1000);
            SR_GLOBAL(uintptr_t, 0x14DF55020ULL + 8 * index) = (uintptr_t)nc_rand_below(1 << 20) * 4;
            SR_GLOBAL(GLint, 0x14FF55020ULL + 4 * index) = (GLint)nc_rand_below(1 << 18) - (1 << 17);
        }
    }
    SR_GLOBAL(int32_t, 0x18B7D2FBCULL) = n % 19 == 1;
    SR_GLOBAL(int32_t, 0x18C434FDCULL) = n % 19 == 2;
    SR_GLOBAL(int32_t, 0x1A4CFF7E4ULL) = active[(n / 8) % 4];
    SR_GLOBAL(int32_t, 0x183E98C08ULL) = 2;
    SR_GLOBAL(int32_t, 0x183E98C0CULL) = 7;
    for (int i = 0; i < 16; i++)
        model_buffers[i] = 100 + 3 * i;
    for (int i = 0; i < 56; i++)
        texture_records[i].gl_name = 1000 + 2 * i;
    SR_GLOBAL(int32_t, 0x183EBE408ULL) = 52;
    SR_GLOBAL(int32_t, 0x183EBE42CULL) = 53;
    SR_GLOBAL(int32_t, 0x183EBC41CULL) = 54;
    SR_GLOBAL(int32_t, 0x183EBC420ULL) = 55;
    const uint64_t program_words[] = {
        0x1515ACFC0ULL, 0x1515ACFD8ULL, 0x1515ACFE8ULL, 0x1515ACFFCULL,
        0x1515AD000ULL, 0x1515ACFF8ULL, 0x1515ACFE0ULL,
        0x1515AD0B0ULL, 0x1515AD0C8ULL, 0x1515AD0D8ULL, 0x1515AD0ECULL,
        0x1515AD0F0ULL, 0x1515AD0E8ULL, 0x1515AD104ULL,
    };
    for (size_t i = 0; i < sizeof program_words / sizeof *program_words; i++)
        SR_GLOBAL(int32_t, program_words[i]) = 301 + 2 * i;
    renderer_ui_program = 124;
    renderer_ui_matrix_uniform = 125;
    for (int i = 0; i < 16; i++)
        renderer_ui_matrix[i] = nc_float(-1, 1);
    for (int i = 0; i < 3; i++) {
        (&SR_GLOBAL(float, 0x183F7C544ULL))[i] = nc_float(-20, 20);
        terrain_light_direction[i] = nc_float(-1, 1);
        terrain_light_ambient[i] = nc_float(0, 1);
        terrain_light_diffuse[i] = nc_float(0, 2);
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    *(void **)slot_glBindBuffer = bind_buffer;
    *(void **)slot_glEnableVertexAttribArray = enable_attrib;
    *(void **)slot_glDisableVertexAttribArray = disable_attrib;
    *(void **)slot_glVertexAttribPointer = attrib_pointer;
    *(void **)slot_glVertexAttrib4f = attrib4f;
    *(void **)slot_glActiveTexture = active_texture;
    *(void **)slot_glBindTexture = bind_texture;
    *(void **)slot_glUseProgram = use_program;
    *(void **)slot_glUniform1i = uniform1i;
    *(void **)slot_glUniform3fv = uniform3fv;
    *(void **)slot_glUniformMatrix4fv = uniform_matrix;
    unk_140404808 = draw;

    for (int n = 0; n < nc_cases(1000); n++) {
        static const int modes[] = {0, 1, 2, 3, -1};
        int mode = modes[n % (sizeof modes / sizeof *modes)];
        nc_line("case %d mode %d", n, mode);
        nc_seed(n);
        seed_state(n);
        draw_stream(mode);
    }
    return 0;
}
