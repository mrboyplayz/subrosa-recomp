#include "shared_client.h"
#include "../engine/menu_draw.h"
#include "../engine/menu.h"
#include "../engine/audio.h"
#include "../engine/math3d.h"
#include "../engine/collision.h"
#include "../engine/net_bits.h"
#include "../engine/text_helpers.h"
#include "../engine/menu_widgets.h"

//----- (000000014006F750) ----------------------------------------------------
__int64            sub_14006F750(
        unsigned __int8 *a1,
        float a2,
        float a3,
        float a4,
        unsigned int a5,
        int a6,
        unsigned int a7,
        __int64 a8,
        __int64 a9)
{
  unsigned int text_label_id_result;
  __int64 menu_allocate_widget_result;
  __int64 scaled_index;
  unsigned int saved_menu_allocate_widget_result;

  text_label_id_result = sr_text_label_id(a1, (g_150F61084 << 8) + 6 + (g_150F610CC << 16));
  menu_allocate_widget_result = (int)sr_menu_allocate_widget(text_label_id_result, a2, a3, a4, a5, g_150F610E8);
  scaled_index = 122 * menu_allocate_widget_result;
  dword_140404A6C[scaled_index + 70087215] = a7;
  dword_140404A6C[scaled_index + 70087146] = a7;
  *(_QWORD *)&dword_140404A6C[scaled_index + 70087217] = a8;
  dword_140404A6C[scaled_index + 70087115] = 6;
  *(_QWORD *)&dword_140404A6C[scaled_index + 70087149] = a9;
  sr_text_copy_visible_label((__int64)&dword_140404A6C[122 * menu_allocate_widget_result + 70087151], (char *)a1);
  saved_menu_allocate_widget_result = g_150F61178;
  if ( g_150F61178 == -1 )
    saved_menu_allocate_widget_result = menu_allocate_widget_result;
  g_150F61178 = saved_menu_allocate_widget_result;
  (*(void (           **)(_QWORD, __int64))&dword_140404A6C[scaled_index + 70087217])(dword_140404A6C[scaled_index + 70087215], 1);
  return 0;
}

//----- (0000000140070B90) ----------------------------------------------------
__int64 sr_menu_begin_grid()
{
  return menu_begin_grid();
}

//----- (0000000140070BD0) ----------------------------------------------------
__int64            sub_140070BD0(int a1, unsigned int a2,      char *a3,      char *a4)
{
  menu_file_dialog(a1, a2, a3, a4);
  return 0;
}

//----- (0000000140070FF0) ----------------------------------------------------
__int64            sub_140070FF0(
        int a1,
        float a2,
        float a3,
        float a4,
        unsigned int a5,
        unsigned int a6,
        float *a7,
        float a8,
        float a9)
{
  unsigned int text_label_id_result;
  unsigned int menu_allocate_widget_result;
  __int64 scaled_index;
  float product_difference;

  text_label_id_result = sr_text_label_id("Scrollbar", a1 + (g_150F610CC << 16) + (g_150F61084 << 8));
  menu_allocate_widget_result = sr_menu_allocate_widget(text_label_id_result, a2, a3, a4, a5, 0);
  scaled_index = 122LL * (int)menu_allocate_widget_result;
  *(float *)&dword_140404A6C[scaled_index + 70087220] = a8;
  *(float *)&dword_140404A6C[scaled_index + 70087221] = a9;
  dword_140404A6C[scaled_index + 70087219] = a6;
  dword_140404A6C[scaled_index + 70087115] = 7;
  *(_QWORD *)&dword_140404A6C[scaled_index + 70087217] = (uint64)(uintptr_t)(a7);
  if ( g_151042650 || (dword_140404A6C[scaled_index + 70087215] = 0, g_151042650) )
  {
    if ( !g_1510426EC )
    {
      if ( menu_allocate_widget_result != g_150F61180 )
        goto LABEL_12;
      dword_140404A6C[scaled_index + 70087215] = 1;
    }
  }
  if ( menu_allocate_widget_result == g_150F61180 )
  {
    product_difference = *a7 - (float)((float)(int)g_160FC481C * 16.0);
    if ( product_difference < a8 )
      product_difference = a8;
    if ( product_difference > a9 )
      product_difference = a9;
    *a7 = product_difference;
  }
LABEL_12:
  if ( dword_140404A6C[scaled_index + 70087215] )
    **(float **)&dword_140404A6C[scaled_index + 70087217] = fminf(
                                                     fmaxf(
                                                       (float)((float)((float)(*(float *)&g_1B0032364
                                                                             - *(float *)&dword_140404A6C[scaled_index + 70087135])
                                                                     - (float)(*(float *)&dword_140404A6C[scaled_index + 70087219]
                                                                             * 0.5))
                                                             / (float)(*(float *)&dword_140404A6C[scaled_index + 70087128]
                                                                     - *(float *)&dword_140404A6C[scaled_index + 70087219]))
                                                     * (float)(*(float *)&dword_140404A6C[scaled_index + 70087221]
                                                             - *(float *)&dword_140404A6C[scaled_index + 70087220]),
                                                       *(float *)&dword_140404A6C[scaled_index + 70087220]),
                                                     *(float *)&dword_140404A6C[scaled_index + 70087221]);
  return menu_allocate_widget_result;
}

