#include "shared_client.h"
#include "../engine/pause_input.h"
#include "../engine/menu_servers.h"
#include "../engine/menu_launch.h"
#include "../engine/menu_screens.h"
#include "../engine/menu_draw.h"
#include "../engine/menu.h"

//----- (000000014006F380) ----------------------------------------------------
__int64            sub_14006F380(unsigned __int8 *a1)
{
  return menu_test_popup(a1);
}

//----- (000000014006FEB0) ----------------------------------------------------
__int64            sub_14006FEB0(unsigned __int8 *a1, __int64 a2, float a3, float a4)
{
  unsigned int text_label_id_result;
  signed int menu_allocate_widget_result;
  int saved_menu_allocate_widget_result;
  __int64 scaled_index;
  __int64 result;
  double float_word;

  text_label_id_result = sr_text_label_id(a1, (g_150F61084 << 8) + (g_150F610CC << 16));
  menu_allocate_widget_result = sr_menu_allocate_widget(
         text_label_id_result,
         menu_x,
         menu_y,
         *(float *)&menu_item_width,
         menu_item_height,
         g_150F610E8);
  saved_menu_allocate_widget_result = menu_allocate_widget_result;
  if ( menu_vertical )
  {
    menu_y = menu_y
                                         + (float)(*(float *)&menu_item_height + 4.0);
  }
  else
  {
    menu_x = menu_x
                                         + (float)(*(float *)&menu_item_width + 4.0);
    menu_row_height = *(float *)&menu_item_height + 4.0;
  }
  scaled_index = 122LL * menu_allocate_widget_result;
  menu_last_widget = menu_allocate_widget_result;
  *(float *)&dword_140404A6C[scaled_index + 70087219] = a3;
  *(float *)&dword_140404A6C[scaled_index + 70087220] = a4;
  dword_140404A6C[scaled_index + 70087115] = 4;
  *(_QWORD *)&dword_140404A6C[scaled_index + 70087217] = a2;
  g_151042A3C = 24;
  result = sr_text_copy_visible_label((__int64)&dword_140404A6C[scaled_index + 70087151], (char *)a1);
  if ( saved_menu_allocate_widget_result == g_150F61174 )
  {
    *(_QWORD *)&float_word = g_1B0032364;
    *(float *)&float_word = *(float *)&g_1B0032364 - *(float *)&dword_140404A6C[scaled_index + 70087135];
    return sub_140075A40(saved_menu_allocate_widget_result, g_1B0032360 - *(float *)&dword_140404A6C[scaled_index + 70087134], float_word);
  }
  return result;
}

//----- (0000000140070200) ----------------------------------------------------
__int64            sub_140070200(unsigned __int8 *a1, __int64 a2, unsigned int a3)
{
  unsigned int text_label_id_result;
  signed int menu_allocate_widget_result;
  int saved_menu_allocate_widget_result;
  __int64 scaled_index;
  double float_word;

  text_label_id_result = sr_text_label_id(a1, (g_150F61084 << 8) + (g_150F610CC << 16));
  menu_allocate_widget_result = sr_menu_allocate_widget(
         text_label_id_result,
         menu_x,
         menu_y,
         *(float *)&menu_item_width,
         menu_item_height,
         g_150F610E8);
  saved_menu_allocate_widget_result = menu_allocate_widget_result;
  if ( menu_vertical )
  {
    menu_y = menu_y
                                         + (float)(*(float *)&menu_item_height + 4.0);
  }
  else
  {
    menu_x = menu_x
                                         + (float)(*(float *)&menu_item_width + 4.0);
    menu_row_height = *(float *)&menu_item_height + 4.0;
  }
  scaled_index = 122LL * menu_allocate_widget_result;
  menu_last_widget = menu_allocate_widget_result;
  dword_140404A6C[scaled_index + 70087115] = 3;
  *(_QWORD *)&dword_140404A6C[scaled_index + 70087215] = a2;
  g_151042A3C = a3;
  sr_text_copy_visible_label((__int64)&dword_140404A6C[scaled_index + 70087151], (char *)a1);
  if ( saved_menu_allocate_widget_result != g_150F61174 )
    return 0;
  *(_QWORD *)&float_word = g_1B0032364;
  *(float *)&float_word = *(float *)&g_1B0032364 - *(float *)&dword_140404A6C[scaled_index + 70087135];
  return sub_140075A40(saved_menu_allocate_widget_result, g_1B0032360 - *(float *)&dword_140404A6C[scaled_index + 70087134], float_word);
}

