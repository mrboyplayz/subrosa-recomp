// NC_WRAPPERS: 1400FC480 1400FD300
#include "menu_capture.h"
#include "menu_servers.h"
#include "menu.h"
#include "net_bits.h"
#include "frame.h"
#define U(a) SR_GLOBAL(unsigned,a##ULL)
#ifndef NC_NATIVE
int dword_1402B231C, dword_1402B2658, dword_1402B26C8;
#endif
static unsigned step, pending, reply;
static unsigned hash(void *data,int n)
{
    unsigned h=0;
    for (int i=0;i<n;i++)
        h=h*33+((unsigned char *)data)[i];
    return h;
}
static unsigned button(const unsigned char *s)
{
    nc_line("button %s %u %u %u",s,menu_layout->next_shortcut,menu_layout->next_disabled,menu_layout->next_unknown_108);
    nc_floats("layout",&menu_layout->x,4);
    menu_layout->next_shortcut=menu_layout->next_disabled=0;
    menu_layout->y+=menu_layout->height+4;
    return (step%17==0 && !strcmp(s,"Server 0")) || (step%19==0 && !strcmp(s,"Page Down"))
        || (step%23==0 && !strcmp(s,"Page Up")) || (step%7==0 && !strcmp(s,"Connect"));
}
int64_t sub_140070200(unsigned char *s,int64_t dst,unsigned n) { nc_line("edit %s %u",s,n); return 0; }
int64_t sub_140050C80(unsigned *a,unsigned *b,unsigned seed) { nc_line("seed %x",seed); return 0; }
unsigned SDL_GetTicks(void) { return step*51; }
void sub_140130350(int64_t ip,uint16_t port,int64_t id)
{
    nc_line("send %x %u %d %d %d %x",(unsigned)ip,port,(int)id,net_write_position,net_write_bit,
            hash(net_write_buffer,net_write_position));
}
int64_t sub_14011C760(void)
{
    if (!pending)
        return 0;
    --pending;
    net_read_position=net_read_bit=0;
    net_read_length=128;
    for (int i=0;i<128;i++)
        net_read_buffer[i]=step*7+i;
    net_read_buffer[0]=reply;
    if (reply==74) {
        memcpy(net_read_buffer+1,&(unsigned){3},4);
        memcpy(net_read_buffer+5,&(unsigned){step%3},4);
    }
    if (reply==1)
        net_read_buffer[1]=step%48;
    if (reply==3)
        net_read_buffer[1]=9;
    if (reply==6)
        net_read_buffer[5]=(step&1) ? 7 : 4;
    return 1;
}
int64_t sub_140095B00(void) { nc_line("launch %d %u",game_type,U(0x183F7A604)); return 33; }
static unsigned swap32(unsigned x) { return __builtin_bswap32(x); }
static unsigned swap16(unsigned x) { return __builtin_bswap16(x); }
int main(void)
{
#ifdef NC_NATIVE
    nc_bind_import("SDL2.dll","SDL_GetTicks",SDL_GetTicks);
    nc_bind_import("WSOCK32.dll","#14",swap32);
    nc_bind_import("WSOCK32.dll","#15",swap16);
#endif
    nc_map_image();
    REPLACE(0x14006F1F0,menu_button,button);
#ifdef NC_NATIVE
    nc_redirect(0x140070200,sub_140070200);
    nc_redirect(0x140158AB0,sprintf);
    nc_redirect(0x140050C80,sub_140050C80);
    nc_redirect(0x140130350,sub_140130350);
    nc_redirect(0x14011C760,sub_14011C760);
    nc_redirect(0x140095B00,sub_140095B00);
#else
    dword_1402B231C=U(0x1402B231C);
    dword_1402B2658=U(0x1402B2658);
    dword_1402B26C8=U(0x1402B26C8);
#endif
    for (step=0;step<nc_cases(1000);++step) {
        nc_line("case %u",step);
        memset(menu_layout,0,sizeof *menu_layout);
        U(0x183EBFAA4)=1;
        U(0x16B15FF00)=step%21;
        U(0x16B15FF28)=step%7==0;
        U(0x16B15FF2C)=step%13;
        U(0x16B15FF24)=step%2 ? 0 : SDL_GetTicks();
        U(0x16B0A7EE4)=3;
        U(0x16B0A7EE0)=1;
        U(0x16B15FF38)=0;
        U(0x16B165F40)=2;
        U(0x18329C1E0)=45;
        U(0x18329C1E4)=123;
        U(0x18539D3E8)=0x01020304;
        U(0x18539D3E4)=0x43210000;
        ServerRow *rows=&SR_GLOBAL(ServerRow,0x16B0A7F00ULL);
        memset(rows,0,22*sizeof *rows);
        rows[0].major=38;
        rows[0].seed=987;
        rows[0].ip=step%5 ? 0 : 0x04030201;
        rows[0].port=0x2143;
        rows[0].password=step&1;
        pending=1;
        reply=step%4 ? 1 : 74;
#ifdef NC_NATIVE
        ((void (*)(void))NC_ADDR(0x1400FD300))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern void sub_1400FD300(void);
        sub_1400FD300();
#else
        menu_servers();
#endif
        nc_line("servers %u %u %u %u %u %x %x %d %d",U(0x16B15FF00),U(0x16B0A7EE4),U(0x16B15FF28),
                U(0x16B15FF2C),U(0x16B15FF38),hash(rows,22*sizeof *rows),hash(&U(0x16B097EE0),32),
                net_read_position,net_read_bit);
        U(0x16B15FF3C)=step%3;
        U(0x16B15FF24)=0;
        U(0x1603612E4)=step*91;
        U(0x1603612F0)=step*710;
        U(0x1603612F4)=step*3;
        for (int i=0;i<6;i++)
            (&U(0x151E461E8))[i]=(step+i)%5;
        pending=1;
        reply=((unsigned[]){75,6,3,0})[(step/3)%4];
#ifdef NC_NATIVE
        int result=((int (*)(void))NC_ADDR(0x1400FC480))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_1400FC480(void);
        int result=sub_1400FC480();
#else
        int result=menu_connect();
#endif
        nc_line("join %u %u %x %x %x %d %d %d",U(0x16B15FF3C),U(0x183EBFAA4),U(0x1603612F8),
                hash(&U(0x16B160340),64),hash(&U(0x183EBFAB0),32),net_read_position,net_read_bit,result);
    }
    return 0;
}
