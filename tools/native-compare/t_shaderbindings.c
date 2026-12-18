// NC_WRAPPERS: 14014B2A0
#include <string.h>
#include "camera.h"
#include "gl.h"
#include "nc.h"
#include "shader_bindings.h"

#define shader_records (&SR_GLOBAL(uint32_t, 0x1515ACFC0ULL))
#define shader_log (&SR_GLOBAL(char, 0x1515B0BC0ULL))

#ifndef NC_NATIVE
char sr_mem_1402ff550[4496], lit_vertex_source[496], lit_fragment_source[1472];
#endif

static GLint uniform_seed;
static int log_mode;

static void program(GLuint id) { nc_line("program %u", id); }
static void compile(GLuint id) { nc_line("compile %u", id); }
static void link(GLuint id) { nc_line("link %u", id); }
static void validate(GLuint id) { nc_line("validate %u", id); }
static void attach(GLuint id, GLuint shader) { nc_line("attach %u %u", id, shader); }
static void source(GLuint shader, GLsizei count, const char *const *text, const GLint *length)
{ nc_line("source %u %d %p %016llx", shader, count, length, (unsigned long long)nc_hash(text[0], strlen(text[0]))); }
static void info(GLuint id, GLsizei capacity, GLsizei *length, char *log)
{
    nc_line("driver log %u %d", id, capacity);
    if (log_mode & 1) {
        memcpy(log, "reported\n", sizeof "reported\n");
        *length = sizeof "reported\n" - 1;
    } else {
        *length = 0;
    }
}
static GLint query(GLuint id, const char *name)
{
    GLint value = uniform_seed++;
    nc_line("query %u %s %d", id, name, value);
    return value;
}
static void integer(GLint location, GLint value) { nc_line("integer %d %d", location, value); }
static void vector(GLint location, GLsizei count, const GLfloat *v, int lanes)
{
    nc_line("vector %d %d %d", location, count, lanes);
    nc_floats("values", v, lanes);
}
static void vector2(GLint location, GLsizei count, const GLfloat *v) { vector(location, count, v, 2); }
static void vector3(GLint location, GLsizei count, const GLfloat *v) { vector(location, count, v, 3); }
static void vector4(GLint location, GLsizei count, const GLfloat *v) { vector(location, count, v, 4); }
static void feedback(GLuint program, GLsizei count, const char *const *names, GLenum mode)
{
    nc_line("feedback %u %d %x", program, count, mode);
    for (int i = 0; i < count; i++)
        nc_line("  %s", names[i]);
}
static int64_t open_log(const char *path, const char *mode)
{
    nc_line("open %s %s", path, mode);
    return log_mode & 2 ? 0 : 43;
}
static int64_t write_log(int64_t handle, const char *format, ...)
{
    nc_line("write %lld %016llx", (long long)handle, (unsigned long long)nc_hash(format, strlen(format)));
    return 0;
}
static int64_t close_log(int64_t handle)
{
    nc_line("close %lld", (long long)handle);
    return log_mode & 4 ? 0xFFFFFFFFu : 0;
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
#ifndef NC_NATIVE
    memcpy(sr_mem_1402ff550, NC_ADDR(0x1402FF550), sizeof sr_mem_1402ff550);
    memcpy(lit_vertex_source, NC_ADDR(0x1402F9820), sizeof lit_vertex_source);
    memcpy(lit_fragment_source, NC_ADDR(0x1402F9A10), sizeof lit_fragment_source);
#endif
    nc_redirect(0x14020B8D8, open_log);
    nc_redirect(0x14020B9E8, close_log);
    nc_redirect(0x1400920F0, write_log);
    *(void **)slot_glUseProgram = program;
    *(void **)slot_glShaderSource = source;
    *(void **)slot_glCompileShader = compile;
    *(void **)slot_glLinkProgram = link;
    *(void **)slot_glValidateProgram = validate;
    *(void **)slot_glAttachShader = attach;
    *(void **)slot_glGetProgramInfoLog = info;
    *(void **)slot_glGetUniformLocation = query;
    *(void **)slot_glUniform1i = integer;
    *(void **)slot_glUniform3fv = vector3;
    SR_GLOBAL(void *, 0x140404330ULL) = vector2;
    SR_GLOBAL(void *, 0x140404340ULL) = vector4;
    SR_GLOBAL(void *, 0x140404538ULL) = feedback;
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n + 1);
        renderer_target_width = (int)nc_rand_below(8) ? (int)nc_rand() : 0;
        renderer_target_height = (int)nc_rand_below(8) ? (int)nc_rand() : 0;
        uniform_seed = (GLint)nc_rand_below(10000) - 5000;
        log_mode = n & 7;
        for (int i = 0; i < 13 * 0xF0 / sizeof(uint32_t); i++)
            shader_records[i] = (uint32_t)nc_rand();
        memset(shader_log, 0, 0x10000);
        nc_line("case %d", n);
#ifdef NC_NATIVE
        int64_t result = ((int64_t (*)(void))NC_ADDR(0x14014B2A0))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t render_cache_camera_uniforms_candidate(void);
        int64_t result = render_cache_camera_uniforms_candidate();
#else
        int64_t result = renderer_cache_shader_bindings();
#endif
        nc_line("return %lld", (long long)result);
        nc_line("records %016llx", (unsigned long long)nc_hash(shader_records, 13 * 0xF0));
    }
    return 0;
}