//----- (00000001400707C0) ----------------------------------------------------
__int64            sub_1400707C0(
        unsigned __int8 *a1,
        float a2,
        float a3,
        float a4,
        unsigned int a5,
        unsigned int a6,
        unsigned int *a7,
        __int64 a8,
        unsigned int a9,
        unsigned int a10)
{
  unsigned int text_label_id_result;
  signed int menu_allocate_widget_result;
  float component_sum;
  signed int saved_menu_allocate_widget_result;
  __int64 scaled_index;
  int integer_quotient;
  unsigned int *state_address;
  float combined_products;
  float component_delta;
  float squared_component;
  float weighted_sum;
  float scaled_value;
  float combined_products_2;
  float combined_products_3;
  float state_scalar;
  float product_difference;
  float weighted_sum_2;
  int state_address_2;
  unsigned int table_value;
  int saved_state_address;
  int masked_bits;
  signed int scaled_index_2;
  signed int *loaded_record_pointer;

  text_label_id_result = sr_text_label_id(a1, (g_150F61084 << 8) + (g_150F610CC << 16));
  menu_allocate_widget_result = sr_menu_allocate_widget(
          text_label_id_result,
          menu_x,
          menu_y,
          a2,
          LODWORD(a3),
          g_150F610E8);
  component_sum = a3 + 4.0;
  saved_menu_allocate_widget_result = menu_allocate_widget_result;
  if ( menu_vertical )
  {
    menu_y = menu_y + component_sum;
  }
  else
  {
    menu_row_height = a3 + 4.0;
    menu_x = menu_x + (float)(a2 + 4.0);
  }
  scaled_index = 122LL * menu_allocate_widget_result;
  menu_last_widget = menu_allocate_widget_result;
  dword_140404A6C[scaled_index + 70087215] = a6;
  *(_QWORD *)&dword_140404A6C[scaled_index + 70087225] = (uint64)(uintptr_t)(a7);
  dword_140404A6C[scaled_index + 70087115] = 8;
  dword_140404A6C[scaled_index + 70087222] = *a7;
  *(_QWORD *)&dword_140404A6C[scaled_index + 70087217] = a8;
  dword_140404A6C[scaled_index + 70087219] = a9;
  dword_140404A6C[scaled_index + 70087220] = a10;
  dword_140404A6C[scaled_index + 70087230] = 0;
  *(float *)&dword_140404A6C[scaled_index + 70087228] = a4;
  integer_quotient = (int)(float)(a2 / a4);
  dword_140404A6C[scaled_index + 70087229] = a5;
  if ( integer_quotient < 1 )
    integer_quotient = 1;
  dword_140404A6C[scaled_index + 70087227] = integer_quotient;
  sr_text_copy_visible_label((__int64)&dword_140404A6C[scaled_index + 70087151], (char *)a1);
  state_address = &dword_140404A6C[scaled_index + 70087232];
  combined_products = (float)((int)(dword_140404A6C[scaled_index + 70087227] + a10 - 1) / (int)dword_140404A6C[scaled_index + 70087227])
      * (float)(*(float *)&dword_140404A6C[scaled_index + 70087230] + *(float *)&dword_140404A6C[scaled_index + 70087229]);
  if ( combined_products <= a3 )
  {
    *state_address = 0;
    dword_140404A6C[scaled_index + 70087234] = 0;
  }
  else
  {
    component_delta = combined_products - a3;
    squared_component = (float)(a3 * a3) / combined_products;
    weighted_sum = *(float *)&dword_140404A6C[scaled_index + 70087125] + *(float *)&dword_140404A6C[scaled_index + 70087127];
    *(float *)&dword_140404A6C[scaled_index + 70087234] = component_delta;
    sub_140070FF0(
      text_label_id_result,
      weighted_sum - 16.0,
      *(float *)&dword_140404A6C[scaled_index + 70087126],
      16.0,
      LODWORD(a3),
      COERCE_UNSIGNED_INT(fmaxf(squared_component, 16.0)),
      (float *)&dword_140404A6C[scaled_index + 70087232],
      0.0,
      component_delta);
  }
  if ( saved_menu_allocate_widget_result != g_150F61180 )
    goto LABEL_28;
  scaled_value = *(float *)state_address;
  combined_products_2 = *(float *)&g_1B0032364 - *(float *)&dword_140404A6C[scaled_index + 70087135];
  combined_products_3 = g_1B0032360 - *(float *)&dword_140404A6C[scaled_index + 70087134];
  state_scalar = (float)(int)g_160FC481C;
  g_160FC481C = 0;
  product_difference = scaled_value - (float)(state_scalar * 16.0);
  if ( product_difference < 0.0 )
    product_difference = 0.0;
  weighted_sum_2 = *(float *)&dword_140404A6C[scaled_index + 70087234];
  *(float *)state_address = product_difference;
  if ( product_difference > weighted_sum_2 )
  {
    *(float *)state_address = weighted_sum_2;
    product_difference = weighted_sum_2;
  }
  state_address_2 = 0;
  if ( (int)(float)(combined_products_3
                  / (float)(*(float *)&dword_140404A6C[scaled_index + 70087230] + *(float *)&dword_140404A6C[scaled_index + 70087228])) >= 0 )
    state_address_2 = (int)(float)(combined_products_3
                     / (float)(*(float *)&dword_140404A6C[scaled_index + 70087230] + *(float *)&dword_140404A6C[scaled_index + 70087228]));
  table_value = dword_140404A6C[scaled_index + 70087227];
  saved_state_address = table_value - 1;
  if ( state_address_2 <= (int)(table_value - 1) )
    saved_state_address = state_address_2;
  masked_bits = 0;
  if ( (int)(float)((float)(product_difference + combined_products_2)
                  / (float)(*(float *)&dword_140404A6C[scaled_index + 70087230] + *(float *)&dword_140404A6C[scaled_index + 70087229])) >= 0 )
    masked_bits = (int)(float)((float)(product_difference + combined_products_2)
                     / (float)(*(float *)&dword_140404A6C[scaled_index + 70087230] + *(float *)&dword_140404A6C[scaled_index + 70087229]));
  scaled_index_2 = table_value * masked_bits + saved_state_address;
  if ( scaled_index_2 > (int)(dword_140404A6C[scaled_index + 70087220] - 1) )
  {
LABEL_28:
    dword_140404A6C[scaled_index + 70087223] = -1;
    return 0;
  }
  dword_140404A6C[scaled_index + 70087223] = scaled_index_2;
  if ( scaled_index_2 == -1 || g_151042650 || !g_1510426EC || saved_menu_allocate_widget_result != g_150F61174 )
    return 0;
  loaded_record_pointer = *(signed int **)&dword_140404A6C[scaled_index + 70087225];
  dword_140404A6C[scaled_index + 70087222] = scaled_index_2;
  if ( loaded_record_pointer )
    *loaded_record_pointer = scaled_index_2;
  return 1;
}

