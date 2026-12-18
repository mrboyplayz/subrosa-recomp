// NC_WRAPPERS: 140099730 14009A5F0
#include <string.h>
#include "nc.h"
#include "render_maps.h"
#include "gl.h"

static unsigned char images[20][128 * 128 * 4];
static int next_image;
static void *allocate(size_t bytes)
{
    nc_line("allocate %zu", bytes);
    if (next_image >= 20 || bytes > sizeof images[0])
        return NULL;
    return images[next_image++];
}
static void release(void *block)
{
    if (block)
        nc_line("release %d", (int)(((uintptr_t)block - (uintptr_t)images) / sizeof images[0]));
}
#ifndef NC_NATIVE
long long sr_path_malloc(unsigned long long bytes) { return (intptr_t)allocate(bytes); }
void free(void *p)
{
    if ((uintptr_t)p >= (uintptr_t)images && (uintptr_t)p < (uintptr_t)(images + 20))
        release(p);
}
#endif
static void bind(GLenum type, GLuint id) { nc_line("bind %x %u", type, id); }
static void parameter(GLenum type, GLenum name, GLint value) { nc_line("parameter %x %x %d", type, name, value); }
static void anisotropy(GLenum type, GLenum name, GLfloat value) { nc_line("anisotropy %x %x %a", type, name, value); }
static void upload(GLenum target, GLint level, GLint format, GLsizei width, GLsizei height,
                   GLint border, GLenum pixels, GLenum type, const void *data)
{
    nc_line("image %x %d %d %d %d %d %x %x %016llx", target, level, format, width, height,
            border, pixels, type, (unsigned long long)nc_hash(data, 4 * width * height));
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
#ifdef NC_NATIVE
    nc_redirect(0x14023ACF8, allocate);
    nc_redirect(0x14023ACE4, release);
#else
    nc_redirect(0x14009A370, texture_build_mipmaps);
#endif
    *(void **)slot_glBindTexture = bind;
    SR_GLOBAL(void *, 0x144980CF0ULL) = anisotropy;
    SR_GLOBAL(void *, 0x144980D00ULL) = parameter;
    SR_GLOBAL(void *, 0x144980D18ULL) = upload;
    int index = 1;
    for (int i = 0; i < 7; i++)
        SR_GLOBAL(int32_t, 0x183EBE434ULL + 4 * i) = index++;
    for (int i = 0; i < 8; i++)
        SR_GLOBAL(int32_t, 0x183EBF050ULL + 4 * i) = index++;
    for (int i = 0; i < 3; i++)
        SR_GLOBAL(int32_t, 0x183EBF074ULL + 4 * i) = index++;
    for (int i = 0; i < 11; i++)
        SR_GLOBAL(int32_t, 0x183EBF0F0ULL + 4 * i) = index++;
    for (int i = 0; i < 4; i++) {
        SR_GLOBAL(int32_t, 0x183EBC404ULL + 16 * i) = 32 + 2 * i;
        SR_GLOBAL(int32_t, 0x183EBC408ULL + 16 * i) = 33 + 2 * i;
    }
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n + 1);
        next_image = 0;
        render_map_channel_order = (n / 33) & 1;
        int mipmaps = (n / 66) & 1;
        int key = n % 33;
        unsigned s = nc_rand(), t = nc_rand(), mag = nc_rand(), min = nc_rand();
        for (int i = 0; i < 40; i++)
            texture_records[i] = (TextureRecord){.width = 32, .height = 64, .gl_name = (uint32_t)nc_rand()};
        nc_line("case %d", n);
        if (key < 4) {
#ifdef NC_NATIVE
            ((void (*)(int,int,unsigned,unsigned,unsigned,unsigned))NC_ADDR(0x140099730))(key,mipmaps,s,t,mag,min);
#elif defined(NC_CLIENT_WRAPPERS)
            extern double sub_140099730(int,int,unsigned,unsigned,unsigned,unsigned);
            sub_140099730(key, mipmaps, s, t, mag, min);
#else
            render_material_textures(key, mipmaps, s, t, mag, min);
#endif
        } else {
            int texture = key - 3;
#ifdef NC_NATIVE
            ((void (*)(int,int,unsigned,unsigned,unsigned,unsigned))NC_ADDR(0x14009A5F0))(texture,mipmaps,s,t,mag,min);
#elif defined(NC_CLIENT_WRAPPERS)
            extern void sub_14009A5F0(int,int,unsigned,unsigned,unsigned,unsigned);
            sub_14009A5F0(texture, mipmaps, s, t, mag, min);
#else
            render_procedural_texture(texture, mipmaps, s, t, mag, min);
#endif
        }
        for (int i = 0; i < 40; i++)
            if (texture_records[i].pixels[0])
                texture_records[i].pixels[0] = 1;
        nc_line("scratch %d %d %016llx records %016llx", render_map_scratch_width, render_map_scratch_height,
                (unsigned long long)nc_hash(render_map_scratch_pixels, 4 * render_map_scratch_width * render_map_scratch_height),
                (unsigned long long)nc_hash(texture_records, 40 * sizeof *texture_records));
    }
    return 0;
}
