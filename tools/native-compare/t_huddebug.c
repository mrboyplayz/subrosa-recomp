// NC_WRAPPERS: 1400808E0
#include "menu_capture.h"
#include "frame.h"
#include "hud_debug.h"

#define U(a) SR_GLOBAL(unsigned, a##ULL)
int main(void)
{
    capture_menu();
#ifdef NC_NATIVE
    nc_redirect(0x140158AB0, sprintf);
#endif
    for (int n=0; n<nc_cases(1000); ++n) {
        U(0x16B165F64)=n%7;
        game_connected=(n/7)%2;
        local_player=n-1;
        frame_duration_average=n*.123f;
        SR_GLOBAL(float,0x16B27E090ULL)=n*.435f;
        U(0x16B27EDC4)=n%10;
        U(0x16B097E04)=64+n%6;
        U(0x16B097E00)=70+n%3;
        for (int i=0;i<10;++i) {
            unsigned *v=&U(0x16B27EDC8)+35*i;
            v[0]=i%3;
            v[1]=n+i;
            *(float *)(v+2)=i*.751f-n;
            sprintf((char *)(v+3),"var%d",i);
            unsigned *row=&U(0x16B160740)+22*(i+64);
            sprintf((char *)row,"row%d",i);
            row[20]=n+i;
            row[21]=n-i;
        }
        for (int i=0;i<256;++i) {
            (&U(0x151620C60))[3597*i]=(i+n)%15==0;
            (&U(0x151623978))[3597*i]=(i+n/2)%4==0;
            sprintf((char *)(&U(0x151620C64)+3597*i),"user%d",i);
        }
#ifdef NC_NATIVE
        ((void (*)(void))NC_ADDR(0x1400808E0))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_1400808E0(void);
        sub_1400808E0();
#else
        hud_debug();
#endif
        nc_line("end %d %u",renderer_current_font,U(0x16B27E19C));
    }
    return 0;
}