//----- (00000001400711D0) ----------------------------------------------------
__int64            sub_1400711D0(unsigned __int8 *a1, float *a2, float a3, float a4, float a5)
{
  unsigned int text_label_id_result;
  signed int menu_allocate_widget_result;
  unsigned int saved_menu_allocate_widget_result;
  __int64 scaled_index;
  __m128 vector_result;
  __m128d converted_vector;
  int table_value;
  float limited_value;

  text_label_id_result = sr_text_label_id(a1, (g_150F61084 << 8) + (g_150F610CC << 16));
  menu_allocate_widget_result = sr_menu_allocate_widget(
         text_label_id_result,
         menu_x,
         menu_y,
         *(float *)&menu_item_width,
         menu_item_height,
         g_150F610E8);
  saved_menu_allocate_widget_result = menu_allocate_widget_result;
  if ( menu_vertical )
  {
    menu_y = menu_y
                                         + (float)(*(float *)&menu_item_height + 4.0);
  }
  else
  {
    menu_x = menu_x
                                         + (float)(*(float *)&menu_item_width + 4.0);
    menu_row_height = *(float *)&menu_item_height + 4.0;
  }
  scaled_index = 122LL * menu_allocate_widget_result;
  menu_last_widget = menu_allocate_widget_result;
  dword_140404A6C[scaled_index + 70087115] = 12;
  sr_text_copy_visible_label((__int64)&dword_140404A6C[scaled_index + 70087151], (char *)a1);
  *(float *)&dword_140404A6C[scaled_index + 70087219] = a5;
  *(float *)&dword_140404A6C[scaled_index + 70087217] = a3;
  *(float *)&dword_140404A6C[scaled_index + 70087218] = a4;
  *(_QWORD *)&dword_140404A6C[scaled_index + 70087215] = (uint64)(uintptr_t)(a2);
  dword_140404A6C[scaled_index + 70087220] = 1098907648;
  if ( saved_menu_allocate_widget_result == g_150F61174 )
  {
    if ( g_151042650 )
    {
      vector_result = _mm_castsi128_ps(_mm_cvtsi32_si128((int)*(unsigned int *)&g_1B0032360))  /* lane 0 = that word (was the array address, indexed as a vector) */;
      SR_VEC_LANES(128, vector_result, f32)[0] = (float)((float)((float)(g_1B0032360
                                              - *(float *)&dword_140404A6C[scaled_index + 70087134])
                                      - 8.0)
                              / (float)(*(float *)&dword_140404A6C[scaled_index + 70087127] - 16.0))
                      * fmaxf(a4 - a3, 0.0);
      if ( LOBYTE(g_151041AA0) && a5 != 0.0 )
      {
        SR_VEC_LANES(128, vector_result, f32)[0] = (float)(SR_VEC_LANES(128, vector_result, f32)[0] / a5) + 0.5;
        converted_vector = _mm_cvtps_pd(vector_result);
        table_value = (int)SR_VEC_LANES(128, converted_vector, f64)[0];
        if ( (double)table_value != SR_VEC_LANES(128, converted_vector, f64)[0] )
          SR_VEC_LANES(128, converted_vector, f64)[0] = (double)(table_value - (_mm_movemask_pd(_mm_unpacklo_pd(converted_vector, converted_vector)) & 1));
        SR_VEC_LANES(128, vector_result, f32)[0] = SR_VEC_LANES(128, converted_vector, f64)[0] * a5;
      }
      limited_value = fmaxf(SR_VEC_LANES(128, vector_result, f32)[0] + a3, a3);
      if ( limited_value > a4 )
        limited_value = a4;
      *a2 = limited_value;
    }
    else
    {
      dword_140404A6C[scaled_index + 70087116] = 0;
    }
  }
  return saved_menu_allocate_widget_result;
}

//----- (00000001400745F0) ----------------------------------------------------
__int64            sub_1400745F0(unsigned int a1)
{
  menu_draw_panel(a1);
  return 0;
}

