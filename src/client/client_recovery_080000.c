#include "shared_client.h"
#include "../engine/world_images.h"
#include "../engine/scoreboard.h"
#include "../engine/hud_debug.h"
#include "../engine/menu_screens.h"
#include "../engine/render_scene_hud.h"
#include "../engine/gpu_buffers.h"
#include "../engine/texture_solid.h"
#include "../engine/renderer_state.h"
#include "../engine/gl_loader.h"
#include "../engine/math_random_double.h"
#include "../engine/disk.h"

//----- (00000001400802F0) ----------------------------------------------------
void            sub_1400802F0(int a1)
{
  __int64 player_record_offset;
  int iteration_count;
  unsigned int *state_address;
  __int64 table_value;
  __int64 scaled_index;
  __int64 table_value_2;
  __int64 scaled_index_2;

  player_record_offset = 3597LL * a1;
  if ( !dword_140404A6C[player_record_offset + 71859139] )
  {
    sub_1400F3B30(a1);
    sub_14011AF80(a1, dword_140404A6C[player_record_offset + 71856288]);
    if ( (unsigned int)a1 <= 0xFF )
      sub_14011AF80(a1, dword_140404A6C[player_record_offset + 71856288]);
    iteration_count = 0;
    state_address = &g_183EBFDC4;
    do
    {
      if ( *state_address == a1 )
      {
        if ( game_type == 4 )
          sub_140194C10(iteration_count);
        *state_address = -1;
        state_address[5654] = 0;
      }
      ++iteration_count;
      state_address += 5873;
    }
    while ( iteration_count < 6 );
    table_value = (int)dword_140404A6C[player_record_offset + 71856268];
    if ( (_DWORD)table_value != -1 )
    {
      scaled_index = 28 * table_value;
      dword_140404A6C[scaled_index + 134050374] = dword_140404A6C[player_record_offset + 71856272];
      dword_140404A6C[scaled_index + 134050375] = dword_140404A6C[player_record_offset + 71856275];
      dword_140404A6C[scaled_index + 134050376] = dword_140404A6C[player_record_offset + 71856276];
      dword_140404A6C[scaled_index + 134050377] = dword_140404A6C[player_record_offset + 71856291];
    }
  }
  table_value_2 = (int)dword_140404A6C[player_record_offset + 71856292];
  if ( (_DWORD)table_value_2 != -1 )
  {
    scaled_index_2 = 7166 * table_value_2;
    if ( dword_140404A6C[7166 * table_value_2 + 280651305] == a1 )
    {
      dword_140404A6C[scaled_index_2 + 280651306] = dword_140404A6C[player_record_offset + 71856268];
      dword_140404A6C[scaled_index_2 + 280651305] = -1;
    }
  }
  dword_140404A6C[player_record_offset + 71856253] = 0;
  sr_event_player_update(a1);
}

//----- (00000001400805E0) ----------------------------------------------------
__int64            sub_1400805E0(int a1)
{
  __int64 input_value;
  __int64 result;

  input_value = a1;
  result = closesocket_sr((int)dword_140404A6C[input_value + 289301078]);
  dword_140404A6C[input_value + 289301070] = 0;
  return result;
}

//----- (0000000140080720) ----------------------------------------------------
__int64            sub_140080720(int a1, int a2, __int64 a3)
{
  unsigned int element_index;
  __int64 record_word_offset;
  int table_value;
  unsigned int *i;
  unsigned int *state_address;
  __int64 integer_difference;
  int loaded_word;
  int loaded_word_2;

  element_index = 1;
  record_word_offset = 2570LL * a1;
  table_value = dword_140404A6C[record_word_offset + 275753047];
  if ( table_value <= 1 )
    return 0xFFFFFFFFLL;
  for ( i = &dword_140404A6C[record_word_offset + 275753055]; ; i += 4 )
  {
    if ( *i == a2 )
    {
      state_address = &dword_140404A6C[4 * element_index + 275753048 + record_word_offset];
      integer_difference = a3 - (_QWORD)state_address;
      do
      {
        loaded_word = *((unsigned __int8 *)state_address + integer_difference);
        loaded_word_2 = *(unsigned __int8 *)state_address - loaded_word;
        if ( loaded_word_2 )
          break;
        state_address = (unsigned int *)((char *)state_address + 1);
      }
      while ( loaded_word );
      if ( !loaded_word_2 )
        break;
    }
    if ( (int)++element_index >= table_value )
      return 0xFFFFFFFFLL;
  }
  return element_index;
}

//----- (0000000140080820) ----------------------------------------------------
__int64            sub_140080820(int a1, int a2, __int64 a3)
{
    return disk_find_file(a1, (uint32_t)a2, (const char *)a3);
}

//----- (00000001400808E0) ----------------------------------------------------
__int64 sub_1400808E0()
{
  hud_debug();
  return 0;
}


//----- (00000001400814D0) ----------------------------------------------------
__int64            sub_1400814D0(int a1, int a2)
{
  menu_player_card(a1, a2);
  return 0;
}


//----- (0000000140081B60) ----------------------------------------------------
void            sub_140081B60(int a1)
{
  menu_waveform(a1);
}

//----- (0000000140081CC0) ----------------------------------------------------
__m128            sub_140081CC0(__int64 a1, float *a2, float a3, float a4, float a5)
{
  __int128 limited_value;
  float scaled_value;
  float weighted_sum;
  float squared_value;
  float square_root;
  float scaled_ratio;
  float scaled_ratio_2;

  limited_value = *(unsigned int *)(a1 + 4);
  scaled_value = *(float *)a1;
  weighted_sum = *(float *)(a1 + 8);
  squared_value = (float)((float)(scaled_value * scaled_value) + (float)(*(float *)&limited_value * *(float *)&limited_value)) + (float)(weighted_sum * weighted_sum);
  square_root = fsqrt(squared_value);
  if ( square_root == 0.0 )
  {
    scaled_ratio = 0.0;
    limited_value = 0;
    scaled_ratio_2 = 0.0;
  }
  else
  {
    scaled_ratio = scaled_value * (float)(1.0 / square_root);
    *(float *)&limited_value = *(float *)&limited_value * (float)(1.0 / square_root);
    scaled_ratio_2 = weighted_sum * (float)(1.0 / square_root);
  }
  *(float *)&limited_value = fminf(
                    fmaxf(
                      (float)((float)((float)((float)((float)((float)((float)(*(float *)&limited_value * a2[1]) + (float)(scaled_ratio * *a2))
                                                            + (float)(scaled_ratio_2 * a2[2]))
                                                    * a3)
                                            * a4)
                                    * -0.75)
                            * squared_value)
                    / a5,
                      square_root * -0.125),
                    square_root * 0.125);
  return (__m128)limited_value;
}

//----- (0000000140084950) ----------------------------------------------------
void sub_140084950()
{
  menu_editor_legend();
}

//----- (0000000140084EB0) ----------------------------------------------------
__int64 sub_140084EB0()
{
  scoreboard_eliminator();
  return 0;
}


//----- (0000000140088C00) ----------------------------------------------------
void sub_140088C00()
{
  menu_spectator();
}

//----- (0000000140088F80) ----------------------------------------------------
double sub_140088F80()
{
  menu_network_stats();
  return 0.0;
}

//----- (0000000140089430) ----------------------------------------------------
void sub_140089430()
{
  scoreboard_standings();
}

// 140089DCC: conditional instruction was optimized away because ebx.4>=8
// 140089DC6: mask 0x80000007 is shortened because ebx.4 <= 0x7FFFFFFF

//----- (000000014008A110) ----------------------------------------------------
__int64 sub_14008A110()
{
  scoreboard_stocks();
  return 0;
}


// 14008ABBF: conditional instruction was optimized away because ebx.4>=8
// 14008ABB9: mask 0x80000007 is shortened because ebx.4 <= 0x7FFFFFFF

//----- (000000014008B050) ----------------------------------------------------
__int64 sub_14008B050()
{
  scoreboard_totals();
  return 0;
}


// 14008B1AD: conditional instruction was optimized away because ecx.4==1
// 14008B2A0: conditional instruction was optimized away because esi.4<2u
// 14008B9EF: conditional instruction was optimized away because ebx.4>=8
// 14008B9E9: mask 0x80000007 is shortened because ebx.4 <= 0x7FFFFFFF

//----- (000000014008BE70) ----------------------------------------------------
// local variable allocation has failed, the output may be wrong!
__m128            sub_14008BE70(__int64 a1, double a2, double a3, double a4)
{
  return _mm_set_ss(menu_multiline((const char *)a1, menu_coordinate(a2), menu_coordinate(a3), menu_coordinate(a4)));
}

// 14008BE70: inconsistent variable size for 'xmm2_8.8'

//----- (000000014008C030) ----------------------------------------------------
void sub_14008C030()
{
  int iteration_count;
  unsigned int *state_address;
  __int64 i;
  int loaded_word;
  signed int iteration_count_2;
  __int64 j;
  __int64 scaled_index;
  __int64 scaled_index_2;
  __int64 masked_bits;
  __int64 scaled_index_3;
  unsigned int rand_result;
  __int64 packed_word_bits;
  __int64 saved_packed_word_bits;

  iteration_count = 0;
  if ( (int)item_block_region_count > 0 )
  {
    state_address = &g_1760D202C;
    for ( i = 0; ; i += 4673 )
    {
      if ( *(state_address - 12925) == 3 )
      {
        loaded_word = *state_address;
        iteration_count_2 = 0;
        for ( j = 0; iteration_count_2 < (int)*state_address; loaded_word = *state_address )
        {
          if ( (rand() & 7) != 0 )
          {
            ++iteration_count_2;
            ++j;
          }
          else
          {
            scaled_index = (int)*state_address;
            *state_address = scaled_index - 1;
            scaled_index_2 = 3 * (i + scaled_index);
            masked_bits = *(_QWORD *)&dword_140404A6C[3 * i + 225654126 + 3 * scaled_index];
            scaled_index_3 = 3 * (i + j);
            *(_QWORD *)&dword_140404A6C[scaled_index_3 + 225654129] = masked_bits;
            dword_140404A6C[scaled_index_3 + 225654131] = dword_140404A6C[scaled_index_2 + 225654128];
          }
        }
        if ( loaded_word < 8 )
          break;
      }
LABEL_24:
      ++iteration_count;
      state_address += 14019;
      if ( iteration_count >= (int)item_block_region_count )
        return;
    }
    while ( 1 )
    {
      rand_result = rand() & 0xF;
      if ( rand_result < 2 )
        break;
      if ( rand_result >= 6 )
      {
        if ( rand_result < 0xA )
        {
          packed_word_bits = 15;
          goto LABEL_22;
        }
        if ( rand_result < 0xD )
        {
          packed_word_bits = 9;
          goto LABEL_22;
        }
        if ( rand_result < 0xF )
        {
          packed_word_bits = 6;
          goto LABEL_22;
        }
        LODWORD(packed_word_bits) = 4;
        saved_packed_word_bits = 4;
        if ( (rand() & 0xF) == 0 )
        {
          packed_word_bits = 5;
          goto LABEL_22;
        }
      }
      else
      {
        LODWORD(packed_word_bits) = 0;
        saved_packed_word_bits = 0;
      }
LABEL_23:
      dword_140404A6C[3 * i + 225654129 + 3 * (int)*state_address] = packed_word_bits;
      dword_140404A6C[3 * i + 225654130 + 3 * (int)*state_address] = dword_140404A6C[24944 * saved_packed_word_bits + 346707730];
      dword_140404A6C[3 * i + 225654131 + 3 * (int)(*state_address)++] = rand() % 6;
      if ( (int)*state_address >= 8 )
        goto LABEL_24;
    }
    packed_word_bits = 7;
LABEL_22:
    saved_packed_word_bits = packed_word_bits;
    goto LABEL_23;
  }
}

//----- (000000014008C1F0) ----------------------------------------------------
void sub_14008C1F0()
{
  unsigned int *record_byte_offset;
  unsigned int *record_byte_offset_2;
  unsigned int rand_result;
  __int64 packed_word_bits;
  __int64 saved_packed_word_bits;

  record_byte_offset = &g_19021F244;
  record_byte_offset_2 = &g_19021F244;
  do
  {
    if ( *record_byte_offset_2 )
    {
      if ( (rand() & 7) == 0 )
        *record_byte_offset_2 = 0;
    }
    record_byte_offset_2 += 4;
  }
  while ( (__int64)record_byte_offset_2 < (__int64)&g_19021F2C4 );
  do
  {
    if ( *record_byte_offset )
      goto LABEL_21;
    rand_result = rand() & 0xF;
    if ( rand_result < 2 )
    {
      packed_word_bits = 7;
LABEL_19:
      saved_packed_word_bits = packed_word_bits;
      goto LABEL_20;
    }
    if ( rand_result >= 6 )
    {
      if ( rand_result < 0xA )
      {
        packed_word_bits = 15;
        goto LABEL_19;
      }
      if ( rand_result < 0xD )
      {
        packed_word_bits = 9;
        goto LABEL_19;
      }
      if ( rand_result < 0xF )
      {
        packed_word_bits = 6;
        goto LABEL_19;
      }
      LODWORD(packed_word_bits) = 4;
      saved_packed_word_bits = 4;
      if ( (rand() & 0xF) == 0 )
      {
        packed_word_bits = 5;
        goto LABEL_19;
      }
    }
    else
    {
      LODWORD(packed_word_bits) = 0;
      saved_packed_word_bits = 0;
    }
LABEL_20:
    *record_byte_offset = 1;
    record_byte_offset[1] = packed_word_bits;
    record_byte_offset[3] = dword_140404A6C[24944 * saved_packed_word_bits + 346707730];
    record_byte_offset[2] = rand() % 6;
LABEL_21:
    record_byte_offset += 4;
  }
  while ( (__int64)record_byte_offset < (__int64)&g_19021F2C4 );
}

