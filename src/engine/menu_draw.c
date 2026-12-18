#include "menu_draw.h"
#include "menu_widgets.h"
#include "renderer.h"
#include "text.h"
#include "gl.h"
#include "arith.h"

typedef void (*WidgetPainter)(unsigned, unsigned, float, float, float, float, unsigned);

typedef struct MenuList {
    const char *items;
    int stride, count, reserved, selected, hovered, extra;
    int padding[2], columns;
    float width, height, gap, unused, scroll;
} MenuList;

static void bind_font(void)
{
    glBindTexture(GL_TEXTURE_2D, renderer_fonts[renderer_current_font].texture);
}

static void gray(float x, float y, float w, float h, float shade, float alpha)
{
    renderer_draw_flat_rect(x, y, w, h, 0, shade, shade, shade, alpha);
}

static void caption(const char *s, float x, float y, float size, int flags)
{
    text_draw(s, x, y, size, flags, 1, 1, 1, 1, NULL);
}

static void paint(const MenuWidget *w, unsigned item, float x, float y, unsigned flags)
{
    WidgetPainter callback = (WidgetPainter)(uintptr_t)w->attachment;
    callback(w->unknown_84, item, x, y, w->local[2], w->local[3], flags);
}

static void frame(float x, float y, float width, float height, float outer, float inner)
{
    gray(x, y, width, height, outer, 1);
    gray(x+2, y+2, width-4, height-4, inner, 1);
}

void menu_draw_button(int index, float x, float y)
{
    const MenuWidget *w = &menu_widgets[index];
    unsigned flags = index == menu_hovered_widget;
    float outer = 0.625f, inner = flags ? 0.5f : 0;
    if (index == menu_keyboard_widget) {
        outer = 0.875f;
        inner = 0.5f;
    }
    if (w->disabled) {
        outer = 0.25f;
        inner = 0;
        flags |= 8;
    }
    if (w->type == 2 && *(uint32_t *)(uintptr_t)w->value_pointer == w->option) {
        inner = 0.375f;
        flags |= 4;
    }
    if (w->attachment) {
        paint(w, w->unknown_88, x, y, flags);
        bind_font();
        return;
    }
    frame(x, y, w->local[2], w->local[3], outer, inner);
    caption((const char *)w->label, x + w->local[2]*0.5f, y + w->local[3]*0.5f, menu_layout->font_size, 69);
}

static void checkbox(int index, float x, float y, int checked)
{
    const MenuWidget *w = &menu_widgets[index];
    int hover = index == menu_hovered_widget;
    if (w->attachment) {
        paint(w, w->unknown_88, x, y, hover);
        bind_font();
        return;
    }
    float width = w->local[2], height = w->local[3];
    float side = max_float(height-8, 4);
    float fill = checked ? (hover ? 1 : 0.875f) : (hover ? 0.25f : 0);
    frame(x, y, width, height, 0.875f, 0);
    frame(x+4, y+4, side, side, 0.5f, fill);
    caption((const char *)w->label, (side+width)*0.5f+x, height*0.5f+y, menu_layout->font_size, 69);
}

void menu_draw_toggle(int index, float x, float y)
{
    checkbox(index, x, y, menu_widgets[index].value_word != 0);
}

void menu_draw_mask(int index, float x, float y)
{
    const MenuWidget *w = &menu_widgets[index];
    checkbox(index, x, y, (*(uint32_t *)(uintptr_t)w->value_pointer & w->option) == w->option);
}

void menu_draw_custom(int index, float x, float y)
{
    const MenuWidget *w = &menu_widgets[index];
    if (menu_push_clip(x, y, w->local[2], w->local[3])) {
        if (w->attachment)
            paint(w, w->unknown_88, x, y, 0);
        menu_pop_clip();
        camera_begin_2d();
    }
}

void menu_draw_scroll(int index, float x, float y)
{
    const MenuWidget *w = &menu_widgets[index];
    const float *value = *(const float *const *)&w->option;
    const float *range = (const float *)&w->slider_step;
    float height = w->local[3];
    gray(x, y, w->local[2], height, index == menu_hovered_widget || w->unknown_0c ? 0.375f : 0.25f, 1);
    float offset = (*value - range[1]) * (height - range[0]) / (range[2] - range[1]);
    gray(x, offset+y, 16, range[0], 0.5f, 1);
}


static uint64_t float_arg(float value)
{
    double promoted = value;
    uint64_t bits;
    memcpy(&bits, &promoted, sizeof bits);
    return bits;
}

