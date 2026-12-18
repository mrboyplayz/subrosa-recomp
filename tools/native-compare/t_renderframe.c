// NC_WRAPPERS: 14001B6A0
/* Cubemap mip filtering. Every GL call is recorded; matrix uploads and the
 * 96-byte direction quad are printed word for word. */
#include <string.h>
#include "nc.h"
#include "camera.h"
#include "gl.h"
#include "memory.h"
#include "render_frame.h"
#include "renderer.h"
#include "texture_solid.h"

static void rec_disable(GLenum x) { nc_line("glDisable %#x", x); }
static void rec_enable(GLenum x) { nc_line("glEnable %#x", x); }
static void rec_depth_mask(GLboolean x) { nc_line("glDepthMask %u", x); }
static void rec_use(GLuint x) { nc_line("glUseProgram %u", x); }
static void rec_bind_texture(GLenum t, GLuint n) { nc_line("glBindTexture %#x %u", t, n); }
static void rec_bind_framebuffer(GLenum t, GLuint n) { nc_line("glBindFramebuffer %#x %u", t, n); }
static void rec_framebuffer_texture(GLenum t, GLenum a, GLenum tt, GLuint n, GLint l)
{
    nc_line("glFramebufferTexture2D %#x %#x %#x %u %d", t, a, tt, n, l);
}
static void rec_uniform1f(GLint l, GLfloat x) { nc_line("glUniform1f %d", l); nc_floats("  ", &x, 1); }
static void rec_matrix(GLint l, GLsizei n, GLboolean t, const GLfloat *m)
{
    nc_line("glUniformMatrix4fv %d %d %u", l, n, t);
    nc_floats("  ", m, 16);
}
static void rec_viewport(GLint x, GLint y, GLsizei w, GLsizei h) { nc_line("glViewport %d %d %d %d", x,y,w,h); }
static void rec_bind_buffer(GLenum t, GLuint n) { nc_line("glBindBuffer %#x %u", t, n); }
static void rec_buffer_sub(GLenum t, GLintptr o, GLsizeiptr s, const void *p)
{
    nc_line("glBufferSubData %#x %lld %lld", t, (long long)o, (long long)s);
    nc_floats("  ", (const float *)p, (size_t)s / 4);
}
static void rec_attrib(GLuint i, GLint n, GLenum t, GLboolean norm, GLsizei stride, const void *p)
{
    nc_line("glVertexAttribPointer %u %d %#x %u %d %lld", i,n,t,norm,stride,(long long)(intptr_t)p);
}
static void rec_enable_attrib(GLuint i) { nc_line("glEnableVertexAttribArray %u", i); }
static void rec_disable_attrib(GLuint i) { nc_line("glDisableVertexAttribArray %u", i); }
static void rec_draw(GLenum m, GLint f, GLsizei n) { nc_line("glDrawArrays %#x %d %d",m,f,n); }

static void install_gl(void)
{
    SR_GLOBAL(void *, 0x144980D60ULL) = rec_disable;
    SR_GLOBAL(void *, 0x144980D68ULL) = rec_enable;
    SR_GLOBAL(void *, 0x144980D58ULL) = rec_depth_mask;
    SR_GLOBAL(void *, 0x1404042E0ULL) = rec_use;
    SR_GLOBAL(void *, 0x140404050ULL) = rec_bind_texture;
    SR_GLOBAL(void *, 0x1404046F0ULL) = rec_bind_framebuffer;
    SR_GLOBAL(void *, 0x140404718ULL) = rec_framebuffer_texture;
    SR_GLOBAL(void *, 0x1404042E8ULL) = rec_uniform1f;
    SR_GLOBAL(void *, 0x140404378ULL) = rec_matrix;
    SR_GLOBAL(void *, 0x140302FE8ULL) = rec_viewport;
    SR_GLOBAL(void *, 0x140404170ULL) = rec_bind_buffer;
    SR_GLOBAL(void *, 0x140404198ULL) = rec_buffer_sub;
    SR_GLOBAL(void *, 0x1404044A8ULL) = rec_attrib;
    SR_GLOBAL(void *, 0x140404238ULL) = rec_enable_attrib;
    SR_GLOBAL(void *, 0x140404230ULL) = rec_disable_attrib;
    SR_GLOBAL(void *, 0x140302FF8ULL) = rec_draw;
}

#ifdef NC_NATIVE
#define filter_cubemap ((void (*)(void))NC_ADDR(0x14001B6A0))
#elif defined(NC_CLIENT_WRAPPERS)
int64_t sub_14001B6A0(void);
#define filter_cubemap sub_14001B6A0
#else
#define filter_cubemap render_frame_filter_cubemap
#endif

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    nc_save(renderer_camera, sizeof(RendererCamera));
    nc_save(texture_records, sizeof(TextureRecord) * 4);
    nc_save(NC_ADDR(0x183E97754ULL), 4 * 9);
    nc_save(NC_ADDR(0x183E990C0ULL), 8 * 16);
    nc_save(NC_ADDR(0x183E9B0C0ULL), 8 * 16);
    nc_save(&render_frame_shading_cubemap, 4);
    nc_save(NC_ADDR(0x1515AD920ULL), 4);
    install_gl();
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed((uint64_t)n);
        nc_restore();
        install_gl();
        for (size_t k = 0; k < sizeof(RendererCamera); k++) ((uint8_t *)renderer_camera)[k] = (uint8_t)nc_rand();
        render_frame_shading_cubemap = n & 3;
        for (int k = 0; k < 4; k++) texture_records[k].gl_name = 1000 + n * 16 + k;
        for (int k = 0; k < 9; k++) ((int32_t *)NC_ADDR(0x183E97754ULL))[k] = k + (n & 3);
        for (int k = 0; k < 16; k++) {
            ((uint32_t *)NC_ADDR(0x183E990C0ULL))[2 * k] = 6000 + n * 16 + k;
            ((uint32_t *)NC_ADDR(0x183E9B0C0ULL))[2 * k] = 2000 + n * 16 + k;
        }
        SR_GLOBAL(int32_t, 0x183E98C44ULL) = n & 15;
        SR_GLOBAL(uint32_t, 0x1515AD920ULL) = 3000 + n;
        SR_GLOBAL(int32_t, 0x1515AD944ULL) = 4000 + n;
        SR_GLOBAL(int32_t, 0x1515AD954ULL) = 5000 + n;
        nc_line("case %d", n);
        filter_cubemap();
        nc_line("camera %016llx", (unsigned long long)nc_hash(renderer_camera, sizeof(RendererCamera)));
    }
    return 0;
}