//----- (000000014008C310) ----------------------------------------------------
unsigned int *sub_14008C310()
{
  unsigned int *result;
  signed int cached_item_block_region_count;
  signed int iteration_count;
  unsigned int state_word;
  __int64 running_total;
  unsigned int state_word_2;
  unsigned int state_word_3;
  unsigned int state_word_4;
  unsigned int state_word_5;
  unsigned int state_word_6;
  unsigned int state_word_7;
  unsigned int state_word_8;
  unsigned int state_word_9;
  __int64 scaled_index;
  __int64 scaled_index_2;
  __int64 scaled_index_3;
  __int64 scaled_index_4;
  __int64 scaled_index_5;
  __int64 scaled_index_6;
  __int64 scaled_index_7;
  __int64 scaled_index_8;
  __int64 scaled_index_9;
  unsigned int state_word_10;
  __int64 scaled_index_10;
  __int64 scaled_index_11;
  _UNKNOWN *retaddr;

  result = (unsigned int *)&retaddr;
  cached_item_block_region_count = item_block_region_count;
  iteration_count = 0;
  if ( (int)item_block_region_count > 0 )
  {
    state_word = g_182A8F6E4;
    running_total = 0;
    state_word_2 = g_182A8CF44;
    state_word_3 = g_182A893D4;
    state_word_4 = g_182A8A7A4;
    state_word_5 = g_182A8BB74;
    state_word_6 = g_182A830C4;
    state_word_7 = g_182A81CF4;
    result = &g_1760D202C;
    state_word_8 = g_182A88004;
    state_word_9 = g_182A86C34;
    do
    {
      if ( *(result - 12925) == 8 )
      {
        *result = 0;
        result[1] = 11;
        dword_140404A6C[3 * running_total + 225654130] = state_word_5;
        dword_140404A6C[3 * running_total + 225654131 + 3 * (int)*result] = 0;
        scaled_index = (int)*result;
        *result = scaled_index + 1;
        dword_140404A6C[3 * running_total + 225654132 + 3 * scaled_index] = 12;
        dword_140404A6C[3 * running_total + 225654130 + 3 * (int)*result] = state_word_2;
        dword_140404A6C[3 * running_total + 225654131 + 3 * (int)*result] = 0;
        scaled_index_2 = (int)*result;
        *result = scaled_index_2 + 1;
        dword_140404A6C[3 * running_total + 225654132 + 3 * scaled_index_2] = 7;
        dword_140404A6C[3 * running_total + 225654130 + 3 * (int)*result] = state_word_9;
        dword_140404A6C[3 * running_total + 225654131 + 3 * (int)*result] = 0;
        scaled_index_3 = (int)*result;
        *result = scaled_index_3 + 1;
        dword_140404A6C[3 * running_total + 225654132 + 3 * scaled_index_3] = 8;
        dword_140404A6C[3 * running_total + 225654130 + 3 * (int)*result] = state_word_8;
        dword_140404A6C[3 * running_total + 225654131 + 3 * (int)*result] = 0;
        scaled_index_4 = (int)*result;
        *result = scaled_index_4 + 1;
        dword_140404A6C[3 * running_total + 225654132 + 3 * scaled_index_4] = 1;
        dword_140404A6C[3 * running_total + 225654130 + 3 * (int)*result] = g_182A7F554;
        dword_140404A6C[3 * running_total + 225654131 + 3 * (int)*result] = 0;
        scaled_index_5 = (int)*result;
        *result = scaled_index_5 + 1;
        dword_140404A6C[3 * running_total + 225654132 + 3 * scaled_index_5] = 2;
        dword_140404A6C[3 * running_total + 225654130 + 3 * (int)*result] = g_182A80924;
        dword_140404A6C[3 * running_total + 225654131 + 3 * (int)*result] = 0;
        scaled_index_6 = (int)*result;
        *result = scaled_index_6 + 1;
        dword_140404A6C[3 * running_total + 225654132 + 3 * scaled_index_6] = 3;
        dword_140404A6C[3 * running_total + 225654130 + 3 * (int)*result] = state_word_7;
        dword_140404A6C[3 * running_total + 225654131 + 3 * (int)*result] = 0;
        scaled_index_7 = (int)*result;
        *result = scaled_index_7 + 1;
        dword_140404A6C[3 * running_total + 225654132 + 3 * scaled_index_7] = 4;
        dword_140404A6C[3 * running_total + 225654130 + 3 * (int)*result] = state_word_6;
        dword_140404A6C[3 * running_total + 225654131 + 3 * (int)*result] = 0;
        scaled_index_8 = (int)*result;
        *result = scaled_index_8 + 1;
        dword_140404A6C[3 * running_total + 225654132 + 3 * scaled_index_8] = 9;
        dword_140404A6C[3 * running_total + 225654130 + 3 * (int)*result] = state_word_3;
        dword_140404A6C[3 * running_total + 225654131 + 3 * (int)*result] = 0;
        scaled_index_9 = (int)*result;
        *result = scaled_index_9 + 1;
        dword_140404A6C[3 * running_total + 225654132 + 3 * scaled_index_9] = 10;
        dword_140404A6C[3 * running_total + 225654130 + 3 * (int)*result] = state_word_4;
        state_word_10 = g_182A8E314;
        dword_140404A6C[3 * running_total + 225654131 + 3 * (int)*result] = 0;
        scaled_index_10 = (int)*result;
        *result = scaled_index_10 + 1;
        dword_140404A6C[3 * running_total + 225654132 + 3 * scaled_index_10] = 14;
        dword_140404A6C[3 * running_total + 225654130 + 3 * (int)*result] = state_word;
        dword_140404A6C[3 * running_total + 225654131 + 3 * (int)*result] = 0;
        scaled_index_11 = (int)*result;
        *result = scaled_index_11 + 1;
        dword_140404A6C[3 * running_total + 225654132 + 3 * scaled_index_11] = 13;
        dword_140404A6C[3 * running_total + 225654130 + 3 * (int)*result] = state_word_10;
        dword_140404A6C[3 * running_total + 225654131 + 3 * (int)(*result)++] = 0;
        cached_item_block_region_count = item_block_region_count;
      }
      ++iteration_count;
      running_total += 4673;
      result += 14019;
    }
    while ( iteration_count < cached_item_block_region_count );
  }
  return result;
}

//----- (000000014008C810) ----------------------------------------------------
__int64 sub_14008C810()
{
  float *state_address;
  unsigned int *state_address_2;
  int i;
  int loaded_word;
  int *state_address_3;
  __int64 remaining_count;
  float product_difference;
  int integer_quotient;
  int integer_quotient_2;
  int integer_quotient_3;
  int integer_quotient_4;
  float weighted_sum;
  unsigned int *state_address_4;
  __int64 result;
  int j;
  __int64 saved_record_byte_offset;
  int saved_weighted_sum;
  int *state_address_5;
  __int64 record_byte_offset;
  __int64 remaining_count_2;
  float weighted_sum_2;
  float weighted_sum_3;
  float weighted_sum_4;
  float weighted_sum_5;
  __int64 running_total;
  unsigned int *buffer_cursor;
  unsigned __int64 running_total_2;
  unsigned int *state_address_6;
  __int64 remaining_count_3;
  unsigned int *buffer_cursor_2;
  int scaled_index;
  __int64 scaled_index_2;

  state_address = (float *)&g_19021F0C4;
  state_address_2 = &g_183EBFDBC;
  for ( i = 0; i < 3; ++i )
  {
    loaded_word = *state_address_2;
    state_address_3 = (int *)&g_151620CA8;
    remaining_count = 64;
    product_difference = (float)((float)(int)*state_address_2 * 0.0099999998) - 0.5;
    do
    {
      if ( *(state_address_3 - 18) && *state_address_3 > 0 && state_address_3[15] == i )
      {
        integer_quotient = loaded_word / 2;
        if ( product_difference >= 1.0 && state_address_3[18] )
          integer_quotient = (int)(float)((float)((float)((float)state_address_3[17] * *state_address) * (float)(product_difference * 0.001)) + (float)integer_quotient);
        state_address_3[1] += 150 + integer_quotient;
      }
      if ( state_address_3[3579] && state_address_3[3597] > 0 && state_address_3[3612] == i )
      {
        integer_quotient_2 = loaded_word / 2;
        if ( product_difference >= 1.0 && state_address_3[3615] )
          integer_quotient_2 = (int)(float)((float)((float)((float)state_address_3[3614] * *state_address) * (float)(product_difference * 0.001)) + (float)integer_quotient_2);
        state_address_3[3598] += 150 + integer_quotient_2;
      }
      if ( state_address_3[7176] && state_address_3[7194] > 0 && state_address_3[7209] == i )
      {
        integer_quotient_3 = loaded_word / 2;
        if ( product_difference >= 1.0 && state_address_3[7212] )
          integer_quotient_3 = (int)(float)((float)((float)((float)state_address_3[7211] * *state_address) * (float)(product_difference * 0.001)) + (float)integer_quotient_3);
        state_address_3[7195] += 150 + integer_quotient_3;
      }
      if ( state_address_3[10773] && state_address_3[10791] > 0 && state_address_3[10806] == i )
      {
        integer_quotient_4 = loaded_word / 2;
        if ( product_difference >= 1.0 && state_address_3[10809] )
          integer_quotient_4 = (int)(float)((float)((float)((float)state_address_3[10808] * *state_address) * (float)(product_difference * 0.001)) + (float)integer_quotient_4);
        state_address_3[10792] += 150 + integer_quotient_4;
      }
      state_address_3 += 14388;
      --remaining_count;
    }
    while ( remaining_count );
    weighted_sum = (float)((float)(product_difference * 0.0049999999) + 1.0) * *state_address;
    if ( weighted_sum >= 10.0 )
    {
      *state_address = weighted_sum;
      if ( weighted_sum >= 500.0 )
      {
        state_address_4 = &g_151620CEC;
        *state_address = weighted_sum * 0.2;
        do
        {
          if ( *(state_address_4 - 35) && *(state_address_4 - 2) == i )
            *state_address_4 *= 5;
          state_address_4 += 3597;
        }
        while ( (__int64)state_address_4 < (__int64)&g_1519A40EC );
      }
    }
    else
    {
      *state_address = 10.0;
    }
    state_address_2 += 5873;
    state_address += 6;
  }
  result = (__int64)&g_151620CF0;
  do
  {
    if ( *(_DWORD *)(result - 144) )
      *(_DWORD *)result = 0;
    if ( *(_DWORD *)(result + 14244) )
      *(_DWORD *)(result + 14388) = 0;
    result += 28776;
  }
  while ( result < (__int64)&g_1519A40F0 );
  for ( j = 0; j < 3; ++j )
  {
    saved_record_byte_offset = -1;
    saved_weighted_sum = 1000;
    state_address_5 = (int *)&g_151620CA8;
    record_byte_offset = 2;
    remaining_count_2 = 64;
    do
    {
      if ( *(state_address_5 - 18) )
      {
        if ( *state_address_5 > 0 )
        {
          result = state_address_5[15];
          if ( (_DWORD)result == j )
          {
            weighted_sum_2 = (float)((float)state_address_5[17] * *(float *)&dword_140404A6C[6 * result + 335047062]) + (float)state_address_5[1];
            if ( (float)saved_weighted_sum < weighted_sum_2 )
            {
              saved_record_byte_offset = record_byte_offset - 2;
              saved_weighted_sum = (int)weighted_sum_2;
            }
          }
        }
      }
      if ( state_address_5[3579] )
      {
        if ( state_address_5[3597] > 0 )
        {
          result = state_address_5[3612];
          if ( (_DWORD)result == j )
          {
            weighted_sum_3 = (float)((float)state_address_5[3614] * *(float *)&dword_140404A6C[6 * result + 335047062]) + (float)state_address_5[3598];
            if ( (float)saved_weighted_sum < weighted_sum_3 )
            {
              saved_record_byte_offset = record_byte_offset - 1;
              saved_weighted_sum = (int)weighted_sum_3;
            }
          }
        }
      }
      if ( state_address_5[7176] )
      {
        if ( state_address_5[7194] > 0 )
        {
          result = state_address_5[7209];
          if ( (_DWORD)result == j )
          {
            weighted_sum_4 = (float)((float)state_address_5[7211] * *(float *)&dword_140404A6C[6 * result + 335047062]) + (float)state_address_5[7195];
            if ( (float)saved_weighted_sum < weighted_sum_4 )
            {
              saved_record_byte_offset = record_byte_offset;
              saved_weighted_sum = (int)weighted_sum_4;
            }
          }
        }
      }
      if ( state_address_5[10773] )
      {
        if ( state_address_5[10791] > 0 )
        {
          result = state_address_5[10806];
          if ( (_DWORD)result == j )
          {
            weighted_sum_5 = (float)((float)state_address_5[10808] * *(float *)&dword_140404A6C[6 * result + 335047062]) + (float)state_address_5[10792];
            if ( (float)saved_weighted_sum < weighted_sum_5 )
            {
              saved_record_byte_offset = record_byte_offset + 1;
              saved_weighted_sum = (int)weighted_sum_5;
            }
          }
        }
      }
      record_byte_offset += 4;
      state_address_5 += 14388;
      --remaining_count_2;
    }
    while ( remaining_count_2 );
    if ( saved_record_byte_offset != -1 )
    {
      result = 14388 * saved_record_byte_offset;
      dword_140404A6C[3597 * saved_record_byte_offset + 71856289] = 1;
    }
  }
  running_total = 0;
  buffer_cursor = &g_151620CFC;
  do
  {
    if ( *(buffer_cursor - 39) )
    {
      result = (int)*buffer_cursor;
      if ( (_DWORD)result != -1 )
      {
        running_total_2 = 0;
        state_address_6 = &dword_140404A6C[7166 * result + 280658140];
        while ( 1 )
        {
          remaining_count_3 = (int)*(state_address_6 - 1);
          buffer_cursor[running_total_2 + 1494] = 0;
          if ( remaining_count_3 > 0 )
            break;
LABEL_87:
          running_total_2 += 25LL;
          state_address_6 += 10;
          if ( (__int64)running_total_2 >= 175 )
            goto LABEL_88;
        }
        buffer_cursor_2 = state_address_6;
        while ( 1 )
        {
          result = (int)*buffer_cursor_2;
          scaled_index = dword_140404A6C[1760 * result + 278845898];
          if ( scaled_index > 14 )
          {
            if ( scaled_index != 27 )
              goto LABEL_86;
            result = (int)dword_140404A6C[1760 * result + 278846053];
            if ( (_DWORD)result == -1 )
              goto LABEL_86;
            scaled_index_2 = 5210 * result;
            if ( (int)dword_140404A6C[5210 * result + 129716712] <= 0 )
              goto LABEL_86;
            dword_140404A6C[3 * running_total + 71857787 + 3 * (int)buffer_cursor[running_total_2 + 1494] + running_total_2] = 27;
            dword_140404A6C[3 * running_total + 71857788 + 3 * (int)buffer_cursor[running_total_2 + 1494] + running_total_2] = dword_140404A6C[scaled_index_2 + 129716710];
            result = dword_140404A6C[scaled_index_2 + 129716715];
            dword_140404A6C[3 * running_total + 71857789 + 3 * (int)buffer_cursor[running_total_2 + 1494] + running_total_2] = result;
          }
          else
          {
            result = 3 * (running_total + (int)buffer_cursor[running_total_2 + 1494]);
            dword_140404A6C[3 * running_total + 71857787 + 3 * (int)buffer_cursor[running_total_2 + 1494] + running_total_2] = scaled_index;
          }
          ++buffer_cursor[running_total_2 + 1494];
LABEL_86:
          ++buffer_cursor_2;
          if ( !--remaining_count_3 )
            goto LABEL_87;
        }
      }
    }
LABEL_88:
    buffer_cursor += 3597;
    running_total += 1199;
  }
  while ( (__int64)buffer_cursor < (__int64)&g_1519A40FC );
  return result;
}

