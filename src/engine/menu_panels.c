#include "menu.h"
#include "camera.h"
#include "text_helpers.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int64_t sub_140070FF0(int, float, float, float, unsigned, unsigned, float *, float, float);
extern int64_t sub_140071C20(unsigned char *, float, float, float, float, int, int16_t);
extern int64_t sub_1400707C0(unsigned char *, float, float, float, unsigned, unsigned,
                             unsigned *, int64_t, unsigned, unsigned);
extern int64_t sub_140070200(unsigned char *, int64_t, unsigned);
extern int64_t sub_14023A198(unsigned char *, int64_t);
extern int64_t sub_14023A5C4(int64_t, int64_t);
extern int64_t sub_140239CCC(int64_t);

#define position_depth SR_GLOBAL(int, 0x151042810ULL)
#define position_stack (&SR_GLOBAL(float, 0x151042814ULL))
#define panel_stack (&SR_GLOBAL(int, 0x150F61044ULL))
#define wheel_delta SR_GLOBAL(int, 0x160FC481CULL)
#define hovered_panel SR_GLOBAL(int, 0x150F61170ULL)

static unsigned bits(float value)
{
    unsigned word;
    memcpy(&word, &value, 4);
    return word;
}

/* 0x140077230 */
unsigned menu_end_panel(void)
{
    if (!menu_unknown_61040)
        menu_parent = -1;
    if (menu_parent == -1)
        return 1;
    MenuPanel *panel = &menu_panels[menu_parent];
    if (hovered_panel == menu_parent) {
        panel->scroll -= wheel_delta*16.f;
        wheel_delta = 0;
        if (panel->scroll < 0)
            panel->scroll = 0;
        if (panel->scroll > panel->limit)
            panel->scroll = panel->limit;
    }
    float bottom = 0, width = panel->content[2], height = panel->content[3];
    for (int i = 0; i < MENU_WIDGET_CAPACITY; ++i) {
        MenuWidget *w = menu_widgets+i;
        if (w->status == 3 && w->input_source == (unsigned)menu_parent && w->visible) {
            float edge = w->local[1] + w->local[3];
            if (bottom < edge)
                bottom = edge;
        }
    }
    if (bottom <= height) {
        panel->scroll = panel->limit = 0;
    } else {
        float thumb = fmaxf(height*(height-16)/bottom, 16);
        sub_140070FF0(panel->id, width-16, panel->scroll, 16, bits(height-16), bits(thumb),
                      &panel->scroll, 0, bottom-height);
        panel->limit = bottom-height;
    }
    menu_push_size(16, 16);
    if (position_depth < 16) {
        memcpy(position_stack+2*position_depth, &menu_layout->x, 8);
        ++position_depth;
    }
    menu_layout->x = width-16;
    menu_layout->y = panel->scroll-16;
    unsigned closed = !!menu_button((const unsigned char *)"X");
    if (position_depth > 0) {
        --position_depth;
        memcpy(&menu_layout->x, position_stack+2*position_depth, 8);
    }
    menu_pop_size();
    --menu_unknown_61040;
    menu_parent = (int)menu_unknown_61040 > 0 ? panel_stack[menu_unknown_61040-1] : -1;
    return closed;
}

typedef struct FileDialog {
    int status;
    unsigned mode;
    int panel, selected, previous;
    char filename[1024], result[1024];
} FileDialog;
_Static_assert(sizeof(FileDialog) == 2068, "file dialog stride");

typedef struct FindResult {
    unsigned attributes;
    char metadata[32];
    char name[260];
    char padding[8];
} FindResult;

#define file_count SR_GLOBAL(int, 0x1601E12A0ULL)
#define file_names (&SR_GLOBAL(char, 0x1601E12A4ULL))

static int compare_names(const void *a, const void *b)
{
    return (int)text_compare_bytes(a, b);
}

static void refresh_files(FileDialog *dialog, const char *folder, const char *pattern)
{
    char path[1024];
    FindResult entry;
    snprintf(path, sizeof path, "%s/%s", folder, pattern);
    int64_t handle = sub_14023A198((unsigned char *)path, (int64_t)&entry);
    file_count = 0;
    if ((int)handle != -1) {
        do {
            if (file_count >= 1024)
                break;
            if (!(entry.attributes & 16)) {
                strcpy(file_names + 128*file_count, entry.name);
                ++file_count;
            }
        } while ((int)sub_14023A5C4(handle, (int64_t)&entry) != -1);
    }
    file_names[128*file_count] = 0;
    sub_140239CCC(handle);
    qsort(file_names, file_count, 128, compare_names);
    dialog->filename[0] = dialog->result[0] = 0;
    dialog->selected = dialog->previous = -1;
}

/* 0x140070BD0 */
void menu_file_dialog(int index, unsigned mode, const char *folder, const char *pattern)
{
    FileDialog *d = &SR_GLOBAL(FileDialog, 0x151040998ULL + 2068LL*index);
    if (d->status <= 1 && mode <= 1)
        refresh_files(d, folder, pattern);
    d->status = 3;
    d->mode = mode;
    if (mode <= 1) {
        d->panel = sub_140071C20((unsigned char *)(mode ? "Save File" : "Open File"),
                                 renderer_canvas_width*.5f-256, renderer_canvas_height*.5f-160,
                                 512, 320, bits(13), 256);
        sub_1400707C0((unsigned char *)"Files", 256, 128, 256, bits(20), 1,
                      (unsigned *)&d->selected, (int64_t)file_names, 128, file_count);
        if (d->selected != d->previous && d->selected >= 0 && d->selected < file_count)
            strcpy(d->filename, file_names + 128*d->selected);
        sub_140070200((unsigned char *)"Filename", (int64_t)d->filename, 256);
        menu_layout->x = 324;
        menu_layout->y = 4;
        menu_push_size(128, 24);
        if (menu_button((const unsigned char *)(mode ? "Save" : "Open")))
            strcpy(d->result, d->filename);
        menu_layout->next_shortcut = 41;
        menu_button((const unsigned char *)"Cancel");
        menu_pop_size();
    }
    d->previous = d->selected;
    menu_end_panel();
}