static void slider(int index, float x, float y, int fractional)
{
    const MenuWidget *w = &menu_widgets[index];
    const float *color = (const float *)(index == menu_hovered_widget || w->unknown_0c
                                       ? menu_unknown_61158 : menu_unknown_61148);
    float width = w->local[2], height = w->local[3], span = width - w->slider_thumb;
    renderer_draw_flat_rect(x, y, width, height, 0, color[0], color[1], color[2], color[3]);
    float offset;
    uint64_t argument;
    if (fractional) {
        float value = *(float *)(uintptr_t)w->value_pointer;
        float low = *(const float *)&w->slider_min, high = *(const float *)&w->slider_max;
        float clamped = min_float(max_float(value, low), high);
        offset = (clamped-low) * span / (high-low);
        argument = float_arg(value);
    } else {
        int value = *(int *)(uintptr_t)w->value_pointer;
        int low = w->slider_min, high = w->slider_max;
        int clamped = value < low ? low : value;
        if (clamped > high)
            clamped = high;
        offset = (float)subtract_int(clamped, low) * span / (float)subtract_int(high, low);
        argument = (uint32_t)value;
    }
    gray(offset+x, y+4, w->slider_thumb, height-8, 0.5f, 1);
    text_draw(fractional ? "/f" : "/i", width*0.5f+x, height*0.5f+y, w->text_size, 5, 1, 1, 1, 1, &argument);
    caption((const char *)w->label, x+width+4, height*0.5f+y, w->text_size, 4);
}

void menu_draw_float_slider(int index, float x, float y)
{
    slider(index, x, y, 1);
}

void menu_draw_integer_slider(int index, float x, float y)
{
    slider(index, x, y, 0);
}

void menu_draw_choice(int index, float x, float y)
{
    const MenuWidget *w = &menu_widgets[index];
    const MenuList *list = (const MenuList *)&w->option;
    int choice = **(int *const *)&list->hovered;
    int hover = index == menu_hovered_widget;
    if (w->attachment) {
        paint(w, choice, x, y, hover);
        camera_begin_2d();
        return;
    }
    float width = w->local[2], height = w->local[3];
    gray(x, y, width, height, hover ? 0.75f : 0.5f, 0.5f);
    if (choice != -1)
        caption(list->items + multiply_int(choice, list->stride), x+width*0.5f, y+height*0.5f, 13, 69);
    caption((const char *)w->label, x+width+4, y+height*0.5f, w->text_size, 4);
}

void menu_draw_grid(int index, float x, float y)
{
    const MenuWidget *w = &menu_widgets[index];
    if (!menu_push_clip(x, y, w->local[2], w->local[3]))
        return;
    gray(x, y, w->local[2], w->local[3], 0.125f, 0.5f);
    const MenuList *list = (const MenuList *)&w->option;
    float left = list->gap*0.5f+x, cx = left, cy = list->gap*0.5f+y-list->scroll;
    int column = 0;
    for (int i = 0; i < list->count; i++) {
        unsigned flags = (i == list->hovered) | ((i == list->selected) << 2);
        if (w->attachment) {
            WidgetPainter callback = (WidgetPainter)(uintptr_t)w->attachment;
            callback(w->unknown_84, i, cx, cy, list->width, list->height, flags);
        } else {
            if (flags)
                gray(cx, cy, list->width, list->height, flags & 4 ? 0.75f : 0.625f, 0.5f);
            caption(list->items + multiply_int(i, list->stride), cx+4, cy+3.5f, 13, 0);
        }
        if (++column < list->columns)
            cx += list->width + list->gap;
        else {
            column = 0;
            cx = left;
            cy += list->height + list->gap;
        }
    }
    menu_pop_clip();
    camera_begin_2d();
}

void menu_draw_edit(int index, float x, float y)
{
    const MenuWidget *w = &menu_widgets[index];
    float width = w->local[2], height = w->local[3], size = w->text_size;
    float middle = height*0.5f+y;
    float bg = w->unknown_0c ? 0.4375f : index == menu_hovered_widget ? 0.3125f : 0.1875f;
    gray(x, y, width, height, bg, 0.5f);
    caption((const char *)w->label, x+width+4, middle, size, 68);
    int focus = index == menu_active_widget;
    const char *value = focus ? (const char *)menu_text_buffer : (const char *)(uintptr_t)w->value_pointer;
    if (w->password) {
        char masked[32];
        size_t n = strlen(value);
        if (n > 31)
            n = 31;
        memset(masked, '*', n);
        masked[n] = 0;
        caption(masked, x, middle, size, 68);
    } else if (!focus && (w->type == 4 || w->type == 5)) {
        const void *number = *(void *const *)&w->option;
        uint64_t arg = w->type == 4 ? float_arg(*(const float *)number) : *(const uint32_t *)number;
        text_draw(w->type == 4 ? "/f" : "/i", x, middle, size, 4, 1, 1, 1, 1, &arg);
    } else {
        caption(value, x, middle, size, 68);
    }
    if (focus) {
        int first = menu_text_caret, last = menu_text_anchor;
        float cursor = menu_text_prefix_width(index, first) + x;
        renderer_draw_flat_rect(cursor, middle+size*0.25f, size*0.5f, 4, 0, 1, 1, 1, 0.5f);
        if (first != last) {
            int lo = first < last ? first : last, hi = first < last ? last : first;
            float start = menu_text_prefix_width(index, lo);
            float span = menu_text_prefix_width(index, hi) - start;
            renderer_draw_flat_rect(x+start, y, span, height, 0, 1, 1, 1, 0.25f);
        }
    }
}