//----- (0000000140074E50) ----------------------------------------------------
void sub_140074E50()
{
  int iteration_count;
  __int64 record_byte_offset;
  unsigned int *record_byte_offset_2;
  unsigned int *record_byte_offset_3;
  int running_total;
  int *saved_record_byte_offset;
  __int64 running_total_2;
  __int64 table_value;
  unsigned int table_value_2;
  __int64 scaled_index;
  __int64 remaining_count;
  __int64 remaining_count_2;
  _DWORD *buffer_cursor;
  unsigned int *state_address;
  unsigned int table_value_3;
  __int64 scaled_index_2;
  __int64 table_value_4;
  __int64 remaining_count_3;
  __int64 table_value_5;
  int *buffer_cursor_2;
  __int64 table_value_6;
  unsigned int table_value_7;
  __int64 scaled_index_3;
  __int64 remaining_count_4;
  __int64 remaining_count_5;
  _DWORD *buffer_cursor_3;
  unsigned int *state_address_2;
  unsigned int table_value_8;
  __int64 scaled_index_4;
  __int64 table_value_9;
  __int64 remaining_count_6;
  __int64 table_value_10;
  int *buffer_cursor_4;
  __int64 table_value_11;
  unsigned int table_value_12;
  __int64 scaled_index_5;
  __int64 remaining_count_7;
  _DWORD *buffer_cursor_5;
  unsigned int *state_address_3;
  unsigned int table_value_13;
  __int64 scaled_index_6;
  __int64 table_value_14;
  __int64 i;
  unsigned int *state_address_4;
  __int64 table_value_15;
  __int64 remaining_count_8;
  _DWORD *buffer_cursor_6;

  iteration_count = 0;
  g_15104AA48 = 0;
  record_byte_offset = 0;
  record_byte_offset_2 = &g_15104AA4C;
  record_byte_offset_3 = &g_15104AA10;
  do
  {
    running_total = 0;
    saved_record_byte_offset = (int *)record_byte_offset_3;
    running_total_2 = 2;
    do
    {
      table_value = saved_record_byte_offset[15];
      if ( (_DWORD)table_value == -1 )
        goto LABEL_30;
      table_value_2 = saved_record_byte_offset[16];
      if ( table_value_2 == -1 )
      {
        if ( running_total <= 0 )
          goto LABEL_9;
        dword_140404A6C[122 * table_value + 70087141] = *record_byte_offset_2;
        scaled_index = (int)*record_byte_offset_2;
      }
      else
      {
        dword_140404A6C[122 * table_value + 70087141] = table_value_2;
        scaled_index = saved_record_byte_offset[16];
      }
      dword_140404A6C[122 * scaled_index + 70087140] = table_value;
LABEL_9:
      remaining_count = running_total_2 - 2;
      remaining_count_2 = running_total_2 - 2;
      if ( running_total_2 - 2 > 0 )
      {
        buffer_cursor = saved_record_byte_offset + 31;
        do
        {
          if ( *buffer_cursor != -1 )
            break;
          --remaining_count_2;
          --buffer_cursor;
        }
        while ( remaining_count_2 > 0 );
      }
      state_address = &dword_140404A6C[record_byte_offset + 70087029 + remaining_count_2];
      table_value_3 = state_address[239251];
      if ( table_value_3 == -1 )
      {
        if ( !iteration_count )
          goto LABEL_30;
        remaining_count_3 = running_total_2 - 2;
        if ( remaining_count > 0 )
        {
          do
          {
            if ( dword_140404A6C[remaining_count_3 + 70326264] != -1 )
              break;
            --remaining_count_3;
          }
          while ( remaining_count_3 > 0 );
        }
        scaled_index_2 = 122 * table_value;
        dword_140404A6C[122 * table_value + 70087139] = dword_140404A6C[remaining_count_3 + 70326264];
        table_value_5 = (int)dword_140404A6C[remaining_count_3 + 70326264];
        if ( dword_140404A6C[122 * table_value_5 + 70087138] == -1 )
          dword_140404A6C[122 * table_value_5 + 70087138] = table_value;
LABEL_24:
        if ( dword_140404A6C[scaled_index_2 + 70087138] == -1 )
        {
          if ( remaining_count > 0 )
          {
            buffer_cursor_2 = saved_record_byte_offset - 1;
            do
            {
              if ( *buffer_cursor_2 != -1 )
                break;
              --remaining_count;
              --buffer_cursor_2;
            }
            while ( remaining_count > 0 );
          }
          dword_140404A6C[scaled_index_2 + 70087138] = dword_140404A6C[remaining_count + 70326248 + record_byte_offset];
        }
        goto LABEL_30;
      }
      scaled_index_2 = 122 * table_value;
      dword_140404A6C[122 * table_value + 70087139] = table_value_3;
      table_value_4 = (int)state_address[239251];
      if ( dword_140404A6C[122 * table_value_4 + 70087138] == -1 )
        dword_140404A6C[122 * table_value_4 + 70087138] = table_value;
      if ( iteration_count )
        goto LABEL_24;
LABEL_30:
      table_value_6 = saved_record_byte_offset[16];
      if ( (_DWORD)table_value_6 == -1 )
        goto LABEL_57;
      table_value_7 = saved_record_byte_offset[17];
      if ( table_value_7 == -1 )
      {
        if ( running_total + 1 <= 0 )
          goto LABEL_36;
        dword_140404A6C[122 * table_value_6 + 70087141] = *record_byte_offset_2;
        scaled_index_3 = (int)*record_byte_offset_2;
      }
      else
      {
        dword_140404A6C[122 * table_value_6 + 70087141] = table_value_7;
        scaled_index_3 = saved_record_byte_offset[17];
      }
      dword_140404A6C[122 * scaled_index_3 + 70087140] = table_value_6;
LABEL_36:
      remaining_count_4 = running_total_2 - 1;
      remaining_count_5 = running_total_2 - 1;
      if ( running_total_2 - 1 > 0 )
      {
        buffer_cursor_3 = saved_record_byte_offset + 32;
        do
        {
          if ( *buffer_cursor_3 != -1 )
            break;
          --remaining_count_5;
          --buffer_cursor_3;
        }
        while ( remaining_count_5 > 0 );
      }
      state_address_2 = &dword_140404A6C[record_byte_offset + 70087029 + remaining_count_5];
      table_value_8 = state_address_2[239251];
      if ( table_value_8 == -1 )
      {
        if ( !iteration_count )
          goto LABEL_57;
        remaining_count_6 = running_total_2 - 1;
        if ( remaining_count_4 > 0 )
        {
          do
          {
            if ( dword_140404A6C[remaining_count_6 + 70326264] != -1 )
              break;
            --remaining_count_6;
          }
          while ( remaining_count_6 > 0 );
        }
        scaled_index_4 = 122 * table_value_6;
        dword_140404A6C[122 * table_value_6 + 70087139] = dword_140404A6C[remaining_count_6 + 70326264];
        table_value_10 = (int)dword_140404A6C[remaining_count_6 + 70326264];
        if ( dword_140404A6C[122 * table_value_10 + 70087138] == -1 )
          dword_140404A6C[122 * table_value_10 + 70087138] = table_value_6;
LABEL_51:
        if ( dword_140404A6C[scaled_index_4 + 70087138] == -1 )
        {
          if ( remaining_count_4 > 0 )
          {
            buffer_cursor_4 = saved_record_byte_offset;
            do
            {
              if ( *buffer_cursor_4 != -1 )
                break;
              --remaining_count_4;
              --buffer_cursor_4;
            }
            while ( remaining_count_4 > 0 );
          }
          dword_140404A6C[scaled_index_4 + 70087138] = dword_140404A6C[remaining_count_4 + 70326248 + record_byte_offset];
        }
        goto LABEL_57;
      }
      scaled_index_4 = 122 * table_value_6;
      dword_140404A6C[122 * table_value_6 + 70087139] = table_value_8;
      table_value_9 = (int)state_address_2[239251];
      if ( dword_140404A6C[122 * table_value_9 + 70087138] == -1 )
        dword_140404A6C[122 * table_value_9 + 70087138] = table_value_6;
      if ( iteration_count )
        goto LABEL_51;
LABEL_57:
      table_value_11 = saved_record_byte_offset[17];
      if ( (_DWORD)table_value_11 == -1 )
        goto LABEL_84;
      table_value_12 = saved_record_byte_offset[18];
      if ( table_value_12 == -1 )
      {
        if ( running_total + 2 <= 0 )
          goto LABEL_63;
        dword_140404A6C[122 * table_value_11 + 70087141] = *record_byte_offset_2;
        scaled_index_5 = (int)*record_byte_offset_2;
      }
      else
      {
        dword_140404A6C[122 * table_value_11 + 70087141] = table_value_12;
        scaled_index_5 = saved_record_byte_offset[18];
      }
      dword_140404A6C[122 * scaled_index_5 + 70087140] = table_value_11;
LABEL_63:
      remaining_count_7 = running_total_2;
      if ( running_total_2 > 0 )
      {
        buffer_cursor_5 = saved_record_byte_offset + 33;
        do
        {
          if ( *buffer_cursor_5 != -1 )
            break;
          --remaining_count_7;
          --buffer_cursor_5;
        }
        while ( remaining_count_7 > 0 );
      }
      state_address_3 = &dword_140404A6C[record_byte_offset + 70087029 + remaining_count_7];
      table_value_13 = state_address_3[239251];
      if ( table_value_13 == -1 )
      {
        if ( !iteration_count )
          goto LABEL_84;
        for ( i = running_total_2; i > 0; --i )
        {
          if ( dword_140404A6C[i + 70326264] != -1 )
            break;
        }
        state_address_4 = &dword_140404A6C[i + 70087029];
        scaled_index_6 = 122 * table_value_11;
        dword_140404A6C[122 * table_value_11 + 70087139] = state_address_4[239235];
        table_value_15 = (int)state_address_4[239235];
        if ( dword_140404A6C[122 * table_value_15 + 70087138] == -1 )
          dword_140404A6C[122 * table_value_15 + 70087138] = table_value_11;
LABEL_78:
        if ( dword_140404A6C[scaled_index_6 + 70087138] == -1 )
        {
          remaining_count_8 = running_total_2;
          if ( running_total_2 > 0 )
          {
            buffer_cursor_6 = saved_record_byte_offset + 1;
            do
            {
              if ( *buffer_cursor_6 != -1 )
                break;
              --remaining_count_8;
              --buffer_cursor_6;
            }
            while ( remaining_count_8 > 0 );
          }
          dword_140404A6C[scaled_index_6 + 70087138] = dword_140404A6C[record_byte_offset + 70326248 + remaining_count_8];
        }
        goto LABEL_84;
      }
      scaled_index_6 = 122 * table_value_11;
      dword_140404A6C[122 * table_value_11 + 70087139] = table_value_13;
      table_value_14 = (int)state_address_3[239251];
      if ( dword_140404A6C[122 * table_value_14 + 70087138] == -1 )
        dword_140404A6C[122 * table_value_14 + 70087138] = table_value_11;
      if ( iteration_count )
        goto LABEL_78;
LABEL_84:
      running_total += 3;
      saved_record_byte_offset += 3;
      running_total_2 += 3;
    }
    while ( running_total < 15 );
    ++iteration_count;
    record_byte_offset += 16;
    record_byte_offset_3 += 16;
    record_byte_offset_2 += 16;
  }
  while ( iteration_count < 15 );
}

