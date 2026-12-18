// NC_WRAPPERS: 14009B1A0 14009B9F0 14009BE40 14009D7A0 1400D40C0
#include "menu_capture.h"
#include "world_images.h"
#include "texture_solid.h"
#include "human.h"
#include "render_maps.h"

#define U(a) SR_GLOBAL(unsigned,a##ULL)
#ifdef NC_NATIVE
#define ATLAS ((void (*)(int))NC_ADDR(0x14009B1A0))
#define ROAD ((void (*)(int))NC_ADDR(0x14009B9F0))
#define WATER ((void (*)(int,int,unsigned,unsigned,unsigned,unsigned))NC_ADDR(0x14009BE40))
#define DIRECTION ((void (*)(int))NC_ADDR(0x14009D7A0))
#define NORMALS() ((void (*)(void))NC_ADDR(0x1400D40C0))()
#elif defined(NC_CLIENT_WRAPPERS)
extern void sub_14009B1A0(int), sub_14009BE40(int,int,unsigned,unsigned,unsigned,unsigned);
extern double sub_14009B9F0(int), sub_14009D7A0(int), sub_1400D40C0(double);
#define ATLAS sub_14009B1A0
#define ROAD sub_14009B9F0
#define WATER sub_14009BE40
#define DIRECTION sub_14009D7A0
#define NORMALS() sub_1400D40C0(0)
#else
#define ATLAS world_image_build_terminal_atlas
#define ROAD world_image_build_pavement
#define WATER world_image_build_water
#define DIRECTION world_image_build_direction_texture
#define NORMALS() world_image_build_terrain_normals()
#endif

#ifndef NC_NATIVE
unsigned char unk_1402B2410[320];
#endif
static uint32_t allocation[2048*2048];
long long sr_path_malloc(unsigned long long n)
{
    nc_line("allocate %llu",n);
    return (uintptr_t)allocation;
}
void free(void *p) { nc_line("free %d",p != NULL); }
static unsigned hash(const uint32_t *p, int count)
{
    unsigned h=0;
    for (int i=0;i<count;++i) h=h*33+p[i];
    return h;
}
static void upload(int slot,int release)
{
    const TextureRecord *r=&texture_records[slot];
    nc_line("upload %d %d %d %d %d %d %d %x %x %x %x %x %x",
            slot,release,r->width,r->height,r->levels,r->pixel_format,r->internal_format,
            r->wrap_s,r->wrap_t,r->filter_mag,r->filter_min,r->unknown_28,
            hash((void *)(uintptr_t)r->pixels[0],r->width*r->height));
}
static unsigned mip(int slot)
{
    nc_line("mipmaps %d",slot);
    return 0;
}
static void gl_mipmap(unsigned target) { nc_line("gl mipmap %x",target); }
static void param(unsigned target,unsigned which,float value)
{ nc_line("param %x %x %.0f",target,which,value); }
static void direction(float p[3],float a,float b)
{
    for (int i=0;i<3;++i) p[i]=nc_float_plain(-.99f,.99f);
}
extern float noise_value_2d(float x,float y,int mask);
static float noise(float x,float y,int mask) { return .125f*(1+(unsigned)(x*57+y*17+mask)%13); }

int main(void)
{
    nc_map_image();
#ifdef NC_NATIVE
    nc_redirect(0x140253F60,sr_path_malloc);
    nc_redirect(0x14023ACE4,free);
#else
    memcpy(unk_1402B2410,&U(0x1402B2410),sizeof unk_1402B2410);
#endif
    REPLACE(0x14014D3E0,texture_upload,upload);
    REPLACE(0x14009A370,texture_build_mipmaps,mip);
    REPLACE(0x1400A56B0,human_random_direction,direction);
    REPLACE(0x1400384F0,noise_value_2d,noise);
    *(void **)slot_glGenerateMipmap=gl_mipmap;
    SR_GLOBAL(void *,0x144980CF0ULL)=param;
    U(0x183EBF154)=2;
    U(0x183EBC404)=3;
    float *heights=&SR_GLOBAL(float,0x16D48282CULL);
    for (int i=0;i<2049*2049;++i) heights[i]=nc_float_plain(-2.f,2.f);
    for (int n=0;n<nc_cases(16);++n) {
        U(0x1862AE010)=n&1;
        if (n<2) NORMALS();
        ATLAS(1);
        ROAD(0);
        WATER(4,!!(n&2),0x812f,0x812f,0x2600,0x2600);
        DIRECTION(5);
    }
    return 0;
}