void menu_draw_widget(int index, float x, float y)
{
    switch (menu_widgets[index].type) {
    case 0: case 2: menu_draw_button(index, x, y); break;
    case 1: menu_draw_mask(index, x, y); break;
    case 3: case 4: case 5: menu_draw_edit(index, x, y); break;
    case 6: menu_draw_custom(index, x, y); break;
    case 7: menu_draw_scroll(index, x, y); break;
    case 8: menu_draw_grid(index, x, y); break;
    case 10: menu_draw_choice(index, x, y); break;
    case 11: menu_draw_integer_slider(index, x, y); break;
    case 12: menu_draw_float_slider(index, x, y); break;
    case 13: menu_draw_toggle(index, x, y); break;
    }
}

static void draw_contents(int parent)
{
    for (int i = 0; i < MENU_WIDGET_CAPACITY; i++) {
        const MenuWidget *widget = &menu_widgets[i];
        if (widget->status == 3 && widget->visible && (int)widget->input_source == parent) {
            renderer_current_font = widget->font;
            menu_draw_widget(i, widget->screen[0], widget->screen[1]);
        }
    }
    for (int i = 0; i < (int)menu_text_record_count; i++) {
        const MenuTextRecord *record = menu_label_record(i);
        if (record->parent != parent)
            continue;
        if (parent == -1)
            renderer_current_font = record->font;
        const float *p = parent == -1 ? record->local : record->screen;
        const float *c = (const float *)record->border;
        text_draw((const char *)record->label, p[0], p[1], record->size, 64, c[0], c[1], c[2], c[3], NULL);
    }
    int order[256], count = 0;
    for (int i = 0; i < 256; i++) {
        if (menu_panels[i].status == 3 && menu_panels[i].parent == parent) {
            order[menu_panels[i].order] = i;
            count++;
        }
    }
    while (count) {
        int index = order[--count];
        if (menu_panels[index].status == 3)
            menu_draw_panel(index);
    }
}

void menu_draw_panel(unsigned index)
{
    if (index >= 256)
        return;
    const MenuPanel *panel = &menu_panels[index];
    const float *p = panel->outer;
    if (!menu_push_clip(p[0], p[1], p[2], p[3]))
        return;
    bind_font();
    const float *c = (const float *)menu_unknown_61138;
    float edge = panel->border;
    renderer_draw_flat_rect(p[0], p[1], p[2], p[3], 0, c[0], c[1], c[2], c[3]);
    gray(p[0], p[1], p[2], edge, 0.375f, 1);
    gray(p[0], p[3]+p[1]-edge, p[2], edge, 0.375f, 1);
    gray(p[0], p[1], edge, p[3], 0.375f, 1);
    gray(p[0]+p[2]-edge, p[1], edge, p[3], 0.375f, 1);
    if (!panel->hide_title) {
        p = panel->heading;
        gray(p[0], p[1], p[2], p[3], index == SR_GLOBAL(unsigned, 0x150F6116CULL) ? 0.625f : 0.5f, 1);
        caption(panel->title, p[0]+edge+4, p[1]+4, menu_layout->font_size, 64);
    }
    menu_pop_clip();
    p = panel->content;
    if (menu_push_clip(p[0], p[1], p[2], p[3])) {
        draw_contents(index);
        menu_pop_clip();
    }
}

void menu_present(int flags)
{
    for (int i = 0; i < 256; i++) {
        if (menu_panels[i].status != 2)
            continue;
        for (int j = 0; j < 256; j++) {
            if (menu_panels[j].status >= 2 && menu_panels[j].parent == menu_panels[i].parent && menu_panels[j].order > menu_panels[i].order)
                --menu_panels[j].order;
        }
    }
    menu_clip_depth = 0;
    bind_font();
    menu_clip_rect[0] = menu_clip_rect[1] = 0;
    menu_clip_rect[2] = renderer_canvas_width;
    menu_clip_rect[3] = renderer_canvas_height;
    draw_contents(-1);
    if (!(flags & 1)) {
        glBindTexture(GL_TEXTURE_2D, SR_GLOBAL(uint32_t, 0x1519A4068ULL + 0x3820 * renderer_current_font));
        renderer_draw_textured_rect(menu_mouse_x, SR_GLOBAL(float, 0x1B0032364ULL), 32, 32, 5, 1, 1, 1, 1);
    }
    menu_text_record_count = 0;
}
