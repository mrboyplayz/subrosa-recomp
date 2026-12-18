// NC_WRAPPERS: 140084EB0 140089430 14008A110 14008B050
#include "menu_capture.h"
#include "scoreboard.h"
#include "frame.h"
#define U(a) SR_GLOBAL(unsigned,a##ULL)
#define P(a,i) SR_GLOBAL(unsigned,a##ULL+14388LL*(i))
static void icon(int atlas,int entry,float x,float y,float w,float h,int flags,float r,float g,float b,float a)
{
    nc_line("icon %d %d",atlas,entry);
    record_rect(x,y,w,h,flags,r,g,b,a);
}
static void mute(unsigned p) { nc_line("mute %u",p); }
#ifdef NC_NATIVE
#define CALL(a,f) ((void (*)(void))NC_ADDR(0x##a))()
#else
char *off_1402B2890[17], *off_1402B2920[8];
void sub_140117820(unsigned p) { mute(p); }
#ifdef NC_CLIENT_WRAPPERS
extern int64_t sub_140084EB0(void),sub_14008A110(void),sub_14008B050(void);
extern void sub_140089430(void);
#define CALL(a,f) sub_##a()
#else
#define CALL(a,f) f()
#endif
#endif

int main(void)
{
    capture_menu();
    REPLACE(0x14006D300,renderer_draw_atlas_sprite,icon);
#ifdef NC_NATIVE
    nc_redirect(0x140158AB0,sprintf);
    nc_redirect(0x140117820,mute);
#else
    memcpy(off_1402B2890,&U(0x1402B2890),sizeof off_1402B2890);
    memcpy(off_1402B2920,&U(0x1402B2920),sizeof off_1402B2920);
#endif
    for (int n=0;n<nc_cases(1000);++n) {
        game_type=n%5 ? 3 : 1;
        game_state=(n/4)%4;
        local_player=n%9;
        renderer_current_font=0;
        U(0x183EBFCB0)=n%3!=0;
        U(0x183EBFCC4)=(n/16)%2 ? 5 : n/3%8;
        U(0x183F7A320)=n/16%4;
        U(0x183F7C750)=n%7!=0;
        U(0x192E8F450)=n%8==0;
        SR_GLOBAL(float,0x183F7C6C0ULL)=n%4==0?752:9+248*(n/3%4);
        SR_GLOBAL(float,0x183F7C6C4ULL)=128+24*(n/5%4);
        for (int i=0;i<3;++i) {
            (&U(0x192E8F444))[i]=33+i;
            (&U(0x183F7AE14))[i]=(n+i)%3*(n%5);
            (&U(0x183EBFDB0))[5873*i]=n+i-60;
            (&U(0x19021F0CC))[6*i]=(n*71+i*519)%4000;
            (&U(0x19021F0D0))[6*i]=n%5 ? 176 : 0;
            for (int j=0;j<3;++j) (&U(0x183F7A324))[9*i+j]=3*i+j;
        }
        for (int i=0;i<55;++i) {
            P(0x151620C60,i)=i<n%55;
            P(0x151623978,i)=i%17==9;
            P(0x151620CE4,i)=((int[]){0,1,2,3,7,17})[i%6];
            P(0x151620CAC,i)=i*37-n;
            P(0x151620CEC,i)=i%8;
            P(0x151620CA8,i)=i&1;
            P(0x151620CA4,i)=i&2;
            P(0x151620C90,i)=100023*i;
            (&U(0x183F7AEF4))[i]=i%3==2;
            sprintf((char *)&P(0x151620C64,i),"user%d",i);
        }
        nc_line("board %d",n);
        switch(n%4) {
        case 0: CALL(140084EB0,scoreboard_eliminator); break;
        case 1: CALL(140089430,scoreboard_standings); break;
        case 2: CALL(14008A110,scoreboard_stocks); break;
        case 3: CALL(14008B050,scoreboard_totals); break;
        }
        unsigned hash=0;
        for (int i=0;i<55;++i) hash=hash*33+P(0x151620CC4,i)+(&U(0x183F7AEF4))[i];
        nc_line("end %d %u %u %x",renderer_current_font,U(0x192E8EC40),U(0x192E8F450),hash);
    }
    return 0;
}
