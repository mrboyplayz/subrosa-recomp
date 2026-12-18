// NC_WRAPPERS: 140087810 140088130
#include "menu_capture.h"
#include "frame.h"
#include "hud_inventory.h"
#include "renderer_shapes.h"
#define U(a) SR_GLOBAL(int,a##ULL)
static void icon(int atlas,int entry,float x,float y,float w,float h,int flags,float r,float g,float b,float a)
{
    nc_line("icon %d %d",atlas,entry);
    record_rect(x,y,w,h,flags,r,g,b,a);
}
static void circle(float x,float y,float z,float r,float g,float b,float a)
{ nc_floats("circle",(float[]){x,y,z,r,g,b,a},7); }
static void marker(float x,float y,float z,float r,float g,float b,float a,float angle)
{ nc_floats("marker",(float[]){x,y,z,r,g,b,a,angle},8); }
static void ortho(int x,int y,int w,int h,float a,float b,float c)
{ nc_line("ortho %d %d %d %d",x,y,w,h); nc_floats("shape",(float[]){a,b,c},3); }
static void view(const float *e,const float *r) { nc_floats("eye",e,3); nc_floats("rotation",r,9); }
static void width(float f) { nc_floats("width",&f,1); }
#ifndef NC_NATIVE
char *off_1402B2890[17];
#endif
int main(void)
{
    capture_menu();
    REPLACE(0x14006D300,renderer_draw_atlas_sprite,icon);
    REPLACE(0x140081DA0,renderer_draw_circle_outline,circle);
    REPLACE(0x1400891B0,renderer_draw_spiked_circle,marker);
    REPLACE(0x14007A2C0,camera_begin_orthographic,ortho);
    REPLACE(0x14007BE20,camera_set_view,view);
    SR_GLOBAL(void *,0x144980D68ULL)=disable;
    SR_GLOBAL(void *,0x144980CD0ULL)=width;
#ifndef NC_NATIVE
    memcpy(off_1402B2890,&U(0x1402B2890),sizeof off_1402B2890);
#endif
    for (int n=0;n<nc_cases(1000);++n) {
        nc_line("case %d",n);
        for (int i=0;i<40;++i) {
            (&U(0x18399EB70))[i]=i%7?i:-1;
            renderer_atlases[0].entries[i].width=63+i;
            renderer_atlases[0].entries[i].height=48+i;
            (&U(0x182A7E1A4))[1268*i]=i%2;
        }
        U(0x1832A4DD8)=n%3;
        U(0x182BBB194)=n%2?25:33;
        U(0x182BBB3FC)=n%2;
        U(0x1832A50E8)=n%3;
        U(0x1832A50F0)=n%101;
        U(0x1832A50F4)=n%2;
        U(0x1832A50F8)=n%5;
        U(0x151620DB0)=3+n%5;
        for (int i=0;i<7;++i) {
            int *slot=&U(0x151622334)+9*i;
            slot[0]=(n+i/2)%3;
            slot[1]=(n+i)%40 + 256*((n/5)%5-1);
            slot[2]=(n+i+1)%40 + 256*(n%3);
            SR_GLOBAL(char,0x183F7C97CULL+i)=(i+n)%2;
        }
        local_player=n%7?0:-1;
        game_type=2+n%4;
        U(0x183F79DF0)=(n/3)%2;
        U(0x183F7CB60)=(n/5)%2;
        U(0x151620CE4)=n%3;
        U(0x151620C60)=1;
        U(0x1B4657DB8)=2;
        U(0x1760C55F4)=1;
        U(0x1760C5638)=n%2?1:6;
        U(0x175FF3464)=1;
        strcpy((char *)&U(0x175FF3468),"Street");
        U(0x175FF3494)=n%3;
        U(0x175FD146C)=320;
        U(0x175FD1464)=312;
        SR_GLOBAL(float,0x18399EB64ULL)=n*.124f;
        SR_GLOBAL(float,0x18399EB6CULL)=n*.42f;
        SR_GLOBAL(float,0x18329E3A0ULL)=n*.312f;
        int h=n%3?0:-1;
#ifdef NC_NATIVE
        ((void (*)(int,int))NC_ADDR(0x140087810))(0,0);
        ((void (*)(int))NC_ADDR(0x140088130))(h);
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_140087810(int,int);
        extern double sub_140088130(int);
        sub_140087810(0,0);
        sub_140088130(h);
#else
        hud_inventory(0,0);
        hud_map(h);
#endif
        nc_line("end %d %d",renderer_current_font,U(0x183EBFDB4));
    }
    return 0;
}
