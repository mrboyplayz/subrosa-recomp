// NC_WRAPPERS: 140124320
#include <string.h>
#include "camera.h"
#include "gl.h"
#include "nc.h"
#include "render_targets.h"
#include "renderer.h"
#include "texture_solid.h"

static void enum1(GLenum v) { nc_line("state %x", v); }
static void boolean1(GLboolean v) { nc_line("depth mask %u", v); }
static void depth_clear(double v) { nc_line("depth clear %a", v); }
static void rgba(GLfloat r, GLfloat g, GLfloat b, GLfloat a)
{ float value[] = {r,g,b,a}; nc_floats("clear color", value, 4); }
static void mask(GLboolean r, GLboolean g, GLboolean b, GLboolean a)
{ nc_line("color mask %u %u %u %u", r, g, b, a); }
static void pair(GLenum a, GLuint b) { nc_line("pair %x %u", a, b); }
static void parameter(GLenum t, GLenum pname, GLint value)
{ nc_line("parameter %x %x %x", t, pname, (unsigned)value); }
static void image(GLenum t, GLint l, GLint f, GLsizei w, GLsizei h, GLint b, GLenum p, GLenum y, const void *d)
{ nc_line("image %x %d %x %d %d %d %x %x %p", t, l, (unsigned)f, w, h, b, p, y, d); }
static void viewport(GLint x, GLint y, GLsizei w, GLsizei h) { nc_line("viewport %d %d %d %d", x, y, w, h); }
static int64_t setup(int mode)
{ nc_line("setup %d", mode); return 88; }
static void vertex(GLuint index, GLint size, GLenum type, GLboolean normalized,
                   GLsizei stride, const void *offset)
{ nc_line("vertex %u %d %x %u %d %p", index, size, type, normalized, stride, offset); }
static void vertex4(GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w)
{ float values[] = {x,y,z,w}; nc_line("attrib %u", index); nc_floats("values", values, 4); }
static void matrix(GLint location, GLsizei count, GLboolean transposed, const GLfloat *data)
{ nc_line("matrix %d %d %u", location, count, transposed); nc_floats("values", data, 16); }
static void multi_draw(GLenum mode, const GLsizei *counts, GLenum type,
                       const void *const *indices, GLsizei draws, const GLint *base)
{
    nc_line("multi %x %x %d %p %p %p", mode, type, draws, counts, indices, base);
    for (int i = 0; i < draws; i++)
        nc_line("  draw %d %p %d", counts[i], indices[i], base[i]);
}
static void copy(GLenum target, GLint level, GLint dx, GLint dy, GLint x, GLint y, GLsizei w, GLsizei h)
{ nc_line("copy %x %d %d %d %d %d %d %d", target, level, dx, dy, x, y, w, h); }

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    nc_redirect(0x14011CC30, setup);
    glDepthFunc = enum1;
    *(void **)slot_glViewport = viewport;
    *(void **)slot_glBindTexture = pair;
    *(void **)slot_glBindBuffer = pair;
    *(void **)slot_glEnableVertexAttribArray = enum1;
    *(void **)slot_glDisableVertexAttribArray = enum1;
    *(void **)slot_glVertexAttribPointer = vertex;
    *(void **)slot_glUseProgram = enum1;
    *(void **)slot_glUniformMatrix4fv = matrix;
    *(void **)slot_glActiveTexture = enum1;
    *(void **)&flt_140384000[131086] = copy;
    SR_GLOBAL(void *, 0x140404468ULL) = vertex4;
    SR_GLOBAL(void *, 0x140404808ULL) = multi_draw;
    SR_GLOBAL(void *, 0x144980D00ULL) = parameter;
    SR_GLOBAL(void *, 0x144980D18ULL) = image;
    SR_GLOBAL(void *, 0x144980D28ULL) = enum1;
    SR_GLOBAL(void *, 0x144980D30ULL) = rgba;
    SR_GLOBAL(void *, 0x144980D40ULL) = depth_clear;
    SR_GLOBAL(void *, 0x144980D50ULL) = mask;
    SR_GLOBAL(void *, 0x144980D58ULL) = boolean1;
    SR_GLOBAL(void *, 0x144980D60ULL) = enum1;
    SR_GLOBAL(void *, 0x144980D68ULL) = enum1;
    SR_GLOBAL(void *, 0x144980CC0ULL) = enum1;
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n + 1);
        glClipControl = n & 1 ? pair : NULL;
        SR_GLOBAL(int, 0x183F7CB60ULL) = (n >> 1) % 4 == 3;
        SR_GLOBAL(int, 0x18B7D2FBCULL) = (n >> 3) % 4 == 1;
        SR_GLOBAL(int, 0x18C434FDCULL) = (n >> 3) % 4 == 2;
        SR_GLOBAL(int, 0x183EBF11CULL) = n % 4;
        SR_GLOBAL(int, 0x183E98C08ULL) = 1;
        SR_GLOBAL(int, 0x183E98C0CULL) = 3;
        SR_GLOBAL(GLuint, 0x183E9B0C8ULL) = (GLuint)nc_rand();
        SR_GLOBAL(GLuint, 0x183E9B0D8ULL) = (GLuint)nc_rand();
        renderer_ui_program = (GLuint)nc_rand();
        renderer_ui_matrix_uniform = (GLint)nc_rand();
        renderer_canvas_width = 1024.0f;
        renderer_canvas_height = 640.0f;
        *renderer_display = (RendererDisplay){.window_width=1280,.window_height=720,.render_width=1280,.render_height=720};
        memset(renderer_camera, 0x15, sizeof *renderer_camera);
        memset(&SR_GLOBAL(float, 0x18399EB64ULL), 0x13, 3 * sizeof(float));
        memset(&SR_GLOBAL(GLsizei, 0x149F54C20ULL), 0, 256 * sizeof(GLsizei));
        for (int i = 0; i < 4; i++)
            texture_records[i] = (TextureRecord){.gl_name = (GLuint)nc_rand()};
        const int materials[] = {0, 64, 255};
        for (int i = 0; i < 3; i++) {
            int m = materials[i];
            SR_GLOBAL(GLsizei, 0x149F54C20ULL + 4 * m) = i == 1 ? -3 : 2;
            SR_GLOBAL(int32_t, 0x183EBC404ULL + 16 * m) = n % 4;
            for (int j = 0; j < 2; j++) {
                SR_GLOBAL(GLsizei, 0x149F55020ULL + 0x10000ULL * m + 4 * j) = n + j;
                SR_GLOBAL(uintptr_t, 0x14DF55020ULL + 0x20000ULL * m + 8 * j) = (n + j) * 8;
                SR_GLOBAL(GLint, 0x14FF55020ULL + 0x10000ULL * m + 4 * j) = n + j + m;
            }
        }
        nc_line("case %d", n);
#ifdef NC_NATIVE
        ((void (*)(void))NC_ADDR(0x140124320))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_140124320(void);
        sub_140124320();
#else
        renderer_render_practice_map();
#endif
        nc_floats("origin", &SR_GLOBAL(float, 0x18399EB64ULL), 3);
        nc_bytes("camera", renderer_camera, sizeof *renderer_camera);
        nc_bytes("textures", texture_records, 4 * sizeof *texture_records);
    }
    return 0;
}
