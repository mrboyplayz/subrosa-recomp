// NC_WRAPPERS: 140072760 1400729D0 140072A90 140072CA0 140072F90 140073430 140073860 140073C40 140073D90 140074040 1400742F0 140072450 1400745F0
#include "menu_capture.h"

static void paint(unsigned id, unsigned row, float x, float y, float w, float h, unsigned flags)
{
    nc_line("paint %u %u %u", id, row, flags);
    nc_floats("box", (float[]){x,y,w,h}, 4);
}
static void draw(int kind, int index, float x, float y)
{
#ifdef NC_NATIVE
    static const uintptr_t addresses[] = {0x140072760, 0x1400729D0, 0x140072A90, 0x140072CA0, 0x140072F90, 0x140073430, 0x140073860, 0x140073C40, 0x140073D90, 0x140074040, 0x1400742F0};
    ((void (*)(int,float,float))addresses[kind])(index,x,y);
#elif defined(NC_CLIENT_WRAPPERS)
    double a = 0, b = 0;
    memcpy(&a, &x, 4);
    memcpy(&b, &y, 4);
    extern double sub_140072760(int, double, double);
    extern double sub_1400729D0(int, double, float);
    extern double sub_140072A90(int, double, double);
    extern double sub_140072CA0(int, double, double);
    extern int64_t sub_140072F90(int, double, double);
    extern double sub_140073430(int, double, double);
    extern double sub_140073860(int, double, double);
    extern int64_t sub_140073C40(int, double, double);
    extern double sub_140073D90(int, double, double);
    extern double sub_140074040(int, double, double);
    extern double sub_1400742F0(int, double, double);
    switch (kind) {
    case 0: sub_140072760(index, a, b); break;
    case 1: sub_1400729D0(index, a, y); break;
    case 2: sub_140072A90(index, a, b); break;
    case 3: sub_140072CA0(index, a, b); break;
    case 4: sub_140072F90(index, a, b); break;
    case 5: sub_140073430(index, a, b); break;
    case 6: sub_140073860(index, a, b); break;
    case 7: sub_140073C40(index, a, b); break;
    case 8: sub_140073D90(index, a, b); break;
    case 9: sub_140074040(index, a, b); break;
    case 10: sub_1400742F0(index, a, b); break;
    }
#else
    static void (*const functions[])(int, float, float) = {
        menu_draw_button,
        menu_draw_custom,
        menu_draw_choice,
        menu_draw_toggle,
        menu_draw_edit,
        menu_draw_widget,
        menu_draw_grid,
        menu_draw_scroll,
        menu_draw_float_slider,
        menu_draw_integer_slider,
        menu_draw_mask
    };
    functions[kind](index,x,y);
#endif
}

int main(void)
{
    capture_menu();
    char items[4][16] = {"north","west","east","south"};
    strcpy((char *)menu_text_buffer, "editing");
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n+1);
        int kind = n % 11;
        int index = 4;
        int types[] = {n & 1 ? 0 : 2,6,10,13,3 + (n/11)%3,(n/11)%14,8,7,12,11,1};
        MenuWidget *w = &menu_widgets[index];
        memset(w, 0, sizeof *w);
        w->type = types[kind];
        w->status = 3;
        w->input_source = -1;
        w->visible = 1;
        w->local[2] = nc_float_plain(16, 300);
        w->local[3] = nc_float_plain(6, 48);
        w->text_size = 15;
        menu_layout->font_size = 17;
        w->disabled = nc_rand_below(3) == 1;
        w->unknown_0c = nc_rand_below(2);
        w->unknown_84 = 65;
        w->unknown_88 = 55;
        if (nc_rand_below(2))
            w->attachment = (uintptr_t)paint;
        strcpy((char *)w->label, "label");
        int value = (int)nc_rand_below(5)-1;
        float number = nc_float_plain(-10, 10);
        w->value_pointer = (uintptr_t)&value;
        w->option = 1;
        w->slider_max = 7;
        w->slider_thumb = 6;
        int *data = (int *)&w->option;
        float *numbers = (float *)data;
        if (w->type == 12) {
            w->value_pointer = (uintptr_t)&number;
            numbers[0] = -5;
            numbers[1] = 5;
        } else if (w->type == 8 || w->type == 10) {
            *(char **)data = items[0];
            data[2] = 16;
            data[3] = 4;
            data[5] = 1;
            data[6] = 2;
            if (w->type == 10)
                *(int **)(data+6) = &value;
            data[10] = 2;
            numbers[11] = 22;
            numbers[12] = 16;
            numbers[13] = 4;
            numbers[15] = 2;
        } else if (w->type == 7) {
            *(float **)data = &number;
            numbers[2] = 4;
            numbers[3] = -10;
            numbers[4] = 10;
        } else if (w->type >= 3 && w->type <= 5) {
            w->value_pointer = (uintptr_t)items[0];
            *(uintptr_t *)data = w->type == 4 ? (uintptr_t)&number : (uintptr_t)&value;
            w->password = nc_rand_below(3) == 1;
        }
        menu_hovered_widget = nc_rand_below(2) ? index : -1;
        menu_active_widget = nc_rand_below(2) ? index : -1;
        menu_keyboard_widget = nc_rand_below(2) ? index : -1;
        menu_text_caret = 3;
        menu_text_anchor = 1;
        accept = n % 7 != 0;
        menu_clip_depth = 0;
        renderer_current_font = 0;
        renderer_fonts[0].texture = 37;
        nc_line("case %d type %d", n,w->type);
        draw(kind, index, 7, 11);
        if (n % 13 == 0) {
            uint32_t *p = menu_parent_status(0);
            p[0] = 3;
            p[2] = -1;
            p[4] = 0;
            for (int i = 82; i < 94; i++)
                ((float *)p)[i] = nc_float_plain(10, 50);
            menu_text_record_count = 2;
            menu_label_record(0)->parent = -1;
            menu_label_record(1)->parent = 0;
            strcpy((char *)menu_label_record(0)->label, "root");
            strcpy((char *)menu_label_record(1)->label, "child");
#ifdef NC_NATIVE
            ((void (*)(int))NC_ADDR(0x140072450))(n & 1);
#elif defined(NC_CLIENT_WRAPPERS)
            extern void sr_DrawMenu(char);
            sr_DrawMenu(n & 1);
#else
            menu_present(n & 1);
#endif
            nc_line("labels %u", menu_text_record_count);
        }
    }
    return 0;
}
