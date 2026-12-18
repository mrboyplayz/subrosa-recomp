// NC_WRAPPERS: 140078610 140079140
#include "menu_capture.h"
#include "font_load.h"
#include "texture_load.h"
#include "render_maps.h"
#include "text_helpers.h"
#include <stdlib.h>
static int step, serial;
static char csv[8192];
static unsigned hash(const void *p, int length)
{
    unsigned h=0;
    for (int i=0;i<length;i++)
        h=h*33+((const unsigned char *)p)[i];
    return h;
}
static int pixels(const char *s)
{
    nc_line("path %s",s);
    if (step%11==0 || (step%7==0 && strstr(s,"mouse")))
        return 0;
    render_map_scratch_width=64;
    render_map_scratch_height=32;
    for (int i=0;i<2048;i++)
        render_map_scratch_pixels[i]=step+i;
    return 1;
}
int64_t crt_fopen(const char *path,const char *mode)
{
    nc_line("open %s %s",path,mode);
    return step%13 ? 11 : 0;
}
int64_t crt_fclose(int64_t f) { nc_line("close"); return 0; }
int64_t sub_14020C4A8(int64_t f,int offset,unsigned mode) { nc_line("seek %u",mode); return 0; }
int ftell_sr(FILE *f) { return strlen(csv); }
size_t fread_sr(void *out,size_t size,size_t count,FILE *f)
{
    nc_line("read %llu %llu",(unsigned long long)size,(unsigned long long)count);
    if (count==1)
        memcpy(out,csv,size);
    return count;
}
int64_t sub_14006EDD0(void)
{
    return atoi((char *)text_scan->data+text_scan->position);
}
long long sr_path_malloc(unsigned long long bytes) { return (intptr_t)malloc(bytes); }
int64_t sub_140177E50(void *file,unsigned offset,float height,unsigned char *alpha,int w,int h,
                      int first,int count,void *out)
{
    nc_line("bake %u %d %d %d %d %d",offset,(int)height,w,h,first,count);
    for (int i=0;i<w*h;i++)
        alpha[i]=i*17+step;
    for (int i=0;i<count;i++) {
        uint16_t *r=(uint16_t *)out+10*i;
        r[0]=i; r[1]=i+3; r[2]=i+5+i%4; r[3]=i+10;
        float *v=(float *)(r+4);
        v[0]=i*.25f; v[1]=-i*.5f; v[2]=i*.2f+1;
    }
    return 1;
}
static void gen(int n,unsigned *out) { *out=++serial; }
static void sampler(unsigned t,unsigned key,int value) { nc_line("sampler %x %x %x",t,key,value); }
static void image(unsigned t,int level,int fmt,int w,int h,int border,unsigned f,unsigned type,void *p)
{
    nc_line("upload %x %d %d %d %d %d %x %x %x",t,level,fmt,w,h,border,f,type,hash(p,4*w*h));
}
int main(void)
{
    capture_menu();
    REPLACE(0x140079840,texture_read_client_pixels,pixels);
#ifdef NC_NATIVE
    nc_redirect(0x140158AB0,sprintf);
    nc_redirect(0x14020B8D8,crt_fopen);
    nc_redirect(0x14020B9E8,crt_fclose);
    nc_redirect(0x14020C0C8,fread_sr);
    nc_redirect(0x14020C4A8,sub_14020C4A8);
    nc_redirect(0x14020CB20,ftell_sr);
    nc_redirect(0x14006EDD0,sub_14006EDD0);
    nc_redirect(0x140177E50,sub_140177E50);
    nc_redirect(0x14023ACE4,free);
    nc_redirect(0x14023ACF8,sr_path_malloc);
#endif
    *(void **)slot_glGenTextures=gen;
    SR_GLOBAL(void *,0x144980D00ULL)=sampler;
    SR_GLOBAL(void *,0x144980D18ULL)=image;
    strcpy(csv,"Cell Height,38\n");
    for (int i=0;i<256;i++)
        sprintf(csv+strlen(csv),"Char %d Base Width,%d\n",i,8+i%17);
    for (step=0;step<nc_cases(32);++step) {
        unsigned index=step%9 ? step%4 : 64;
        int result=0;
#ifdef NC_NATIVE
        if (step&4)
            ((void (*)(unsigned,char *))NC_ADDR(0x140079140))(index,"test");
        else
            result=((int (*)(unsigned,char *,int))NC_ADDR(0x140078610))(index,"test",step&3);
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t ui_load_base_assets_candidate(unsigned,char *,int);
        extern int64_t ui_reload_mouse_texture_candidate(unsigned,char *);
        if (step&4)
            ui_reload_mouse_texture_candidate(index,"test");
        else
            result=ui_load_base_assets_candidate(index,"test",step&3);
#else
        if (step&4)
            font_load_truetype(index,"test");
        else
            result=font_load_bitmap(index,"test",step&3);
#endif
        RendererFont *font=renderer_fonts+step%4;
        nc_line("font %d %d %u %u %d %d %x %x %x %d",result,font->loaded,font->texture,
                font->cursor_texture,font->width,font->height,hash(font->advance,sizeof font->advance),
                hash(font->uv,sizeof font->uv),hash(font->box,sizeof font->box),text_scan->position);
    }
    return 0;
}
