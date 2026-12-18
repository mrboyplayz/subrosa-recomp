// NC_WRAPPERS: 140085AA0
#include "menu_capture.h"
#include "hud_prompts.h"
#include "frame.h"
#define U(a) SR_GLOBAL(unsigned, a##ULL)
#ifndef NC_NATIVE
char *off_1402B29C0[2];
#endif
int main(void)
{
    capture_menu();
#ifdef NC_NATIVE
    nc_redirect(0x140158AB0,sprintf);
#else
    memcpy(off_1402B29C0,&U(0x1402B29C0),sizeof off_1402B29C0);
#endif
    for (int n=0;n<nc_cases(1000);++n) {
        local_player=n%31 ? 0 : -1;
        U(0x18329CC24)=n%17==0;
        U(0x151620CFC)=n%23 ? 0 : -1;
        U(0x1832A4E00)=n&1;
        U(0x1832A4E04)=1;
        U(0x1832A4DD8)=n%13!=0;
        U(0x1832A4DDC)=0;
        U(0x182BBB194)=n%18;
        (&U(0x182BBB194))[1760]=n%18+1;
        for (int i=0;i<20;++i)
            (&U(0x182A7E190))[1268*i]=(n+i/2)%3==0;
        U(0x151622338)=(n/9%4)*256;
        U(0x15162235C)=n%4==1 ? 1000 : 0;
        SR_GLOBAL(float,0x18329E56CULL)=n&4 ? .4f : .8f;
#ifdef NC_NATIVE
        ((void (*)(void))NC_ADDR(0x140085AA0))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_140085AA0(void);
        sub_140085AA0();
#else
        hud_context_help();
#endif
    }
    return 0;
}
