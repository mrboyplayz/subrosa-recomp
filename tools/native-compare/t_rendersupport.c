// NC_WRAPPERS: 1400A7C70 1400A63E0 1400A77C0 1400A7A40
#include "menu_capture.h"
#include "render_support.h"
static int step;
extern char slot_glGetString[] __asm__("glGetString");
const char *SDL_GetPlatform(void) { return "Fixture"; }
int SDL_GetSystemRAM(void) { return 8192+step; }
int SDL_HasSSE2(void) { return step&1; }
int SDL_SetClipboardText(const char *s)
{
    nc_line("report %s",s);
    return -(step&1);
}
static const char *query(unsigned id)
{
    static const char *names[]={"test vendor","sample","4.2"};
    return names[id-0x1f00];
}
static void flush(void)
{
    unsigned hash=0;
    for (int i=0; i<renderer_batch->vertex_count*9; ++i) {
        unsigned word;
        memcpy(&word,renderer_batch->vertex_data+i,4);
        hash=hash*33+word;
    }
    nc_line("vertices %d %d %d %x",renderer_batch->primitive,renderer_batch->vertex_count,
            renderer_batch->floats_per_vertex,hash);
}
int main(void)
{
#ifdef NC_NATIVE
    nc_bind_import("SDL2.dll","SDL_GetPlatform",SDL_GetPlatform);
    nc_bind_import("SDL2.dll","SDL_GetSystemRAM",SDL_GetSystemRAM);
    nc_bind_import("SDL2.dll","SDL_HasSSE2",SDL_HasSSE2);
    nc_bind_import("SDL2.dll","SDL_SetClipboardText",SDL_SetClipboardText);
#endif
    nc_map_image();
#ifdef NC_NATIVE
    nc_redirect(0x140158AB0,sprintf);
#endif
    *(void **)slot_glGetString=query;
    *(void **)slot_glBindTexture=record_bind;
    REPLACE(0x14006E0D0,renderer_batch_flush,flush);
    for (int i=0; i<128; ++i)
        (&SR_GLOBAL(float,0x192E8F454ULL))[i]=nc_float_plain(-1,1);
    for (step=0; step<nc_cases(1000); ++step) {
        float x=nc_float_plain(-500,500), y=nc_float_plain(-500,500);
        float a=step%9 ? nc_float_plain(-500,500) : x;
        float b=step%9 ? nc_float_plain(-500,500) : y;
        float radius=nc_float_plain(1,25);
#ifdef NC_NATIVE
        int result=((int (*)(void))NC_ADDR(0x1400A63E0))();
        ((void (*)(float,float,float,float,float))NC_ADDR(0x1400A77C0))(x,y,a,b,radius);
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_1400A63E0(void);
        extern void sub_1400A77C0(float,float,float,float,float);
        int result=sub_1400A63E0();
        sub_1400A77C0(x,y,a,b,radius);
#else
        int result=render_copy_diagnostics();
        render_capsule(x,y,a,b,radius);
#endif
#ifdef NC_NATIVE
        ((void (*)(float,float,float,float,float))NC_ADDR(0x1400A7A40))(x,y,a,b,radius);
#elif defined(NC_CLIENT_WRAPPERS)
        extern void sub_1400A7A40(float,float,float,float,float);
        sub_1400A7A40(x,y,a,b,radius);
#else
        render_capsule_outline(x,y,a,b,radius);
#endif
        nc_line("return %d",result);
        for (int i=0; i<16; ++i) {
            SR_GLOBAL(int,0x18399DF38ULL+100*i)=i%3;
            SR_GLOBAL(float,0x18399DF3CULL+100*i)=nc_float_plain(.1f,1);
            SR_GLOBAL(float,0x18399DF40ULL+100*i)=nc_float_plain(.01f,.1f);
            if (i<15) {
                SR_GLOBAL(int,0x18399DF44ULL+100*i)=i/2;
                for (int j=0;j<6;j++)
                    SR_GLOBAL(float,0x18399DF48ULL+100*i+4*j)=nc_float_plain(-.25f,.25f);
            }
            for (int j=0;j<9;j++) {
                uintptr_t matrix=i ? 0x18430A5D0ULL+84*(i-1) : 0x18430A558ULL;
                SR_GLOBAL(float,matrix+4*j)=nc_float_plain(-1,1);
            }
        }
        for (int i=0;i<6;i++)
            SR_GLOBAL(int,0x1832A5064ULL+8*i)=step%2 ? 100 : 10*i;
        SR_GLOBAL(float,0x18329E3A0ULL)=nc_float_plain(-2,2);
#ifdef NC_NATIVE
        ((void (*)(int,float,float))NC_ADDR(0x1400A7C70))(0,x,y);
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_1400A7C70(int,float,float);
        sub_1400A7C70(0,x,y);
#else
        render_health(0,x,y);
#endif
    }
    return 0;
}
