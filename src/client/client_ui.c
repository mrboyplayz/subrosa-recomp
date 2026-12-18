#include "shared_client.h"
#include "../engine/client_startup.h"
#include "../engine/font_load.h"
#include "../engine/menu_launch.h"
#include "../engine/menu_draw.h"
#include "../engine/menu.h"

// 14006D660: inconsistent variable size for 'xmm0_8.8'
// 14006D660: inconsistent variable size for 'xmm1_8.8'

unsigned sr_text_float_bits(float value){unsigned bits;memcpy(&bits,&value,4);return bits;}

float sr_text_bits_float(unsigned bits){float value;memcpy(&value,&bits,4);return value;}

void sr_text_draw_recovered(char *text,float x,float y,float size,unsigned flags,
 float red,float green,float blue,float alpha,const uint64 *arguments)
{
 /* sr_CSDrawText (0x14006D930) with its variadic arguments as 8-byte slots:
    src/engine/text.c. */
 extern void text_draw(const char *format, float x, float y, float size, int flags,
                       float red, float green, float blue, float alpha, const unsigned long long *arguments);
 static const unsigned long long no_arguments[8];
 text_draw(text, x, y, size, (int)flags, red, green, blue, alpha,
           arguments ? (const unsigned long long *)arguments : no_arguments);
}

//----- (000000014006F8D0) ----------------------------------------------------
// Immediate-mode combo-box helper. Widget type code 10; stores current index pointer, item table, and item count; mouse wheel changes selection.
__int64            sr_DrawMenuList(
        unsigned __int8 *a1,
        float a2,
        float a3,
        float a4,
        unsigned int a5,
        int a6,
        unsigned int *a7,
        __int64 a8,
        unsigned int a9,
        unsigned int a10)
{
  unsigned int text_label_id_result;
  signed int menu_allocate_widget_result;
  signed int saved_menu_allocate_widget_result;
  __int64 scaled_index;
  unsigned int loaded_word;
  bool comparison_result;
  int *loaded_record_pointer;
  bool comparison_result_2;
  signed int integer_sum;
  _DWORD *loaded_record_pointer_2;
  unsigned int masked_bits;
  unsigned int masked_bits_2;
  unsigned int masked_bits_3;
  int masked_bits_4;
  int saved_masked_bits;
  __int64 masked_bits_5;
  unsigned int table_value;
  unsigned int state_word;

  text_label_id_result = sr_text_label_id(a1, (g_150F61084 << 8) + (g_150F610CC << 16));
  menu_allocate_widget_result = sr_menu_allocate_widget(
          text_label_id_result,
          menu_x,
          menu_y,
          a4,
          a5,
          g_150F610E8);
  saved_menu_allocate_widget_result = menu_allocate_widget_result;
  if ( menu_vertical )
  {
    menu_y = menu_y + (float)(*(float *)&a5 + 4.0);
  }
  else
  {
    menu_row_height = *(float *)&a5 + 4.0;
    menu_x = menu_x + (float)(a4 + 4.0);
  }
  menu_last_widget = menu_allocate_widget_result;
  scaled_index = 122LL * menu_allocate_widget_result;
  dword_140404A6C[scaled_index + 70087115] = 10;
  *(_QWORD *)&dword_140404A6C[scaled_index + 70087223] = (uint64)(uintptr_t)(a7);
  loaded_word = *a7;
  *(float *)&dword_140404A6C[scaled_index + 70087225] = a4;
  dword_140404A6C[scaled_index + 70087226] = a5;
  dword_140404A6C[scaled_index + 70087222] = loaded_word;
  *(_QWORD *)&dword_140404A6C[scaled_index + 70087217] = a8;
  dword_140404A6C[scaled_index + 70087219] = a9;
  dword_140404A6C[scaled_index + 70087220] = a10;
  sr_text_copy_visible_label((__int64)&dword_140404A6C[scaled_index + 70087151], (char *)a1);
  if ( saved_menu_allocate_widget_result == g_150F61180 )
  {
    if ( (int)dword_140404A6C[scaled_index + 70087220] <= 0 )
    {
      **(_DWORD **)&dword_140404A6C[scaled_index + 70087223] = 0;
    }
    else
    {
      comparison_result = (signed int)g_160FC481C <= 0;
      if ( (g_160FC481C & 0x80000000) != 0 )
      {
        do
        {
          --**(_DWORD **)&dword_140404A6C[scaled_index + 70087223];
          loaded_record_pointer = *(int **)&dword_140404A6C[scaled_index + 70087223];
          if ( *loaded_record_pointer < 0 )
            *loaded_record_pointer = dword_140404A6C[scaled_index + 70087220] - 1;
          comparison_result_2 = (signed int)(g_160FC481C + 1) < 0;
          integer_sum = ++g_160FC481C;
        }
        while ( comparison_result_2 );
        comparison_result = integer_sum <= 0;
      }
      if ( !comparison_result )
      {
        do
        {
          ++**(_DWORD **)&dword_140404A6C[scaled_index + 70087223];
          loaded_record_pointer_2 = *(_DWORD **)&dword_140404A6C[scaled_index + 70087223];
          if ( *loaded_record_pointer_2 >= (signed int)dword_140404A6C[scaled_index + 70087220] )
            *loaded_record_pointer_2 = 0;
          --g_160FC481C;
        }
        while ( (int)g_160FC481C > 0 );
      }
    }
  }
  if ( !g_151042650
    && g_1510426EC
    && saved_menu_allocate_widget_result == g_150F61180
    && saved_menu_allocate_widget_result == g_150F61174 )
  {
    dword_140404A6C[scaled_index + 70087215] = 1;
  }
  if ( !dword_140404A6C[scaled_index + 70087215] )
    return dword_140404A6C[scaled_index + 70087215];
  masked_bits = *(unsigned int *)&menu_y;
  masked_bits_2 = *(unsigned int *)&menu_x;
  if ( (int)g_151042810 < 16 )
  {
    dword_140404A6C[2 * g_151042810 + 70317930] = *(unsigned int *)&menu_x;
    dword_140404A6C[2 * g_151042810++ + 70317931] = *(unsigned int *)&menu_y;
  }
  masked_bits_3 = *(unsigned int *)&menu_row_height;
  *(unsigned int *)&menu_y = masked_bits;
  *(unsigned int *)&menu_x = masked_bits_2;
  masked_bits_4 = sub_140071C20(
          "cs_combobox",
          *(float *)&masked_bits_2,
          (float)(*(float *)&masked_bits - *(float *)&a5) - g_150F610EC,
          (float)(g_150F610EC + a2) + 16.0,
          COERCE_UNSIGNED_INT(g_150F610EC + a3),
          1095761920,
          1792);
  *(_QWORD *)&menu_x = 0;
  saved_masked_bits = masked_bits_4;
  masked_bits_5 = *(_QWORD *)&dword_140404A6C[scaled_index + 70087149];
  if ( masked_bits_5 )
  {
    table_value = dword_140404A6C[scaled_index + 70087147];
    g_150F61108 = dword_140404A6C[scaled_index + 70087146];
    g_150F6110C = table_value;
    g_150F61110 = masked_bits_5;
  }
  if ( (unsigned int)sub_1400707C0(a1, a2 + 16.0, a3, a4, a5, 0, a7, a8, a9, a10) )
    dword_140404A6C[scaled_index + 70087215] = 0;
  sub_140077230();
  state_word = g_151042810;
  if ( (int)g_151042810 > 0 )
  {
    --g_151042810;
    *(unsigned int *)&menu_x = dword_140404A6C[2 * (state_word - 1) + 70317930];
    *(unsigned int *)&menu_y = dword_140404A6C[2 * (state_word - 1) + 70317931];
  }
  *(unsigned int *)&menu_row_height = masked_bits_3;
  if ( saved_masked_bits != -1 && g_150F61168 == saved_masked_bits )
    return dword_140404A6C[scaled_index + 70087215];
  dword_140404A6C[scaled_index + 70087215] = 0;
  return 0;
}

