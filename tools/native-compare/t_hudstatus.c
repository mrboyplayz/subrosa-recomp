// NC_WRAPPERS: 140086000
#include "menu_capture.h"
#include "hud_status.h"
#include "hud_inventory.h"
#include "renderer_shapes.h"
#include "render_support.h"
#include "frame.h"

#define U(a) SR_GLOBAL(int,a##ULL)
#define F(a) SR_GLOBAL(float,a##ULL)
#ifndef NC_NATIVE
char *off_1402B2890[17];
#endif
static void inventory(int p,int h) { nc_line("inventory %d %d",p,h); }
static void map(int h) { nc_line("map %d",h); }
static void health(int h,float x,float y) { nc_line("health %d %.0f %.0f",h,x,y); }
static void gauge(float x,float y,float r,float a) { nc_floats("gauge",(float[]){x,y,r,a},4); }
static void flush(void)
{
    int n=renderer_batch->vertex_count;
    nc_line("batch %d %d",renderer_batch->primitive,n);
    for (int i=0;i<n;i+=n>15?35:1)
        nc_floats("point",renderer_batch->vertex_data+i*9,9);
}
int main(void)
{
    capture_menu();
    REPLACE(0x140087810,hud_inventory,inventory);
    REPLACE(0x140088130,hud_map,map);
    REPLACE(0x1400A7C70,render_health,health);
    REPLACE(0x140082110,renderer_draw_direction_circle,gauge);
    REPLACE(0x14006E0D0,renderer_batch_flush,flush);
#ifndef NC_NATIVE
    memcpy(off_1402B2890,&U(0x1402B2890),sizeof off_1402B2890);
#endif
    local_player=0;
    for (int n=0;n<nc_cases(1000);++n) {
        nc_line("case %d",n);
        game_type=3+n%2;
        game_state=n%21==1?3:2;
        U(0x151620CFC)=n%37?0:-1;
        U(0x18399EF70)=n;
        U(0x18399EF78)=n%240;
        strcpy((char *)&U(0x18399EF80),"hello");
        U(0x183F79DF0)=n%2;
        U(0x18329CC24)=n%3==0;
        U(0x1832A50E4)=n%255;
        U(0x18329CC38)=n%3==1;
        U(0x1832A4DD8)=n%7!=2;
        U(0x182BBB194)=((int[]){25,33,39,4})[(n/3)%4];
        U(0x182BBB3FC)=n%5;
        U(0x182BBB2E8)=n%2?n:0;
        U(0x18329E324)=n%118;
        U(0x18329E328)=n%178;
        U(0x18329E330)=n%3==0?-1:0;
        U(0x151620D94)=n%4;
        U(0x183E93544)=n%3;
        U(0x151620DC4)=n%27;
        U(0x151620DB8)=2+n%2;
        F(0x151620D1C)=n*.001f;
        F(0x151620D00)=n*.003f;
        F(0x151620D08)=-n*.001f;
        F(0x151620D0C)=n*.006f;
        F(0x15F2D928C)=n*.003f;
        U(0x15F2DCB30)=91*n;
        U(0x151622334)=n%9!=0;
        U(0x151622338)=((int[]){28,39,2,3})[n%4];
        (&U(0x182A7E190))[1268*2]=1;
        F(0x183F7C574)=1+n*.01f;
        U(0x151620D80)=n%7==1?16:0;
#ifdef NC_NATIVE
        ((void (*)(int))NC_ADDR(0x140086000))(0);
#elif defined(NC_CLIENT_WRAPPERS)
        extern void ui_draw_hud_menu_prompt_candidate(int);
        ui_draw_hud_menu_prompt_candidate(0);
#else
        hud_status(0);
#endif
    }
    return 0;
}
