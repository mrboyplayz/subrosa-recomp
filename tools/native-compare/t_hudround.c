// NC_WRAPPERS: 140082420
#include "menu_capture.h"
#include "frame.h"
#include "hud_round.h"
#include "scoreboard.h"
#define U(a) SR_GLOBAL(int,a##ULL)
#ifndef NC_NATIVE
char *off_1402B2890[17];
#endif
static void stocks(void) { nc_line("stocks"); }
static void totals(void) { nc_line("totals"); }
static void roles(void) { nc_line("roles"); }
static void formatted(const char *s,float x,float y,float size,int flags,float r,float g,float b,float a,...)
{
    nc_line("text %s %d %d",s,flags,renderer_current_font);
    nc_floats("style",(float[]){x,y,size,r,g,b,a},7);
    if (flags&64) return;
    va_list ap;
    va_start(ap,a);
#ifndef NC_NATIVE
    const uint64_t *args=va_arg(ap,const uint64_t *);
#endif
    for (;*s;s++) {
        if (*s!='/' || !s[1]) continue;
        ++s;
#ifdef NC_NATIVE
        uint64_t v=va_arg(ap,uint64_t);
#else
        uint64_t v=*args++;
#endif
        if (*s=='s') nc_line("string %s",(char *)v);
        else nc_line("arg %d",(int)v);
    }
    va_end(ap);
}
int main(void)
{
    capture_menu();
    REPLACE(0x14006D930,text_draw,formatted);
    REPLACE(0x140084EB0,scoreboard_eliminator,roles);
    REPLACE(0x14008A110,scoreboard_stocks,stocks);
    REPLACE(0x14008B050,scoreboard_totals,totals);
#ifdef NC_NATIVE
    nc_redirect(0x140158AB0,sprintf);
#else
    memcpy(off_1402B2890,&U(0x1402B2890),sizeof off_1402B2890);
#endif
    strcpy((char *)&U(0x151620C64),"Local");
    strcpy((char *)&U(0x182A7E1B0),"disk");
    strcpy((char *)&U(0x175FF3468),"Avenue");
    strcpy((char *)&U(0x1B4657DC8),"Drop");
    U(0x183F7A604)=12;
    for (int n=0;n<nc_cases(1000);++n) {
        nc_line("step %d",n);
        local_player=n%83?0:-1;
        game_type=2+n%6;
        game_state=n/6%4;
        game_state_time=n%650;
        game_day_time=n*4231;
        renderer_current_font=0;
        U(0x183F79DF0)=n%5!=0;
        U(0x183F79F84)=n%7?91*n:0;
        U(0x183EBFCD4)=n*41;
        U(0x183F7C34C)=n/7%3;
        U(0x151620DC4)=n/5%3;
        U(0x151620CE4)=n/11%3;
        U(0x151620CFC)=n%7?0:-1;
        U(0x151620CBC)=n%9;
        U(0x151620CF8)=n;
        U(0x18329E344)=n%2;
        for (int t=0;t<3;++t) {
            int *m=&U(0x183EBFF44)+5873*t;
            m[-18]=n%13!=0;
            m[-15]=n/6%10;
            m[-11]=1;
            m[-10]=2;
            m[-2]=n*57;
            m[0]=n/17%2?-1:0;
            m[1]=91;
        }
        for (int i=1;i<8;++i) {
            int *m=&U(0x192E8F660)+38*i;
            m[0]=i%7;
            m[2]=n+i;
            m[3]=23;
            m[4]=n/8%2?-1:0;
            sprintf((char *)(m+6),"note%d",i%7);
        }
#ifdef NC_NATIVE
        ((void (*)(void))NC_ADDR(0x140082420))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_140082420(void);
        sub_140082420();
#else
        hud_round();
#endif
        nc_line("font %d",renderer_current_font);
    }
    return 0;
}
