// NC_WRAPPERS: 14004C4E0 140077710 140077660 1401945F0
#include <string.h>
#include <windows.h>

#include "gl.h"
#include "model_draw.h"
#include "nc.h"
#include "render_frame.h"
#include "renderer.h"
#include "shader_program.h"
#include "texture_solid.h"

#define program_record(i) (&SR_GLOBAL(uint32_t, 0x1515ACFC0ULL + 0xF0ULL * (i)))
#define shader_log (&SR_GLOBAL(char, 0x1515B0BC0ULL))
#define driver_log (&SR_GLOBAL(char, 0x1515F0C00ULL))

#ifdef NC_NATIVE
#define compile(i, v, f, g) ((uint32_t (*)(int, const char *, const char *, const char *))NC_ADDR(0x14004C4E0))(i, v, f, g)
#define init_ui() ((void (*)(void))NC_ADDR(0x140077710))()
#define init_textures(m) ((int (*)(char))NC_ADDR(0x140077660))(m)
#define draw_water() ((void (*)(void))NC_ADDR(0x1401945F0))()
#elif defined(NC_CLIENT_WRAPPERS)
long long shader_compile_program(int, long long, long long, long long);
long long sub_140077660(char);
void sub_140077710(void);
long long sub_1401945F0(void);
#define compile(i, v, f, g) ((uint32_t)shader_compile_program(i, (intptr_t)(v), (intptr_t)(f), (intptr_t)(g)))
#define init_textures(m) ((int)sub_140077660(m))
#define init_ui sub_140077710
#define draw_water sub_1401945F0
#else
#define compile shader_build_program
#define init_ui renderer_initialize_ui
#define init_textures renderer_initialize_client_textures
#define draw_water render_frame_draw_water
#endif

#ifndef NC_NATIVE
char sr_mem_1402b21b0[368], sr_mem_1402b2320[256];
#endif

static uint64_t trace;
static unsigned calls, object_id, log_index;
static int active_case;
static void record(unsigned tag, const uint64_t *values, size_t count)
{
    calls++;
    trace = trace * 1000003u + tag;
    for (size_t i = 0; i < count; i++)
        trace = trace * 1000003u + values[i];
}
#define RECORD(tag, ...) record(tag, (const uint64_t[]){__VA_ARGS__}, sizeof((const uint64_t[]){__VA_ARGS__}) / sizeof(uint64_t))

static GLuint create_program(void) { RECORD(1, object_id); return object_id++; }
static GLuint create_shader(GLenum type) { RECORD(2, type, object_id); return object_id++; }
static void shader_source(GLuint id, GLsizei count, const char *const *source, const GLint *length)
{
    RECORD(3, id, count, length != NULL, nc_hash(source[0], strlen(source[0])));
}
static void compile_shader(GLuint id) { RECORD(4, id); }
static void attach_shader(GLuint program, GLuint shader) { RECORD(5, program, shader); }
static void link_program(GLuint id) { RECORD(6, id); }
static void use_program(GLuint id) { RECORD(7, id); }
static GLint uniform_location(GLuint program, const char *name)
{
    RECORD(8, program, nc_hash(name, strlen(name)), object_id);
    return (GLint)object_id++;
}
static void uniform_int(GLint location, GLint value) { RECORD(9, location, value); }
static void gen_array(GLsizei count, GLuint *name) { RECORD(10, count, object_id); *name = object_id++; }
static void gen_buffer(GLsizei count, GLuint *name) { RECORD(11, count, object_id); *name = object_id++; }
static void gen_texture(GLsizei count, GLuint *name) { RECORD(12, count, object_id); *name = object_id++; }
static void bind_texture(GLenum type, GLuint id) { RECORD(13, type, id); }
static void texture_param(GLenum type, GLenum param, GLint value) { RECORD(14, type, param, value); }
static void texture_image(GLenum type, GLint level, GLint internal, GLsizei w, GLsizei h,
                          GLint border, GLenum format, GLenum data_type, const void *data)
{
    RECORD(15, type, level, internal, w, h, border, format, data_type, nc_hash(data, 4));
}
static void bind_array(GLuint id) { RECORD(16, id); }
static void bind_buffer(GLenum type, GLuint id) { RECORD(17, type, id); }
static void buffer_data(GLenum type, GLsizeiptr size, const void *data, GLenum usage)
{
    RECORD(18, type, size, usage, data ? nc_hash(data, size) : 0);
}
static void info_log(GLuint id, GLsizei capacity, GLsizei *length, char *output)
{
    RECORD(19, id, capacity, log_index);
    unsigned mode = (log_index++ + active_case / 4) % 3;
    if (mode == 0) {
        *length = 0;
        output[0] = '\0';
    } else if (mode == 1) {
        *length = -1;
    } else {
        *length = sprintf(output, "log %u for %u\n", log_index, id);
    }
}
static void validate_program(GLuint id) { RECORD(20, id); }
static void matrix4(GLint location, GLsizei count, GLboolean transpose, const GLfloat *m)
{
    RECORD(21, location, count, transpose, nc_hash(m, sizeof(float[16])));
}
static void vector3(GLint location, GLsizei count, const GLfloat *v)
{
    RECORD(22, location, count, nc_hash(v, sizeof(float[3])));
}
static void buffer_sub(GLenum type, GLintptr offset, GLsizeiptr size, const void *data)
{
    RECORD(23, type, offset, size, nc_hash(data, size));
}
static void attrib_enable(GLuint id) { RECORD(24, id); }
static void attrib_disable(GLuint id) { RECORD(25, id); }
static void attrib(GLuint id, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void *offset)
{
    RECORD(26, id, size, type, normalized, stride, (uintptr_t)offset);
}
static void draw_arrays(GLenum mode, GLint first, GLsizei count) { RECORD(27, mode, first, count); }
static int64_t socket_start(int64_t version, int64_t data)
{
    RECORD(28, version, data);
    return -1;
}
#ifdef NC_NATIVE
static int copy_format(char *target, const char *literal)
{
    strcpy(target, literal);
    return (int)strlen(literal);
}
#endif

