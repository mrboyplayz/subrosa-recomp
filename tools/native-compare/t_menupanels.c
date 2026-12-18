// NC_WRAPPERS: 140070BD0 140077230 14006F380
#include "menu_capture.h"
#include "menu.h"
#include <stdlib.h>

static int step, next;
static unsigned button(const unsigned char *label)
{
    nc_line("button %s %u",label,menu_layout->next_shortcut);
    nc_floats("layout",&menu_layout->x,4);
    return step&1;
}
int64_t sub_140070FF0(int id,float x,float y,float w,float h,float thumb,float *scroll,float low,float high)
{
    nc_line("bar %d",id);
    nc_floats("params",(float[]){x,y,w,h,thumb,*scroll,low,high},8);
    return 0;
}
int64_t sub_140071C20(unsigned char *name,float x,float y,float w,float h,float size,short flags)
{
    nc_line("panel %s %d",name,flags);
    nc_floats("params",(float[]){x,y,w,h,size},5);
    return 3;
}
int64_t sub_1400707C0(unsigned char *name,float w,float h,float col,float row,unsigned mode,int *choice,
                      char *list,unsigned stride,int count)
{
    nc_line("list %s %u %u %d",name,mode,stride,count);
    for (int i=0;i<count;i++)
        nc_line("item %s",list+stride*i);
    *choice=step%4-1;
    return 0;
}
int64_t sub_140070200(unsigned char *label,char *value,unsigned size)
{
    nc_line("edit %s %s %u",label,value,size);
    return 0;
}
int64_t sub_14023A198(char *path,char *entry)
{
    nc_line("path %s",path);
    next=0;
    *(int *)entry=0;
    strcpy(entry+36,"zeta");
    return step%5 ? 42 : -1;
}
int64_t sub_14023A5C4(int64_t handle,char *entry)
{
    *(int *)entry=next==0 ? 16 : 0;
    strcpy(entry+36,next ? "alpha" : "skip");
    return ++next>2 ? -1 : 0;
}
int64_t sub_140239CCC(int64_t handle) { nc_line("closed %lld",(long long)handle); return 0; }
#ifdef NC_NATIVE
#define END ((unsigned (*)(void))NC_ADDR(0x140077230))
#define DIALOG ((void (*)(int,unsigned,char *,char *))NC_ADDR(0x140070BD0))
#define POPUP ((unsigned (*)(unsigned char *))NC_ADDR(0x14006F380))
#elif defined(NC_CLIENT_WRAPPERS)
extern int64_t sub_140077230(void), sub_140070BD0(int,unsigned,char *,char *), sub_14006F380(unsigned char *);
#define END sub_140077230
#define DIALOG sub_140070BD0
#define POPUP sub_14006F380
#else
#define END menu_end_panel
#define DIALOG menu_file_dialog
#define POPUP menu_test_popup
#endif

int main(void)
{
    nc_map_image();
    REPLACE(0x14006F1F0,menu_button,button);
#ifdef NC_NATIVE
    nc_redirect(0x140070FF0,sub_140070FF0);
    nc_redirect(0x140071C20,sub_140071C20);
    nc_redirect(0x1400707C0,sub_1400707C0);
    nc_redirect(0x140070200,sub_140070200);
    nc_redirect(0x14023A198,sub_14023A198);
    nc_redirect(0x14023A5C4,sub_14023A5C4);
    nc_redirect(0x140239CCC,sub_140239CCC);
    nc_redirect(0x14023AE00,qsort);
    nc_redirect(0x140158AB0,sprintf);
#endif
    renderer_canvas_width=1024;
    renderer_canvas_height=576;
    for (step=0; step<nc_cases(1000); ++step) {
        memset(menu_widgets,0,488*MENU_WIDGET_CAPACITY);
        menu_unknown_61040=step%4;
        menu_parent=0;
        SR_GLOBAL(int,0x150F61044ULL)=4;
        SR_GLOBAL(int,0x150F61048ULL)=5;
        SR_GLOBAL(int,0x150F61170ULL)=step&1;
        SR_GLOBAL(int,0x160FC481CULL)=step%5-2;
        MenuPanel *p=menu_panels;
        p->content[2]=200;
        p->content[3]=100;
        p->scroll=12;
        p->limit=33;
        menu_widgets[875].status=3;
        menu_widgets[875].visible=1;
        menu_widgets[875].local[1]=step%7*40;
        menu_widgets[875].local[3]=40;
        unsigned result=END();
        nc_line("end %u %d %u",result,menu_parent,menu_unknown_61040);
        nc_floats("scroll",(float[]){p->scroll,p->limit},2);
        menu_unknown_61040=0;
        menu_parent=-1;
        int *d=&SR_GLOBAL(int,0x151040998ULL);
        d[0]=0;
        DIALOG(0,step%2,"test","*.txt");
        nc_line("dialog %d %d %d %d %d %s %s",d[0],d[1],d[2],d[3],d[4],(char *)(d+5),(char *)(d+261));
        menu_hovered_widget=0;
        menu_click=step&2;
        menu_active_parent=step%4;
        result=POPUP((unsigned char *)"test");
        nc_line("popup %u %u",result,menu_widgets[0].value_word);
    }
    return 0;
}