//----- (0000000140076770) ----------------------------------------------------
__int64            sub_140076770(char a1)
{
  unsigned int *record_byte_offset;
  unsigned int *record_byte_offset_2;
  __int64 remaining_count;
  __int64 remaining_count_2;
  __int128 loaded_word;
  unsigned int state_word;
  int j;
  unsigned int scaled_index;
  __int64 scaled_index_2;
  int i;
  __int64 scaled_index_3;
  unsigned int ui_mouse_state_result;
  int masked_bits;
  int shifted_bits;
  unsigned int masked_bits_2;
  unsigned int float_word;
  signed int saved_loaded_word;
  __int64 scaled_index_4;
  unsigned int loaded_word_2;
  int selection_flag;
  __int64 iteration_count;
  int iteration_count_2;
  unsigned int *state_address;
  __int64 remaining_count_3;
  unsigned __int64 remaining_count_4;
  unsigned int *state_address_2;
  __int64 scaled_index_5;
  float weighted_sum;
  float weighted_sum_2;
  __int64 scaled_index_6;
  float weighted_sum_3;
  float weighted_sum_4;
  __int64 scaled_index_7;
  float weighted_sum_5;
  float weighted_sum_6;
  __int64 scaled_index_8;
  float weighted_sum_7;
  float weighted_sum_8;
  __int64 scaled_index_9;
  float weighted_sum_9;
  float weighted_sum_10;
  unsigned int saved_iteration_count;
  unsigned int *state_address_3;
  int iteration_count_3;
  signed int saved_loaded_word_2;
  int iteration_count_4;
  __int64 scaled_index_10;
  unsigned int *state_address_4;
  signed int table_value;
  unsigned int table_value_2;
  __int64 scaled_index_11;
  unsigned int *buffer_cursor;
  int iteration_count_5;
  __int64 remaining_count_5;
  __int64 scaled_index_12;
  float *state_address_5;
  int iteration_count_6;
  unsigned int saved_iteration_count_2;
  signed int saved_iteration_count_3;
  float product_difference;
  __int64 scaled_index_13;
  unsigned int state_word_2;
  __int64 element_index;
  int rol4_result;
  __int64 remaining_count_6;
  unsigned int *state_address_6;
  int scaled_index_14;
  unsigned int *state_address_7;
  int scaled_index_15;
  __int64 result;
  /* Stack locals keep their original frame adjacency (see frameify.py). */
  _Alignas(16) unsigned char sr_frame_140076770[16];
#define callee_output_word (*(int (*))(void *)(sr_frame_140076770 + 0)) /* [rsp+60h] */
#define callee_output_word_2 (*(int (*))(void *)(sr_frame_140076770 + 8)) /* [rsp+68h] */

  record_byte_offset = &g_151041BC0;
  g_150F6117C = g_150F61174;
  record_byte_offset_2 = &g_1510419C0;
  remaining_count = 2;
  remaining_count_2 = 128;
  do
  {
    *(_OWORD *)record_byte_offset = *(_OWORD *)record_byte_offset_2;
    *((_OWORD *)record_byte_offset + 1) = *((_OWORD *)record_byte_offset_2 + 1);
    *((_OWORD *)record_byte_offset + 2) = *((_OWORD *)record_byte_offset_2 + 2);
    *((_OWORD *)record_byte_offset + 3) = *((_OWORD *)record_byte_offset_2 + 3);
    *((_OWORD *)record_byte_offset + 4) = *((_OWORD *)record_byte_offset_2 + 4);
    *((_OWORD *)record_byte_offset + 5) = *((_OWORD *)record_byte_offset_2 + 5);
    *((_OWORD *)record_byte_offset + 6) = *((_OWORD *)record_byte_offset_2 + 6);
    record_byte_offset += 32;
    loaded_word = *((_OWORD *)record_byte_offset_2 + 7);
    record_byte_offset_2 += 32;
    *((_OWORD *)record_byte_offset - 1) = loaded_word;
    --remaining_count;
  }
  while ( remaining_count );
  state_word = g_1B0032400;
  *(_OWORD *)record_byte_offset = *(_OWORD *)record_byte_offset_2;
  *((_OWORD *)record_byte_offset + 1) = *((_OWORD *)record_byte_offset_2 + 1);
  *((_OWORD *)record_byte_offset + 2) = *((_OWORD *)record_byte_offset_2 + 2);
  *((_OWORD *)record_byte_offset + 3) = *((_OWORD *)record_byte_offset_2 + 3);
  *((_WORD *)record_byte_offset + 32) = *((_WORD *)record_byte_offset_2 + 32);
  *((_BYTE *)record_byte_offset + 66) = *((_BYTE *)record_byte_offset_2 + 66);
  if ( (a1 & 2) != 0 )
  {
    if ( !g_151042A2C )
    {
      for ( i = g_150F61184; i != state_word; g_150F61184 = i )
      {
        if ( !dword_140404A6C[5 * i + 468760167] )
        {
          scaled_index_3 = (int)dword_140404A6C[dword_140404A6C[5 * i + 468760168] + 70317269];
          if ( (_DWORD)scaled_index_3 != -1 )
          {
            dword_140404A6C[122 * scaled_index_3 + 70087121] = 1;
            LOWORD(i) = g_150F61184;
          }
        }
        i = ((_WORD)i + 1) & 0x3FF;
      }
    }
  }
  else if ( !g_151042A2C )
  {
    for ( j = g_1B0032404; j != state_word; g_1B0032404 = j )
    {
      scaled_index = dword_140404A6C[5 * j + 468760167];
      if ( scaled_index == 1 )
      {
        scaled_index_2 = (int)dword_140404A6C[dword_140404A6C[5 * j + 468760168] + 70317269];
        if ( (_DWORD)scaled_index_2 != -1 )
          dword_140404A6C[122 * scaled_index_2 + 70087121] = 1;
        *((_BYTE *)&g_1510419C0 + (int)dword_140404A6C[5 * j + 468760168]) = 0;
      }
      if ( !scaled_index )
        *((_BYTE *)&g_1510419C0 + (int)dword_140404A6C[5 * j + 468760168]) = 1;
      j = ((_WORD)j + 1) & 0x3FF;
    }
  }
  g_150F61184 = state_word;
  g_1510426F4 = g_151042658;
  g_15104265C = *(_OWORD *)&g_1510425C0;
  g_15104266C = g_1510425D0;
  g_15104267C = g_1510425E0;
  g_15104268C = g_1510425F0;
  g_15104269C = g_151042600;
  g_1510426AC = g_151042610;
  g_1510426BC = g_151042620;
  g_1510426CC = g_151042630;
  *(_QWORD *)&g_1510426EC = *(_QWORD *)&g_151042650;
  g_1510426DC = g_151042640;
  if ( (a1 & 1) != 0 )
  {
    ui_mouse_state_result = g_1B00323F8;
    shifted_bits = g_1B00323F4;
    masked_bits = g_1B00323F0;
    float_word = g_1B0032364;
    masked_bits_2 = *(unsigned int *)&g_1B0032360;
  }
  else
  {
    ui_mouse_state_result = sr_ui_mouse_state(&callee_output_word, &callee_output_word_2);
    masked_bits = ui_mouse_state_result & 1;
    shifted_bits = ((unsigned __int8)ui_mouse_state_result >> 2) & 1;
    g_1B00323F8 = ui_mouse_state_result;
    g_1B00323F0 = masked_bits;
    g_1B00323F4 = shifted_bits;
    *(float *)&masked_bits_2 = (float)((float)callee_output_word * (renderer_canvas_width))
                   / (float)(int)g_160FC47D8;
    *(unsigned int *)&g_1B0032360 = masked_bits_2;
    *(float *)&float_word = (float)((float)callee_output_word_2 * (renderer_canvas_height))
                   / (float)(int)g_160FC47DC;
    g_1B0032364 = float_word;
  }
  saved_loaded_word = g_150F61168;
  g_151042658 = ui_mouse_state_result;
  g_150F61084 = -1;
  g_150F61040 = 0;
  g_150F610CC = -1;
  g_150F61088 = 0;
  *(unsigned int *)&menu_x = 1082130432;
  *(unsigned int *)&menu_y = 1082130432;
  menu_vertical = 1;
  *(_OWORD *)&g_1510425C0 = *(_OWORD *)&g_1B0032360;
  g_1510425D0 = g_1B0032370;
  g_1510425E0 = g_1B0032380;
  g_1510425F0 = g_1B0032390;
  g_151042600 = g_1B00323A0;
  g_151042610 = g_1B00323B0;
  g_151042620 = g_1B00323C0;
  g_151042630 = g_1B00323D0;
  *(_QWORD *)&g_151042650 = *(_QWORD *)&g_1B00323F0;
  g_151042640 = g_1B00323E0;
  if ( g_150F61168 != -1 )
  {
    scaled_index_4 = 98LL * (int)g_150F61168;
    if ( (int)dword_140404A6C[scaled_index_4 + 70290891] < 3 )
    {
      saved_loaded_word = dword_140404A6C[scaled_index_4 + 70290894];
      g_150F61168 = saved_loaded_word;
    }
  }
  loaded_word_2 = -1;
  do
  {
    selection_flag = 0;
    iteration_count = 0;
    iteration_count_2 = 0;
    state_address = &g_1510281A0;
    do
    {
      if ( *(state_address - 2) == 3 && *state_address == loaded_word_2 )
      {
        ++iteration_count;
        dword_140404A6C[state_address[2] + 18215381] = iteration_count_2;
      }
      ++iteration_count_2;
      state_address += 98;
    }
    while ( iteration_count_2 < 256 );
    remaining_count_3 = iteration_count - 1;
    if ( iteration_count - 1 < 0 )
      break;
    if ( iteration_count < 4 )
      goto LABEL_163;
    remaining_count_4 = (unsigned __int64)iteration_count >> 2;
    state_address_2 = &dword_140404A6C[remaining_count_3 + 18215379];
    remaining_count_3 -= 4 * remaining_count_4;
    do
    {
      scaled_index_5 = 98LL * (int)state_address_2[2];
      if ( dword_140404A6C[scaled_index_5 + 70290891] == 3 )
      {
        weighted_sum = *(float *)&dword_140404A6C[scaled_index_5 + 70290973];
        if ( *(float *)&masked_bits_2 >= weighted_sum && *(float *)&masked_bits_2 < (float)(weighted_sum + *(float *)&dword_140404A6C[scaled_index_5 + 70290975]) )
        {
          weighted_sum_2 = *(float *)&dword_140404A6C[scaled_index_5 + 70290974];
          if ( *(float *)&float_word >= weighted_sum_2 && *(float *)&float_word < (float)(weighted_sum_2 + *(float *)&dword_140404A6C[scaled_index_5 + 70290976]) )
          {
            loaded_word_2 = state_address_2[2];
            selection_flag = 1;
          }
        }
      }
      scaled_index_6 = 98LL * (int)state_address_2[1];
      if ( dword_140404A6C[scaled_index_6 + 70290891] == 3 )
      {
        weighted_sum_3 = *(float *)&dword_140404A6C[scaled_index_6 + 70290973];
        if ( *(float *)&masked_bits_2 >= weighted_sum_3 && *(float *)&masked_bits_2 < (float)(weighted_sum_3 + *(float *)&dword_140404A6C[scaled_index_6 + 70290975]) )
        {
          weighted_sum_4 = *(float *)&dword_140404A6C[scaled_index_6 + 70290974];
          if ( *(float *)&float_word >= weighted_sum_4 && *(float *)&float_word < (float)(weighted_sum_4 + *(float *)&dword_140404A6C[scaled_index_6 + 70290976]) )
          {
            loaded_word_2 = state_address_2[1];
            selection_flag = 1;
          }
        }
      }
      scaled_index_7 = 98LL * (int)*state_address_2;
      if ( dword_140404A6C[scaled_index_7 + 70290891] == 3 )
      {
        weighted_sum_5 = *(float *)&dword_140404A6C[scaled_index_7 + 70290973];
        if ( *(float *)&masked_bits_2 >= weighted_sum_5 && *(float *)&masked_bits_2 < (float)(weighted_sum_5 + *(float *)&dword_140404A6C[scaled_index_7 + 70290975]) )
        {
          weighted_sum_6 = *(float *)&dword_140404A6C[scaled_index_7 + 70290974];
          if ( *(float *)&float_word >= weighted_sum_6 && *(float *)&float_word < (float)(weighted_sum_6 + *(float *)&dword_140404A6C[scaled_index_7 + 70290976]) )
          {
            loaded_word_2 = *state_address_2;
            selection_flag = 1;
          }
        }
      }
      scaled_index_8 = 98LL * (int)*(state_address_2 - 1);
      if ( dword_140404A6C[scaled_index_8 + 70290891] == 3 )
      {
        weighted_sum_7 = *(float *)&dword_140404A6C[scaled_index_8 + 70290973];
        if ( *(float *)&masked_bits_2 >= weighted_sum_7 && *(float *)&masked_bits_2 < (float)(weighted_sum_7 + *(float *)&dword_140404A6C[scaled_index_8 + 70290975]) )
        {
          weighted_sum_8 = *(float *)&dword_140404A6C[scaled_index_8 + 70290974];
          if ( *(float *)&float_word >= weighted_sum_8 && *(float *)&float_word < (float)(weighted_sum_8 + *(float *)&dword_140404A6C[scaled_index_8 + 70290976]) )
          {
            loaded_word_2 = *(state_address_2 - 1);
            selection_flag = 1;
          }
        }
      }
      state_address_2 -= 4;
      --remaining_count_4;
    }
    while ( remaining_count_4 );
    if ( remaining_count_3 >= 0 )
    {
LABEL_163:
      do
      {
        scaled_index_9 = 98LL * (int)dword_140404A6C[remaining_count_3 + 18215381];
        if ( dword_140404A6C[scaled_index_9 + 70290891] == 3 )
        {
          weighted_sum_9 = *(float *)&dword_140404A6C[scaled_index_9 + 70290973];
          if ( *(float *)&masked_bits_2 >= weighted_sum_9 && *(float *)&masked_bits_2 < (float)(weighted_sum_9 + *(float *)&dword_140404A6C[scaled_index_9 + 70290975]) )
          {
            weighted_sum_10 = *(float *)&dword_140404A6C[scaled_index_9 + 70290974];
            if ( *(float *)&float_word >= weighted_sum_10 && *(float *)&float_word < (float)(weighted_sum_10 + *(float *)&dword_140404A6C[scaled_index_9 + 70290976]) )
            {
              loaded_word_2 = dword_140404A6C[remaining_count_3 + 18215381];
              selection_flag = 1;
            }
          }
        }
        --remaining_count_3;
      }
      while ( remaining_count_3 >= 0 );
    }
  }
  while ( selection_flag );
  saved_iteration_count = g_150F61178;
  if ( g_151040998 == 3 )
    loaded_word_2 = g_1510409A0;
  g_150F61170 = loaded_word_2;
  if ( g_150F61178 != -1 )
  {
    if ( dword_140404A6C[122 * g_150F61178 + 70087113] != 3 )
      saved_iteration_count = -1;
    g_150F61178 = saved_iteration_count;
  }
  if ( masked_bits && !g_1510426EC || shifted_bits && !g_1510426F0 )
  {
    saved_loaded_word = loaded_word_2;
    state_address_3 = &g_150F61198;
    g_150F61168 = loaded_word_2;
    iteration_count_3 = 0;
    saved_loaded_word_2 = loaded_word_2;
    do
    {
      if ( *(state_address_3 - 2) == 3 && *state_address_3 == 6 )
      {
        if ( state_address_3[7] == loaded_word_2 )
          saved_iteration_count = iteration_count_3;
        g_150F61178 = saved_iteration_count;
      }
      ++iteration_count_3;
      state_address_3 += 122;
    }
    while ( iteration_count_3 < 1024 );
    if ( loaded_word_2 != -1 )
    {
      do
      {
        iteration_count_4 = 0;
        scaled_index_10 = 98LL * saved_loaded_word_2;
        state_address_4 = &g_1510281A8;
        table_value = dword_140404A6C[scaled_index_10 + 70290895];
        table_value_2 = dword_140404A6C[scaled_index_10 + 70290893];
        do
        {
          if ( (int)*(state_address_4 - 4) >= 2 && iteration_count_4 != saved_loaded_word_2 && *(state_address_4 - 2) == table_value_2 && (int)*state_address_4 < table_value )
            ++*state_address_4;
          ++iteration_count_4;
          state_address_4 += 98;
        }
        while ( iteration_count_4 < 256 );
        saved_loaded_word_2 = dword_140404A6C[scaled_index_10 + 70290893];
        dword_140404A6C[scaled_index_10 + 70290895] = 0;
      }
      while ( saved_loaded_word_2 != -1 );
      saved_loaded_word = g_150F61168;
    }
  }
  g_150F6116C = saved_loaded_word;
  if ( saved_loaded_word != -1 )
  {
    scaled_index_11 = 98LL * saved_loaded_word;
    if ( dword_140404A6C[scaled_index_11 + 70290972] )
      g_150F6116C = dword_140404A6C[scaled_index_11 + 70290894];
  }
  g_150F61180 = -1;
  buffer_cursor = &g_151041DC0;
  iteration_count_5 = 0;
  remaining_count_5 = 512;
  do
  {
    scaled_index_12 = (int)*buffer_cursor;
    if ( (_DWORD)scaled_index_12 != -1
      && ((int)dword_140404A6C[122 * scaled_index_12 + 70087113] < 3 || dword_140404A6C[122 * scaled_index_12 + 70087120] != iteration_count_5) )
    {
      *buffer_cursor = -1;
    }
    ++iteration_count_5;
    ++buffer_cursor;
  }
  while ( iteration_count_5 < 512 );
  state_address_5 = (float *)&g_150F611E8;
  iteration_count_6 = 0;
  saved_iteration_count_2 = g_150F61180;
  saved_iteration_count_3 = g_150F61174;
  do
  {
    if ( *((_DWORD *)state_address_5 - 22) == 3 && *((_DWORD *)state_address_5 - 13) == loaded_word_2 )
    {
      if ( *((_DWORD *)state_address_5 - 17) )
      {
        product_difference = *(state_address_5 - 1);
        if ( g_1510425C0 >= product_difference
          && g_1510425C0 < (float)(product_difference + state_address_5[1])
          && g_1510425C4 >= *state_address_5
          && g_1510425C4 < (float)(*state_address_5 + state_address_5[2])
          && (!g_151042650 || !g_1510426EC || saved_iteration_count_3 == iteration_count_6) )
        {
          g_150F61180 = iteration_count_6;
          saved_iteration_count_2 = iteration_count_6;
          if ( g_151042650 )
          {
            if ( !g_1510426EC )
              saved_iteration_count_3 = iteration_count_6;
            g_150F61174 = saved_iteration_count_3;
          }
        }
      }
    }
    ++iteration_count_6;
    state_address_5 += 122;
  }
  while ( iteration_count_6 < 1024 );
  if ( saved_iteration_count_2 != -1 )
  {
LABEL_126:
    if ( g_151042650 )
      goto LABEL_132;
    goto LABEL_127;
  }
  if ( g_151042650 )
  {
    if ( !g_1510426EC )
      saved_iteration_count_3 = -1;
    g_150F61174 = saved_iteration_count_3;
    goto LABEL_126;
  }
LABEL_127:
  *(_QWORD *)&g_1510426FC = -1;
  if ( saved_iteration_count_3 != -1 && !g_1510426EC )
  {
    scaled_index_13 = 122LL * saved_iteration_count_3;
    if ( (int)dword_140404A6C[scaled_index_13 + 70087113] < 3 || dword_140404A6C[scaled_index_13 + 70087115] - 3 > 2 )
      g_150F61174 = -1;
  }
LABEL_132:
  state_word_2 = g_150F61188;
  if ( g_150F61188 != -1 )
  {
    element_index = 0;
    rol4_result = 1;
    remaining_count_6 = 4;
    do
    {
      if ( (g_15104AA40 & rol4_result) == rol4_result && (g_15104AA44 & rol4_result) != rol4_result )
      {
        if ( dword_140404A6C[122 * (int)state_word_2 + 70087138 + element_index] != -1 )
          state_word_2 = dword_140404A6C[122 * (int)state_word_2 + 70087138 + element_index];
        g_150F61188 = state_word_2;
      }
      rol4_result = __ROL4__(rol4_result, 1);
      ++element_index;
      --remaining_count_6;
    }
    while ( remaining_count_6 );
    if ( (int)dword_140404A6C[122 * state_word_2 + 70087113] < 3 )
      state_word_2 = -1;
    g_150F61188 = state_word_2;
  }
  g_150F6118C = 0;
  if ( (g_15104AA40 & 0x10) != 0 )
    g_150F6118C = (g_15104AA44 & 0x10) == 0;
  g_15104AA44 = g_15104AA40;
  state_address_6 = &g_151028320;
  do
  {
    scaled_index_14 = *(state_address_6 - 98);
    if ( scaled_index_14 > 1 )
      *(state_address_6 - 98) = scaled_index_14 - 1;
    if ( (int)*state_address_6 > 1 )
      --*state_address_6;
    state_address_6 += 196;
    --remaining_count_2;
  }
  while ( remaining_count_2 );
  state_address_7 = &g_150F61378;
  do
  {
    scaled_index_15 = *(state_address_7 - 122);
    if ( scaled_index_15 > 1 )
      *(state_address_7 - 122) = scaled_index_15 - 1;
    if ( (int)*state_address_7 > 1 )
      --*state_address_7;
    state_address_7 += 244;
    --remaining_count_5;
  }
  while ( remaining_count_5 );
  if ( (int)g_151040998 > 0 )
    --g_151040998;
  result = g_1510411AC;
  g_151042A2C = 0;
  if ( (int)g_1510411AC > 0 )
    return --g_1510411AC;
  return result;
}
#undef callee_output_word
#undef callee_output_word_2