//----- (0000000140071C20) ----------------------------------------------------
__int64            sub_140071C20(unsigned __int8 *a1, float a2, float a3, float a4, float a5, int a6, __int16 a7)
{
  __int64 state_word;
  float combined_products;
  float combined_products_2;
  unsigned __int8 *buffer_cursor;
  unsigned int text_label_id_result;
  unsigned int *state_address;
  int iteration_count;
  signed int element_index;
  BOOL comparison_result;
  __int64 saved_element_index;
  __int64 saved_element_index_2;
  unsigned int *state_address_2;
  __int64 scaled_index;
  char *state_address_3;
  unsigned __int8 loaded_word;
  int iteration_count_2;
  _BYTE *buffer_cursor_2;
  char scaled_index_2;
  __int64 scaled_index_3;
  __int64 iteration_count_3;
  unsigned int *state_address_4;
  __int64 remaining_count;
  float component_delta;
  float component_delta_2;
  float combined_products_3;
  float component_delta_3;
  unsigned int masked_bits;
  unsigned int state_address_5;
  float weighted_sum;
  unsigned int float_word;
  float weighted_sum_2;
  unsigned int table_value;
  unsigned int table_value_2;
  unsigned int masked_bits_2;
  unsigned int masked_bits_3;
  float state_address_6;
  float component_delta_4;
  float weighted_sum_3;
  float component_delta_5;
  float weighted_sum_4;
  float combined_products_4;

  state_word = (int)g_150F61084;
  combined_products = a2;
  combined_products_2 = a3;
  buffer_cursor = a1;
  text_label_id_result = sr_text_label_id(a1, 1u);
  state_address = &g_15102819C;
  iteration_count = 0;
  element_index = -1;
  do
  {
    if ( *(state_address - 1) - 1 <= 1 && *state_address == text_label_id_result )
      element_index = iteration_count;
    ++iteration_count;
    state_address += 98;
  }
  while ( iteration_count < 256 );
  comparison_result = 0;
  if ( element_index == -1 )
  {
    element_index = 0;
    state_address_2 = &g_151028198;
    while ( *state_address_2 )
    {
      ++element_index;
      state_address_2 += 98;
      if ( (__int64)state_address_2 >= (__int64)&g_151040998 )
        return 0xFFFFFFFFLL;
    }
    if ( element_index == -1 )
      return 0xFFFFFFFFLL;
    saved_element_index = element_index;
    saved_element_index_2 = element_index;
    goto LABEL_18;
  }
  if ( (a7 & 0x100) != 0 )
    comparison_result = dword_140404A6C[98 * element_index + 70290891] == 1;
  saved_element_index = element_index;
  saved_element_index_2 = element_index;
  if ( comparison_result )
  {
LABEL_18:
    if ( (a7 & 1) != 0 )
    {
      combined_products = a2 + (float)(a4 * -0.5);
    }
    else if ( (a7 & 2) != 0 )
    {
      combined_products = a2 - a4;
    }
    if ( (a7 & 4) != 0 )
    {
      combined_products_2 = a3 + (float)(a5 * -0.5);
    }
    else if ( (a7 & 8) != 0 )
    {
      combined_products_2 = a3 - a5;
    }
    scaled_index = 98 * saved_element_index_2;
    crt_memset((void *)(uintptr_t)(&dword_140404A6C[98 * saved_element_index_2 + 70290891]), 0, 0x188u);
    *(float *)&dword_140404A6C[scaled_index + 70290899] = a5;
    *(float *)&dword_140404A6C[scaled_index + 70290896] = combined_products;
    *(float *)&dword_140404A6C[scaled_index + 70290897] = combined_products_2;
    *(float *)&dword_140404A6C[scaled_index + 70290898] = a4;
    dword_140404A6C[scaled_index + 70290901] = 1101004800;
    if ( (a7 & 0x200) != 0 )
    {
      dword_140404A6C[scaled_index + 70290901] = 0;
      dword_140404A6C[scaled_index + 70290972] = 1;
    }
    dword_140404A6C[scaled_index + 70290900] = 0x40000000;
    state_address_3 = (char *)&g_150F61040 + scaled_index * 4 - (_QWORD)buffer_cursor;
    do
    {
      loaded_word = *buffer_cursor;
      buffer_cursor[(_QWORD)state_address_3 + 815516] = *buffer_cursor;
      ++buffer_cursor;
    }
    while ( loaded_word );
    iteration_count_2 = 0;
    buffer_cursor_2 = (char *)&dword_140404A6C[scaled_index + 70290908] + 1;
    do
    {
      scaled_index_2 = *(buffer_cursor_2 - 1);
      if ( !scaled_index_2 || scaled_index_2 == 35 && *buffer_cursor_2 == 35 )
        break;
      ++buffer_cursor_2;
      ++iteration_count_2;
    }
    while ( (intptr_t)((uintptr_t)(buffer_cursor_2) - (uintptr_t)(((char *)&dword_140404A6C[scaled_index + 70290908] + 1))) < 255 );
    *((_BYTE *)&dword_140404A6C[scaled_index + 70290908] + iteration_count_2) = 0;
  }
  scaled_index_3 = 98 * saved_element_index_2;
  if ( (int)dword_140404A6C[98 * saved_element_index_2 + 70290891] <= 1 )
  {
    iteration_count_3 = 0;
    state_address_4 = &g_1510281A8;
    remaining_count = 256;
    do
    {
      if ( (int)*(state_address_4 - 4) >= 2 && iteration_count_3 != saved_element_index && *(state_address_4 - 2) == (_DWORD)state_word && (int)*state_address_4 < 256 )
        ++*state_address_4;
      ++iteration_count_3;
      state_address_4 += 98;
      --remaining_count;
    }
    while ( remaining_count );
    dword_140404A6C[scaled_index_3 + 70290895] = 0;
    dword_140404A6C[scaled_index_3 + 70290894] = g_150F61168;
    g_150F61168 = element_index;
  }
  dword_140404A6C[scaled_index_3 + 70290891] = 3;
  dword_140404A6C[scaled_index_3 + 70290892] = text_label_id_result;
  dword_140404A6C[scaled_index_3 + 70290893] = state_word;
  if ( g_1510426FC == element_index )
  {
    if ( g_1510426F8 )
    {
      if ( g_1510426F8 == 1 )
      {
        combined_products_3 = (float)(g_1510425C0 - g_151042704)
            - *(float *)&dword_140404A6C[scaled_index_3 + 70290973];
        *(float *)&dword_140404A6C[scaled_index_3 + 70290898] = combined_products_3;
        component_delta_3 = g_1510425C4 - g_151042708;
        *(float *)&dword_140404A6C[scaled_index_3 + 70290898] = fmaxf(combined_products_3, 64.0);
        *(float *)&dword_140404A6C[scaled_index_3 + 70290899] = fmaxf(component_delta_3 - *(float *)&dword_140404A6C[scaled_index_3 + 70290974], 64.0);
      }
    }
    else
    {
      component_delta = g_1510425C0 - g_151042704;
      *(float *)&dword_140404A6C[scaled_index_3 + 70290896] = g_1510425C0
                                                 - g_151042704;
      component_delta_2 = g_1510425C4 - g_151042708;
      *(float *)&dword_140404A6C[scaled_index_3 + 70290896] = fmaxf(component_delta, 4.0);
      *(float *)&dword_140404A6C[scaled_index_3 + 70290897] = fmaxf(component_delta_2, 4.0);
    }
  }
  masked_bits = dword_140404A6C[scaled_index_3 + 70290896];
  state_address_5 = dword_140404A6C[scaled_index_3 + 70290897];
  if ( (_DWORD)state_word != -1 )
  {
    *(float *)&masked_bits = *(float *)&masked_bits + *(float *)&dword_140404A6C[98 * state_word + 70290981];
    *(float *)&state_address_5 = (float)(*(float *)&dword_140404A6C[98 * state_word + 70290982]
                           - *(float *)&dword_140404A6C[98 * state_word + 70290905])
                   + *(float *)&state_address_5;
  }
  weighted_sum = *(float *)&dword_140404A6C[scaled_index_3 + 70290900];
  float_word = dword_140404A6C[scaled_index_3 + 70290901];
  weighted_sum_2 = *(float *)&masked_bits + weighted_sum;
  dword_140404A6C[scaled_index_3 + 70290973] = masked_bits;
  table_value = dword_140404A6C[scaled_index_3 + 70290898];
  dword_140404A6C[scaled_index_3 + 70290974] = state_address_5;
  dword_140404A6C[scaled_index_3 + 70290975] = table_value;
  table_value_2 = dword_140404A6C[scaled_index_3 + 70290899];
  *(float *)&dword_140404A6C[scaled_index_3 + 70290977] = *(float *)&masked_bits + weighted_sum;
  dword_140404A6C[scaled_index_3 + 70290976] = table_value_2;
  *(float *)&masked_bits_2 = *(float *)&dword_140404A6C[scaled_index_3 + 70290898] - (float)(weighted_sum + weighted_sum);
  *(float *)&dword_140404A6C[scaled_index_3 + 70290978] = *(float *)&state_address_5 + weighted_sum;
  dword_140404A6C[scaled_index_3 + 70290980] = float_word;
  *(float *)&dword_140404A6C[scaled_index_3 + 70290981] = *(float *)&masked_bits + weighted_sum;
  dword_140404A6C[scaled_index_3 + 70290979] = masked_bits_2;
  *(float *)&masked_bits_3 = *(float *)&dword_140404A6C[scaled_index_3 + 70290898] - (float)(weighted_sum + weighted_sum);
  *(float *)&dword_140404A6C[scaled_index_3 + 70290982] = (float)(*(float *)&state_address_5 + weighted_sum) + *(float *)&float_word;
  dword_140404A6C[scaled_index_3 + 70290983] = masked_bits_3;
  *(float *)&dword_140404A6C[scaled_index_3 + 70290984] = (float)(*(float *)&dword_140404A6C[scaled_index_3 + 70290899] - (float)(weighted_sum + weighted_sum))
                                             - *(float *)&float_word;
  state_address_6 = (float)(*(float *)&masked_bits + *(float *)&dword_140404A6C[scaled_index_3 + 70290898]) - 16.0;
  *(float *)&dword_140404A6C[scaled_index_3 + 70290987] = weighted_sum + 16.0;
  component_delta_4 = state_address_6 - weighted_sum;
  *(float *)&dword_140404A6C[scaled_index_3 + 70290985] = component_delta_4;
  weighted_sum_3 = *(float *)&state_address_5 + *(float *)&dword_140404A6C[scaled_index_3 + 70290899];
  *(float *)&dword_140404A6C[scaled_index_3 + 70290988] = weighted_sum + 16.0;
  component_delta_5 = (float)(weighted_sum_3 - 16.0) - weighted_sum;
  *(float *)&dword_140404A6C[scaled_index_3 + 70290986] = component_delta_5;
  if ( g_150F61170 != element_index || !g_151042650 || g_1510426EC )
    goto LABEL_66;
  if ( g_1510425C0 >= weighted_sum_2
    && g_1510425C0 < (float)(weighted_sum_2 + *(float *)&dword_140404A6C[scaled_index_3 + 70290979]) )
  {
    weighted_sum_4 = *(float *)&dword_140404A6C[scaled_index_3 + 70290978];
    if ( g_1510425C4 >= weighted_sum_4
      && g_1510425C4 < (float)(weighted_sum_4 + *(float *)&dword_140404A6C[scaled_index_3 + 70290980]) )
    {
      g_1510426F8 = 0;
      g_1510426FC = element_index;
      g_151042704 = g_1510425C0
                                           - *(float *)&dword_140404A6C[scaled_index_3 + 70290896];
      combined_products_4 = g_1510425C4 - *(float *)&dword_140404A6C[scaled_index_3 + 70290897];
LABEL_65:
      g_151042708 = combined_products_4;
      goto LABEL_66;
    }
  }
  if ( g_1510425C0 >= component_delta_4
    && g_1510425C0 < (float)(component_delta_4 + *(float *)&dword_140404A6C[scaled_index_3 + 70290987])
    && g_1510425C4 >= component_delta_5
    && g_1510425C4 < (float)(component_delta_5 + *(float *)&dword_140404A6C[scaled_index_3 + 70290988]) )
  {
    g_1510426F8 = 1;
    g_1510426FC = element_index;
    g_151042704 = g_1510425C0
                                         - (float)(*(float *)&dword_140404A6C[scaled_index_3 + 70290985]
                                                 + *(float *)&dword_140404A6C[scaled_index_3 + 70290987]);
    combined_products_4 = g_1510425C4
        - (float)(*(float *)&dword_140404A6C[scaled_index_3 + 70290988] + *(float *)&dword_140404A6C[scaled_index_3 + 70290986]);
    goto LABEL_65;
  }
LABEL_66:
  g_150F61084 = element_index;
  if ( (int)g_150F61040 < 16 )
  {
    dword_140404A6C[g_150F61040 + 70087030] = element_index;
    ++g_150F61040;
  }
  *(unsigned int *)&menu_x = 1082130432;
  *(unsigned int *)&menu_y = 1082130432;
  return (unsigned int)element_index;
}