//----- (000000014008D150) ----------------------------------------------------
__int64            sub_14008D150(int a1, float *a2, float *a3)
{
  __int64 record_word_offset;
  int table_value;
  int table_value_2;
  int table_value_3;
  int table_value_4;
  int integer_difference;
  int integer_difference_2;
  int integer_difference_3;
  __int64 remaining_count;
  int cached_table_value;
  __int64 result;

  record_word_offset = 24LL * a1;
  table_value = dword_140404A6C[record_word_offset + 225171871];
  table_value_2 = dword_140404A6C[record_word_offset + 225171872];
  table_value_3 = dword_140404A6C[record_word_offset + 225171870];
  table_value_4 = dword_140404A6C[record_word_offset + 225171873];
  integer_difference = table_value - 1;
  integer_difference_2 = table_value_2 - 1;
  if ( table_value_3 == 1 )
  {
    integer_difference_3 = table_value_2 - 1;
  }
  else
  {
    integer_difference_3 = 0;
    if ( table_value_3 == 2 )
    {
LABEL_7:
      remaining_count = dword_140404A6C[record_word_offset + 225171870];
      do
      {
        cached_table_value = table_value;
        table_value = table_value_2;
        table_value_2 = cached_table_value;
        --remaining_count;
      }
      while ( remaining_count );
      goto LABEL_9;
    }
  }
  integer_difference_2 = table_value - 1;
  integer_difference = 0;
  if ( table_value_3 != 3 )
  {
    integer_difference_2 = 0;
    integer_difference = integer_difference_3;
  }
  if ( table_value_3 > 0 )
    goto LABEL_7;
LABEL_9:
  *a2 = (float)(int)(dword_140404A6C[record_word_offset + 225171867] - integer_difference) * 4.0;
  a2[1] = (float)(int)dword_140404A6C[record_word_offset + 225171868] * 4.0;
  result = dword_140404A6C[record_word_offset + 225171869] - integer_difference_2;
  a2[2] = (float)(int)result * 4.0;
  *a3 = (float)table_value * 4.0;
  a3[2] = (float)table_value_2 * 4.0;
  a3[1] = (float)table_value_4 * 4.0;
  return result;
}

//----- (000000014008ED50) ----------------------------------------------------
unsigned __int64            sub_14008ED50(int a1)
{
  __int64 record_word_offset;
  unsigned __int64 result;
  unsigned __int64 byte_count;
  unsigned int *state_address;

  record_word_offset = 39LL * a1;
  sr_net_write_bits(&dword_140404A6C[record_word_offset + 290382647], 6);
  sr_net_write_bits(&dword_140404A6C[record_word_offset + 290382648], 28);
  result = dword_140404A6C[record_word_offset + 290382647];
  if ( !(_DWORD)result )
  {
    sr_net_write_bits(&dword_140404A6C[record_word_offset + 290382649], 12);
    sr_net_write_bits(&dword_140404A6C[record_word_offset + 290382650], 6);
    sr_net_write_bits(&dword_140404A6C[record_word_offset + 290382651], 7);
    result = packet_out_byte;
    byte_count = (int)dword_140404A6C[record_word_offset + 290382651];
    if ( (int)packet_out_byte >= 0x10000 )
      return result;
    if ( (int)packet_out_bit > 0 )
    {
      LODWORD(result) = ++packet_out_byte;
      packet_out_bit = 0;
    }
    state_address = &g_1857BD75C;
    goto LABEL_14;
  }
  if ( (_DWORD)result == 1 )
  {
    sr_net_write_bits(&dword_140404A6C[record_word_offset + 290382649], 12);
    sr_net_write_bits(&dword_140404A6C[record_word_offset + 290382650], 5);
    sr_net_write_bits(&dword_140404A6C[record_word_offset + 290382651], 7);
    byte_count = (int)dword_140404A6C[record_word_offset + 290382651];
    result = packet_out_byte;
    if ( (int)packet_out_byte < 0x10000 )
    {
      if ( (int)packet_out_bit > 0 )
      {
        LODWORD(result) = packet_out_byte + 1;
        packet_out_bit = 0;
        ++packet_out_byte;
      }
      crt_memcpy(
        (__m128i *)((char *)&packet_out_data + (int)result),
        (     __m128i *)&dword_140404A6C[record_word_offset + 290382652],
        byte_count);
      result = (unsigned int)(byte_count + packet_out_byte);
      packet_out_byte = result;
      if ( (int)result < 0x10000 )
      {
        if ( (int)packet_out_bit > 0 )
        {
          LODWORD(result) = result + 1;
          packet_out_bit = 0;
          packet_out_byte = result;
        }
        state_address = &g_1857BD79C;
LABEL_14:
        result = (unsigned __int64)crt_memcpy(
                                     (__m128i *)((char *)&packet_out_data + (int)result),
                                     (     __m128i *)&state_address[record_word_offset],
                                     byte_count);
        packet_out_byte += byte_count;
      }
    }
  }
  return result;
}

//----- (000000014008EF00) ----------------------------------------------------
__int64            sub_14008EF00(int a1)
{
  __int64 packed_word_bits;
  unsigned int saved_decoded_value;
  __int64 result;
  __int64 scaled_index;
  __int64 scaled_index_2;
  __int64 scaled_index_3;
  /* Stack locals keep their original frame adjacency (see frameify.py). */
  _Alignas(16) unsigned char sr_frame_14008EF00[16];
#define decoded_value (*(unsigned int (*))(void *)(sr_frame_14008EF00 + 0)) /* [rsp+40h] */
#define decoded_value_2 (*(unsigned int (*))(void *)(sr_frame_14008EF00 + 8)) /* [rsp+48h] */

  packed_word_bits = a1;
  sr_net_read_bits(&decoded_value, 6);
  sr_net_read_bits(&decoded_value_2, 28);
  saved_decoded_value = decoded_value;
  result = decoded_value_2;
  scaled_index = 39 * packed_word_bits;
  if ( dword_140404A6C[39 * packed_word_bits + 290382645] && decoded_value_2 <= dword_140404A6C[scaled_index + 290382648] )
  {
    LODWORD(packed_word_bits) = 0x4000;
  }
  else
  {
    dword_140404A6C[scaled_index + 290382647] = decoded_value;
    dword_140404A6C[scaled_index + 290382648] = result;
    *(_QWORD *)&dword_140404A6C[scaled_index + 290382645] = 1;
  }
  if ( !saved_decoded_value )
  {
    scaled_index_2 = 39LL * (int)packed_word_bits;
    sr_net_read_bits(&dword_140404A6C[scaled_index_2 + 290382649], 12);
    sr_net_read_bits(&dword_140404A6C[scaled_index_2 + 290382650], 6);
    sr_net_read_bits(&dword_140404A6C[scaled_index_2 + 290382651], 7);
    result = sr_net_read_bytes((__m128i *)&dword_140404A6C[scaled_index_2 + 290382652], 1, dword_140404A6C[scaled_index_2 + 290382651]);
  }
  if ( saved_decoded_value == 1 )
  {
    scaled_index_3 = 39LL * (int)packed_word_bits;
    sr_net_read_bits(&dword_140404A6C[scaled_index_3 + 290382649], 12);
    sr_net_read_bits(&dword_140404A6C[scaled_index_3 + 290382650], 5);
    sr_net_read_bits(&dword_140404A6C[scaled_index_3 + 290382651], 7);
    sr_net_read_bytes((__m128i *)&dword_140404A6C[scaled_index_3 + 290382652], 1, dword_140404A6C[scaled_index_3 + 290382651]);
    return sr_net_read_bytes((__m128i *)&dword_140404A6C[scaled_index_3 + 290382668], 1, dword_140404A6C[scaled_index_3 + 290382651]);
  }
  return result;
}

#undef decoded_value
#undef decoded_value_2

//----- (0000000140090D00) ----------------------------------------------------
__int64            sub_140090D00(FILE *Stream, int a2)
{
  int iteration_count;
  int running_total;
  unsigned int *destination_buffer;
  int integer_sum;
  unsigned int *state_address;
  __int64 cached_integer_sum;
  __int64 scaled_index;
  char *destination_buffer_2;
  char *state_address_2;
  signed int element_index;
  __int64 scaled_index_2;
  unsigned int *destination_buffer_3;
  char *destination_buffer_4;
  signed int element_index_2;
  int *running_total_2;
  char *destination_buffer_5;
  int element_index_3;
  __int64 scaled_index_3;
  unsigned int *destination_buffer_6;
  /* Stack locals keep their original frame adjacency (see frameify.py). */
  _Alignas(16) unsigned char sr_frame_140090D00[32];
#define Buffer (*(int (*))(void *)(sr_frame_140090D00 + 0)) /* [rsp+68h] */
#define iteration_count_2 (*(int (*))(void *)(sr_frame_140090D00 + 8)) /* [rsp+70h] */
#define cached_scaled_index (*(__int64 (*))(void *)(sr_frame_140090D00 + 16)) /* [rsp+78h] */

  Buffer = 1;
  if ( a2 )
  {
    crt_fread((__int64)&Buffer, 4, 1, (__int64)Stream);
    crt_fread((__int64)&g_16696E3D8, 4, 1, (__int64)Stream);
  }
  else
  {
    fread_sr((void *)(uintptr_t)(&Buffer), 4, 1, (FILE *)(uintptr_t)(Stream));
    if ( Buffer != 1 )
      return 0;
    fread_sr((void *)(uintptr_t)(&g_16696E3D8), 4, 1, (FILE *)(uintptr_t)(Stream));
  }
  iteration_count = 0;
  if ( (int)g_16696E3D8 > 0 )
  {
    running_total = 0;
    do
    {
      destination_buffer = &dword_140404A6C[running_total + 160802396];
      if ( a2 )
        crt_fread((__int64)destination_buffer, 4, 3, (__int64)Stream);
      else
        fread_sr((void *)(uintptr_t)(destination_buffer), 4, 3, (FILE *)(uintptr_t)(Stream));
      ++iteration_count;
      running_total += 3;
    }
    while ( iteration_count < (int)g_16696E3D8 );
  }
  if ( a2 )
    crt_fread((__int64)&g_16696FBDC, 4, 1, (__int64)Stream);
  else
    fread_sr((void *)(uintptr_t)(&g_16696FBDC), 4, 1, (FILE *)(uintptr_t)(Stream));
  integer_sum = 0;
  iteration_count_2 = 0;
  if ( (int)g_16696FBDC > 0 )
  {
    state_address = &g_1669703F0;
    do
    {
      cached_integer_sum = integer_sum;
      scaled_index = 26648LL * integer_sum;
      cached_scaled_index = scaled_index;
      destination_buffer_2 = (char *)&g_16696FBE0 + scaled_index;
      state_address_2 = (char *)&g_16677CBC0 + scaled_index;
      if ( a2 )
      {
        crt_fread((__int64)destination_buffer_2, 4, 3, (__int64)Stream);
        crt_fread((__int64)(state_address_2 + 2043948), 4, 1, (__int64)Stream);
      }
      else
      {
        fread_sr((void *)(uintptr_t)(destination_buffer_2), 4, 3, (FILE *)(uintptr_t)(Stream));
        fread_sr((void *)(uintptr_t)(state_address_2 + 2043948), 4, 1, (FILE *)(uintptr_t)(Stream));
      }
      element_index = 0;
      if ( (int)*(state_address - 513) > 0 )
      {
        scaled_index_2 = 6662 * cached_integer_sum;
        do
        {
          destination_buffer_3 = &dword_140404A6C[scaled_index_2 + 160803937 + element_index];
          if ( a2 )
            crt_fread((__int64)destination_buffer_3, 4, 1, (__int64)Stream);
          else
            fread_sr((void *)(uintptr_t)(destination_buffer_3), 4, 1, (FILE *)(uintptr_t)(Stream));
          ++element_index;
        }
        while ( element_index < (int)*(state_address - 513) );
      }
      destination_buffer_4 = (char *)&g_1669703F0 + scaled_index;
      if ( a2 )
        crt_fread((__int64)destination_buffer_4, 4, 1, (__int64)Stream);
      else
        fread_sr((void *)(uintptr_t)(destination_buffer_4), 4, 1, (FILE *)(uintptr_t)(Stream));
      element_index_2 = 0;
      if ( (int)*state_address > 0 )
      {
        running_total_2 = (int *)(state_address + 2);
        do
        {
          destination_buffer_5 = (char *)&dword_140404A6C[9 * element_index_2 + 160804451] + scaled_index;
          if ( a2 )
            crt_fread((__int64)destination_buffer_5, 4, 1, (__int64)Stream);
          else
            fread_sr((void *)(uintptr_t)(destination_buffer_5), 4, 1, (FILE *)(uintptr_t)(Stream));
          element_index_3 = 0;
          if ( *running_total_2 > 0 )
          {
            scaled_index_3 = 9LL * element_index_2 + 6662LL * iteration_count_2;
            do
            {
              destination_buffer_6 = &dword_140404A6C[scaled_index_3 + 160804452 + element_index_3];
              if ( a2 )
                crt_fread((__int64)destination_buffer_6, 4, 1, (__int64)Stream);
              else
                fread_sr((void *)(uintptr_t)(destination_buffer_6), 4, 1, (FILE *)(uintptr_t)(Stream));
              ++element_index_3;
            }
            while ( element_index_3 < *running_total_2 );
            scaled_index = cached_scaled_index;
          }
          ++element_index_2;
          running_total_2 += 9;
        }
        while ( element_index_2 < (int)*state_address );
      }
      state_address += 6662;
      integer_sum = ++iteration_count_2;
    }
    while ( iteration_count_2 < (int)g_16696FBDC );
  }
  return 1;
}

