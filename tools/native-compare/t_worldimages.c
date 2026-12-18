// NC_WRAPPERS: 1400E7590 1400E7720 1400ED9D0 1400EDB70 1400EDD10 1400EDED0 1400EE0A0
#include "menu_capture.h"
#include "world_images.h"
#include "render_maps.h"
#include "texture_solid.h"

typedef int (*Load)(int, const char *, int, unsigned, unsigned, unsigned, unsigned);
typedef int (*LoadAlpha)(int, const char *, int, unsigned, unsigned, unsigned, unsigned, unsigned);
typedef int (*LoadEncoded)(int, int, const void *, int, unsigned, unsigned, unsigned, unsigned, unsigned);
#ifdef NC_NATIVE
#define DECODE ((void (*)(int,const void *))NC_ADDR(0x1400E7720))
#define READ ((int (*)(const char *))NC_ADDR(0x1400E7590))
#define LOAD ((Load)NC_ADDR(0x1400ED9D0))
#define COPY ((Load)NC_ADDR(0x1400EDB70))
#define CROP ((void (*)(int,const char *,int,int,unsigned,unsigned))NC_ADDR(0x1400EDD10))
#define ALPHA ((LoadAlpha)NC_ADDR(0x1400EDED0))
#define ENCODED ((LoadEncoded)NC_ADDR(0x1400EE0A0))
#elif defined(NC_CLIENT_WRAPPERS)
extern int64_t sub_1400E7720(int, const void *);
#define DECODE sub_1400E7720
extern int64_t sub_1400E7590(const char *);
extern int64_t sub_1400ED9D0(int, const char *, int, unsigned, unsigned, unsigned, unsigned);
extern int64_t sub_1400EDB70(int, const char *, int, unsigned, unsigned, unsigned, unsigned);
extern void sub_1400EDD10(int, const char *, int, int, unsigned, unsigned);
extern int64_t sub_1400EDED0(int, const char *, int, unsigned, unsigned, unsigned, unsigned, unsigned);
extern int64_t sub_1400EE0A0(int, int, const void *, int, unsigned, unsigned, unsigned, unsigned, unsigned);
#define READ sub_1400E7590
#define LOAD sub_1400ED9D0
#define COPY sub_1400EDB70
#define CROP sub_1400EDD10
#define ALPHA sub_1400EDED0
#define ENCODED sub_1400EE0A0
#else
#define DECODE world_image_decode_encoded
#define READ world_image_decode_file
#define LOAD world_image_load
#define COPY world_image_load_copy
#define CROP world_image_load_crop
#define ALPHA world_image_load_with_alpha
#define ENCODED world_image_load_encoded
#endif

static uint8_t decoded[260], allocation[512], encoded[25];
static int width, height, available;
static unsigned channels;
static uintptr_t decode(const char *name, int *w, int *h, unsigned *comp, unsigned req)
{
    nc_line("decode %s %u", name, req);
    *w=width;
    *h=height;
    *comp=channels;
    return available ? (uintptr_t)decoded : 0;
}
static void *decode_memory(intptr_t context, int *w, int *h, unsigned *comp, unsigned req)
{
    const uint8_t **span = (void *)(context+192);
    for (int i=0; i<4; ++i) nc_line("context %d %lld", i, (long long)(span[i]-encoded));
    return (void *)decode("memory",w,h,comp,req);
}

long long sr_path_malloc(unsigned long long n)
{
    nc_line("allocate %llu", n);
    memset(allocation,0x2a,sizeof allocation);
    return (uintptr_t)allocation;
}
void free(void *p)
{
    nc_line("release %d", p == NULL ? 0 : p == decoded ? 1 : p == allocation ? 2 : 3);
}
static unsigned hash(const void *p, unsigned count)
{
    unsigned h=0;
    const uint8_t *bytes=p;
    for (unsigned i=0;i<count;++i) h=h*33+bytes[i];
    return h;
}
static void upload(int slot, int release)
{
    const TextureRecord *r=&texture_records[slot];
    nc_line("upload %d %d %d %d %d %d %d %x %x %x %x %x %x",
            slot,release,r->width,r->height,r->levels,r->pixel_format,r->internal_format,
            r->wrap_s,r->wrap_t,r->filter_mag,r->filter_min,r->unknown_28,
            hash((void *)(uintptr_t)r->pixels[0],r->width*r->height*4));
}
static unsigned mip(int slot)
{
    nc_line("mipmaps %d",slot);
    return 0;
}
int main(void)
{
    nc_map_image();
    nc_redirect(0x140170C30,decode);
    nc_redirect(0x140166160,decode_memory);
#ifdef NC_NATIVE
    nc_redirect(0x140253F60,sr_path_malloc);
    nc_redirect(0x14023ACE4,free);
#endif
    REPLACE(0x14014D3E0,texture_upload,upload);
    REPLACE(0x14009A370,texture_build_mipmaps,mip);
    char *path=&SR_GLOBAL(char,0x18402CC20ULL);
    for (int n=0;n<nc_cases(1000);++n) {
        available=n%7!=0;
        width=2+(n/6)%4;
        height=4;
        channels=1+(n/3)%4;
        SR_GLOBAL(int,0x1862AE010ULL)=(n/6)&1;
        strcpy(path,n%3 ? "last.png" : "image.png");
        render_map_scratch_width=width;
        render_map_scratch_height=height;
        for (unsigned i=0;i<sizeof decoded;++i) decoded[i]=nc_rand_below(256);
        memset(render_map_scratch_pixels,0xac,100*sizeof(uint32_t));
        uint32_t mode = n%2 ? 9728 : 9729;
        int result=0;
        switch (n%7) {
        case 0: result=READ("image.png"); break;
        case 1: result=LOAD(2,"image.png",n&4,0x2901,0x812f,mode,mode); break;
        case 2: result=COPY(2,"image.png",n&4,0x2901,0x812f,mode,mode); break;
        case 3: CROP(2,"image.png",0,1,3+(n/6)%4,2+(n/12)%2); break;
        case 4: result=ALPHA(2,"image.png",n&4,0x2901,0x812f,mode,mode,n); break;
        case 6: DECODE(n%5 ? sizeof encoded : 0, encoded); break;
        case 5: result=ENCODED(2,n%5 ? sizeof encoded : 0,encoded,n&4,0x2901,0x812f,mode,mode,n); break;
        }
        nc_line("finish %d %s %x",result,path,hash(render_map_scratch_pixels,width*height*4));
    }
    return 0;
}