//----- (00000001400722C0) ----------------------------------------------------
__int64 sub_1400722C0()
{
  /* Clean implementation: src/engine/menu_widgets.c, checked against the original
     executable (tools/native-compare/t_menuedit.c). This wrapper keeps the entry
     point the recompiled callers use (client_ui.c, client_widgets.c and this
     cluster call it by address). */
  return menu_text_delete_selection();
}

//----- (0000000140072760) ----------------------------------------------------
double sub_140072760(int a1,double a2,double a3)
{
  menu_draw_button(a1, menu_coordinate(a2), menu_coordinate(a3));
  return 0;
}

//----- (00000001400729D0) ----------------------------------------------------
double            sub_1400729D0(int a1, double a2, float a3)
{
  menu_draw_custom(a1, menu_coordinate(a2), a3);
  return 0;
}

//----- (0000000140072A90) ----------------------------------------------------
double            sub_140072A90(int a1, double a2, double a3)
{
  menu_draw_choice(a1, menu_coordinate(a2), menu_coordinate(a3));
  return 0;
}

//----- (0000000140072CA0) ----------------------------------------------------
double sub_140072CA0(int a1,double a2,double a3)
{
  menu_draw_toggle(a1, menu_coordinate(a2), menu_coordinate(a3));
  return 0;
}

