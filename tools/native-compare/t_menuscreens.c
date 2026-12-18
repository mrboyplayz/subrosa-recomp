// NC_WRAPPERS: 140119220 14011A330 140118B70 140119F70 14011ACC0 14006BDC0 1400FCB50 1400FCC30 1400FCC90 1400FDD80 1400FE5D0 1400FE760 1400FE870 140119050 1400CFC80 1400FB870 14011AA20 14011AB60 140084950 140088F80
#include "menu_capture.h"
#include "menu_screens.h"
#include "menu.h"

static int step;
static void price(const unsigned char *s,float x,float y,float size,unsigned flags)
{
    nc_line("price %s %u",s,flags);
    nc_floats("at",(float[]){x,y,size},3);
}
static unsigned option(const unsigned char *label, int *p, unsigned value)
{
    nc_line("disabled %u",menu_layout->next_disabled);
    menu_layout->next_disabled=0;
    nc_line("option %s %lld %u",label,(long long)((uintptr_t)p-(uintptr_t)dword_140404A6C),value);
    nc_floats("position",&menu_layout->x,4);
    return 0;
}
static unsigned slider(const unsigned char *s, int *p, int low, int high, int increment)
{
    nc_line("slider %d %d %d",low,high,increment);
    return option(s,p,0);
}
#ifdef NC_NATIVE
#define ACTION(a,b,c) ((void (*)(int))NC_ADDR(a))(0)
#define ROW ((void (*)(int,unsigned,float,float,float,float,unsigned))NC_ADDR(0x1400CFC80))
#elif defined(NC_CLIENT_WRAPPERS)
#define ACTION(a,b,c) do { extern void b(int); b(0); } while(0)
extern void sub_1400CFC80(int,unsigned,float,float,float,float,unsigned);
#define ROW sub_1400CFC80
#else
#define ACTION(a,b,c) c(0)
#define ROW menu_server_row
#endif
static unsigned button(const unsigned char *s)
{
    nc_line("button %s %u", s, menu_layout->next_shortcut);
    nc_floats("position", &menu_layout->x, 4);
    return step&1;
}
int64_t sub_1400707C0(unsigned char *s, float w, float h, float item, unsigned height, unsigned mode,
                      unsigned *selection, int64_t data, unsigned stride, unsigned count)
{
    nc_line("list %s %u %u %u %u %u %lld %d",s,height,mode,*selection,stride,count,(long long)data,!!menu_layout->next_attachment);
    nc_floats("dimensions",(float[]){w,h,item},3);
    nc_floats("layout",&menu_layout->x,4);
    return step&2;
}
void sub_140117820(unsigned player) { nc_line("mute %u",player); }
#ifndef NC_NATIVE
int dword_1402B231C, dword_1402B23DC;
char (*off_1402B2810)[7];
#endif
#ifdef NC_NATIVE
#define CALL(a,b,c) ((void (*)(void))NC_ADDR(a))()
#elif defined(NC_CLIENT_WRAPPERS)
#define CALL(a,b,c) do { extern void b(void); b(); } while(0)
#else
#define CALL(a,b,c) c()
#endif
#define U(a) SR_GLOBAL(unsigned, a##ULL)
int main(void)
{
    capture_menu();
    REPLACE(0x1400764B0,menu_label_at,price);
    REPLACE(0x14006F5A0,menu_selectable,option);
    REPLACE(0x140071440,menu_slider,slider);
    REPLACE(0x14006F1F0,menu_button,button);
#ifdef NC_NATIVE
    nc_redirect(0x140158AB0, sprintf);
    nc_redirect(0x1400707C0,sub_1400707C0);
    nc_redirect(0x140117820,sub_140117820);
#else
    dword_1402B231C = U(0x1402B231C);
    dword_1402B23DC = U(0x1402B23DC);
    off_1402B2810 = (void *)SR_GLOBAL(uintptr_t,0x1402B2810ULL);
#endif
    strcpy((char *)&U(0x16B160340),"Offline");
    for (step=0; step<nc_cases(1000); ++step) {
        U(0x151620DC4)=step&1 ? 12 : 0;
        U(0x151620DC8)=step%3 ? 0 : -1;
        U(0x1760C5638)=step&1 ? 3 : 0;
        U(0x189F0EEA4)=step%5;
        U(0x189F0EF44)=step&1 ? -1 : 0;
        U(0x175EFB094)=step+123;
        strcpy((char *)&U(0x175EFB098),"selection");
        strcpy((char *)&U(0x175FBB3A0),"tower");
        for (int i=0; i<256; ++i)
            (&U(0x1A6F9E144))[i]=i<step%257 ? i+1 : 0;
        for (int i=0; i<23; ++i)
            (&U(0x16B0A7F00))[i]=step+17*i;
        strcpy((char *)&U(0x16B0A7F0C),"test");
        U(0x16B0A7F50)=step%9;
        U(0x16B0A7F58)=step&1;
        ROW(0,1,23,42,640,24,step);
        CALL(0x1400FB870,sub_1400FB870,menu_appearance);
        U(0x183EBFAAC)=step%9;
        U(0x151620CE4)=step&1 ? 17 : 1;
        ACTION(0x14011ACC0,sub_14011ACC0,menu_team_choices);
        ACTION(0x140119050,sub_140119050,menu_bank);
        ACTION(0x14011AA20,sub_14011AA20,menu_trade);
        ACTION(0x14011AB60,sub_14011AB60,menu_car_sale);
        CALL(0x140084950,sub_140084950,menu_editor_legend);
        CALL(0x140088F80,sub_140088F80,menu_network_stats);
        U(0x151620DC4)=step%28;
        U(0x18329CC24)=step%3;
        U(0x151620CF8)=step&1;
        U(0x151622774)=step%15;
        for (int j=0; j<15; ++j) {
            unsigned *record=&U(0x151622778)+18*j;
            record[0]=j+(j%4==0 ? 0x1000000 : (j&1)*256);
            sprintf((char *)(record+1),"choice%d",j);
        }
        U(0x151620CF0)=step&2;
        U(0x151620CAC)=step%45;
        U(0x151624424)=step%10;
        U(0x151624434)=step%3;
        U(0x1760C5638)=((int[]){3,5,8,9,1})[step%5];
        U(0x1760D202C)=step%6;
        for (int j=0;j<5;j++) {
            unsigned *entry=&U(0x1760D2030)+3*j;
            entry[0]=0;
            entry[1]=j*10;
            entry[2]=(step+j)%7;
        }
        strcpy((char *)&U(0x192E9A694),"car");
        strcpy((char *)&U(0x182A7E1B0),"item");
        ACTION(0x140119220,sub_140119220,menu_catalog);
        ACTION(0x14011A330,sub_14011A330,menu_shop);
        ACTION(0x140118B70,sub_140118B70,menu_player_actions);
        ACTION(0x140119F70,sub_140119F70,menu_world_actions);
        nc_line("actions %u %u %u",U(0x18329CC24),U(0x151620DD0),menu_layout->next_disabled);
        U(0x16B165F40)=step%5;
        U(0x1829F8BC0)=step&1;
        U(0x1829F8FD8)=step&2;
        U(0x1603612F0)=step*1234567u;
        U(0x16B15FF3C)=step%6;
        U(0x16B0A7EE4)=step*19;
        U(0x16B15FF2C)=step*7;
        U(0x183EBFAA4)=U(0x183EBFCBC)=7;
        U(0x18329C400)=step%4-1;
        U(0x18329C404)=2;
        U(0x18329C408)=0;
        U(0x18329C40C)=1;
        U(0x151620CA4)=step&1;
        U(0x151620C90)=step*57563;
        U(0x183F7AEF4)=step&2;
        strcpy((char *)&U(0x151620C64),"Sam");
        CALL(0x14006BDC0,sr_auth_draw_status,menu_auth_status);
        CALL(0x1400FCB50,sub_1400FCB50,menu_connecting);
        CALL(0x1400FCC30,sub_1400FCC30,menu_back);
        CALL(0x1400FCC90,sub_1400FCC90,menu_credits);
        CALL(0x1400FDD80,sub_1400FDD80,menu_server_headings);
        CALL(0x1400FE5D0,sub_1400FE5D0,menu_version);
        CALL(0x1400FE760,sub_1400FE760,menu_mute_list);
        nc_line("pages %u %u",U(0x183EBFAA4),U(0x183EBFCBC));
#ifdef NC_NATIVE
        ((void (*)(int,int,float,float,float,float,int))NC_ADDR(0x1400FE870))(0,0,10,20,160,48,step);
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_1400FE870(int64_t,int,double,double,float,float,char);
        double x=0,y=0;
        memcpy(&x,&(float){10},4);
        memcpy(&y,&(float){20},4);
        sub_1400FE870(0,0,x,y,160,48,step);
#else
        menu_mute_row(0,0,10,20,160,48,step);
#endif
    }
    return 0;
}