#undef Buffer
#undef iteration_count_2
#undef cached_scaled_index

//----- (0000000140091020) ----------------------------------------------------
__int64            sub_140091020(__int64 a1, int a2)
{
  int element_index;
  int running_total;
  unsigned int *destination_buffer;
  int element_index_2;
  unsigned int *state_address;
  unsigned int *destination_buffer_2;
  signed int element_index_3;
  __int64 scaled_index;
  unsigned int *destination_buffer_3;
  unsigned int *destination_buffer_4;
  /* Stack locals keep their original frame adjacency (see frameify.py). */
  _Alignas(16) unsigned char sr_frame_140091020[32];
#define Buffer (*(int (*))(void *)(sr_frame_140091020 + 0)) /* [rsp+68h] */
#define saved_element_index (*(int (*))(void *)(sr_frame_140091020 + 8)) /* [rsp+70h] */
#define scaled_index_2 (*(unsigned __int64 (*))(void *)(sr_frame_140091020 + 16)) /* [rsp+78h] */

  Buffer = 2;
  if ( a2 )
  {
    crt_fread((__int64)&Buffer, 4, 1, a1);
    crt_fread((__int64)&g_16684E3CC, 4, 1, a1);
    crt_fread((__int64)&g_16684E3D0, 4, 1, a1);
  }
  else
  {
    fread_sr((void *)(uintptr_t)(&Buffer), 4, 1, (FILE *)(uintptr_t)(a1));
    if ( Buffer != 2 )
      return 0;
    fread_sr((void *)(uintptr_t)(&g_16684E3CC), 4, 1, (FILE *)(uintptr_t)(a1));
    fread_sr((void *)(uintptr_t)(&g_16684E3D0), 4, 1, (FILE *)(uintptr_t)(a1));
  }
  element_index = 0;
  if ( (int)g_16684E3D0 > 0 )
  {
    running_total = 0;
    do
    {
      destination_buffer = &dword_140404A6C[running_total + 160507482];
      if ( a2 )
      {
        crt_fread((__int64)destination_buffer, 4, 3, a1);
        crt_fread((__int64)&dword_140404A6C[element_index + 160556634], 4, 1, a1);
      }
      else
      {
        fread_sr((void *)(uintptr_t)(destination_buffer), 4, 3, (FILE *)(uintptr_t)(a1));
        fread_sr((void *)(uintptr_t)(&dword_140404A6C[element_index + 160556634]), 4, 1, (FILE *)(uintptr_t)(a1));
      }
      ++element_index;
      running_total += 3;
    }
    while ( element_index < (int)g_16684E3D0 );
  }
  if ( a2 )
    crt_fread((__int64)&g_16688E3D4, 4, 1, a1);
  else
    fread_sr((void *)(uintptr_t)(&g_16688E3D4), 4, 1, (FILE *)(uintptr_t)(a1));
  element_index_2 = 0;
  saved_element_index = 0;
  if ( (int)g_16688E3D4 > 0 )
  {
    state_address = &g_16688E3D8;
    do
    {
      destination_buffer_2 = &dword_140404A6C[14 * element_index_2 + 160573019];
      scaled_index_2 = 56LL * element_index_2;
      if ( a2 )
        crt_fread((__int64)destination_buffer_2, 4, 1, a1);
      else
        fread_sr((void *)(uintptr_t)(destination_buffer_2), 4, 1, (FILE *)(uintptr_t)(a1));
      element_index_3 = 0;
      if ( (int)*state_address > 0 )
      {
        scaled_index = 7LL * element_index_2;
        do
        {
          destination_buffer_3 = &dword_140404A6C[14 * element_index_2 + 160573020 + element_index_3];
          if ( a2 )
          {
            crt_fread((__int64)destination_buffer_3, 4, 1, a1);
            crt_fread((__int64)&dword_140404A6C[2 * scaled_index + 160573024 + 2 * element_index_3], 4, 2, a1);
          }
          else
          {
            fread_sr((void *)(uintptr_t)(destination_buffer_3), 4, 1, (FILE *)(uintptr_t)(a1));
            fread_sr((void *)(uintptr_t)(&dword_140404A6C[2 * scaled_index + 160573024 + 2 * element_index_3]), 4, 2, (FILE *)(uintptr_t)(a1));
          }
          ++element_index_3;
        }
        while ( element_index_3 < (int)*state_address );
        element_index_2 = saved_element_index;
      }
      destination_buffer_4 = &dword_140404A6C[scaled_index_2 / 4 + 160573032];
      if ( a2 )
        crt_fread((__int64)destination_buffer_4, 4, 1, a1);
      else
        fread_sr((void *)(uintptr_t)(destination_buffer_4), 4, 1, (FILE *)(uintptr_t)(a1));
      ++element_index_2;
      state_address += 14;
      saved_element_index = element_index_2;
    }
    while ( element_index_2 < (int)g_16688E3D4 );
  }
  return 1;
}

#undef Buffer
#undef saved_element_index
#undef scaled_index_2

//----- (0000000140091310) ----------------------------------------------------
__int64            sub_140091310(FILE *Stream, int a2)
{
  int iteration_count;
  int i;
  __int64 scaled_index;
  unsigned int *destination_buffer;
  unsigned int *state_address;
  int running_total;
  unsigned int *destination_buffer_2;
  int Buffer;

  Buffer = 1;
  if ( a2 )
  {
    crt_fread((__int64)&Buffer, 4, 1, (__int64)Stream);
    crt_fread((__int64)&g_16677CBC0, 4, 1, (__int64)Stream);
  }
  else
  {
    fread_sr((void *)(uintptr_t)(&Buffer), 4, 1, (FILE *)(uintptr_t)(Stream));
    fread_sr((void *)(uintptr_t)(&g_16677CBC0), 4, 1, (FILE *)(uintptr_t)(Stream));
  }
  iteration_count = 0;
  for ( i = 0; i < (int)g_16677CBC0; ++i )
  {
    scaled_index = 6LL * i;
    destination_buffer = &dword_140404A6C[scaled_index + 160292950];
    state_address = &dword_140404A6C[scaled_index + 160292949];
    if ( a2 )
    {
      crt_fread((__int64)destination_buffer, 4, 1, (__int64)Stream);
      crt_fread((__int64)(state_address + 2), 4, 1, (__int64)Stream);
      crt_fread((__int64)&dword_140404A6C[scaled_index + 160292952], 4, 1, (__int64)Stream);
      crt_fread((__int64)&dword_140404A6C[scaled_index + 160292953], 4, 1, (__int64)Stream);
      crt_fread((__int64)&dword_140404A6C[scaled_index + 160292954], 4, 1, (__int64)Stream);
      crt_fread((__int64)&dword_140404A6C[scaled_index + 160292955], 4, 1, (__int64)Stream);
    }
    else
    {
      fread_sr((void *)(uintptr_t)(destination_buffer), 4, 1, (FILE *)(uintptr_t)(Stream));
      fread_sr((void *)(uintptr_t)(state_address + 2), 4, 1, (FILE *)(uintptr_t)(Stream));
      fread_sr((void *)(uintptr_t)(&dword_140404A6C[scaled_index + 160292952]), 4, 1, (FILE *)(uintptr_t)(Stream));
      fread_sr((void *)(uintptr_t)(&dword_140404A6C[scaled_index + 160292953]), 4, 1, (FILE *)(uintptr_t)(Stream));
      fread_sr((void *)(uintptr_t)(&dword_140404A6C[scaled_index + 160292954]), 4, 1, (FILE *)(uintptr_t)(Stream));
      fread_sr((void *)(uintptr_t)(&dword_140404A6C[scaled_index + 160292955]), 4, 1, (FILE *)(uintptr_t)(Stream));
    }
  }
  if ( a2 )
    crt_fread((__int64)&g_16677E3C4, 4, 1, (__int64)Stream);
  else
    fread_sr((void *)(uintptr_t)(&g_16677E3C4), 4, 1, (FILE *)(uintptr_t)(Stream));
  if ( (int)g_16677E3C4 > 0 )
  {
    running_total = 0;
    do
    {
      destination_buffer_2 = &dword_140404A6C[running_total + 160294487];
      if ( a2 )
        crt_fread((__int64)destination_buffer_2, 4, 3, (__int64)Stream);
      else
        fread_sr((void *)(uintptr_t)(destination_buffer_2), 4, 3, (FILE *)(uintptr_t)(Stream));
      ++iteration_count;
      running_total += 3;
    }
    while ( iteration_count < (int)g_16677E3C4 );
  }
  if ( a2 )
  {
    crt_fread((__int64)&g_1667AE3C8, 4, 1, (__int64)Stream);
    crt_fread((__int64)&g_1667AE3CC, 4, 3 * g_1667AE3C8, (__int64)Stream);
    crt_fread((__int64)&g_1667DE3CC, 4, (int)g_1667AE3C8, (__int64)Stream);
    crt_fread((__int64)&g_1667EE3CC, 4, 6 * g_1667AE3C8, (__int64)Stream);
  }
  else
  {
    fread_sr((void *)(uintptr_t)(&g_1667AE3C8), 4, 1, (FILE *)(uintptr_t)(Stream));
    fread_sr((void *)(uintptr_t)(&g_1667AE3CC), 4, 3 * g_1667AE3C8, (FILE *)(uintptr_t)(Stream));
    fread_sr((void *)(uintptr_t)(&g_1667DE3CC), 4, (int)g_1667AE3C8, (FILE *)(uintptr_t)(Stream));
    fread_sr((void *)(uintptr_t)(&g_1667EE3CC), 4, 6 * g_1667AE3C8, (FILE *)(uintptr_t)(Stream));
  }
  return 1;
}

//----- (0000000140091660) ----------------------------------------------------
__int64            sub_140091660(__int64 a1, int a2)
{
  int iteration_count;
  unsigned int *state_address;
  __int64 scaled_index;
  unsigned int *destination_buffer;
  signed int i;
  unsigned int *destination_buffer_2;
  int Buffer;

  Buffer = 1;
  if ( a2 )
  {
    crt_fread((__int64)&Buffer, 4, 1, a1);
    crt_fread((__int64)&g_1669A3CB8, 4, 1, a1);
  }
  else
  {
    fread_sr((void *)(uintptr_t)(&Buffer), 4, 1, (FILE *)(uintptr_t)(a1));
    if ( Buffer != 1 )
      return 0;
    fread_sr((void *)(uintptr_t)(&g_1669A3CB8), 4, 1, (FILE *)(uintptr_t)(a1));
  }
  iteration_count = 0;
  if ( (int)g_1669A3CB8 > 0 )
  {
    state_address = &g_1669A3CBC;
    do
    {
      scaled_index = 13LL * iteration_count;
      destination_buffer = &dword_140404A6C[scaled_index + 160857236];
      if ( a2 )
        crt_fread((__int64)destination_buffer, 4, 1, a1);
      else
        fread_sr((void *)(uintptr_t)(destination_buffer), 4, 1, (FILE *)(uintptr_t)(a1));
      for ( i = 0; i < (int)*state_address; ++i )
      {
        destination_buffer_2 = &dword_140404A6C[3 * i + 160857237 + scaled_index];
        if ( a2 )
          crt_fread((__int64)destination_buffer_2, 4, 3, a1);
        else
          fread_sr((void *)(uintptr_t)(destination_buffer_2), 4, 3, (FILE *)(uintptr_t)(a1));
      }
      ++iteration_count;
      state_address += 13;
    }
    while ( iteration_count < (int)g_1669A3CB8 );
  }
  return 1;
}

//----- (00000001400917C0) ----------------------------------------------------
__int64            sub_1400917C0(__int64 a1, int a2)
{
  int Buffer;

  Buffer = 1;
  if ( a2 )
  {
    crt_fread((__int64)&Buffer, 4, 1, a1);
    crt_fread((__int64)(unsigned int *)&g_1669A3CA0, 4, 3, a1);
    crt_fread((__int64)&g_1669A3CAC, 4, 3, a1);
    return 1;
  }
  else
  {
    fread_sr((void *)(uintptr_t)(&Buffer), 4, 1, (FILE *)(uintptr_t)(a1));
    if ( Buffer == 1 )
    {
      fread_sr((void *)(uintptr_t)((unsigned int *)&g_1669A3CA0), 4, 3, (FILE *)(uintptr_t)(a1));
      fread_sr((void *)(uintptr_t)(&g_1669A3CAC), 4, 3, (FILE *)(uintptr_t)(a1));
      return 1;
    }
    else
    {
      return 0;
    }
  }
}

//----- (0000000140091880) ----------------------------------------------------
__int64 sub_140091880()
{
  return gl_read_version();
}

//----- (0000000140091BA0) ----------------------------------------------------
__int64 sub_140091BA0()
{
  return gl_find_clip_control();
}