//----- (0000000140072F90) ----------------------------------------------------
__int64 sub_140072F90(int a1,double a2,double a3)
{
  menu_draw_edit(a1, menu_coordinate(a2), menu_coordinate(a3));
  return 0;
}

//----- (0000000140073430) ----------------------------------------------------
double sub_140073430(int a1,double a2,double a3)
{
  menu_draw_widget(a1, menu_coordinate(a2), menu_coordinate(a3));
  return 0;
}

//----- (0000000140073860) ----------------------------------------------------
double sub_140073860(int a1,double a2,double a3)
{
  menu_draw_grid(a1, menu_coordinate(a2), menu_coordinate(a3));
  return 0;
}

//----- (0000000140073C40) ----------------------------------------------------
__int64            sub_140073C40(int a1, double a2, double a3)
{
  menu_draw_scroll(a1, menu_coordinate(a2), menu_coordinate(a3));
  return 0;
}

//----- (0000000140073D90) ----------------------------------------------------
double sub_140073D90(int a1,double a2,double a3)
{
  menu_draw_float_slider(a1, menu_coordinate(a2), menu_coordinate(a3));
  return 0;
}

//----- (0000000140074040) ----------------------------------------------------
double sub_140074040(int a1,double a2,double a3)
{
  menu_draw_integer_slider(a1, menu_coordinate(a2), menu_coordinate(a3));
  return 0;
}

