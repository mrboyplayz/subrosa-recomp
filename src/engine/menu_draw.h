#ifndef SR_ENGINE_MENU_DRAW_H
#define SR_ENGINE_MENU_DRAW_H
#include <string.h>

/* Client entry points carry single-precision coordinates in the low XMM lane. */
static inline float menu_coordinate(double lane)
{
    float value;
    memcpy(&value, &lane, sizeof value);
    return value;
}

void menu_draw_button(int index, float x, float y); /* 0x140072760 */
void menu_draw_custom(int index, float x, float y); /* 0x1400729D0 */
void menu_draw_choice(int index, float x, float y); /* 0x140072A90 */
void menu_draw_toggle(int index, float x, float y); /* 0x140072CA0 */
void menu_draw_edit(int index, float x, float y); /* 0x140072F90 */
void menu_draw_widget(int index, float x, float y); /* 0x140073430 */
void menu_draw_grid(int index, float x, float y); /* 0x140073860 */
void menu_draw_scroll(int index, float x, float y); /* 0x140073C40 */
void menu_draw_float_slider(int index, float x, float y); /* 0x140073D90 */
void menu_draw_integer_slider(int index, float x, float y); /* 0x140074040 */
void menu_draw_mask(int index, float x, float y); /* 0x1400742F0 */
void menu_draw_panel(unsigned index); /* 0x1400745F0 */
void menu_present(int flags); /* 0x140072450 */
#endif