//----- (0000000140091E60) ----------------------------------------------------
unsigned __int64            sub_140091E60(int a1)
{
  __int64 player_record_offset;
  __int64 player_record_offset_2;
  unsigned int *state_address;
  char i;
  __int64 iteration_count;
  _BYTE *buffer_cursor;
  __int64 iteration_count_2;
  unsigned __int64 result;
  __int64 remaining_count;

  player_record_offset = 3597LL * a1;
  if ( LOBYTE(dword_140404A6C[player_record_offset + 71856254]) == 47 )
    LOBYTE(dword_140404A6C[player_record_offset + 71856254]) = 32;
  if ( BYTE1(dword_140404A6C[player_record_offset + 71856254]) == 47 )
    BYTE1(dword_140404A6C[player_record_offset + 71856254]) = 32;
  if ( BYTE2(dword_140404A6C[player_record_offset + 71856254]) == 47 )
    BYTE2(dword_140404A6C[player_record_offset + 71856254]) = 32;
  if ( HIBYTE(dword_140404A6C[player_record_offset + 71856254]) == 47 )
    HIBYTE(dword_140404A6C[player_record_offset + 71856254]) = 32;
  if ( LOBYTE(dword_140404A6C[player_record_offset + 71856255]) == 47 )
    LOBYTE(dword_140404A6C[player_record_offset + 71856255]) = 32;
  if ( BYTE1(dword_140404A6C[player_record_offset + 71856255]) == 47 )
    BYTE1(dword_140404A6C[player_record_offset + 71856255]) = 32;
  if ( BYTE2(dword_140404A6C[player_record_offset + 71856255]) == 47 )
    BYTE2(dword_140404A6C[player_record_offset + 71856255]) = 32;
  if ( HIBYTE(dword_140404A6C[player_record_offset + 71856255]) == 47 )
    HIBYTE(dword_140404A6C[player_record_offset + 71856255]) = 32;
  if ( LOBYTE(dword_140404A6C[player_record_offset + 71856256]) == 47 )
    LOBYTE(dword_140404A6C[player_record_offset + 71856256]) = 32;
  if ( BYTE1(dword_140404A6C[player_record_offset + 71856256]) == 47 )
    BYTE1(dword_140404A6C[player_record_offset + 71856256]) = 32;
  if ( BYTE2(dword_140404A6C[player_record_offset + 71856256]) == 47 )
    BYTE2(dword_140404A6C[player_record_offset + 71856256]) = 32;
  if ( HIBYTE(dword_140404A6C[player_record_offset + 71856256]) == 47 )
    HIBYTE(dword_140404A6C[player_record_offset + 71856256]) = 32;
  if ( LOBYTE(dword_140404A6C[player_record_offset + 71856257]) == 47 )
    LOBYTE(dword_140404A6C[player_record_offset + 71856257]) = 32;
  if ( BYTE1(dword_140404A6C[player_record_offset + 71856257]) == 47 )
    BYTE1(dword_140404A6C[player_record_offset + 71856257]) = 32;
  if ( BYTE2(dword_140404A6C[player_record_offset + 71856257]) == 47 )
    BYTE2(dword_140404A6C[player_record_offset + 71856257]) = 32;
  if ( HIBYTE(dword_140404A6C[player_record_offset + 71856257]) == 47 )
    HIBYTE(dword_140404A6C[player_record_offset + 71856257]) = 32;
  if ( LOBYTE(dword_140404A6C[player_record_offset + 71856258]) == 47 )
    LOBYTE(dword_140404A6C[player_record_offset + 71856258]) = 32;
  if ( BYTE1(dword_140404A6C[player_record_offset + 71856258]) == 47 )
    BYTE1(dword_140404A6C[player_record_offset + 71856258]) = 32;
  if ( BYTE2(dword_140404A6C[player_record_offset + 71856258]) == 47 )
    BYTE2(dword_140404A6C[player_record_offset + 71856258]) = 32;
  if ( HIBYTE(dword_140404A6C[player_record_offset + 71856258]) == 47 )
    HIBYTE(dword_140404A6C[player_record_offset + 71856258]) = 32;
  if ( LOBYTE(dword_140404A6C[player_record_offset + 71856259]) == 47 )
    LOBYTE(dword_140404A6C[player_record_offset + 71856259]) = 32;
  if ( BYTE1(dword_140404A6C[player_record_offset + 71856259]) == 47 )
    BYTE1(dword_140404A6C[player_record_offset + 71856259]) = 32;
  if ( BYTE2(dword_140404A6C[player_record_offset + 71856259]) == 47 )
    BYTE2(dword_140404A6C[player_record_offset + 71856259]) = 32;
  if ( HIBYTE(dword_140404A6C[player_record_offset + 71856259]) == 47 )
    HIBYTE(dword_140404A6C[player_record_offset + 71856259]) = 32;
  if ( LOBYTE(dword_140404A6C[player_record_offset + 71856260]) == 47 )
    LOBYTE(dword_140404A6C[player_record_offset + 71856260]) = 32;
  if ( BYTE1(dword_140404A6C[player_record_offset + 71856260]) == 47 )
    BYTE1(dword_140404A6C[player_record_offset + 71856260]) = 32;
  if ( BYTE2(dword_140404A6C[player_record_offset + 71856260]) == 47 )
    BYTE2(dword_140404A6C[player_record_offset + 71856260]) = 32;
  if ( HIBYTE(dword_140404A6C[player_record_offset + 71856260]) == 47 )
    HIBYTE(dword_140404A6C[player_record_offset + 71856260]) = 32;
  if ( LOBYTE(dword_140404A6C[player_record_offset + 71856261]) == 47 )
    LOBYTE(dword_140404A6C[player_record_offset + 71856261]) = 32;
  if ( BYTE1(dword_140404A6C[player_record_offset + 71856261]) == 47 )
    BYTE1(dword_140404A6C[player_record_offset + 71856261]) = 32;
  if ( BYTE2(dword_140404A6C[player_record_offset + 71856261]) == 47 )
    BYTE2(dword_140404A6C[player_record_offset + 71856261]) = 32;
  player_record_offset_2 = 3597LL * a1;
  state_address = &dword_140404A6C[player_record_offset_2 + 71856253];
  HIBYTE(dword_140404A6C[player_record_offset_2 + 71856261]) = 0;
  for ( i = dword_140404A6C[player_record_offset_2 + 71856254]; i == 32; i = *((_BYTE *)state_address + 4) )
  {
    iteration_count = 0;
    buffer_cursor = state_address + 1;
    do
    {
      if ( !i )
        break;
      i = buffer_cursor[1];
      ++iteration_count;
      *buffer_cursor++ = i;
    }
    while ( iteration_count < 31 );
  }
  iteration_count_2 = -1;
  do
    ++iteration_count_2;
  while ( *((_BYTE *)state_address + iteration_count_2 + 4) );
  result = (unsigned int)(iteration_count_2 - 1);
  remaining_count = (int)result;
  if ( (result & 0x80000000) == 0LL )
  {
    result = (unsigned __int64)&g_151620C64 + (int)result + player_record_offset_2 * 4;
    do
    {
      if ( *(_BYTE *)result != 32 )
        break;
      *(_BYTE *)result-- = 0;
      --remaining_count;
    }
    while ( remaining_count >= 0 );
  }
  if ( !*((_BYTE *)state_address + 4) )
  {
    strcpy((char *)state_address + 4, "Noname");
    result = 0;
  }
  HIBYTE(dword_140404A6C[player_record_offset_2 + 71856261]) = 0;
  return result;
}

//----- (00000001400920F0) ----------------------------------------------------
__int64 sub_1400920F0(__int64 a1,      char *a2, ...)
{
  __int64 *returned_pointer;
  va_list va;

  va_start(va, a2);
  returned_pointer = (__int64 *)sub_140001BB0();
  return sub_140224AEC(*returned_pointer, a1, (__int64)a2, 0, (__int64)va);
}

//----- (0000000140092370) ----------------------------------------------------
__int64 sub_140092370()
{
  return render_scene_speech_labels();
}

// 140092850: conditional instruction was optimized away because esi.4==2
// 140092B9D: conditional instruction was optimized away because esi.4==2

//----- (0000000140094690) ----------------------------------------------------
__int64 sub_140094690()
{
  renderer_reset_cull_depth();
  return 0;
}

//----- (00000001400946D0) ----------------------------------------------------
double sub_1400946D0()
{
  gpu_draw_world_shadows();
  return 0.0;
}

//----- (0000000140095800) ----------------------------------------------------
unsigned __int64            sub_140095800(_BYTE *a1, __int64 a2, unsigned __int64 a3, FILE *a4)
{
  _BYTE *buffer_cursor;
  int i;
  int iteration_count;
  _BYTE *running_total;
  char call_result;
  int scaled_index;
  int iteration_count_2;
  _BYTE *record_byte_offset;
  char call_result_2;
  int scaled_index_2;

  buffer_cursor = a1;
  switch ( a2 )
  {
    case 1LL:
      for ( i = 0; i < a3; ++buffer_cursor )
      {
        ++i;
        *buffer_cursor = sub_14020BB2C(a4);
      }
      break;
    case 2LL:
      iteration_count = 0;
      if ( a3 )
      {
        running_total = a1 + 1;
        do
        {
          *running_total = sub_14020BB2C(a4);
          call_result = sub_14020BB2C(a4);
          scaled_index = 2 * iteration_count++;
          running_total += 2;
          buffer_cursor[scaled_index] = call_result;
        }
        while ( iteration_count < a3 );
      }
      break;
    case 4LL:
      iteration_count_2 = 0;
      if ( a3 )
      {
        record_byte_offset = a1 + 2;
        do
        {
          record_byte_offset[1] = sub_14020BB2C(a4);
          *record_byte_offset = sub_14020BB2C(a4);
          *(record_byte_offset - 1) = sub_14020BB2C(a4);
          call_result_2 = sub_14020BB2C(a4);
          scaled_index_2 = 4 * iteration_count_2++;
          record_byte_offset += 4;
          buffer_cursor[scaled_index_2] = call_result_2;
        }
        while ( iteration_count_2 < a3 );
      }
      break;
  }
  return a3;
}

//----- (0000000140095910) ----------------------------------------------------
void sub_140095910()
{
  char *allocation_buffer;
  int iteration_count;
  __int64 record_byte_offset;

  allocation_buffer = *(char **)&g_144980DB0;
  if ( g_144980DB0 )
  {
    iteration_count = 0;
    if ( (int)g_144980DA8 > 0 )
    {
      record_byte_offset = 0;
      do
      {
        free(*(void **)&allocation_buffer[record_byte_offset]);
        allocation_buffer = *(char **)&g_144980DB0;
        record_byte_offset += 8;
        ++iteration_count;
      }
      while ( iteration_count < (int)g_144980DA8 );
    }
    free(allocation_buffer);
    g_144980DB0 = 0;
  }
}

//----- (00000001400959E0) ----------------------------------------------------
unsigned __int64            sub_1400959E0(char *a1, __int64 a2, unsigned __int64 a3, __int64 a4)
{
  char *text_cursor;
  int i;
  int element_index;
  char *running_total;
  int element_index_2;
  char *record_byte_offset;

  text_cursor = a1;
  switch ( a2 )
  {
    case 1LL:
      for ( i = 0; i < a3; ++text_cursor )
      {
        sub_14020BCA8(*text_cursor, a4);
        ++i;
      }
      break;
    case 2LL:
      element_index = 0;
      if ( a3 )
      {
        running_total = a1 + 1;
        do
        {
          sub_14020BCA8(*running_total, a4);
          sub_14020BCA8(text_cursor[2 * element_index++], a4);
          running_total += 2;
        }
        while ( element_index < a3 );
      }
      break;
    case 4LL:
      element_index_2 = 0;
      if ( a3 )
      {
        record_byte_offset = a1 + 2;
        do
        {
          sub_14020BCA8(record_byte_offset[1], a4);
          sub_14020BCA8(*record_byte_offset, a4);
          sub_14020BCA8(*(record_byte_offset - 1), a4);
          sub_14020BCA8(text_cursor[4 * element_index_2++], a4);
          record_byte_offset += 4;
        }
        while ( element_index_2 < a3 );
      }
      break;
  }
  return a3;
}

//----- (0000000140095FC0) ----------------------------------------------------
void            sub_140095FC0(__int64 a1, __int64 a2, __int64 a3)
{
  int iteration_count;
  unsigned int *state_address;
  unsigned int *state_address_2;
  unsigned int *state_address_3;

  if ( g_183EBFAA0 )
  {
    g_183EBFAA0 = 0;
    g_1AD04B1E0 = 0;
    g_183EBFD5C = 0;
    sub_140198F0B(0, a2, a3);
    if ( game_connected )
    {
      iteration_count = 0;
      state_address = &g_151620C60;
      do
      {
        if ( *state_address )
          sub_1400802F0(iteration_count);
        ++iteration_count;
        state_address += 3597;
      }
      while ( iteration_count < 256 );
    }
    else if ( !replay_active )
    {
      packet_out_data = dword_1402B2658;
      *(_QWORD *)&packet_out_byte = 5;
      LOBYTE(g_18539D408) = 7;
      sub_140130350(g_1AD04B1D4, g_1AD04B1D8, *(__int64 *)&g_1AD04B1E0);
    }
    state_address_2 = &g_15F2D9200;
    do
    {
      *state_address_2 = 0;
      state_address_2 += 5210;
    }
    while ( (__int64)state_address_2 < (__int64)&g_15FD06200 );
    state_address_3 = &g_140654DB4;
    do
    {
      if ( *(state_address_3 - 278721) && !*(state_address_3 - 278720) )
        *(state_address_3 - 278720) = 1;
      if ( *(state_address_3 - 1) && !*state_address_3 )
        *state_address_3 = 1;
      if ( state_address_3[278719] && !state_address_3[278720] )
        state_address_3[278720] = 1;
      if ( state_address_3[557439] && !state_address_3[557440] )
        state_address_3[557440] = 1;
      if ( state_address_3[836159] && !state_address_3[836160] )
        state_address_3[836160] = 1;
      if ( state_address_3[1114879] && !state_address_3[1114880] )
        state_address_3[1114880] = 1;
      if ( state_address_3[1393599] && !state_address_3[1393600] )
        state_address_3[1393600] = 1;
      if ( state_address_3[1672319] && !state_address_3[1672320] )
        state_address_3[1672320] = 1;
      if ( state_address_3[1951039] && !state_address_3[1951040] )
        state_address_3[1951040] = 1;
      if ( state_address_3[2229759] && !state_address_3[2229760] )
        state_address_3[2229760] = 1;
      if ( state_address_3[2508479] && !state_address_3[2508480] )
        state_address_3[2508480] = 1;
      if ( state_address_3[2787199] && !state_address_3[2787200] )
        state_address_3[2787200] = 1;
      if ( state_address_3[3065919] && !state_address_3[3065920] )
        state_address_3[3065920] = 1;
      if ( state_address_3[3344639] && !state_address_3[3344640] )
        state_address_3[3344640] = 1;
      if ( state_address_3[3623359] && !state_address_3[3623360] )
        state_address_3[3623360] = 1;
      if ( state_address_3[3902079] && !state_address_3[3902080] )
        state_address_3[3902080] = 1;
      if ( state_address_3[4180799] && !state_address_3[4180800] )
        state_address_3[4180800] = 1;
      if ( state_address_3[4459519] && !state_address_3[4459520] )
        state_address_3[4459520] = 1;
      if ( state_address_3[4738239] && !state_address_3[4738240] )
        state_address_3[4738240] = 1;
      if ( state_address_3[5016959] && !state_address_3[5016960] )
        state_address_3[5016960] = 1;
      if ( state_address_3[5295679] && !state_address_3[5295680] )
        state_address_3[5295680] = 1;
      if ( state_address_3[5574399] && !state_address_3[5574400] )
        state_address_3[5574400] = 1;
      if ( state_address_3[5853119] && !state_address_3[5853120] )
        state_address_3[5853120] = 1;
      if ( state_address_3[6131839] && !state_address_3[6131840] )
        state_address_3[6131840] = 1;
      if ( state_address_3[6410559] && !state_address_3[6410560] )
        state_address_3[6410560] = 1;
      if ( state_address_3[6689279] && !state_address_3[6689280] )
        state_address_3[6689280] = 1;
      if ( state_address_3[6967999] && !state_address_3[6968000] )
        state_address_3[6968000] = 1;
      if ( state_address_3[7246719] && !state_address_3[7246720] )
        state_address_3[7246720] = 1;
      if ( state_address_3[7525439] && !state_address_3[7525440] )
        state_address_3[7525440] = 1;
      if ( state_address_3[7804159] && !state_address_3[7804160] )
        state_address_3[7804160] = 1;
      if ( state_address_3[8082879] && !state_address_3[8082880] )
        state_address_3[8082880] = 1;
      if ( state_address_3[8361599] )
      {
        if ( !state_address_3[8361600] )
          state_address_3[8361600] = 1;
      }
      state_address_3 += 8919040;
    }
    while ( (__int64)state_address_3 < (__int64)&g_144A60DB4 );
  }
}