//----- (00000001400742F0) ----------------------------------------------------
double sub_1400742F0(int a1,double a2,double a3)
{
  menu_draw_mask(a1, menu_coordinate(a2), menu_coordinate(a3));
  return 0;
}

//----- (0000000140075A40) ----------------------------------------------------
__int64            sub_140075A40(int a1, float a2, double a3)
{
  unsigned int integer_difference;
  double input_value;
  __int64 widget;
  __int64 record_word_offset;
  unsigned int *state_address;
  unsigned int scaled_index;
  char *text_cursor;
  unsigned int *state_address_2;
  char input_byte;
  unsigned __int64 iteration_count;
  signed int saved_iteration_count;
  __int64 iteration_count_2;
  unsigned __int64 iteration_count_3;
  int menu_text_hit_index_result;
  int menu_text_hit_index_result_2;
  unsigned __int64 iteration_count_4;
  unsigned __int64 iteration_count_5;
  int call_result;
  unsigned __int64 iteration_count_6;
  signed int state_word;
  int remaining_count;
  _BYTE *buffer_cursor;
  char *text_cursor_2;
  char table_value;
  unsigned int state_word_2;
  char *text_cursor_3;
  char table_value_2;
  __int64 scaled_index_2;
  unsigned int scaled_index_3;
  float *weighted_sum;
  float weighted_sum_2;
  float weighted_sum_3;
  __int64 result;
  signed int *loaded_record_pointer;
  signed int table_value_3;
  signed int table_value_4;
  _BYTE *buffer_cursor_2;
  char input_byte_2;

  integer_difference = 0;
  input_value = a3;
  widget = a1;
  g_151042A2C = 1;
  if ( g_150F6117C == a1 )
  {
    if ( g_151042650 )
    {
      if ( g_1510426EC )
      {
        menu_text_hit_index_result = g_151042A30;
      }
      else
      {
        menu_text_hit_index_result = sr_menu_text_hit_index(a1, a2);
        g_151042A30 = menu_text_hit_index_result;
      }
      menu_text_hit_index_result_2 = sr_menu_text_hit_index(widget, a2);
      g_151042A34 = menu_text_hit_index_result_2;
    }
    else
    {
      menu_text_hit_index_result_2 = g_151042A34;
      menu_text_hit_index_result = g_151042A30;
    }
    state_address = &g_151042A40;
    if ( menu_text_hit_index_result < 0 )
      menu_text_hit_index_result = 0;
    iteration_count_4 = -1;
    g_151042A30 = menu_text_hit_index_result;
    do
      ++iteration_count_4;
    while ( *((_BYTE *)&g_151042A40 + iteration_count_4) );
    if ( menu_text_hit_index_result > iteration_count_4 )
      menu_text_hit_index_result = iteration_count_4;
    g_151042A30 = menu_text_hit_index_result;
    iteration_count_5 = -1;
    if ( menu_text_hit_index_result_2 < 0 )
      menu_text_hit_index_result_2 = 0;
    g_151042A34 = menu_text_hit_index_result_2;
    do
      ++iteration_count_5;
    while ( *((_BYTE *)&g_151042A40 + iteration_count_5) );
    if ( menu_text_hit_index_result_2 > iteration_count_5 )
      menu_text_hit_index_result_2 = iteration_count_5;
    g_151042A34 = menu_text_hit_index_result_2;
    call_result = sub_140075FE0();
    if ( call_result != -1 )
    {
      while ( call_result != 11 && call_result != 1 )
      {
        if ( call_result < 32 )
        {
          if ( call_result == 9 )
          {
            if ( !(unsigned int)sub_1400722C0() )
            {
              text_cursor_2 = (char *)&g_151042A40 + (int)g_151042A34;
              if ( *text_cursor_2 )
              {
                do
                {
                  table_value = text_cursor_2[1];
                  *text_cursor_2++ = table_value;
                }
                while ( table_value );
              }
            }
          }
          else if ( call_result == 10 && !(unsigned int)sub_1400722C0() )
          {
            state_word_2 = g_151042A34;
            if ( (int)g_151042A34 > 0 )
            {
              text_cursor_3 = (char *)&g_151042A3C + g_151042A34 + 3;
              if ( *text_cursor_3 )
              {
                do
                {
                  table_value_2 = text_cursor_3[1];
                  *text_cursor_3++ = table_value_2;
                }
                while ( table_value_2 );
                state_word_2 = g_151042A34;
              }
              g_151042A34 = state_word_2 - 1;
              g_151042A30 = state_word_2 - 1;
            }
          }
        }
        else
        {
          sub_1400722C0();
          iteration_count_6 = -1;
          do
            ++iteration_count_6;
          while ( *((_BYTE *)&g_151042A40 + iteration_count_6) );
          if ( iteration_count_6 < (int)g_151042A3C )
          {
            state_word = g_151042A34;
            if ( (int)g_151042A34 < 0x2000 )
            {
              if ( g_151042A38 )
              {
                if ( !*((_BYTE *)&g_151042A40 + (int)g_151042A34) )
                {
                  *((_BYTE *)&g_151042A40 + g_151042A34 + 1) = 0;
                  state_word = g_151042A34;
                }
              }
              else
              {
                remaining_count = iteration_count_6 + 1;
                if ( (int)iteration_count_6 + 1 > (int)g_151042A34 )
                {
                  buffer_cursor = (char *)&g_151042A40 + remaining_count;
                  do
                  {
                    --remaining_count;
                    *buffer_cursor = *(buffer_cursor - 1);
                    --buffer_cursor;
                    state_word = g_151042A34;
                  }
                  while ( remaining_count > (int)g_151042A34 );
                }
              }
              *((_BYTE *)&g_151042A40 + state_word) = call_result;
              g_151042A30 = ++g_151042A34;
            }
          }
        }
        call_result = sub_140075FE0();
        if ( call_result == -1 )
          goto LABEL_75;
      }
      g_150F61174 = -1;
      integer_difference = 1;
      if ( call_result != 11 )
        integer_difference = -1;
    }
  }
  else
  {
    record_word_offset = 122LL * a1;
    state_address = &g_151042A40;
    scaled_index = dword_140404A6C[122 * widget + 70087115];
    if ( scaled_index == 4 )
    {
      a3 = **(float **)&dword_140404A6C[record_word_offset + 70087217];
      crt_sprintf(&g_151042A40, "%.3f", a3);
    }
    else if ( scaled_index == 5 )
    {
      crt_sprintf(&g_151042A40, "%d", **(_DWORD **)&dword_140404A6C[record_word_offset + 70087217]);
    }
    else
    {
      text_cursor = *(char **)&dword_140404A6C[record_word_offset + 70087215];
      state_address_2 = &g_151042A40;
      do
      {
        input_byte = *text_cursor++;
        *(_BYTE *)state_address_2 = input_byte;
        state_address_2 = (unsigned int *)((char *)state_address_2 + 1);
      }
      while ( input_byte );
    }
    iteration_count = -1;
    if ( !g_151042650 || g_1510426EC )
    {
      saved_iteration_count = 0;
      g_151042A30 = 0;
      iteration_count_2 = -1;
      do
        ++iteration_count_2;
      while ( *((_BYTE *)&g_151042A40 + iteration_count_2) );
      g_151042A34 = iteration_count_2;
    }
    else
    {
      a3 = input_value;
      g_151042A30 = sr_menu_text_hit_index(widget, a2);
      saved_iteration_count = g_151042A30;
      g_151042A34 = g_151042A30;
      LODWORD(iteration_count_2) = g_151042A30;
      if ( (g_151042A30 & 0x80000000) != 0 )
      {
        saved_iteration_count = 0;
        g_151042A30 = 0;
      }
    }
    iteration_count_3 = -1;
    do
      ++iteration_count_3;
    while ( *((_BYTE *)&g_151042A40 + iteration_count_3) );
    if ( saved_iteration_count > iteration_count_3 )
      saved_iteration_count = iteration_count_3;
    g_151042A30 = saved_iteration_count;
    if ( (int)iteration_count_2 < 0 )
      LODWORD(iteration_count_2) = 0;
    g_151042A34 = iteration_count_2;
    do
      ++iteration_count;
    while ( *((_BYTE *)&g_151042A40 + iteration_count) );
    if ( (int)iteration_count_2 > iteration_count )
      g_151042A34 = iteration_count;
  }
LABEL_75:
  scaled_index_2 = 122 * widget;
  scaled_index_3 = dword_140404A6C[122 * widget + 70087115];
  if ( scaled_index_3 == 4 )
  {
    crt_sscanf((__int64)&g_151042A40, "%f", a3);
    weighted_sum = *(float **)&dword_140404A6C[scaled_index_2 + 70087217];
    weighted_sum_2 = *(float *)&dword_140404A6C[scaled_index_2 + 70087219];
    if ( weighted_sum_2 > *weighted_sum )
    {
      *weighted_sum = weighted_sum_2;
      weighted_sum = *(float **)&dword_140404A6C[scaled_index_2 + 70087217];
    }
    weighted_sum_3 = *(float *)&dword_140404A6C[scaled_index_2 + 70087220];
    result = integer_difference;
    if ( weighted_sum_3 < *weighted_sum )
      *weighted_sum = weighted_sum_3;
  }
  else
  {
    if ( scaled_index_3 == 5 )
    {
      crt_sscanf((__int64)&g_151042A40, "%d", *(_QWORD *)&dword_140404A6C[scaled_index_2 + 70087217]);
      loaded_record_pointer = *(signed int **)&dword_140404A6C[scaled_index_2 + 70087217];
      table_value_3 = dword_140404A6C[scaled_index_2 + 70087219];
      if ( *loaded_record_pointer < table_value_3 )
      {
        *loaded_record_pointer = table_value_3;
        loaded_record_pointer = *(signed int **)&dword_140404A6C[scaled_index_2 + 70087217];
      }
      table_value_4 = dword_140404A6C[scaled_index_2 + 70087220];
      if ( *loaded_record_pointer > table_value_4 )
      {
        *loaded_record_pointer = table_value_4;
        return integer_difference;
      }
    }
    else
    {
      buffer_cursor_2 = *(_BYTE **)&dword_140404A6C[scaled_index_2 + 70087215];
      do
      {
        input_byte_2 = *(_BYTE *)state_address;
        state_address = (unsigned int *)((char *)state_address + 1);
        *buffer_cursor_2++ = input_byte_2;
      }
      while ( input_byte_2 );
    }
    return integer_difference;
  }
  return result;
}