static void install_gl(void)
{
    *(void **)slot_glCreateProgram = create_program;
    *(void **)slot_glCreateShader = create_shader;
    *(void **)slot_glShaderSource = shader_source;
    *(void **)slot_glCompileShader = compile_shader;
    *(void **)slot_glAttachShader = attach_shader;
    *(void **)slot_glLinkProgram = link_program;
    *(void **)slot_glUseProgram = use_program;
    *(void **)slot_glGetUniformLocation = uniform_location;
    *(void **)slot_glUniform1i = uniform_int;
    *(void **)slot_glGenVertexArrays = gen_array;
    *(void **)slot_glGenBuffers = gen_buffer;
    *(void **)slot_glGenTextures = gen_texture;
    *(void **)slot_glBindTexture = bind_texture;
    SR_GLOBAL(void *, 0x144980D00ULL) = texture_param;
    SR_GLOBAL(void *, 0x144980D18ULL) = texture_image;
    *(void **)slot_glBindVertexArray = bind_array;
    *(void **)slot_glBindBuffer = bind_buffer;
    *(void **)slot_glBufferData = buffer_data;
    *(void **)slot_glGetProgramInfoLog = info_log;
    *(void **)slot_glValidateProgram = validate_program;
    *(void **)slot_glUniformMatrix4fv = matrix4;
    *(void **)slot_glUniform3fv = vector3;
    *(void **)slot_glBufferSubData = buffer_sub;
    *(void **)slot_glEnableVertexAttribArray = attrib_enable;
    *(void **)slot_glDisableVertexAttribArray = attrib_disable;
    *(void **)slot_glVertexAttribPointer = attrib;
    *(void **)slot_glDrawArrays = draw_arrays;
}

static void test_program(int n)
{
    static const char *sources[3] = {"input for vertex", "fragment input", "geometry stage"};
    uint32_t *record = program_record(n % 4);
    for (int i = 0; i < 5; i++)
        record[i] = (uint32_t)nc_rand();
    memset(shader_log, 0x9B, 256);
    snprintf(shader_log, 256, "prior log %d\n", n);
    memset(driver_log, 0x5E, 256);
    unsigned bits = (unsigned)n / 4 % 8;
    uint32_t result = compile(n % 4, bits & 1 ? sources[0] : NULL, bits & 2 ? sources[1] : NULL,
                              bits & 4 ? sources[2] : NULL);
    nc_line("built %u status %u %016llx %016llx", result, record[4],
            (unsigned long long)nc_hash(shader_log, 256), (unsigned long long)nc_hash(driver_log, 256));
}