//----- (0000000140070060) ----------------------------------------------------
// Immediate-mode text entry helper. Widget type code 5; stores text buffer pointer and length bounds.
__int64            sr_DrawMenuTextBox(unsigned __int8 *a1, __int64 a2, unsigned int a3, unsigned int a4)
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
  dword_140404A6C[scaled_index + 70087115] = 5;
  *(_QWORD *)&dword_140404A6C[scaled_index + 70087217] = a2;
  dword_140404A6C[scaled_index + 70087219] = a3;
  dword_140404A6C[scaled_index + 70087220] = a4;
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

// 1400713C6: conditional instruction was optimized away because rcx.8<100000000u

//----- (0000000140072450) ----------------------------------------------------
void               sr_DrawMenu(char a1)
{
  menu_present(a1);
}

//----- (0000000140078610) ----------------------------------------------------
__int64            ui_load_base_assets_candidate(unsigned int a1,      char *a2, int a3)
{
  return font_load_bitmap(a1, a2, a3);
}

//----- (0000000140079140) ----------------------------------------------------
__int64            ui_reload_mouse_texture_candidate(unsigned int a1,      char *a2)
{
  font_load_truetype(a1, a2);
  return 0;
}

//----- (00000001400FE1B0) ----------------------------------------------------
void sub_1400FE1B0()
{
  #ifdef SR_CLIENT_DEBUG_CONSOLE
  menu_main(sr_debug_autostart, sr_debug_autostart_mode, sr_debug_stage);
  #else
  menu_main(NULL, NULL, NULL);
  #endif
}

//----- (00000001400FEB50) ----------------------------------------------------
// Candidate options menu builder: Back, Fullscreen, V-Sync, Frame Smoothing, Sprite Models, Invert Mouse, advanced inventory, audio selectors.
void ui_build_options_menu_candidate()
{
  client_options();
}