//----- (0000000140075FE0) ----------------------------------------------------
int sub_140075FE0()
{
  unsigned int state_word;
  __int64 iteration_count;
  int selection_flag;
  int saved_iteration_count;
  int masked_bits;
  unsigned __int64 iteration_count_2;
  unsigned __int64 iteration_count_3;
  __int64 saved_masked_bits;
  __int64 scaled_index;
  unsigned int table_value;
  unsigned int table_value_2;
  unsigned __int64 iteration_count_4;
  int table_value_3;

  state_word = g_151042A38;
  LODWORD(iteration_count) = g_151042A34;
  selection_flag = 0;
  saved_iteration_count = g_151042A30;
  masked_bits = g_1B0032404;
  do
  {
    while ( 1 )
    {
      while ( 1 )
      {
        while ( 1 )
        {
          while ( 1 )
          {
            iteration_count_2 = -1;
            if ( saved_iteration_count < 0 )
              saved_iteration_count = 0;
            g_151042A30 = saved_iteration_count;
            do
              ++iteration_count_2;
            while ( *((_BYTE *)&g_151042A40 + iteration_count_2) );
            if ( saved_iteration_count > iteration_count_2 )
              saved_iteration_count = iteration_count_2;
            g_151042A30 = saved_iteration_count;
            iteration_count_3 = -1;
            if ( (int)iteration_count < 0 )
              LODWORD(iteration_count) = 0;
            g_151042A34 = iteration_count;
            do
              ++iteration_count_3;
            while ( *((_BYTE *)&g_151042A40 + iteration_count_3) );
            if ( (int)iteration_count > iteration_count_3 )
              LODWORD(iteration_count) = iteration_count_3;
            g_151042A34 = iteration_count;
            if ( masked_bits == g_1B0032400 )
              return -1;
            saved_masked_bits = masked_bits;
            masked_bits = ((_WORD)masked_bits + 1) & 0x3FF;
            scaled_index = 5 * saved_masked_bits;
            g_1B0032404 = masked_bits;
            if ( !dword_140404A6C[5 * saved_masked_bits + 468760167] )
            {
              table_value = dword_140404A6C[scaled_index + 468760168];
              table_value_2 = dword_140404A6C[scaled_index + 468760170] & 3;
              if ( table_value == 76 )
                return 9;
              if ( table_value == 42 )
                return 10;
              if ( table_value != 225 )
                break;
            }
          }
          switch ( table_value )
          {
            case '(':
              return 11;
            case ')':
              return 1;
            case '+':
              LOBYTE(selection_flag) = table_value_2 != 0;
              return selection_flag + 12;
          }
          if ( table_value != 73 )
            break;
          state_word ^= 1u;
          g_151042A38 = state_word;
        }
        if ( table_value != 74 )
          break;
        LODWORD(iteration_count) = 0;
        g_151042A34 = 0;
        if ( !table_value_2 )
          saved_iteration_count = 0;
      }
      if ( table_value == 77 )
      {
        iteration_count = -1;
        do
          ++iteration_count;
        while ( *((_BYTE *)&g_151042A40 + iteration_count) );
        goto LABEL_39;
      }
      if ( table_value != 80 )
        break;
      if ( (int)iteration_count > 0 )
      {
        LODWORD(iteration_count) = iteration_count - 1;
LABEL_39:
        g_151042A34 = iteration_count;
      }
LABEL_40:
      if ( !table_value_2 )
        saved_iteration_count = iteration_count;
    }
    if ( table_value == 79 )
    {
      iteration_count_4 = -1;
      do
        ++iteration_count_4;
      while ( *((_BYTE *)&g_151042A40 + iteration_count_4) );
      if ( (int)iteration_count >= iteration_count_4 )
        goto LABEL_40;
      LODWORD(iteration_count) = iteration_count + 1;
      goto LABEL_39;
    }
    table_value_3 = dword_140404A6C[scaled_index + 468760169];
  }
  while ( table_value_3 < 32 || table_value_3 > 122 );
  if ( table_value_2 )
  {
    if ( (unsigned int)(table_value_3 - 97) <= 0x19 )
      return toupper(table_value_3);
    switch ( table_value_3 )
    {
      case '0':
        return 41;
      case '1':
        return 33;
      case '2':
        return 64;
      case '3':
        return 35;
      case '4':
        return 36;
      case '5':
        return 37;
      case '6':
        return 94;
      case '7':
        return 38;
      case '8':
        return 42;
      case '9':
        return 40;
      case '-':
        return 95;
      case '=':
        return 43;
      case '/':
        return 63;
      case ',':
        return 60;
      case '.':
        return 62;
      case ';':
        return 58;
      case '\'':
        return 34;
    }
  }
  return table_value_3;
}