static void test_ui(int n, int full)
{
    int32_t *vars = &SR_GLOBAL(int32_t, 0x160FC4810ULL);
    vars[0] = (int32_t)nc_rand();
    vars[5] = 12;
    vars[6] = 23;
    SR_GLOBAL(int64_t, 0x160FC4830ULL) = 0;
    SR_GLOBAL(int64_t, 0x160FC4838ULL) = 0;
    memset(&SR_GLOBAL(uint32_t, 0x1ABD4AC00ULL), 0x88, 0xA0);
    for (int i = 0; i < 2048; i++)
        client_texture_records[i].gl_name = 0xA5000000u + i;
    if (full)
        nc_line("init %d", init_textures((char)(n / 4 % 8)));
    else
        init_ui();
    nc_line("start %d %d %d %lld %d", vars[0], vars[5], vars[6],
            (long long)SR_GLOBAL(int64_t, 0x160FC4830ULL), SR_GLOBAL(int64_t, 0x160FC4838ULL) != 0);
    nc_line("ui %016llx batch %u %u mode %d", (unsigned long long)nc_hash(&renderer_ui_program, 0xA0),
            renderer_batch->vertex_buffer, renderer_batch->index_buffer, SR_GLOBAL(int32_t, 0x1AD059444ULL));
    uint32_t names[2048];
    for (int i = 0; i < 2048; i++)
        names[i] = client_texture_records[i].gl_name;
    nc_line("client textures %016llx", (unsigned long long)nc_hash(names, sizeof names));
}

static void test_water(int n)
{
    SR_GLOBAL(uint32_t, 0x1515ADB00ULL) = nc_rand_below(1111);
    SR_GLOBAL(int32_t, 0x1515ADB94ULL) = (int32_t)nc_rand();
    SR_GLOBAL(int32_t, 0x1515ADBA4ULL) = (int32_t)nc_rand();
    SR_GLOBAL(int32_t, 0x1515ADBE8ULL) = (int32_t)nc_rand();
    SR_GLOBAL(int32_t, 0x1515ADBECULL) = (int32_t)nc_rand();
    SR_GLOBAL(uint32_t, 0x183F7C968ULL) = n % 9 ? (uint32_t)nc_rand() : 0x101u;
    SR_GLOBAL(int32_t, 0x183EBE428ULL) = n % 5;
    SR_GLOBAL(float, 0x16D482820ULL) = nc_float_plain(-6, 8);
    SR_GLOBAL(float, 0x16D482828ULL) = nc_float_plain(-2, 2);
    SR_GLOBAL(float, 0x18402CCA0ULL) = nc_float_plain(-16, 16);
    SR_GLOBAL(int32_t, 0x183E98C44ULL) = n % 11;
    texture_records[n % 5].gl_name = nc_rand_below(9876);
    model_buffers[2 * (n % 11)] = (int32_t)nc_rand_below(1111);
    for (int i = 0; i < 16; i++)
        renderer_ui_matrix[i] = nc_float_plain(-120, 120);
    draw_water();
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
#ifdef NC_NATIVE
    nc_bind_import("KERNEL32.dll", "QueryPerformanceFrequency", (void *)QueryPerformanceFrequency);
    nc_bind_import("KERNEL32.dll", "QueryPerformanceCounter", (void *)QueryPerformanceCounter);
#endif
    nc_map_image();
    nc_redirect(0x140199043, (void *)socket_start);
#ifdef NC_NATIVE
    nc_redirect(0x140158AB0, (void *)copy_format);
#else
    memcpy(sr_mem_1402b21b0, NC_ADDR(0x1402B21B0), sizeof sr_mem_1402b21b0);
    memcpy(sr_mem_1402b2320, NC_ADDR(0x1402B2320), sizeof sr_mem_1402b2320);
#endif
    install_gl();
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed((uint64_t)n * 151 + 1);
        nc_line("case %d", n);
        active_case = n;
        calls = 0;
        trace = 0;
        object_id = 100 + nc_rand_below(100);
        log_index = 0;
        switch (n % 4) {
        case 0: test_program(n); break;
        case 1: test_ui(n, 0); break;
        case 2: test_ui(n, 1); break;
        default: test_water(n); break;
        }
        nc_line("  calls %u trace %016llx", calls, (unsigned long long)trace);
    }
    return 0;
}
