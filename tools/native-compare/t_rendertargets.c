// NC_WRAPPERS: 14013D1B0
#include <string.h>
#include "camera.h"
#include "gl.h"
#include "nc.h"
#include "render_targets.h"
#include "texture_solid.h"

enum { TEXTURES = 12 };
static unsigned checks, fail_mask;

static void bind_texture(GLenum target, GLuint name) { nc_line("texture %x %u", target, name); }
static void parameter(GLenum target, GLenum name, GLint value)
{ nc_line("parameter %x %x %x", target, name, (unsigned)value); }
static void image(GLenum target, GLint level, GLint format, GLsizei width, GLsizei height,
                  GLint border, GLenum pixels, GLenum type, const void *data)
{ nc_line("image %x %d %x %d %d %d %x %x %p", target, level, (unsigned)format,
          width, height, border, pixels, type, data); }
static void enable(GLenum cap) { nc_line("enable %x", cap); }
static void mipmap(GLenum target) { nc_line("mipmap %x", target); }
static void framebuffer(GLenum target, GLuint name) { nc_line("framebuffer %x %u", target, name); }
static void attach_texture(GLenum target, GLenum slot, GLenum type, GLuint name, GLint level)
{ nc_line("attach texture %x %x %x %u %d", target, slot, type, name, level); }
static void renderbuffer(GLenum target, GLuint name) { nc_line("renderbuffer %x %u", target, name); }
static void storage(GLenum target, GLenum format, GLsizei width, GLsizei height)
{ nc_line("storage %x %x %d %d", target, format, width, height); }
static void attach_renderbuffer(GLenum target, GLenum slot, GLenum type, GLuint name)
{ nc_line("attach renderbuffer %x %x %x %u", target, slot, type, name); }
static GLenum status(GLenum target)
{
    GLenum result = (fail_mask >> checks++) & 1 ? 0x8CD6 : 0x8CD5;
    nc_line("status %x %x", target, result);
    return result;
}
static int64_t message(int64_t flags, const char *title, const char *body)
{
    nc_line("message %lld %s %s", (long long)flags, title, body);
    return 0;
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    nc_redirect(0x140198F95, message);
    *(void **)slot_glBindTexture = bind_texture;
    SR_GLOBAL(void *, 0x144980D00ULL) = parameter;
    SR_GLOBAL(void *, 0x144980D18ULL) = image;
    SR_GLOBAL(void *, 0x144980D68ULL) = enable;
    *(void **)slot_glGenerateMipmap = mipmap;
    *(void **)slot_glBindFramebuffer = framebuffer;
    *(void **)slot_glFramebufferTexture2D = attach_texture;
    SR_GLOBAL(void *, 0x1404046C0ULL) = renderbuffer;
    SR_GLOBAL(void *, 0x1404046D8ULL) = storage;
    SR_GLOBAL(void *, 0x140404708ULL) = status;
    SR_GLOBAL(void *, 0x140404728ULL) = attach_renderbuffer;

    const uint64_t texture_slots[] = {
        0x183EBE404ULL, 0x183EBE408ULL, 0x183EBE414ULL, 0x183EBE418ULL, 0x183EBE41CULL,
        0x183EBE420ULL, 0x183EBE424ULL, 0x183EBE428ULL, 0x183EBE42CULL, 0x183EBE430ULL,
    };
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n + 1);
        renderer_target_width = (int)nc_rand_below(16001) - 1;
        renderer_target_height = (int)nc_rand_below(16001) - 1;
        SR_GLOBAL(int32_t, 0x151E46190ULL) = n & 1 ? 17 : 0;
        SR_GLOBAL(int32_t, 0x183E97744ULL) = (int)nc_rand_below(16);
        SR_GLOBAL(int32_t, 0x183E9774CULL) = (int)nc_rand_below(16);
        SR_GLOBAL(int32_t, 0x183E97798ULL) = (int)nc_rand_below(16);
        for (unsigned i = 0; i < 32; i++)
            SR_GLOBAL(uint32_t, 0x183E990C0ULL + 4 * i) = (uint32_t)nc_rand();
        for (unsigned i = 0; i < sizeof texture_slots / sizeof *texture_slots; i++)
            SR_GLOBAL(int32_t, texture_slots[i]) = (int)nc_rand_below(TEXTURES);
        for (int i = 0; i < TEXTURES; i++) {
            memset(&texture_records[i], 0x24, sizeof texture_records[i]);
            texture_records[i].gl_name = (uint32_t)nc_rand();
            client_texture_records[i].gl_name = (uint32_t)nc_rand();
            texture_records[i].pixels[0] = 0;
        }
        checks = 0;
        fail_mask = n / 2 % 8;
        nc_line("case %d", n);
#ifdef NC_NATIVE
        ((void (*)(void))NC_ADDR(0x14013D1B0))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern double sub_14013D1B0(void);
        sub_14013D1B0();
#else
        renderer_allocate_targets();
#endif
        nc_floats("blur weights", &SR_GLOBAL(float, 0x1841FA1E0ULL), 8);
        nc_bytes("records", texture_records, TEXTURES * sizeof *texture_records);
    }
    return 0;
}
