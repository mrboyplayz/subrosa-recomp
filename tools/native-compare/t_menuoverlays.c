// NC_WRAPPERS: 1400814D0 140081B60 140088C00 14008BE70
#include "menu_capture.h"
#include "menu_screens.h"
#include <immintrin.h>

static void icon(int atlas, int entry, float x, float y, float w, float h, int flags,
                 float r, float g, float b, float a)
{
    nc_line("icon %d %d",atlas,entry);
    record_rect(x,y,w,h,flags,r,g,b,a);
}

static void flush(void)
{
    unsigned hash = 0;
    for (int i = 0; i < renderer_batch->vertex_count * 9; ++i) {
        unsigned value;
        memcpy(&value,&renderer_batch->vertex_data[i],4);
        hash = hash*33 + value;
    }
    nc_line("batch %d %d %d %x",renderer_batch->primitive,renderer_batch->vertex_count,
            renderer_batch->floats_per_vertex,hash);
    nc_floats("color",renderer_batch->color,4);
}
#ifdef NC_NATIVE
#define CARD ((void (*)(int,int))NC_ADDR(0x1400814D0))
#define WAVE ((void (*)(int))NC_ADDR(0x140081B60))
#define WATCH ((void (*)(void))NC_ADDR(0x140088C00))
#define LINES ((float (*)(const char *,float,float,float))NC_ADDR(0x14008BE70))
#else
char *off_1402B2890[17];
#ifdef NC_CLIENT_WRAPPERS
extern int64_t sub_1400814D0(int,int);
extern void sub_140081B60(int);
extern void sub_140088C00(void);
extern __m128 sub_14008BE70(int64_t,double,double,double);
#define CARD sub_1400814D0
#define WAVE sub_140081B60
#define WATCH sub_140088C00
static float LINES(const char *s, float x, float y, float size)
{
    double a=0,b=0,c=0;
    memcpy(&a,&x,4);
    memcpy(&b,&y,4);
    memcpy(&c,&size,4);
    return _mm_cvtss_f32(sub_14008BE70((int64_t)s,a,b,c));
}
#else
#define CARD menu_player_card
#define WAVE menu_waveform
#define WATCH menu_spectator
#define LINES menu_multiline
#endif
#endif
#define U(a) SR_GLOBAL(unsigned, a##ULL)
int main(void)
{
    capture_menu();
    REPLACE(0x14006D300,renderer_draw_atlas_sprite,icon);
    REPLACE(0x14006E0D0,renderer_batch_flush,flush);
#ifdef NC_NATIVE
    nc_redirect(0x140158AB0,sprintf);
#else
    memcpy(off_1402B2890,&U(0x1402B2890),sizeof off_1402B2890);
#endif
    for (int i=0; i<3; i++)
        (&U(0x192E8F444))[i]=16+i;
    strcpy((char *)&U(0x151620C64),"Sam");
    U(0x151620C60)=1;
    for (int n=0; n<nc_cases(1000); ++n) {
        U(0x151620CE4)=n%10-1;
        U(0x151620C90)=n*1234567u;
        U(0x151620CB0)=n*17;
        U(0x151620CB4)=n*19;
        U(0x151620CB8)=n*21;
        U(0x183F79DE4)=n%2-1;
        U(0x18329E310)=n%3 ? 0 : -1;
        U(0x151620CFC)=n%5 ? -1 : 0;
        U(0x151620CA4)=n&1;
        U(0x183F7AEF4)=n&2;
        CARD(n%11 ? 0 : -1,n%9-1);
        WATCH();
        U(0x183EBFAA4)=n&1 ? 3 : 0;
        U(0x187BDE860)=n&2;
        for (int i=0; i<240; ++i)
            (&U(0x189BFFC60))[4*i]=(n+i)*739;
        WAVE(0);
        const char *samples[]={"","abc","abc\ndef\n","\n\nabc","a\nbc\ndef\nghij"};
        float height=LINES(samples[n%5],10,15,n*.03125f);
        nc_floats("height",&height,1);
    }
    return 0;
}
