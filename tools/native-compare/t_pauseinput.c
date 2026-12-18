// NC_WRAPPERS: 14009FE00
#include "pause_input.h"
#include "controller_poll.h"
#include "menu_screens.h"
#include "menu_capture.h"
#include "menu_launch.h"
#include "menu.h"
#include "frame.h"
#define U(a) SR_GLOBAL(unsigned, a##ULL)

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
    if (step%7==1) *field=value;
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
static void poll(void) { nc_line("poll"); }
static void vehicle(int p) { nc_line("vehicle %d",p); }
void sub_140118B70(int p) { nc_line("input %d",p); }
void sub_1400A3770(int p) { nc_line("player %d",p); }
void sub_1400A21B0(int p) { nc_line("walk %d",p); }
int64_t sub_1400A1D20(int p) { nc_line("seat %d",p); return 0; }
void sub_140095FC0(void) { nc_line("exit"); }
int64_t sub_140105180(int p) { nc_line("observer %d",p); return 0; }
int64_t sub_1400A3970(void) { nc_line("replay"); return 0; }
int64_t sub_1401988C0(unsigned id) { return 0; }
void sub_140198820(void) {}
int64_t sub_140198A10(int64_t id) { return 0; }
void sub_140198C10(int64_t id) { nc_line("invite %lld",(long long)id); }
void sub_1400A1640(int p,unsigned id) { nc_line("phone %d %u",p,id); }
static unsigned hash(unsigned *p,int n)
{
    unsigned h=0;
    while (n--) h=h*33+*p++;
    return h;
}
int main(void)
{
#ifdef NC_NATIVE
    nc_bind_import("SDL2.dll","SDL_SetRelativeMouseMode",SDL_SetRelativeMouseMode);
    nc_bind_import("SDL2.dll","SDL_GetRelativeMouseState",SDL_GetRelativeMouseState);
#endif
    nc_map_image();
    REPLACE(0x14006F1F0,menu_button,button);
    REPLACE(0x14006F5A0,menu_selectable,option);
    REPLACE(0x14003A0F0,controller_poll,poll);
    REPLACE(0x1400A0EB0,controller_vehicle_input,vehicle);
    REPLACE(0x1400FE760,menu_mute_list,poll);
#ifdef NC_NATIVE
    nc_redirect(0x140070060,sr_DrawMenuTextBox);
    nc_redirect(0x140158AB0,sprintf);
#define HOOK(a) nc_redirect(0x##a,sub_##a)
    HOOK(140118B70); HOOK(1400A3770); HOOK(1400A21B0); HOOK(1400A1D20);
    HOOK(140095FC0); HOOK(140105180); HOOK(1400A3970); HOOK(140198C10);
    HOOK(1400A1640);
#endif
    for (step=0;step<nc_cases(1000);++step) {
        nc_line("step %u",step);
        index_in_menu=0;
        local_player=0;
        U(0x151620C94)=1;
        U(0x183EBFAA4)=step%37==0?3:1;
        U(0x183EBFAA8)=step%3==1;
        U(0x183EBFCBC)=step/3%3;
        U(0x18329CC24)=step%11==0;
        U(0x18329CC34)=-1;
        U(0x1829F8FDC)=3;
        U(0x1829F8FE8)=1;
        strcpy((char *)&U(0x1829F8FEC),"friend");
        U(0x1A8E3C9E0)=step%2?0:-1;
        U(0x1A8E379E0)=1;
        U(0x1A8E379E8)=131;
        U(0x1A8E37A2C)=1234567;
        strcpy((char *)&U(0x1A8E379EC),"guest");
        game_type=step%8;
        U(0x151620CFC)=step%5==0?-1:0;
        U(0x18329E344)=1;
        U(0x18329E330)=step%4==1?-1:0;
        U(0x18329E334)=step%3;
        U(0x151620DD0)=step%2?step:-1;
        U(0x151620DC4)=step%20;
        U(0x151622774)=123;
        U(0x1B0032404)=1020;
        U(0x1B0032400)=(1020+step%40)&1023;
        for (int i=0;i<40;++i) {
            unsigned *e=&U(0x1B0032408)+5*((1020+i)&1023);
            e[0]=(i+step)%3;
            e[1]=((int[]){41,43,23,40,6,16,53,75,87})[i%9];
            e[2]=step;
            e[3]=i;
            e[4]=i%5==1;
        }
        int p=step%17?0:-1;
#ifdef NC_NATIVE
        ((void (*)(int))NC_ADDR(0x14009FE00))(p);
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t gameplay_mouse_camera_state_candidate(int,int64_t,double);
        gameplay_mouse_camera_state_candidate(p,0,0);
#else
        pause_input(p,0);
#endif
        nc_line("end %d %d %d %d %x %x %x %x %x %x",U(0x183EBFAA4),U(0x183EBFAA8),
          U(0x183EBFCBC),U(0x151622774),hash(&U(0x18329CC24),170),hash(&U(0x183F7C620),79),
          hash(&U(0x183F7C760),210),hash(&U(0x151620C60),1800),U(0x183F79DF0),U(0x183E93544));
    }
    return 0;
}