// 14009701D: conditional instruction was optimized away because ecx.4<1

//----- (000000014009A370) ----------------------------------------------------
__int64            sub_14009A370(int a1)
{
  return texture_build_mipmaps(a1);
}

//----- (000000014009B1A0) ----------------------------------------------------
void               sub_14009B1A0(int a1)
{
  world_image_build_terminal_atlas(a1);
}

//----- (000000014009B9F0) ----------------------------------------------------
double            sub_14009B9F0(int a1)
{
  world_image_build_pavement(a1);
  return 0;
}

//----- (000000014009BE40) ----------------------------------------------------
void            sub_14009BE40(int a1, int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6)
{
  world_image_build_water(a1, a2, a3, a4, a5, a6);
}

//----- (000000014009D7A0) ----------------------------------------------------
double            sub_14009D7A0(int a1)
{
  world_image_build_direction_texture(a1);
  return 0;
}


//----- (000000014009DE70) ----------------------------------------------------
__int64 sub_14009DE70()
{
  extern uint32_t math_random_next_uint31(void);
    return math_random_next_uint31();
}

//----- (000000014009DFB0) ----------------------------------------------------
double sub_14009DFB0()
{
  return math_random_closed();
  extern double math_random_next_unit(void);
    return math_random_next_unit();
}

//----- (000000014009DFD0) ----------------------------------------------------
double sub_14009DFD0()
{
  return math_random_half_open();
  extern double math_random_next_unit_exact(void);
    return math_random_next_unit_exact();
}

//----- (000000014009DFF0) ----------------------------------------------------
double sub_14009DFF0()
{
  return math_random_open();
  extern double math_random_next_unit_centered(void);
    return math_random_next_unit_centered();
}

//----- (000000014009E020) ----------------------------------------------------
double sub_14009E020()
{
  return math_random_double();
}

//----- (000000014009E070) ----------------------------------------------------
__int64 sub_14009E070()
{
  return gl_read_extensions();
}

//----- (000000014009E190) ----------------------------------------------------
__int64            sub_14009E190(__int64 a1)
{
  /* Clean implementation: src/engine/gl_proc.c, checked against the original executable
     (tools/native-compare). This wrapper keeps the entry point the recompiled callers use. */
  extern long long gl_proc_resolve(const char *name);
  return gl_proc_resolve((const char *)a1);
}

// 14026E300: invalid function type 'FARPROC (__stdcall *GetProcAddress)(HMODULE hModule, LPCSTR lpProcName)' has been ignored

//----- (000000014009E590) ----------------------------------------------------
int sub_14009E590()
{
  unsigned __int64 shifted_bits;
  __int64 cached_frequency;
  __int64 Frequency;

  g_182A7D548 = 1000000000;
  LODWORD(shifted_bits) = QueryPerformanceFrequency((LARGE_INTEGER *)&Frequency);
  cached_frequency = g_182A7D548;
  if ( (_DWORD)shifted_bits )
    cached_frequency = Frequency;
  g_182A7D548 = cached_frequency;
  if ( cached_frequency )
  {
    if ( cached_frequency < 0 )
    {
      shifted_bits = cached_frequency & 1 | ((unsigned __int64)cached_frequency >> 1);
      *(double *)&g_182A7D550 = 1000.0 / ((double)(long long)shifted_bits + (double)(long long)shifted_bits);
    }
    else
    {
      *(double *)&g_182A7D550 = 1000.0 / (double)(long long)cached_frequency;
    }
  }
  else
  {
    g_182A7D550 = 0;
  }
  return shifted_bits;
}

//----- (000000014009E7D0) ----------------------------------------------------
void            sub_14009E7D0(float *a1, __int64 a2)
{
  float weighted_sum;
  double reordered_vector;
  __int64 unrecovered_register_value;
  __m128 call_result;

  weighted_sum = sub_14023F704(*(float *)(a2 + 4), *(float *)(a2 + 16));
  *a1 = weighted_sum;
  *(_QWORD *)&reordered_vector = *(unsigned int *)(a2 + 24);
  *(float *)&reordered_vector = (float)(*(float *)&reordered_vector * *(float *)&reordered_vector) + (float)(*(float *)(a2 + 32) * *(float *)(a2 + 32));
  a1[1] = sub_14023F704(-*(float *)(a2 + 28), fsqrt(*(float *)&reordered_vector));
  call_result = sub_1401F8AC0(COERCE_DOUBLE((unsigned __int64)LODWORD(weighted_sum)), unrecovered_register_value, reordered_vector);
  *(float *)&reordered_vector = SR_VEC_READ_LANES(128, _mm_shuffle_ps(call_result, call_result, 1), f32)[0];
  a1[2] = sub_14023F704(
            (float)(SR_VEC_LANES(128, call_result, f32)[0] * *(float *)(a2 + 20)) - (float)(*(float *)&reordered_vector * *(float *)(a2 + 8)),
            (float)(*(float *)&reordered_vector * *(float *)a2) - (float)(SR_VEC_LANES(128, call_result, f32)[0] * *(float *)(a2 + 12)));
}

//----- (000000014009E880) ----------------------------------------------------
__int64            sub_14009E880(float *a1, float *a2)
{
  float source_float_6;
  float source_float_4;
  float source_float_7;
  double angle;
  float source_float_8;
  double angle_2;
  /* Stack locals keep their original frame adjacency (see frameify.py). */
  _Alignas(16) unsigned char sr_frame_14009E880[80];
#define unused_frame_slot_0 (*(__int64 (*))(void *)(sr_frame_14009E880 + 0)) /* [rsp+0h] */
#define axis (*(__int128 (*))(void *)(sr_frame_14009E880 + 32)) /* [rsp+20h] */
#define frame_float_at_48 (*(float (*))(void *)(sr_frame_14009E880 + 48)) /* [rsp+30h] */
#define unused_written_slot (*(int (*))(void *)(sr_frame_14009E880 + 52)) /* [rsp+34h] */
#define axis_2 (*(float (*)[2])(void *)(sr_frame_14009E880 + 56)) /* [rsp+38h] */
#define frame_float_at_64 (*(float (*))(void *)(sr_frame_14009E880 + 64)) /* [rsp+40h] */
#define unused_frame_slot_72 (*(__int64 (*))(void *)(sr_frame_14009E880 + 72)) /* [rsp+48h] */

  source_float_6 = a2[6];
  source_float_4 = a2[4];
  source_float_7 = a2[7];
  axis = *(_OWORD *)a2;
  *(_QWORD *)&angle = *((unsigned int *)a2 + 5);
  axis_2[0] = source_float_6;
  source_float_8 = a2[8];
  unused_written_slot = LODWORD(angle);
  frame_float_at_48 = source_float_4;
  axis_2[1] = source_float_7;
  frame_float_at_64 = source_float_8;
  *(float *)&angle = sub_14023F704(*(float *)&angle, source_float_4);
  *a1 = *(float *)&angle;
  sr_math_mat3_rotate_rows((__int64)&axis, (float *)&axis, angle);
  *(_QWORD *)&angle_2 = HIDWORD(axis) ^ 0x8000000080000000uLL;
  *(float *)&angle_2 = sub_14023F704(*(float *)&angle_2, frame_float_at_48);
  a1[2] = *(float *)&angle_2;
  sr_math_mat3_rotate_rows((__int64)&axis, axis_2, angle_2);
  a1[1] = sub_14023F704(axis_2[0], frame_float_at_64);
  return 0; /* the function has no caller */
}

#undef unused_frame_slot_0
#undef axis
#undef frame_float_at_48
#undef unused_written_slot
#undef axis_2
#undef frame_float_at_64
#undef unused_frame_slot_72

//----- (000000014009E950) ----------------------------------------------------
float            sub_14009E950(__int64 a1, __int64 a2, double a3)
{
  int i;
  char masked_bits;
  int iteration_count;
  __int64 iteration_count_2;
  char masked_bits_2;
  float unused_local;

  for ( i = g_1862AE020; i < (int)g_1862AE024; g_1862AE020 = ++i )
  {
    masked_bits = *((_BYTE *)&g_1862AE028 + i);
    if ( masked_bits != 47 && masked_bits > 44 && masked_bits < 58 )
      break;
  }
  iteration_count = 0;
  if ( i < (int)g_1862AE024 )
  {
    iteration_count_2 = 0;
    do
    {
      if ( iteration_count_2 >= 255 )
        break;
      masked_bits_2 = *((_BYTE *)&g_1862AE028 + i);
      if ( (unsigned __int8)(masked_bits_2 - 48) > 9u && (unsigned __int8)(masked_bits_2 - 45) > 1u )
        break;
      *((_BYTE *)&g_1863AE028 + iteration_count_2) = masked_bits_2;
      ++iteration_count;
      ++iteration_count_2;
      i = ++g_1862AE020;
    }
    while ( (int)g_1862AE020 < (int)g_1862AE024 );
  }
  *((_BYTE *)&g_1863AE028 + iteration_count) = 0;
  crt_sscanf((__int64)&g_1863AE028, "%f", a3);
  return unused_local;
}

