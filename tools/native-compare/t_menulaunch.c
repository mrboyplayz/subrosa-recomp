// NC_WRAPPERS: 1400FE1B0 1400FCFF0
#include "menu_capture.h"
#include "menu_launch.h"
#include "menu.h"
#include "frame.h"
#define U(a) SR_GLOBAL(unsigned, a##ULL)

int sr_debug_autostart(const char *what) { return 0; }
int sr_debug_autostart_mode(void) { return 0; }
void sr_debug_stage(const char *stage) { (void)stage; }

static unsigned step, index_in_menu;
static unsigned button(const unsigned char *s)
{
    nc_line("button %s %u",s,menu_layout->next_shortcut);
    nc_floats("position",&menu_layout->x,4);
    menu_layout->next_shortcut=0;
    menu_layout->y+=menu_layout->height+4;
    return index_in_menu++==step%10;
}
static unsigned option(const unsigned char *s,int *field,unsigned value)
{
    nc_line("option %s %u %d",s,value,*field);
    nc_floats("position",&menu_layout->x,4);
    menu_layout->x+=menu_layout->width+4;
    menu_layout->row_height=menu_layout->height+4;
    return 0;
}
int64_t sr_DrawMenuTextBox(unsigned char *name,int64_t p,unsigned lo,unsigned hi)
{
    nc_line("box %s %lld %u %u",name,(long long)(p-(intptr_t)dword_140404A6C),lo,hi);
    nc_floats("position",&menu_layout->x,4);
    return 0;
}
int64_t sub_140070200(unsigned char *label,int64_t p,unsigned size)
{
    nc_line("edit %s %s %u",label,(char *)p,size);
    return 0;
}
int SDL_SetRelativeMouseMode(int mode) { nc_line("relative %d",mode); return 0; }
unsigned SDL_GetRelativeMouseState(int *x,int *y) { *x=19; *y=-9; return step/10; }
unsigned SDL_GetTicks(void) { return 171; }
int sub_140199037(char *host,int size) { strcpy(host,"test"); return step%30==2 ? -1 : 0; }
void *sub_140199031(char *name)
{
    static unsigned ip[]={0x0101a8c0,0x4500000a};
    static void *addresses[]={ip,ip+1,NULL};
    static void *host[]={NULL,NULL,NULL,addresses};
    return step%30==12 ? NULL : host;
}
static unsigned swap(unsigned n) { return __builtin_bswap32(n); }
int64_t sub_140095B00(void)
{
    nc_line("start %d %d %s %u %u %u %u %u %u %u %u",game_type,game_connected,(char *)&U(0x1AD04ADD4),
            U(0x1AD04B1F4),U(0x151E4614C),U(0x183EBFCE0),U(0x183EBFCDC),U(0x183EBFD30),
            U(0x183F7C750),U(0x183F7C754),U(0x183F7C758));
    nc_floats("mouse",(float *)&U(0x183F7C6C0),4);
    return 17;
}
int main(void)
{
#ifdef NC_NATIVE
    nc_bind_import("SDL2.dll","SDL_SetRelativeMouseMode",SDL_SetRelativeMouseMode);
    nc_bind_import("SDL2.dll","SDL_GetRelativeMouseState",SDL_GetRelativeMouseState);
    nc_bind_import("SDL2.dll","SDL_GetTicks",SDL_GetTicks);
    nc_bind_import("WSOCK32.dll","#57",sub_140199037);
    nc_bind_import("WSOCK32.dll","#52",sub_140199031);
    nc_bind_import("WSOCK32.dll","#14",swap);
#endif
    nc_map_image();
    REPLACE(0x14006F1F0,menu_button,button);
    REPLACE(0x14006F5A0,menu_selectable,option);
#ifdef NC_NATIVE
    nc_redirect(0x140070060,sr_DrawMenuTextBox);
    nc_redirect(0x140070200,sub_140070200);
    nc_redirect(0x140095B00,sub_140095B00);
    nc_redirect(0x1401FCD30,memset);
#endif
    strcpy((char *)&U(0x151E45B4C),"test session");
    for (step=0; step<nc_cases(100); step++) {
        index_in_menu=0;
        U(0x151E461AC)=step%9;
        U(0x151E461A8)=5;
        U(0x151E461B0)=step+3;
        U(0x18539D3F8)=5555;
        U(0x183EBFAA4)=9;
#ifdef NC_NATIVE
        ((void (*)(void))NC_ADDR(0x1400FE1B0))();
        int result=((int (*)(void))NC_ADDR(0x1400FCFF0))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern void sub_1400FE1B0(void);
        extern int64_t sub_1400FCFF0(void);
        sub_1400FE1B0();
        int result=sub_1400FCFF0();
#else
        menu_main(NULL,NULL,NULL);
        int result=menu_host(NULL,NULL);
#endif
        nc_line("page %u %u %u %u %u %u %u %d",U(0x183EBFAA4),U(0x183EBFAA8),U(0x16B15FF24),
                U(0x16B0A7EE4),U(0x16B097EE0),U(0x16B097EE4),U(0x16B097EE8),result);
    }
    return 0;
}
