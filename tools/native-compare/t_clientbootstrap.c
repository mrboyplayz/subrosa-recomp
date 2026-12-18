// NC_WRAPPERS: 1400FB0A0
#include "menu_capture.h"
#include "client_bootstrap.h"
#include "menu.h"
#include "math3d.h"
#include "frame.h"
#define U(a) SR_GLOBAL(unsigned, a##ULL)
static int step;
static void clear(unsigned flags) { nc_line("clear %x",flags); }
static void color(float a,float b,float c,float d) { nc_floats("color",(float[]){a,b,c,d},4); }
void SDL_GetVersion(void *p) { memset(p,0,3); }
unsigned SDL_GetTicks(void) { return 100+step; }
int64_t sub_140237448(int64_t *p) { return 100; }
int64_t sub_140198EF3(void) { nc_line("swap"); return 0; }
void sub_140139E90(void) { nc_floats("layout",&menu_layout->width,4); }
void sub_14013CDF0(void) { nc_floats("preview",(float *)&U(0x175FD13A0),18); }
int64_t sr_ConnectMasterServer(void) { return step&1; }
void sub_1400E5F10(void) { nc_line("server %x %u",U(0x18329C1E0),U(0x18329C1E4)); }
int64_t sub_140198AF0(char *s) { strcpy(s,"sample"); return step%3; }
int64_t sub_140198A50(void *p) { return 1; }
int64_t sub_1401988C0(unsigned mode) { return step%4; }
void sub_140198820(void *id,void *name,unsigned i,unsigned mode)
{
    nc_line("friend %lld %lld %u %u",(long long)((uintptr_t)id-(uintptr_t)dword_140404A6C),
            (long long)((uintptr_t)name-(uintptr_t)dword_140404A6C),i,mode);
}
int64_t crt_chdir(char *s) { nc_line("dir %s",s); return 0; }
int64_t sub_14008EAD0(int n) { nc_line("network %d",n); return 0; }
void sr_ClientMain(void)
{
    nc_line("main %d %d %u %u %u %s %s",game_type,game_connected,U(0x16B165F44),U(0x183EBFCE0),
            U(0x1AD04B1F4),(char *)&U(0x1AD04ADD4),(char *)&U(0x151E4594C));
}
int64_t closesocket_sr(int64_t fd) { nc_line("close %d",(int)fd); return 0; }
void sub_1401E0F20(void *p) { nc_line("release %d",(int)(uintptr_t)p); }
void sub_1401E2C30(void *p) { nc_line("free %d",(int)(uintptr_t)p); }
static unsigned ip(char *s) { return 0xe348e242; }
static unsigned swap32(unsigned n) { return __builtin_bswap32(n); }
static void rotate(float *matrix,float *axis,float angle) { nc_floats("angle",&angle,1); }
int main(void)
{
#ifdef NC_NATIVE
    nc_bind_import("SDL2.dll","SDL_GetVersion",SDL_GetVersion);
    nc_bind_import("SDL2.dll","SDL_GL_SwapWindow",sub_140198EF3);
    nc_bind_import("SDL2.dll","SDL_GetTicks",SDL_GetTicks);
    nc_bind_import("WSOCK32.dll","#10",ip);
    nc_bind_import("WSOCK32.dll","#14",swap32);
    nc_bind_import("WSOCK32.dll","#3",closesocket_sr);
#endif
    capture_menu();
    REPLACE(0x14007B2A0,math_mat3_rotate_rows,rotate);
#ifdef NC_NATIVE
#define STUB(a) nc_redirect(0x##a,sub_##a)
    STUB(140237448);
    STUB(140139E90);
    STUB(14013CDF0);
    STUB(1400E5F10);
    STUB(140198AF0);
    STUB(140198A50);
    STUB(1401988C0);
    STUB(140198820);
    STUB(14008EAD0);
    STUB(1401E0F20);
    STUB(1401E2C30);
    nc_redirect(0x140096440,sr_ClientMain);
    nc_redirect(0x1400A3F30,sr_ConnectMasterServer);
    nc_redirect(0x14024C22C,crt_chdir);
    nc_redirect(0x140158AB0,sprintf);
    nc_redirect(0x14023B1DC,srand);
#endif
    SR_GLOBAL(void *,0x144980D30ULL)=color;
    SR_GLOBAL(void *,0x144980D28ULL)=clear;
    strcpy((char *)&U(0x182A7D340),"first");
    strcpy((char *)&U(0x182A7D140),"second");
    strcpy((char *)&U(0x151E45B4C),"session");
    for (step=0; step<nc_cases(100); ++step) {
        U(0x18329C1E0)=0;
        U(0x18539D3C8)=step;
#ifdef NC_NATIVE
        ((void (*)(void))NC_ADDR(0x1400FB0A0))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_1400FB0A0(void);
        sub_1400FB0A0();
#else
        client_bootstrap();
#endif
    }
    return 0;
}