//----- (000000014009EA20) ----------------------------------------------------
void            sub_14009EA20(int a1, int a2)
{
  signed int integer_difference;
  __int64 input_value;
  __int64 human_record_offset;
  unsigned int byte1_result;
  __int64 scaled_index;
  unsigned int state_word;
  unsigned int state_word_2;

  if ( a2 != -1 )
  {
    integer_difference = -1;
    input_value = a1;
    human_record_offset = 7166LL * a2;
    if ( (int)dword_140404A6C[human_record_offset + 280658139] > 0 )
      integer_difference = dword_140404A6C[human_record_offset + 280658140];
    byte1_result = 0;
    if ( !g_18329B180 )
      byte1_result = BYTE1(g_183F7CA40) != 0;
    if ( !g_151E46200 )
    {
      byte1_result = 3;
      if ( BYTE1(g_183F7CA40) )
        byte1_result = 2;
    }
    if ( !g_18329B180 )
    {
      if ( !BYTE1(g_183F7C974) && BYTE1(g_183F7C774) )
        sr_player_event_values(input_value, 1u, byte1_result, byte1_result ^ 1);
      if ( LOBYTE(g_183F7C968) && !LOBYTE(g_183F7C768) )
        sr_player_event_values(input_value, 8u, byte1_result, byte1_result ^ 1);
      if ( integer_difference == -1
        || (scaled_index = 1760LL * integer_difference, ((dword_140404A6C[scaled_index + 278845898] - 25) & 0xFFFFFFF7) != 0)
        || dword_140404A6C[scaled_index + 278846052] != 1 )
      {
        if ( !BYTE2(g_183F7C97C) && BYTE2(g_183F7C77C) )
        {
          dword_140404A6C[3597 * input_value + 71856367 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 3;
          dword_140404A6C[3597 * input_value + 71856368 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 3;
          dword_140404A6C[3597 * input_value + 71856369 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = byte1_result;
          dword_140404A6C[3597 * input_value + 71856370 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 0;
          dword_140404A6C[3597 * input_value + 71856362] = ((unsigned __int8)dword_140404A6C[3597 * input_value + 71856362] + 1) & 0x3F;
        }
        if ( !HIBYTE(g_183F7C97C) && HIBYTE(g_183F7C77C) )
        {
          dword_140404A6C[3597 * input_value + 71856367 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 3;
          dword_140404A6C[3597 * input_value + 71856368 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 4;
          dword_140404A6C[3597 * input_value + 71856369 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = byte1_result;
          dword_140404A6C[3597 * input_value + 71856370 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 0;
          dword_140404A6C[3597 * input_value + 71856362] = ((unsigned __int8)dword_140404A6C[3597 * input_value + 71856362] + 1) & 0x3F;
        }
        if ( !LOBYTE(g_183F7C980) && LOBYTE(g_183F7C780) )
        {
          dword_140404A6C[3597 * input_value + 71856367 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 3;
          dword_140404A6C[3597 * input_value + 71856368 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 5;
          dword_140404A6C[3597 * input_value + 71856369 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = byte1_result;
          dword_140404A6C[3597 * input_value + 71856370 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 0;
          dword_140404A6C[3597 * input_value + 71856362] = ((unsigned __int8)dword_140404A6C[3597 * input_value + 71856362] + 1) & 0x3F;
        }
        if ( !BYTE1(g_183F7C980) && BYTE1(g_183F7C780) )
        {
          dword_140404A6C[3597 * input_value + 71856367 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 3;
          dword_140404A6C[3597 * input_value + 71856368 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 6;
          dword_140404A6C[3597 * input_value + 71856369 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = byte1_result;
          dword_140404A6C[3597 * input_value + 71856370 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 0;
          dword_140404A6C[3597 * input_value + 71856362] = ((unsigned __int8)dword_140404A6C[3597 * input_value + 71856362] + 1) & 0x3F;
        }
        if ( !BYTE2(g_183F7C980) && BYTE2(g_183F7C780) )
        {
          dword_140404A6C[3597 * input_value + 71856367 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 3;
          dword_140404A6C[3597 * input_value + 71856368 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 7;
          dword_140404A6C[3597 * input_value + 71856369 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = byte1_result;
          dword_140404A6C[3597 * input_value + 71856370 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 0;
          dword_140404A6C[3597 * input_value + 71856362] = ((unsigned __int8)dword_140404A6C[3597 * input_value + 71856362] + 1) & 0x3F;
        }
      }
      state_word = g_18329CC38;
      if ( g_18329CC38 )
      {
        if ( g_183F7C754 )
        {
          if ( !g_183F7C6B4 )
            state_word = 0;
          g_18329CC38 = state_word;
        }
      }
      else if ( g_18329CC3C )
      {
        dword_140404A6C[3597 * input_value + 71856367 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 3;
        dword_140404A6C[3597 * input_value + 71856368 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = 2;
        dword_140404A6C[3597 * input_value + 71856369 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = byte1_result;
        dword_140404A6C[3597 * input_value + 71856370 + 21 * (int)dword_140404A6C[3597 * input_value + 71856362]] = -1;
        dword_140404A6C[3597 * input_value + 71856362] = ((unsigned __int8)dword_140404A6C[3597 * input_value + 71856362] + 1) & 0x3F;
      }
      if ( g_18329CC2C || state_word )
      {
        state_word_2 = g_18329CC48;
      }
      else
      {
        if ( !g_183F7C750 )
        {
LABEL_49:
          g_18329CC48 = 0;
          return;
        }
        state_word_2 = g_18329CC48;
        if ( !g_183F7C6B0 )
          state_word_2 = 1;
        g_18329CC48 = state_word_2;
      }
      if ( !g_183F7C750 )
        goto LABEL_49;
      if ( state_word_2 )
        dword_140404A6C[3597 * input_value + 71856325] |= 1u;
    }
  }
}

//----- (000000014009F050) ----------------------------------------------------
__int64            sub_14009F050(int a1, __int64 a2, double a3)
{
  unsigned int option_flags;
  __int64 input_value;
  int selection_flag;
  __int64 unrecovered_register_value;
  __int64 unrecovered_register_value_2;
  __int64 unrecovered_register_value_3;
  int masked_bits;
  unsigned int state_word;
  int state_word_2;
  __int64 scaled_index;
  __int64 scaled_index_2;
  __int64 table_value;
  __int64 remaining_count;
  __int64 state_address;
  unsigned int *record_byte_offset;
  __int128 loaded_word;
  __int128 loaded_word_2;
  __int128 loaded_word_3;
  __int128 loaded_word_4;
  __int128 loaded_word_5;
  __int128 loaded_word_6;
  __int128 loaded_word_7;
  __int128 loaded_word_8;
  __int64 loaded_word_9;
  int iteration_count;
  __int128 loaded_word_10;
  __int128 loaded_word_11;
  __int128 loaded_word_12;
  unsigned int *state_address_2;
  int scaled_index_3;
  unsigned int state_word_3;
  unsigned int state_word_4;
  unsigned int cached_game_single_step;
  int state_word_5;
  int state_word_6;
  char byte1_result;
  __int64 scaled_index_4;
  float weighted_sum;
  float scaled_value;
  __int64 scaled_index_5;
  float weighted_sum_2;
  float scaled_value_2;
  char state_word_7;
  unsigned __int8 saved_state_word;
  unsigned int integer_sum;
  int cached_state_word;
  char integer_difference;
  __int64 scaled_index_6;
  int table_value_2;
  unsigned int table_value_3;
  char table_value_4;
  unsigned int cached_game_type;
  unsigned int state_word_8;
  unsigned int xor_value;
  unsigned __int8 integer_difference_2;
  unsigned int integer_sum_2;
  __int64 scaled_index_7;
  char integer_difference_3;
  unsigned __int8 saved_state_word_2;
  unsigned int integer_sum_3;
  int cached_state_word_2;
  __int64 scaled_index_8;
  char integer_difference_4;
  __int64 state_word_9;
  char masked_bits_2;
  __int64 table_value_5;
  __int64 masked_bits_3;
  __int64 lookup_index;
  __int64 scaled_index_9;
  unsigned int table_value_6;
  /* Stack locals keep their original frame adjacency (see frameify.py). */
  _Alignas(16) unsigned char sr_frame_14009F050[96];
#define unused_frame_slot_0 (*(__int64 (*))(void *)(sr_frame_14009F050 + 0)) /* [rsp+0h] */
#define input_value_2 (*(int (*))(void *)(sr_frame_14009F050 + 32)) /* [rsp+20h] */
#define callee_output_word (*(int (*))(void *)(sr_frame_14009F050 + 36)) /* [rsp+24h] */
#define callee_output_word_2 (*(__int64 (*))(void *)(sr_frame_14009F050 + 40)) /* [rsp+28h] */
#define axis (*(__int128 (*))(void *)(sr_frame_14009F050 + 48)) /* [rsp+30h] */
#define cached_xmmword_140278d30 (*(__int128 (*))(void *)(sr_frame_14009F050 + 64)) /* [rsp+40h] */
#define frame_float_at_80 (*(float (*))(void *)(sr_frame_14009F050 + 80)) /* [rsp+50h] */
#define unused_frame_slot_88 (*(__int64 (*))(void *)(sr_frame_14009F050 + 88)) /* [rsp+58h] */

  option_flags = 0;
  input_value = a1;
  input_value_2 = a1;
  renderer_current_font = 2;
  if ( g_183EBFAA8 == 1 )
  {
    g_18329CC24 = 1;
    selection_flag = 1;
    g_183EBFD5C = 0;
  }
  else
  {
    g_183EBFD5C = 1;
    selection_flag = 0;
    if ( !g_183EBFAA8 && a1 != -1 && g_18329CC24 )
      sub_140118B70(a1);
  }
  sub_14003A0F0();
  g_183F7C6B8 = g_183F7C758;
  g_183F7C620 = *(_OWORD *)&g_183F7C6C0;
  g_183F7C630 = g_183F7C6D0;
  g_183F7C640 = g_183F7C6E0;
  g_183F7C650 = g_183F7C6F0;
  g_183F7C660 = g_183F7C700;
  g_183F7C670 = g_183F7C710;
  g_183F7C680 = g_183F7C720;
  g_183F7C690 = g_183F7C730;
  g_183F7C6A0 = g_183F7C740;
  *(_QWORD *)&g_183F7C6B0 = *(_QWORD *)&g_183F7C750;
  g_183F7C758 = sr_menu_relative_mouse(&callee_output_word, (int *)&callee_output_word_2);
  g_183F7C750 = g_183F7C758 & 1;
  g_183F7C754 = (LOBYTE(g_183F7C758) >> 2) & 1;
  g_183F7C6C8 = (float)callee_output_word;
  g_183F7C6CC = (float)(int)callee_output_word_2;
  *(unsigned int *)&g_183F7C6C0 = 1140850688;
  *(unsigned int *)&g_183F7C6C4 = 1134559232;
  sub_140198E40();
  if ( BYTE1(g_183F7C988) )
  {
    BYTE1(g_183F7C988) = 0;
    sub_140095FC0(unrecovered_register_value_2, unrecovered_register_value, unrecovered_register_value_3);
  }
  masked_bits = g_1B0032404;
  state_word = g_1B0032400;
  state_word_2 = 0;
  for ( g_18329CC4C = 0; masked_bits != state_word; g_1B0032404 = masked_bits )
  {
    if ( state_word_2 < 32 )
    {
      dword_140404A6C[5 * state_word_2 + 280649849] = dword_140404A6C[5 * masked_bits + 468760167];
      dword_140404A6C[5 * g_18329CC4C + 280649852] = dword_140404A6C[5 * masked_bits + 468760169];
      dword_140404A6C[5 * g_18329CC4C + 280649851] = dword_140404A6C[5 * masked_bits + 468760168];
      dword_140404A6C[5 * g_18329CC4C + 280649853] = dword_140404A6C[5 * masked_bits + 468760170];
      dword_140404A6C[5 * g_18329CC4C + 280649850] = dword_140404A6C[5 * masked_bits + 468760171];
      state_word_2 = ++g_18329CC4C;
    }
    masked_bits = ((_WORD)masked_bits + 1) & 0x3FF;
  }
  if ( (_DWORD)input_value != -1 )
  {
    scaled_index = (int)dword_140404A6C[3597 * input_value + 71856292];
    if ( (_DWORD)scaled_index != -1 )
    {
      scaled_index_2 = 7166 * scaled_index;
      if ( (int)dword_140404A6C[7166 * scaled_index + 280651318] > 0 && (int)dword_140404A6C[scaled_index_2 + 280658139] > 0 )
      {
        table_value = (int)dword_140404A6C[scaled_index_2 + 280658140];
        if ( (_DWORD)table_value != -1 && dword_140404A6C[1760 * table_value + 278845898] == 39 )
        {
          sub_1400A1640(input_value, table_value);
          state_word_2 = g_18329CC4C;
        }
      }
    }
  }
  remaining_count = 2;
  state_address = (__int64)&g_183F7C960;
  record_byte_offset = &g_183F7C760;
  do
  {
    record_byte_offset += 32;
    loaded_word = *(_OWORD *)state_address;
    loaded_word_2 = *(_OWORD *)(state_address + 16);
    state_address += 128;
    *((_OWORD *)record_byte_offset - 8) = loaded_word;
    loaded_word_3 = *(_OWORD *)(state_address - 96);
    *((_OWORD *)record_byte_offset - 7) = loaded_word_2;
    loaded_word_4 = *(_OWORD *)(state_address - 80);
    *((_OWORD *)record_byte_offset - 6) = loaded_word_3;
    loaded_word_5 = *(_OWORD *)(state_address - 64);
    *((_OWORD *)record_byte_offset - 5) = loaded_word_4;
    loaded_word_6 = *(_OWORD *)(state_address - 48);
    *((_OWORD *)record_byte_offset - 4) = loaded_word_5;
    loaded_word_7 = *(_OWORD *)(state_address - 32);
    *((_OWORD *)record_byte_offset - 3) = loaded_word_6;
    loaded_word_8 = *(_OWORD *)(state_address - 16);
    *((_OWORD *)record_byte_offset - 2) = loaded_word_7;
    *((_OWORD *)record_byte_offset - 1) = loaded_word_8;
    --remaining_count;
  }
  while ( remaining_count );
  loaded_word_9 = *(unsigned __int16 *)(state_address + 64);
  iteration_count = 0;
  loaded_word_10 = *(_OWORD *)(state_address + 16);
  *(_OWORD *)record_byte_offset = *(_OWORD *)state_address;
  loaded_word_11 = *(_OWORD *)(state_address + 32);
  *((_OWORD *)record_byte_offset + 1) = loaded_word_10;
  loaded_word_12 = *(_OWORD *)(state_address + 48);
  *((_OWORD *)record_byte_offset + 2) = loaded_word_11;
  *((_OWORD *)record_byte_offset + 3) = loaded_word_12;
  *((_WORD *)record_byte_offset + 32) = loaded_word_9;
  *((_BYTE *)record_byte_offset + 66) = *(_BYTE *)(state_address + 66);
  if ( state_word_2 > 0 )
  {
    state_address_2 = &g_18329CC58;
    do
    {
      if ( !*(state_address_2 - 1) )
      {
        state_address = (int)*state_address_2;
        if ( (unsigned int)(state_address - 1) <= 0xFE )
        {
          scaled_index_3 = *(state_address_2 - 2);
          if ( scaled_index_3 )
          {
            if ( scaled_index_3 == 1 )
              *((_BYTE *)&g_183F7C960 + state_address) = 0;
          }
          else
          {
            *((_BYTE *)&g_183F7C960 + state_address) = 1;
          }
        }
      }
      ++iteration_count;
      state_address_2 += 5;
    }
    while ( iteration_count < state_word_2 );
  }
  if ( game_unknown_189f0eea0 )
    sub_1400387E0();
  if ( g_183EBFAA8 || !selection_flag )
  {
    state_word_3 = g_18329CC24;
    if ( g_18329CC24 )
    {
      g_18329CC2C = 1;
      goto LABEL_39;
    }
  }
  else
  {
    state_word_3 = 0;
    g_18329CC24 = 0;
  }
  state_word_4 = g_18329CC2C;
  if ( !g_183F7C750 )
    state_word_4 = 0;
  g_18329CC2C = state_word_4;
LABEL_39:
  g_18329CC28 = state_word_3;
  if ( !g_183E93540 && LOBYTE(g_183F7C988) && !LOBYTE(g_183F7C788) )
  {
    LOBYTE(g_183E93550) = 0;
    g_183E93540 = 1;
  }
  if ( replay_active )
  {
    if ( HIBYTE(g_183F7C970) && !HIBYTE(g_183F7C770) )
      game_paused ^= 1u;
    if ( BYTE2(g_183F7C970) )
    {
      cached_game_single_step = game_single_step;
      if ( !BYTE2(g_183F7C770) )
        cached_game_single_step = 1;
      game_single_step = cached_game_single_step;
    }
    if ( LOBYTE(g_183F7C96C) && !LOBYTE(g_183F7C76C) )
      frame_slow_pacing ^= 1u;
    state_word_5 = g_183F79DE4;
    if ( BYTE1(g_183F7C994) )
      state_word_5 = -1;
    g_183F79DE4 = state_word_5;
    if ( BYTE2(g_183F7C97C) )
    {
      state_word_6 = 1;
      g_183F79DE4 = -1;
      g_144CBFAC4 = 1;
      state_word_5 = -1;
    }
    else
    {
      state_word_6 = g_144CBFAC4;
    }
    byte1_result = BYTE1(g_183F7CA40);
    if ( HIBYTE(g_183F7C97C) )
    {
      state_word_6 = 2;
      g_144CBFAC4 = 2;
      if ( BYTE1(g_183F7CA40) )
      {
        g_183F7C398 = g_183F7C37C;
        g_183F7C39C = g_183F7C380;
        g_183F7C3A0 = g_183F7C384;
        axis = xmmword_140278D30;
        frame_float_at_80 = 1.0;
        cached_xmmword_140278d30 = xmmword_140278D30;
        sr_math_mat3_rotate_rows((__int64)&axis, (float *)&axis + 3, sr_export_float_lane_container((unsigned __int64)g_183F7C388));
        sr_math_mat3_rotate_rows((__int64)&axis, (float *)&axis, sr_export_float_lane_container((unsigned __int64)g_183F7C38C));
        *(_QWORD *)&a3 = *(unsigned int *)&g_183F7C390;
        state_word_6 = g_144CBFAC4;
        state_word_5 = g_183F79DE4;
        byte1_result = BYTE1(g_183F7CA40);
        scaled_index_4 = 7LL * (int)g_144CBFAC4;
        weighted_sum = *((float *)&cached_xmmword_140278d30 + 3) * g_183F7C390;
        *(float *)&dword_140404A6C[scaled_index_4 + 284024381] = (float)(*((float *)&cached_xmmword_140278d30 + 2)
                                                            * g_183F7C390)
                                                    + *(float *)&dword_140404A6C[scaled_index_4 + 284024381];
        scaled_value = frame_float_at_80 * *(float *)&a3;
        *(float *)&dword_140404A6C[scaled_index_4 + 284024382] = weighted_sum + *(float *)&dword_140404A6C[scaled_index_4 + 284024382];
        *(float *)&dword_140404A6C[scaled_index_4 + 284024383] = scaled_value + *(float *)&dword_140404A6C[scaled_index_4 + 284024383];
        dword_140404A6C[scaled_index_4 + 284024384] = g_183F7C388;
        dword_140404A6C[scaled_index_4 + 284024385] = g_183F7C38C;
      }
    }
    if ( LOBYTE(g_183F7C980) )
    {
      state_word_6 = 3;
      g_144CBFAC4 = 3;
      if ( byte1_result )
      {
        g_183F7C3B4 = g_183F7C37C;
        g_183F7C3B8 = g_183F7C380;
        g_183F7C3BC = g_183F7C384;
        axis = xmmword_140278D30;
        frame_float_at_80 = 1.0;
        cached_xmmword_140278d30 = xmmword_140278D30;
        sr_math_mat3_rotate_rows((__int64)&axis, (float *)&axis + 3, sr_export_float_lane_container((unsigned __int64)g_183F7C388));
        sr_math_mat3_rotate_rows((__int64)&axis, (float *)&axis, sr_export_float_lane_container((unsigned __int64)g_183F7C38C));
        *(_QWORD *)&a3 = *(unsigned int *)&g_183F7C390;
        state_word_6 = g_144CBFAC4;
        state_word_5 = g_183F79DE4;
        byte1_result = BYTE1(g_183F7CA40);
        scaled_index_5 = 7LL * (int)g_144CBFAC4;
        weighted_sum_2 = *((float *)&cached_xmmword_140278d30 + 3) * g_183F7C390;
        *(float *)&dword_140404A6C[scaled_index_5 + 284024381] = (float)(*((float *)&cached_xmmword_140278d30 + 2)
                                                            * g_183F7C390)
                                                    + *(float *)&dword_140404A6C[scaled_index_5 + 284024381];
        scaled_value_2 = frame_float_at_80 * *(float *)&a3;
        *(float *)&dword_140404A6C[scaled_index_5 + 284024382] = weighted_sum_2 + *(float *)&dword_140404A6C[scaled_index_5 + 284024382];
        *(float *)&dword_140404A6C[scaled_index_5 + 284024383] = scaled_value_2 + *(float *)&dword_140404A6C[scaled_index_5 + 284024383];
        dword_140404A6C[scaled_index_5 + 284024384] = g_183F7C388;
        dword_140404A6C[scaled_index_5 + 284024385] = g_183F7C38C;
      }
    }
    state_word_7 = g_183F7C78C;
    if ( LOBYTE(g_183F7C98C) && !LOBYTE(g_183F7C78C) )
    {
      saved_state_word = state_word_5;
      if ( state_word_5 >= 0 )
      {
        LOBYTE(integer_sum) = state_word_5 + 1;
        if ( byte1_result )
          LOBYTE(integer_sum) = state_word_5 - 1;
      }
      else
      {
        LOBYTE(integer_sum) = 0;
        saved_state_word = -1;
      }
      integer_sum = (unsigned __int8)integer_sum;
      cached_state_word = saved_state_word;
      while ( 1 )
      {
        state_address = 28664LL * integer_sum;
        if ( *(unsigned int *)((char *)&g_18329E308 + state_address) )
        {
          if ( *(int *)((char *)&g_18329E344 + state_address) > 0
            && *(unsigned int *)((char *)&g_1832A5284 + state_address) <= 2 )
          {
            break;
          }
        }
        integer_difference = 1;
        if ( byte1_result )
          integer_difference = -1;
        integer_sum = (unsigned __int8)(integer_sum + integer_difference);
        if ( integer_sum == cached_state_word )
          goto LABEL_82;
      }
      state_word_5 = integer_sum;
      g_183F79DE4 = integer_sum;
    }
LABEL_82:
    if ( state_word_6 == 1 )
    {
      sub_140105180(1, state_address, a3);
    }
    else
    {
      sub_140105470(state_word_6, state_address, a3);
      if ( state_word_5 != -1 )
        sub_14002EDF0(state_word_6, (__int64)&dword_140404A6C[7166 * state_word_5 + 280651335]);
    }
    state_word_3 = g_18329CC24;
  }
  else
  {
    state_word_5 = g_183F79DE4;
    byte1_result = BYTE1(g_183F7CA40);
    state_word_7 = g_183F7C78C;
  }
  if ( (_DWORD)input_value != -1 && !game_unknown_189f0eea0 )
  {
    callee_output_word_2 = input_value;
    scaled_index_6 = 3597 * input_value;
    table_value_2 = dword_140404A6C[scaled_index_6 + 71856345];
    if ( table_value_2 >= 0 )
    {
      table_value_3 = dword_140404A6C[scaled_index_6 + 71856342];
      dword_140404A6C[21 * (int)dword_140404A6C[scaled_index_6 + 71856362] + 71856367 + scaled_index_6] = 0;
      dword_140404A6C[21 * (int)dword_140404A6C[scaled_index_6 + 71856362] + 71856368 + scaled_index_6] = table_value_3;
      dword_140404A6C[21 * (int)dword_140404A6C[scaled_index_6 + 71856362] + 71856369 + scaled_index_6] = table_value_2;
      *(_OWORD *)&dword_140404A6C[21 * (int)dword_140404A6C[scaled_index_6 + 71856362] + 71856372 + scaled_index_6] = *(_OWORD *)&dword_140404A6C[scaled_index_6 + 71856346];
      table_value_4 = dword_140404A6C[scaled_index_6 + 71856362] + 1;
      dword_140404A6C[scaled_index_6 + 71856345] = -1;
      dword_140404A6C[scaled_index_6 + 71856362] = table_value_4 & 0x3F;
      LOBYTE(dword_140404A6C[scaled_index_6 + 71856346]) = 0;
      if ( dword_140404A6C[scaled_index_6 + 71856342] - 14 <= 5 )
        dword_140404A6C[scaled_index_6 + 71857986] = 0;
      dword_140404A6C[scaled_index_6 + 71857986] = 0;
    }
    cached_game_type = game_type;
    state_word_8 = g_18329B180;
    if ( game_type == 4 && dword_140404A6C[scaled_index_6 + 71856266] )
    {
      if ( dword_140404A6C[scaled_index_6 + 71856342] == 1
        && HIBYTE(g_183F7C984)
        && !HIBYTE(g_183F7C784) )
      {
        xor_value = g_183F79DEC ^ 1;
        g_183F79DEC ^= 1u;
      }
      else
      {
        xor_value = g_183F79DEC;
      }
      if ( xor_value )
      {
        if ( BYTE2(g_183F7C97C) )
          state_word_5 = -1;
        g_183F79DE4 = state_word_5;
        if ( LOBYTE(g_183F7C98C) )
        {
          if ( !state_word_7 )
          {
            if ( state_word_5 >= 0 )
            {
              integer_difference_2 = state_word_5 + 1;
              if ( byte1_result )
                integer_difference_2 = state_word_5 - 1;
            }
            else
            {
              integer_difference_2 = 0;
              LOBYTE(state_word_5) = -1;
            }
            integer_sum_2 = integer_difference_2;
            while ( 1 )
            {
              scaled_index_7 = 7166LL * integer_sum_2;
              if ( dword_140404A6C[scaled_index_7 + 280651303] )
              {
                if ( (int)dword_140404A6C[scaled_index_7 + 280651318] > 0 )
                  break;
              }
              integer_difference_3 = 1;
              if ( byte1_result )
                integer_difference_3 = -1;
              integer_sum_2 = (unsigned __int8)(integer_sum_2 + integer_difference_3);
              if ( integer_sum_2 == (unsigned __int8)state_word_5 )
                goto LABEL_140;
            }
            g_183F79DE4 = integer_sum_2;
          }
        }
      }
    }
    else
    {
      g_183F79DEC = 0;
      if ( (game_type == 3 || game_type - 5 <= 2)
        && !g_183F79DE8
        && !g_18329B180 )
      {
        if ( BYTE2(g_183F7C97C) )
          state_word_5 = -1;
        if ( LOBYTE(g_183F7C98C) && !state_word_7 )
        {
          saved_state_word_2 = state_word_5;
          if ( state_word_5 >= 0 )
          {
            LOBYTE(integer_sum_3) = state_word_5 + 1;
            if ( byte1_result )
              LOBYTE(integer_sum_3) = state_word_5 - 1;
          }
          else
          {
            LOBYTE(integer_sum_3) = 0;
            saved_state_word_2 = -1;
          }
          integer_sum_3 = (unsigned __int8)integer_sum_3;
          cached_state_word_2 = saved_state_word_2;
          while ( 1 )
          {
            scaled_index_8 = 7166LL * integer_sum_3;
            if ( dword_140404A6C[scaled_index_8 + 280651303] )
            {
              if ( (int)dword_140404A6C[scaled_index_8 + 280651318] > 0 && dword_140404A6C[scaled_index_8 + 280658438] <= 2 )
                break;
            }
            integer_difference_4 = 1;
            if ( byte1_result )
              integer_difference_4 = -1;
            integer_sum_3 = (unsigned __int8)(integer_sum_3 + integer_difference_4);
            if ( integer_sum_3 == cached_state_word_2 )
              goto LABEL_137;
          }
          state_word_5 = integer_sum_3;
        }
LABEL_137:
        if ( game_state != 2 )
          state_word_5 = -1;
        g_183F79DE4 = state_word_5;
      }
    }
LABEL_140:
    state_word_9 = g_18329CC38;
    g_18329CC3C = g_18329CC38;
    *(_QWORD *)&g_18329CC40 = 0;
    masked_bits_2 = *((_BYTE *)&g_183F7C960 + (int)g_18329DEE0);
    if ( !masked_bits_2 )
      state_word_9 = 0;
    g_18329CC38 = state_word_9;
    if ( !g_18329B180 )
    {
      g_18329CC44 = *((_BYTE *)&g_183F7C960 + (int)g_18329DEE8) != 0;
      if ( !masked_bits_2 || *((_BYTE *)&g_183F7C760 + (int)g_18329DEE0) )
      {
        if ( !(_DWORD)state_word_9 )
          g_18329CC40 = g_183F7C754 != 0;
      }
      else
      {
        g_18329CC38 = 1;
      }
    }
    table_value_5 = (int)dword_140404A6C[scaled_index_6 + 71856292];
    dword_140404A6C[scaled_index_6 + 71856339] = 0;
    if ( (_DWORD)table_value_5 != -1 )
    {
      state_word_9 = 28664 * table_value_5;
      if ( (int)dword_140404A6C[7166 * table_value_5 + 280651318] > 0 )
      {
        masked_bits_3 = *(int *)((char *)&g_18329E330 + state_word_9);
        dword_140404A6C[scaled_index_6 + 71856339] = 1;
        if ( (_DWORD)masked_bits_3 != -1 )
        {
          if ( dword_140404A6C[24944 * dword_140404A6C[5210 * masked_bits_3 + 129716710] + 346707719] == 1
            || *(unsigned int *)((char *)&g_18329E334 + state_word_9) )
          {
            dword_140404A6C[scaled_index_6 + 71856339] = 2;
          }
          else
          {
            dword_140404A6C[scaled_index_6 + 71856339] = 3;
          }
        }
        goto LABEL_175;
      }
    }
    lookup_index = callee_output_word_2;
    scaled_index_9 = 3597 * callee_output_word_2;
    *(_QWORD *)&dword_140404A6C[scaled_index_9 + 71856293] = 0;
    *(_QWORD *)&dword_140404A6C[scaled_index_9 + 71856295] = 0;
    dword_140404A6C[scaled_index_6 + 71856325] = 0;
    *(_QWORD *)&dword_140404A6C[scaled_index_6 + 71856331] = 0;
    if ( cached_game_type == 3 || cached_game_type - 5 <= 2 || cached_game_type == 4 && dword_140404A6C[scaled_index_6 + 71856266] )
    {
      if ( !state_word_3 )
      {
        sub_140105180(1, state_word_9, a3);
        goto LABEL_164;
      }
    }
    else if ( !state_word_3 )
    {
LABEL_164:
      if ( !state_word_8 )
      {
        if ( BYTE2(g_183F7C97C) )
        {
          option_flags = 64;
          dword_140404A6C[scaled_index_6 + 71856325] = 64;
        }
        if ( HIBYTE(g_183F7C97C) )
        {
          option_flags |= 0x80u;
          dword_140404A6C[scaled_index_6 + 71856325] = option_flags;
        }
        if ( LOBYTE(g_183F7C980) )
        {
          option_flags |= 0x100u;
          dword_140404A6C[scaled_index_6 + 71856325] = option_flags;
        }
        if ( BYTE1(g_183F7C980) )
        {
          option_flags |= 0x200u;
          dword_140404A6C[scaled_index_6 + 71856325] = option_flags;
        }
        if ( BYTE1(g_183F7C974) )
          dword_140404A6C[3597 * lookup_index + 71856325] = option_flags | 0x1000;
      }
    }
LABEL_175:
    table_value_6 = dword_140404A6C[scaled_index_6 + 71856339];
    switch ( table_value_6 )
    {
      case 1u:
        sub_1400A21B0(input_value_2);
        break;
      case 2u:
        sub_1400A0EB0(input_value_2);
        break;
      case 3u:
        sub_1400A1D20(input_value_2);
        break;
    }
    dword_140404A6C[scaled_index_6 + 71856340] = dword_140404A6C[scaled_index_6 + 71856339];
  }
  return 0; /* the function has no caller */
}

#undef unused_frame_slot_0
#undef input_value_2
#undef callee_output_word
#undef callee_output_word_2
#undef axis
#undef cached_xmmword_140278d30
#undef frame_float_at_80
#undef unused_frame_slot_88

// 14009F41D: conditional instruction was optimized away because rdx.8 is in (1..FF)

