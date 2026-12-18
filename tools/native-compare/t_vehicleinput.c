// NC_WRAPPERS: 1400A0EB0
#include "nc.h"
#include "controller_poll.h"
#include "frame.h"
#define U(a) SR_GLOBAL(unsigned,a##ULL)
static void snapshot(void)
{
    nc_floats("view",(float *)&U(0x151620D00),6);
    nc_floats("zoom",(float *)&U(0x151620D98),2);
    nc_line("flags %x %d %d",U(0x151620D80),U(0x151620D90),U(0x151620D94));
}
int64_t sub_1400A2C00(int p,int i) { nc_line("zoom %d %d",p,i); return 0; }
int64_t sub_1400A2DC0(int p,unsigned i) { nc_line("item %d %u",p,i); return 0; }
void sub_14009EA20(int p,int i) { nc_line("dispatch %d %d",p,i); snapshot(); }
int main(void)
{
    nc_map_image();
#ifdef NC_NATIVE
    nc_redirect(0x1400A2C00,sub_1400A2C00);
    nc_redirect(0x1400A2DC0,sub_1400A2DC0);
    nc_redirect(0x14009EA20,sub_14009EA20);
#endif
    for (int n=0;n<nc_cases(1000);++n) {
        nc_line("case %d",n);
        U(0x18329CC24)=n%19==0;
        U(0x151620CFC)=n%23 ? 0 : -1;
        U(0x18329E330)=n%13 ? 1 : -1;
        U(0x1832A4DD8)=n%7;
        U(0x1832A4DDC)=0;
        U(0x182BBB194)=n%3 ? 25 : 18;
        U(0x182BBB3FC)=1;
        U(0x151620DBC)=n%4 ? 2 : 1;
        U(0x151620D90)=n%3-1;
        U(0x160FC481C)=n%7-3;
        U(0x183F7C754)=n&2;
        U(0x18329B180)=n%11==0;
        U(0x151E46198)=n&8;
        toggle_183f7c2fc=n&1;
        for (int i=0;i<6;i++) {
            ((float *)&U(0x151620D00))[i]=nc_float_plain(-2,2);
            controller_current->axis[i]=nc_float_plain(-1,1);
            controller_current->button[i]=(n>>i)&1;
            controller_previous->button[i]=(n>>(i+2))&1;
        }
        for (int i=0;i<2;i++) {
            ((float *)&U(0x151620D98))[i]=nc_float_plain(-1,1);
            ((float *)&U(0x183F7C6C8))[i]=nc_float_plain(-200,200);
        }
        for (int i=0;i<224;i++)
            ((unsigned char *)&U(0x183F7C964))[i]=(n>>(i%8))&1;
#ifdef NC_NATIVE
        ((void (*)(int))NC_ADDR(0x1400A0EB0))(0);
#elif defined(NC_CLIENT_WRAPPERS)
        extern void sub_1400A0EB0(int);
        sub_1400A0EB0(0);
#else
        controller_vehicle_input(0);
#endif
        snapshot();
    }
    return 0;
}