//----- (0000000140077230) ----------------------------------------------------
__int64 sub_140077230()
{
  return menu_end_panel();
}

//----- (000000014009FE00) ----------------------------------------------------
// Candidate gameplay/menu mouse-camera state handler: uses SDL relative mouse mode/state and menu actions.
__int64            gameplay_mouse_camera_state_candidate(int a1, __int64 a2, double a3)
{
  (void)a2;
  pause_input(a1, a3);
  return 0;
}

//----- (00000001400FCFF0) ----------------------------------------------------
__int64 sub_1400FCFF0()
{
  #ifdef SR_CLIENT_DEBUG_CONSOLE
  return menu_host(sr_debug_autostart, sr_debug_autostart_mode);
  #else
  return menu_host(NULL, NULL);
  #endif
}

//----- (00000001400FD300) ----------------------------------------------------
void sub_1400FD300()
{
  menu_servers();
}

//----- (00000001400FE760) ----------------------------------------------------
void sub_1400FE760()
{
  menu_mute_list();
}

//----- (0000000140118B70) ----------------------------------------------------
void            sub_140118B70(int a1)
{
  menu_player_actions(a1);
}

//----- (0000000140119050) ----------------------------------------------------
__int64            sub_140119050(int a1)
{
  return menu_bank(a1);
}

//----- (0000000140119220) ----------------------------------------------------
__int64            sub_140119220(int a1)
{
  menu_catalog(a1);
  return 0;
}

//----- (0000000140119F70) ----------------------------------------------------
__int64            sub_140119F70(int a1)
{
  menu_world_actions(a1);
  return 0;
}

//----- (000000014011A330) ----------------------------------------------------
void            sub_14011A330(int a1)
{
  menu_shop(a1);
}

//----- (000000014011AA20) ----------------------------------------------------
__int64            sub_14011AA20(int a1)
{
  return menu_trade(a1);
}

//----- (000000014011AB60) ----------------------------------------------------
void            sub_14011AB60(int a1)
{
  menu_car_sale(a1);
}

//----- (000000014011ACC0) ----------------------------------------------------
__int64            sub_14011ACC0(int a1)
{
  return menu_team_choices(a1);
}