//----- (0000000140076320) ----------------------------------------------------
void            sub_140076320(__int64 a1, int a2)
{
  char input_value;
  unsigned __int64 iteration_count;
  signed int state_word;
  int remaining_count;
  _BYTE *buffer_cursor;
  char *text_cursor;
  char table_value;
  unsigned int state_word_2;
  char *text_cursor_2;
  char table_value_2;

  input_value = a2;
  if ( a2 < 32 )
  {
    if ( a2 == 9 )
    {
      if ( !(unsigned int)sub_1400722C0() )
      {
        text_cursor = (char *)&g_151042A40 + (int)g_151042A34;
        if ( *text_cursor )
        {
          do
          {
            table_value = text_cursor[1];
            *text_cursor++ = table_value;
          }
          while ( table_value );
        }
      }
    }
    else if ( a2 == 10 && !(unsigned int)sub_1400722C0() )
    {
      state_word_2 = g_151042A34;
      if ( (int)g_151042A34 > 0 )
      {
        text_cursor_2 = (char *)&g_151042A3C + g_151042A34 + 3;
        if ( *text_cursor_2 )
        {
          do
          {
            table_value_2 = text_cursor_2[1];
            *text_cursor_2++ = table_value_2;
          }
          while ( table_value_2 );
          state_word_2 = g_151042A34;
        }
        g_151042A34 = state_word_2 - 1;
        g_151042A30 = state_word_2 - 1;
      }
    }
  }
  else
  {
    sub_1400722C0();
    iteration_count = -1;
    do
      ++iteration_count;
    while ( *((_BYTE *)&g_151042A40 + iteration_count) );
    if ( iteration_count < (int)g_151042A3C )
    {
      state_word = g_151042A34;
      if ( (int)g_151042A34 < 0x2000 )
      {
        if ( g_151042A38 )
        {
          if ( !*((_BYTE *)&g_151042A40 + (int)g_151042A34) )
          {
            *((_BYTE *)&g_151042A40 + g_151042A34 + 1) = 0;
            state_word = g_151042A34;
          }
        }
        else
        {
          remaining_count = iteration_count + 1;
          if ( (int)iteration_count + 1 > (int)g_151042A34 )
          {
            buffer_cursor = (char *)&g_151042A40 + remaining_count;
            do
            {
              --remaining_count;
              *buffer_cursor = *(buffer_cursor - 1);
              --buffer_cursor;
              state_word = g_151042A34;
            }
            while ( remaining_count > (int)g_151042A34 );
          }
        }
        *((_BYTE *)&g_151042A40 + state_word) = input_value;
        g_151042A30 = ++g_151042A34;
      }
    }
  }
}

