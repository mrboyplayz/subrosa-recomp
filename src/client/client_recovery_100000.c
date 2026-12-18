#include "shared_client.h"
#include "../engine/render_targets.h"
#include "../engine/render_debug.h"
#include "../engine/render_world_stream.h"
#include "../engine/gpu_buffers.h"
#include "../engine/model_draw.h"
#include "../engine/area_bounds.h"
#include "../engine/net_bits.h"
#include "../engine/physics_kernels.h"

//----- (00000001401063E0) ----------------------------------------------------
unsigned int *sub_1401063E0()
{
  signed int state_word;
  signed int iteration_count;
  signed int integer_sum;
  unsigned int *state_address;
  __int64 iteration_count_2;
  char masked_bits;
  char masked_bits_2;
  int state_word_2;
  int record_byte_offset;
  __int64 shifted_bits;
  int state_word_3;
  __m128i si128;
  __int64 record_byte_offset_2;
  unsigned int *state_address_2;
  __m128i converted_vector;
  __m128i converted_vector_2;
  __m128i converted_vector_3;
  __m128i converted_vector_4;
  __m128i reordered_vector;
  __m128i converted_vector_5;
  __m128i reordered_vector_2;
  __m128i converted_vector_6;
  __m128i vector_result;
  __m128i converted_vector_7;
  unsigned int *buffer_cursor;
  unsigned int *state_address_3;
  __int64 remaining_count;
  int scaled_index;
  int iteration_count_3;
  unsigned int *result;
  unsigned int *buffer_cursor_2;
  char *destination_text;
  bool comparison_result;
  unsigned int *state_address_4;
  unsigned int *state_address_5;
  char input_byte;
  int iteration_count_4;
  int element_index;
  __int64 element_index_2;
       char *source_text;
  char *destination_text_2;

  sub_1400ED940("readme.txt");
  state_word = g_1862AE024;
  iteration_count = g_1862AE020;
  integer_sum = 0;
  g_183E53120 = 0;
  do
  {
    if ( iteration_count >= state_word )
      break;
    state_address = &dword_140404A6C[64 * (__int64)integer_sum + 283720110];
    iteration_count_2 = 0;
    do
    {
      if ( iteration_count_2 >= 123 )
        break;
      masked_bits = *((_BYTE *)&g_1862AE028 + iteration_count);
      if ( masked_bits == 13 )
        break;
      if ( masked_bits == 10 )
        break;
      ++iteration_count;
      *((_BYTE *)state_address + iteration_count_2++) = masked_bits;
      g_1862AE020 = iteration_count;
    }
    while ( iteration_count < state_word );
    for ( *((_BYTE *)state_address + iteration_count_2) = 0; iteration_count < state_word; g_1862AE020 = ++iteration_count )
    {
      masked_bits_2 = *((_BYTE *)&g_1862AE028 + iteration_count);
      if ( masked_bits_2 != 13 && masked_bits_2 != 10 )
        break;
    }
    integer_sum = g_183E53120 + 1;
    g_183E53120 = integer_sum;
  }
  while ( integer_sum < 1022 );
  state_word_2 = g_160361344;
  record_byte_offset = 0;
  renderer_sort_count = g_160361344;
  LOBYTE(dword_140404A6C[64 * (__int64)integer_sum + 283720110]) = 0;
  shifted_bits = (__int64)(int)++g_183E53120 << 8;
  *(_QWORD *)((char *)&g_183E53124 + shifted_bits) = 0x6C20303120706F54LL;
  *(unsigned int *)((char *)&g_183E5312C + shifted_bits) = 7631721;
  state_word_3 = ++g_183E53120;
  if ( state_word_2 >= 8 )
  {
    si128 = _mm_load_si128((     __m128i *)&xmmword_140279890);
    record_byte_offset_2 = 0;
    state_address_2 = &g_160361464;
    do
    {
      converted_vector = _mm_cvtsi32_si128(state_address_2[28]);
      record_byte_offset += 8;
      converted_vector_2 = _mm_cvtsi32_si128(*(state_address_2 - 28));
      converted_vector_3 = _mm_cvtsi32_si128(*state_address_2);
      converted_vector_4 = _mm_cvtsi32_si128(*(state_address_2 - 56));
      state_address_2 += 224;
      reordered_vector = _mm_unpacklo_epi32(converted_vector_3, converted_vector);
      converted_vector_5 = _mm_cvtsi32_si128(*(state_address_2 - 84));
      reordered_vector_2 = _mm_unpacklo_epi64(_mm_unpacklo_epi32(converted_vector_4, converted_vector_2), reordered_vector);
      converted_vector_6 = _mm_cvtsi32_si128(*(state_address_2 - 112));
      vector_result = _mm_sub_epi32(si128, reordered_vector_2);
      converted_vector_7 = _mm_cvtsi32_si128(*(state_address_2 - 168));
      *(__m128i_u *)&dword_140404A6C[record_byte_offset_2 + 437192782] = vector_result;
      *(__m128i_u *)&dword_140404A6C[record_byte_offset_2 + 437192786] = _mm_sub_epi32(
                                                        si128,
                                                        _mm_unpacklo_epi64(
                                                          _mm_unpacklo_epi32(converted_vector_7, _mm_cvtsi32_si128(*(state_address_2 - 140))),
                                                          _mm_unpacklo_epi32(converted_vector_6, converted_vector_5)));
      record_byte_offset_2 += 8;
    }
    while ( record_byte_offset_2 < state_word_2 - (state_word_2 & 7) );
  }
  if ( record_byte_offset < state_word_2 )
  {
    buffer_cursor = &dword_140404A6C[record_byte_offset + 437192782];
    state_address_3 = &dword_140404A6C[28 * record_byte_offset + 134050374];
    remaining_count = (unsigned int)(state_word_2 - record_byte_offset);
    do
    {
      ++buffer_cursor;
      scaled_index = -1879048193 - *state_address_3;
      state_address_3 += 28;
      *(buffer_cursor - 1) = scaled_index;
      --remaining_count;
    }
    while ( remaining_count );
  }
  sr_renderer_sort();
  iteration_count_3 = 0;
  result = &g_1A85C6BCC;
  buffer_cursor_2 = &g_1A85C6BA4;
  do
  {
    if ( iteration_count_3 < state_word_2 )
    {
      crt_sprintf(
        &g_144AFA5A0,
        "%d. %s   $",
        iteration_count_3 + 1,
        (     char *)&dword_140404A6C[28 * *buffer_cursor_2 + 134050365]);
      format_with_thousands(&g_144AFA7A0, dword_140404A6C[28 * *buffer_cursor_2 + 134050374]);
      destination_text = (char *)&g_144AFA59C + 3;
      do
        comparison_result = *++destination_text == 0;
      while ( !comparison_result );
      strcpy(destination_text, (     char *)&g_144AFA7A0);
      state_address_4 = &g_144AFA5A0;
      state_address_5 = &dword_140404A6C[64 * (__int64)(int)g_183E53120 + 283720110];
      do
      {
        input_byte = *(_BYTE *)state_address_4;
        state_address_4 = (unsigned int *)((char *)state_address_4 + 1);
        *(_BYTE *)state_address_5 = input_byte;
        state_address_5 = (unsigned int *)((char *)state_address_5 + 1);
      }
      while ( input_byte );
      result = &g_1A85C6BCC;
      state_word_2 = g_160361344;
      state_word_3 = ++g_183E53120;
    }
    ++iteration_count_3;
    ++buffer_cursor_2;
  }
  while ( (__int64)buffer_cursor_2 < (__int64)&g_1A85C6BCC );
  iteration_count_4 = 0;
  LOBYTE(g_183E93124) = 0;
  element_index = 0;
  if ( state_word_3 > 0 )
  {
    result = nullptr;
    do
    {
      element_index_2 = -1;
      source_text = (     char *)&dword_140404A6C[64 * (__int64)element_index + 283720110];
      do
        ++element_index_2;
      while ( source_text[element_index_2] );
      if ( (unsigned __int64)(iteration_count_4 + element_index_2) < 0x3FE )
      {
        destination_text_2 = (char *)&g_183E93120 + 3;
        do
          comparison_result = *++destination_text_2 == 0;
        while ( !comparison_result );
        strcpy(destination_text_2, source_text);
        for ( ; (__int64)result < 1022; result = (unsigned int *)((char *)result + 1) )
        {
          if ( !*((_BYTE *)&g_183E93124 + (_QWORD)result) )
            break;
          ++iteration_count_4;
        }
        *((_BYTE *)&g_183E93124 + (_QWORD)result) = 10;
        ++iteration_count_4;
        result = (unsigned int *)((char *)result + 1);
        *((_BYTE *)&g_183E93124 + (_QWORD)result) = 0;
        state_word_3 = g_183E53120;
      }
      ++element_index;
    }
    while ( element_index < state_word_3 );
  }
  return result;
}

// 14010653D: conditional instruction was optimized away because esi.4>=8
// 140106537: mask 0x80000007 is shortened because esi.4 <= 0x7FFFFFFF

//----- (000000014010C110) ----------------------------------------------------
__int64            sub_14010C110(int a1)
{
  __int64 record_word_offset;
  unsigned int masked_bits;
  unsigned int masked_bits_2;
  unsigned int masked_bits_3;
  char *state_address;
  __int64 masked_bits_4;
  float weighted_sum;
  float weighted_sum_2;
  float weighted_sum_3;
  __int64 masked_bits_5;
  float weighted_sum_4;
  float weighted_sum_5;
  float weighted_sum_6;
  __int64 masked_bits_6;
  __int64 masked_bits_7;
  float weighted_sum_7;
  float weighted_sum_8;
  __int64 masked_bits_8;
  float weighted_sum_9;
  int running_total;
  int state_address_2;
  float weighted_sum_10;
  int saved_weighted_sum;
  float weighted_sum_11;
  int saved_weighted_sum_2;
  int state_address_3;
  unsigned __int64 iteration_count;
  __int64 running_total_2;
  __int64 record_byte_offset;
  unsigned __int64 remaining_count;
  unsigned __int64 element_index;
  __int64 remaining_count_2;
  __int64 scaled_index;
  __int64 saved_running_total;
  __int64 element_index_2;
  __int64 table_value;
  __int64 scaled_index_2;
  int *saved_state_address;
  __int64 body;
  __int64 scaled_index_3;
  float *state_address_4;
  float *running_total_3;
  float product_difference;
  float combined_products;
  float state_address_5;
  float state_address_6;
  float weighted_sum_12;
  float state_address_7;
  float weighted_sum_13;
  float component_delta;
  float component_delta_2;
  float product_difference_2;
  unsigned int float_word;
  unsigned int float_word_2;
  bool comparison_result;
  _DWORD scratch_buffer[16];
  float sr_train_track_hit[12];
  /* Stack locals keep their original frame adjacency (see frameify.py). */
  _Alignas(16) unsigned char sr_frame_14010C110[49568];
#define remaining_count_3 (*(__int64 (*))(void *)(sr_frame_14010C110 + 0)) /* [rsp+20h] */
#define saved_remaining_count (*(unsigned __int64 (*))(void *)(sr_frame_14010C110 + 8)) /* [rsp+28h] */
#define packed_word_bits (*(__int64 (*))(void *)(sr_frame_14010C110 + 16)) /* [rsp+30h] */
#define saved_state_address_2 (*(int (*))(void *)(sr_frame_14010C110 + 24)) /* [rsp+38h] */
#define saved_record_word_offset (*(__int64 (*))(void *)(sr_frame_14010C110 + 32)) /* [rsp+40h] */
#define state_address_8 (*(char * (*))(void *)(sr_frame_14010C110 + 40)) /* [rsp+48h] */
#define float_buffer (*(float (*)[4])(void *)(sr_frame_14010C110 + 48)) /* [rsp+50h] */
#define offset (*(unsigned int (*)[4])(void *)(sr_frame_14010C110 + 64)) /* [rsp+60h] */
#define callee_output_word (*(int (*)[12356])(void *)(sr_frame_14010C110 + 128)) /* [rsp+A0h] */
#define unused_frame_slot_49552 (*(__int64 (*))(void *)(sr_frame_14010C110 + 49552)) /* [rsp+C1B0h] */

  record_word_offset = 20840LL * a1;
  masked_bits = *(unsigned int *)((char *)&g_15F2D9250 + record_word_offset);
  masked_bits_2 = *(unsigned int *)((char *)&g_15F2D9254 + record_word_offset);
  masked_bits_3 = *(unsigned int *)((char *)&g_15F2D9258 + record_word_offset);
  saved_record_word_offset = record_word_offset;
  state_address = (char *)&g_15F2DE1BC + record_word_offset;
  state_address_8 = (char *)&g_15F2DE1BC + record_word_offset;
  masked_bits_4 = 47LL * *(int *)((char *)&g_15F2D9228 + record_word_offset);
  weighted_sum = *(float *)&dword_140404A6C[masked_bits_4 + 18215729];
  weighted_sum_2 = *(float *)&dword_140404A6C[masked_bits_4 + 18215728];
  weighted_sum_3 = *(float *)&dword_140404A6C[masked_bits_4 + 18215727];
  masked_bits_5 = 47LL * *(int *)((char *)&g_15F2DE1BC + record_word_offset);
  weighted_sum_4 = *(float *)&dword_140404A6C[masked_bits_5 + 18215728];
  weighted_sum_5 = *(float *)&dword_140404A6C[masked_bits_5 + 18215729];
  weighted_sum_6 = *(float *)&dword_140404A6C[masked_bits_5 + 18215727];
  masked_bits_6 = *(int *)((char *)&g_15F2DE1C8 + record_word_offset);
  masked_bits_7 = 18LL * *(int *)((char *)&g_15F2DE1C4 + record_word_offset);
  *(float *)&dword_140404A6C[2 * masked_bits_7 + 485543033] = (float)((float)(weighted_sum_4 * weighted_sum) - (float)(weighted_sum_5 * weighted_sum_2)) * 0.0625;
  *(float *)&dword_140404A6C[2 * masked_bits_7 + 485543034] = (float)((float)(weighted_sum_3 * weighted_sum_5) - (float)(weighted_sum_6 * weighted_sum)) * 0.0625;
  *(float *)&dword_140404A6C[2 * masked_bits_7 + 485543035] = (float)((float)(weighted_sum_6 * weighted_sum_2) - (float)(weighted_sum_3 * weighted_sum_4)) * 0.0625;
  dword_140404A6C[2 * masked_bits_7 + 485543052] = 1;
  dword_140404A6C[2 * masked_bits_7 + 485543053] = masked_bits;
  dword_140404A6C[2 * masked_bits_7 + 485543054] = masked_bits_2;
  dword_140404A6C[2 * masked_bits_7 + 485543055] = masked_bits_3;
  weighted_sum_7 = *(float *)&dword_140404A6C[47 * masked_bits_6 + 18215728];
  weighted_sum_8 = *(float *)&dword_140404A6C[47 * masked_bits_6 + 18215729];
  masked_bits_8 = 18LL * *(int *)((char *)&g_15F2DE1D0 + record_word_offset);
  weighted_sum_9 = *(float *)&dword_140404A6C[47 * masked_bits_6 + 18215727];
  *(float *)&dword_140404A6C[2 * masked_bits_8 + 485543033] = (float)((float)(weighted_sum_7 * weighted_sum) - (float)(weighted_sum_8 * weighted_sum_2)) * 0.0625;
  *(float *)&dword_140404A6C[2 * masked_bits_8 + 485543034] = (float)((float)(weighted_sum_3 * weighted_sum_8) - (float)(weighted_sum_9 * weighted_sum)) * 0.0625;
  *(float *)&dword_140404A6C[2 * masked_bits_8 + 485543035] = (float)((float)(weighted_sum_9 * weighted_sum_2) - (float)(weighted_sum_3 * weighted_sum_7)) * 0.0625;
  dword_140404A6C[2 * masked_bits_8 + 485543052] = 1;
  dword_140404A6C[2 * masked_bits_8 + 485543053] = masked_bits;
  dword_140404A6C[2 * masked_bits_8 + 485543054] = masked_bits_2;
  dword_140404A6C[2 * masked_bits_8 + 485543055] = masked_bits_3;
  running_total = 0;
  state_address_2 = (int)(float)(*(float *)((char *)&g_15F2D92B0 + record_word_offset) * 0.015625);
  weighted_sum_10 = *(float *)((char *)&g_15F2D92BC + record_word_offset) * 0.015625;
  saved_state_address_2 = state_address_2;
  saved_weighted_sum = (int)weighted_sum_10;
  weighted_sum_11 = *(float *)((char *)&g_15F2D92B8 + record_word_offset) * 0.015625;
  LODWORD(packed_word_bits) = saved_weighted_sum;
  saved_weighted_sum_2 = (int)weighted_sum_11;
  state_address_3 = (int)(float)(*(float *)((char *)&g_15F2D92C4 + record_word_offset) * 0.015625);
  if ( (int)weighted_sum_11 <= state_address_3 )
  {
    iteration_count = saved_weighted_sum_2;
    remaining_count_3 = saved_weighted_sum_2;
    running_total_2 = 0;
    record_byte_offset = (__int64)saved_weighted_sum_2 << 6;
    remaining_count = (unsigned int)(state_address_3 - saved_weighted_sum_2 + 1);
    saved_remaining_count = (unsigned int)remaining_count;
    do
    {
      if ( iteration_count <= 0x3F && state_address_2 <= saved_weighted_sum )
      {
        element_index = state_address_2;
        remaining_count_2 = (unsigned int)(saved_weighted_sum - state_address_2 + 1);
        do
        {
          if ( element_index <= 0x3F )
          {
            scaled_index = (int)dword_140404A6C[9 * element_index + 254352099 + 9 * record_byte_offset];
            if ( (int)scaled_index > 0 )
            {
              crt_memcpy(
                (__m128i *)&callee_output_word[running_total_2 + 12292],
                (     __m128i *)(((intptr_t)dword_140404A6C - 0x404a6cLL) + 36 * (element_index + record_byte_offset) + 1021621756),
                4 * scaled_index);
              running_total += scaled_index;
              running_total_2 += scaled_index;
            }
          }
          ++element_index;
          --remaining_count_2;
        }
        while ( remaining_count_2 );
        iteration_count = remaining_count_3;
        state_address_2 = saved_state_address_2;
        remaining_count = saved_remaining_count;
        saved_weighted_sum = packed_word_bits;
      }
      ++iteration_count;
      record_byte_offset += 64;
      --remaining_count;
      remaining_count_3 = iteration_count;
      saved_remaining_count = remaining_count;
    }
    while ( remaining_count );
    record_word_offset = saved_record_word_offset;
    state_address = state_address_8;
  }
  saved_running_total = running_total;
  saved_record_word_offset = running_total;
  if ( running_total > 0 )
  {
    element_index_2 = 0;
    packed_word_bits = 0;
    do
    {
      table_value = callee_output_word[element_index_2 + 12292];
      scaled_index_2 = 15432 * table_value;
      if ( !dword_140404A6C[15432 * table_value + 358297501]
        && *(float *)&dword_140404A6C[scaled_index_2 + 358312926] <= *(float *)((char *)&g_15F2D92BC + record_word_offset)
        && *(float *)&dword_140404A6C[scaled_index_2 + 358312928] <= *(float *)((char *)&g_15F2D92C4 + record_word_offset)
        && *(float *)&dword_140404A6C[scaled_index_2 + 358312929] >= *(float *)((char *)&g_15F2D92B0 + record_word_offset)
        && *(float *)&dword_140404A6C[scaled_index_2 + 358312931] >= *(float *)((char *)&g_15F2D92B8 + record_word_offset) )
      {
        callee_output_word[0] = 0;
        callee_output_word[12289] = 0;
        sub_1401885C0(callee_output_word, table_value, 0);
        sub_1401885C0(callee_output_word, table_value, 1);
        saved_state_address = (int *)state_address;
        saved_remaining_count = (unsigned __int64)state_address;
        remaining_count_3 = 2;
        do
        {
          body = *saved_state_address;
          scaled_index_3 = 47 * body;
          state_address_4 = (float *)&dword_140404A6C[47 * body + 18215715];
          running_total_3 = (float *)dword_1402B34F8;
          do
          {
            product_difference = (float)(*(running_total_3 - 2) - 0.5) * 1.4349999;
            combined_products = (float)((float)(*running_total_3 - 0.5) + *running_total_3) - 0.5;
            state_address_5 = (float)((float)(product_difference * *(float *)&dword_140404A6C[scaled_index_3 + 18215725]) + state_address_4[1])
                + (float)(combined_products * *(float *)&dword_140404A6C[scaled_index_3 + 18215731]);
            state_address_6 = (float)((float)((float)(product_difference * *(float *)&dword_140404A6C[scaled_index_3 + 18215724]) + *state_address_4)
                        + (float)(combined_products * *(float *)&dword_140404A6C[scaled_index_3 + 18215730]))
                - (float)(*(float *)&dword_140404A6C[scaled_index_3 + 18215727] * 0.5);
            weighted_sum_12 = *(float *)&dword_140404A6C[scaled_index_3 + 18215729] * 0.5;
            state_address_7 = (float)((float)(product_difference * *(float *)&dword_140404A6C[scaled_index_3 + 18215726]) + state_address_4[2])
                + (float)(combined_products * *(float *)&dword_140404A6C[scaled_index_3 + 18215732]);
            weighted_sum_13 = *(float *)&dword_140404A6C[scaled_index_3 + 18215728] * 0.5;
            float_buffer[0] = state_address_6;
            component_delta = state_address_7 - weighted_sum_12;
            component_delta_2 = state_address_5 - weighted_sum_13;
            float_buffer[2] = component_delta;
            float_buffer[1] = component_delta_2;
            if ( sub_1400DA300((__int64)sr_train_track_hit, callee_output_word, (float *)&dword_140404A6C[47 * body + 18215715], float_buffer) )
            {
              scratch_buffer[12] = 1040187392;
              scratch_buffer[10] = 1040187392;
              product_difference_2 = state_address_6 - *state_address_4;
              scratch_buffer[8] = 0;
              *(float *)&float_word = component_delta_2 - state_address_4[1];
              *(float *)offset = product_difference_2;
              *(float *)&float_word_2 = component_delta - state_address_4[2];
              offset[1] = float_word;
              offset[2] = float_word_2;
              sr_physics_add_world_contact(
                body,
                offset,
                ((unsigned *)(void *)(sr_train_track_hit+3)),
                (float)((float)((float)(sr_train_track_hit[0] - state_address_6) * *(float *)((unsigned *)(void *)(sr_train_track_hit+3)))
                      + (float)((float)(sr_train_track_hit[1] - component_delta_2) * *(float *)&((unsigned *)(void *)(sr_train_track_hit+3))[1]))
              + (float)((float)(sr_train_track_hit[2] - component_delta) * *(float *)&((unsigned *)(void *)(sr_train_track_hit+3))[2]),
                0,
                0.125,
                0x3E000000u);
              *(unsigned int *)((char *)&g_15F2DE1B0 + record_word_offset) = table_value;
            }
            running_total_3 += 3;
            g_16B2A2EA0 = 0;
          }
          while ( (__int64)running_total_3 < (__int64)&dword_1402B3528 );
          saved_state_address = (int *)(saved_remaining_count + 12);
          comparison_result = remaining_count_3-- == 1;
          saved_remaining_count += 12LL;
        }
        while ( !comparison_result );
        element_index_2 = packed_word_bits;
        saved_running_total = saved_record_word_offset;
      }
      state_address = state_address_8;
      packed_word_bits = ++element_index_2;
    }
    while ( element_index_2 < saved_running_total );
  }
  return 0; /* compatibility result discarded by all reviewed callers */
}
#undef remaining_count_3
#undef saved_remaining_count
#undef packed_word_bits
#undef saved_state_address_2
#undef saved_record_word_offset
#undef state_address_8
#undef float_buffer
#undef offset
#undef callee_output_word
#undef unused_frame_slot_49552

//----- (000000014010CD40) ----------------------------------------------------
__int64            sub_14010CD40(__m128 *a1, float *a2, float *a3)
{
  __int64 result;
  float *component_sum;
  float *running_total;
  float product_difference;
  float component_delta;
  float component_delta_2;
  float product_difference_2;
  float component_delta_3;
  float component_delta_4;
  float product_difference_3;
  float product_difference_4;
  float product_difference_5;
  float square_root;
  float scaled_ratio;
  float scaled_ratio_2;
  float scaled_ratio_3;
  __int64 element_index;
  __int64 iteration_count;
  float *running_total_2;
  float *running_total_3;
  float scaled_value;
  float source_component_y;
  float product_difference_6;
  float product_difference_7;
  float product_difference_8;
  float product_difference_9;
  float product_difference_10;
  float product_difference_11;
  float product_difference_12;
  float square_root_2;
  float scaled_ratio_4;
  float scaled_ratio_5;
  float scaled_ratio_6;
  float product_difference_13;
  float product_difference_14;
  float product_difference_15;
  /* Stack locals keep their original frame adjacency (see frameify.py). */
  _Alignas(16) unsigned char sr_frame_14010CD40[32];
#define retaddr (*(_UNKNOWN * (*))(void *)(sr_frame_14010CD40 + 0)) /* [rsp+A8h] */
#define saved_scaled_ratio (*(float (*))(void *)(sr_frame_14010CD40 + 8)) /* [rsp+B0h] */
#define saved_scaled_ratio_2 (*(float (*))(void *)(sr_frame_14010CD40 + 24)) /* [rsp+C0h] */

  result = (__int64)&retaddr;
  component_sum = a3 + 1;
  running_total = a3 + 2;
  SR_VEC_PTR_LANES(128, a1, u64)[0] = 0;
  SR_VEC_PTR_LANES(128, a1, u64)[1] = 0;
  product_difference = a3[6] - *a3;
  component_delta = a3[7] - a3[1];
  component_delta_2 = a3[8] - a3[2];
  product_difference_2 = a3[3] - *a3;
  component_delta_3 = a3[4] - a3[1];
  component_delta_4 = a3[5] - a3[2];
  product_difference_3 = (float)(component_delta * component_delta_4) - (float)(component_delta_2 * component_delta_3);
  product_difference_4 = (float)(component_delta_2 * product_difference_2) - (float)(product_difference * component_delta_4);
  product_difference_5 = (float)(product_difference * component_delta_3) - (float)(component_delta * product_difference_2);
  square_root = fsqrt((float)((float)(product_difference_4 * product_difference_4) + (float)(product_difference_3 * product_difference_3)) + (float)(product_difference_5 * product_difference_5));
  if ( square_root == 0.0 )
  {
    scaled_ratio = 0.0;
    scaled_ratio_2 = 0.0;
    scaled_ratio_3 = 0.0;
  }
  else
  {
    scaled_ratio = (float)(1.0 / square_root) * product_difference_3;
    scaled_ratio_2 = (float)(1.0 / square_root) * product_difference_4;
    scaled_ratio_3 = (float)(1.0 / square_root) * product_difference_5;
  }
  element_index = 0;
  saved_scaled_ratio_2 = scaled_ratio_2;
  saved_scaled_ratio = scaled_ratio;
  do
  {
    iteration_count = 0;
    running_total_2 = component_sum;
    do
    {
      if ( iteration_count != element_index )
      {
        result = iteration_count + 1;
        if ( iteration_count + 1 < 4 )
        {
          running_total_3 = running_total_2 + 4;
          do
          {
            if ( result != element_index )
            {
              scaled_value = *running_total_2;
              source_component_y = running_total_2[1];
              product_difference_6 = *(running_total_3 - 1) - *running_total_2;
              product_difference_7 = *(running_total_2 - 1);
              product_difference_8 = *running_total_3 - source_component_y;
              product_difference_9 = *(running_total_3 - 2) - product_difference_7;
              product_difference_10 = (float)(product_difference_6 * scaled_ratio_3) - (float)(product_difference_8 * scaled_ratio_2);
              product_difference_11 = (float)(product_difference_8 * scaled_ratio) - (float)(product_difference_9 * scaled_ratio_3);
              product_difference_12 = (float)(product_difference_9 * scaled_ratio_2) - (float)(product_difference_6 * scaled_ratio);
              square_root_2 = fsqrt((float)((float)(product_difference_11 * product_difference_11) + (float)(product_difference_10 * product_difference_10)) + (float)(product_difference_12 * product_difference_12));
              if ( square_root_2 == 0.0 )
              {
                scaled_ratio_4 = 0.0;
                scaled_ratio_5 = 0.0;
                scaled_ratio_6 = 0.0;
              }
              else
              {
                scaled_ratio_4 = (float)(1.0 / square_root_2) * product_difference_10;
                scaled_ratio_5 = (float)(1.0 / square_root_2) * product_difference_11;
                scaled_ratio_6 = (float)(1.0 / square_root_2) * product_difference_12;
              }
              product_difference_13 = *(running_total - 2) - product_difference_7;
              product_difference_14 = *(running_total - 1) - scaled_value;
              product_difference_15 = *running_total - source_component_y;
              if ( (float)((float)((float)(scaled_ratio_5 * product_difference_14) + (float)(scaled_ratio_4 * product_difference_13)) + (float)(scaled_ratio_6 * product_difference_15)) < 0.0 )
              {
                scaled_ratio_4 = -scaled_ratio_4;
                scaled_ratio_5 = -scaled_ratio_5;
                scaled_ratio_6 = -scaled_ratio_6;
              }
              SR_VEC_PTR_LANES(128, a1, f32)[element_index] = (float)((float)((float)((float)((float)(a2[1] - scaled_value) * scaled_ratio_5)
                                                        + (float)((float)(*a2 - product_difference_7) * scaled_ratio_4))
                                                + (float)((float)(a2[2] - source_component_y) * scaled_ratio_6))
                                        / (float)((float)((float)(scaled_ratio_5 * product_difference_14) + (float)(scaled_ratio_4 * product_difference_13)) + (float)(scaled_ratio_6 * product_difference_15)))
                                + SR_VEC_PTR_LANES(128, a1, f32)[element_index];
            }
            scaled_ratio = saved_scaled_ratio;
            ++result;
            scaled_ratio_2 = saved_scaled_ratio_2;
            running_total_3 += 3;
          }
          while ( result < 4 );
        }
      }
      scaled_ratio = saved_scaled_ratio;
      ++iteration_count;
      scaled_ratio_2 = saved_scaled_ratio_2;
      running_total_2 += 3;
    }
    while ( iteration_count < 4 );
    ++element_index;
    running_total += 3;
  }
  while ( element_index < 4 );
  *a1 = _mm_mul_ps(((__m128)_mm_load_si128((const __m128i *)&xmmword_140279310)), *a1);
  return result;
}
#undef retaddr
#undef saved_scaled_ratio
#undef saved_scaled_ratio_2

//----- (00000001401164B0) ----------------------------------------------------
__int64            sub_1401164B0(int a1, int a2)
{
  __int64 speaker;
  unsigned __int64 record_word_offset;
  __int64 speaker_2;
  __int64 scaled_index;
  __int64 record_word_offset_2;
  unsigned int *state_address;
       __m128i *text;
  __int64 result;
  __int64 iteration_count;
  unsigned int *state_address_2;
  __int64 scaled_index_2;
  __int64 speaker_3;
  __int64 scaled_index_3;
  __int64 remaining_count;
  unsigned int *buffer_cursor;
  __int64 saved_record_word_offset;

  speaker = a1;
  if ( game_state == 3 )
    return sr_event_message(
             0,
             (     __m128i *)&dword_140404A6C[3597 * speaker + 71856372 + 21 * a2],
             speaker,
             dword_140404A6C[3597 * speaker + 71856369 + 21 * a2]);
  record_word_offset = 14388LL * a1;
  speaker_2 = (int)dword_140404A6C[record_word_offset / 4 + 71856292];
  if ( (_DWORD)speaker_2 == -1 )
    return sr_event_message(
             0,
             (     __m128i *)&dword_140404A6C[3597 * speaker + 71856372 + 21 * a2],
             speaker,
             dword_140404A6C[3597 * speaker + 71856369 + 21 * a2]);
  scaled_index = 7166 * speaker_2;
  if ( (int)dword_140404A6C[7166 * speaker_2 + 280651318] <= 0 )
    return sr_event_message(
             0,
             (     __m128i *)&dword_140404A6C[3597 * speaker + 71856372 + 21 * a2],
             speaker,
             dword_140404A6C[3597 * speaker + 71856369 + 21 * a2]);
  record_word_offset_2 = 84LL * a2;
  saved_record_word_offset = record_word_offset_2;
  state_address = (unsigned int *)((char *)&g_151620E30 + record_word_offset_2 + record_word_offset);
  text = (     __m128i *)((char *)&g_151620E3C + record_word_offset_2 + record_word_offset);
  result = sr_event_message(1u, text, speaker_2, *state_address);
  iteration_count = 0;
  state_address_2 = &dword_140404A6C[scaled_index + 280658140];
  do
  {
    if ( (int)*(state_address_2 - 1) > 0 )
    {
      scaled_index_2 = (int)*state_address_2;
      if ( !iteration_count && dword_140404A6C[1760 * scaled_index_2 + 278845898] == 25 )
      {
        speaker_3 = (int)dword_140404A6C[1760 * scaled_index_2 + 278845980];
        if ( (_DWORD)speaker_3 != -1 && dword_140404A6C[1760 * speaker_3 + 278845980] == (_DWORD)scaled_index_2 )
          result = sr_event_message(2u, text, speaker_3, *(unsigned int *)((char *)&g_151620E30 + record_word_offset_2 + record_word_offset));
      }
      if ( dword_140404A6C[1760 * scaled_index_2 + 278845898] == 26 )
      {
        scaled_index_3 = 257LL * (int)dword_140404A6C[1760 * scaled_index_2 + 278846111];
        result = dword_140404A6C[scaled_index_3 + 273270157];
        if ( (int)result > 0 )
        {
          remaining_count = (unsigned int)result;
          buffer_cursor = &dword_140404A6C[scaled_index_3 + 273270158];
          do
          {
            if ( (_DWORD)scaled_index_2 != *buffer_cursor )
              result = sr_event_message(2u, text, *buffer_cursor, *state_address);
            ++buffer_cursor;
            --remaining_count;
          }
          while ( remaining_count );
          record_word_offset_2 = saved_record_word_offset;
        }
      }
    }
    ++iteration_count;
    state_address_2 += 10;
  }
  while ( iteration_count < 2 );
  return result;
}

//----- (00000001401166B0) ----------------------------------------------------
#ifndef SR_FRAME_TYPES
#define SR_FRAME_TYPES
typedef __m128 sr_frame_m128 __attribute__((aligned(4)));
typedef __m128i sr_frame_m128i __attribute__((aligned(4)));
typedef __m128d sr_frame_m128d __attribute__((aligned(4)));
typedef __int128 sr_frame_i128 __attribute__((aligned(4)));
typedef unsigned __int128 sr_frame_u128 __attribute__((aligned(4)));
#endif
__int64            sub_1401166B0(int a1)
{
  __int64 player_record_offset;
  __int64 table_value;
  float weighted_sum;
  float weighted_sum_2;
  float weighted_sum_3;
  double weighted_sum_4;
  float state_scalar;
  float scaled_value;
  signed int masked_bits;
  __int64 scaled_index;
  /* Stack locals keep their original frame adjacency (see frameify.py). */
  _Alignas(16) unsigned char sr_frame_1401166B0[112];
#define unused_frame_slot_0 (*(__int64 (*))(void *)(sr_frame_1401166B0 + 0)) /* [rsp+8h] */
#define rand_result (*(float (*))(void *)(sr_frame_1401166B0 + 32)) /* [rsp+28h] */
#define unused_written_slot (*(float (*))(void *)(sr_frame_1401166B0 + 36)) /* [rsp+2Ch] */
#define unused_written_slot_2 (*(float (*))(void *)(sr_frame_1401166B0 + 40)) /* [rsp+30h] */
#define matrix (*(__int128 (*))(void *)(sr_frame_1401166B0 + 48)) /* [rsp+38h] */
#define cached_xmmword_140278d30 (*(__int128 (*))(void *)(sr_frame_1401166B0 + 64)) /* [rsp+48h] */
#define frame_float_at_80 (*(float (*))(void *)(sr_frame_1401166B0 + 80)) /* [rsp+58h] */
#define unused_frame_slot_88 (*(sr_frame_i128 (*))(void *)(sr_frame_1401166B0 + 88)) /* [rsp+60h] */

  player_record_offset = 3597LL * a1;
  if ( (int)dword_140404A6C[player_record_offset + 71856276] < (int)g_183F7A5E0 )
  {
    table_value = (int)dword_140404A6C[player_record_offset + 71856286];
    if ( (unsigned int)table_value > 5 )
    {
      state_scalar = g_16B2A2EC8;
      scaled_value = *(float *)&g_16B2A2ED0;
      unused_written_slot = g_16B2A2ECC;
      rand_result = state_scalar
          + (float)((float)((float)(*(float *)&g_16B2A2ED4 - 2.0) * (float)(unsigned __int8)rand())
                  * 0.001953125);
      unused_written_slot_2 = scaled_value
          + (float)((float)((float)(*(float *)&g_16B2A2EDC - 2.0) * (float)(unsigned __int8)rand())
                  * 0.001953125);
      *(_QWORD *)&weighted_sum_4 = 3217625051LL;
    }
    else
    {
      matrix = xmmword_140278D30;
      cached_xmmword_140278d30 = xmmword_140278D30;
      frame_float_at_80 = 1.0;
      weighted_sum = *(float *)&dword_140404A6C[5873 * table_value + 283831498];
      weighted_sum_2 = *(float *)&dword_140404A6C[5873 * table_value + 283831499];
      weighted_sum_3 = *(float *)&dword_140404A6C[5873 * table_value + 283831500];
      weighted_sum_4 = *(float *)&dword_140404A6C[5873 * table_value + 283831497] + 1.570796326795;
      sr_math_mat3_rotate_rows((__int64)&matrix, (float *)&matrix + 3, sr_export_float_lane_container(sr_text_float_bits((float)(weighted_sum_4))) /* the original converts to float (cvtsd2ss) before this call */);
      rand_result = (float)(weighted_sum - (float)(*((float *)&cached_xmmword_140278d30 + 2) * 4.0)) + (float)(*(float *)&matrix * 18.0);
      unused_written_slot = (float)((float)(weighted_sum_2 - 0.5) - (float)(*((float *)&cached_xmmword_140278d30 + 3) * 4.0)) + (float)(*((float *)&matrix + 1) * 18.0);
      unused_written_slot_2 = (float)(weighted_sum_3 - (float)(frame_float_at_80 * 4.0)) + (float)(*((float *)&matrix + 2) * 18.0);
    }
    frame_float_at_80 = 1.0;
    matrix = xmmword_140278D30;
    cached_xmmword_140278d30 = xmmword_140278D30;
    sr_math_mat3_rotate_rows((__int64)&matrix, (float *)&matrix + 3, sr_export_float_lane_container(sr_text_float_bits((float)(weighted_sum_4))) /* the original converts to float (cvtsd2ss) before this call */);
    masked_bits = sub_140053840(&rand_result, (float *)&matrix, a1);
    dword_140404A6C[player_record_offset + 71856292] = masked_bits;
    if ( masked_bits != -1 )
    {
      scaled_index = 7166LL * masked_bits;
      dword_140404A6C[scaled_index + 280651306] = dword_140404A6C[player_record_offset + 71856268];
      dword_140404A6C[scaled_index + 280651341] = LODWORD(weighted_sum_4);
      sr_event_player_update(a1);
      sr_event_player_finance(a1);
      dword_140404A6C[player_record_offset + 71856342] = 0;
    }
  }
  return 0; /* compatibility result discarded by all reviewed callers */
}
#undef unused_frame_slot_0
#undef rand_result
#undef unused_written_slot
#undef unused_written_slot_2
#undef matrix
#undef cached_xmmword_140278d30
#undef frame_float_at_80
#undef unused_frame_slot_88

//----- (0000000140116CA0) ----------------------------------------------------
unsigned int *           sub_140116CA0(int a1)
{
  unsigned int *result;
  __int64 player_record_offset;
  __int64 table_value;
  __int64 remaining_count;
  unsigned int *state_address;
  __int64 remaining_count_2;
  __int64 scaled_index;
  __int64 scaled_index_2;
  __int64 scaled_index_3;

  result = (unsigned int *)a1;
  player_record_offset = 3597LL * a1;
  table_value = (int)dword_140404A6C[player_record_offset + 71856292];
  if ( (_DWORD)table_value != -1 )
  {
    sub_14011AF80(a1, dword_140404A6C[player_record_offset + 71856288]);
    result = &g_1832A4DDC;
    remaining_count = 7;
    state_address = &dword_140404A6C[7166 * table_value + 280658140];
    do
    {
      remaining_count_2 = (int)*(state_address - 1);
      if ( remaining_count_2 > 0 )
      {
        result = state_address;
        do
        {
          scaled_index = (int)*result;
          if ( dword_140404A6C[1760 * scaled_index + 278845898] == 27 )
          {
            scaled_index_2 = (int)dword_140404A6C[1760 * scaled_index + 278846053];
            if ( (unsigned int)scaled_index_2 <= 0x1FF )
            {
              scaled_index_3 = 5210 * scaled_index_2;
              if ( dword_140404A6C[5210 * scaled_index_2 + 129716709] )
              {
                if ( (int)dword_140404A6C[scaled_index_3 + 129716712] > 0 )
                  dword_140404A6C[player_record_offset + 71856272] += dword_140404A6C[24944 * dword_140404A6C[scaled_index_3 + 129716710] + 346707730];
              }
            }
          }
          ++result;
          --remaining_count_2;
        }
        while ( remaining_count_2 );
      }
      state_address += 10;
      --remaining_count;
    }
    while ( remaining_count );
  }
  return result;
}

//----- (0000000140117020) ----------------------------------------------------
__int64            sub_140117020(int a1)
{
  __int64 result;
  __int64 player_record_offset;
  __int64 human;
  unsigned int table_value;
  int slot;
  unsigned int *state_address;
  float weighted_sum;
  signed int iteration_count;
  int *running_total;
  unsigned int *running_total_2;
  __int64 createitem_result;
  __int64 scaled_index;
  signed int createitem_result_2;
  unsigned int saved_call_status;
  signed int createitem_result_3;
  signed int createitem_result_4;
  __int64 saved_createitem_result;
  int loaded_word;
  unsigned int *record_byte_offset;
  __int64 remaining_count;
  signed int createitem_result_5;
  __int64 scaled_index_2;
  /* Stack locals keep their original frame adjacency (see frameify.py). */
  _Alignas(16) unsigned char sr_frame_140117020[128];
#define float_buffer (*(float (*)[4])(void *)(sr_frame_140117020 + 0)) /* [rsp+20h] */
#define scratch_buffer (*(_OWORD (*)[2])(void *)(sr_frame_140117020 + 16)) /* [rsp+30h] */
#define unused_written_slot (*(int (*))(void *)(sr_frame_140117020 + 48)) /* [rsp+50h] */
#define cached_table_value (*(unsigned int (*))(void *)(sr_frame_140117020 + 112)) /* [rsp+90h] */

  result = a1;
  player_record_offset = 3597LL * a1;
  human = (int)dword_140404A6C[player_record_offset + 71856292];
  table_value = dword_140404A6C[player_record_offset + 71856286];
  cached_table_value = table_value;
  if ( (_DWORD)human != -1 )
  {
    result = (__int64)&g_18329E52C;
    slot = 0;
    state_address = &dword_140404A6C[player_record_offset + 71857786];
    weighted_sum = *(float *)&dword_140404A6C[7166 * human + 280651441];
    LODWORD(float_buffer[0]) = dword_140404A6C[7166 * human + 280651440];
    LODWORD(float_buffer[2]) = dword_140404A6C[7166 * human + 280651442];
    float_buffer[1] = weighted_sum;
    unused_written_slot = 1065353216;
    scratch_buffer[0] = xmmword_140278D30;
    scratch_buffer[1] = xmmword_140278D30;
    do
    {
      iteration_count = 0;
      if ( (int)*state_address > 0 )
      {
        running_total = (int *)(state_address + 2);
        running_total_2 = state_address + 2;
        do
        {
          result = *(running_total_2 - 1);
          if ( (int)result > 14 )
          {
            if ( (_DWORD)result == 27 )
            {
              if ( game_type == 4 )
              {
                createitem_result_4 = sr_CreateItem(27, float_buffer, nullptr, (float *)scratch_buffer);
                saved_createitem_result = createitem_result_4;
                sr_item_transfer(createitem_result_4, -1, human, slot);
                result = g_16B2A2EE0;
                if ( (int)g_16B2A2EE0 > 0 )
                {
                  loaded_word = *running_total;
                  record_byte_offset = &g_16B2A2EEC;
                  remaining_count = g_16B2A2EE0;
                  do
                  {
                    if ( record_byte_offset[1] == loaded_word )
                    {
                      result = *record_byte_offset;
                      dword_140404A6C[1760 * saved_createitem_result + 278846053] = result;
                    }
                    record_byte_offset += 16;
                    --remaining_count;
                  }
                  while ( remaining_count );
                  table_value = cached_table_value;
                }
              }
              else if ( table_value <= 2 )
              {
                result = sub_1400F00D0(*running_total_2, table_value, running_total_2[1]);
                saved_call_status = result;
                if ( (_DWORD)result != -1 )
                {
                  createitem_result_3 = sr_CreateItem(27, float_buffer, nullptr, (float *)scratch_buffer);
                  dword_140404A6C[1760 * createitem_result_3 + 278846053] = saved_call_status;
                  result = sr_item_transfer(createitem_result_3, -1, human, slot);
                }
              }
            }
            else if ( (_DWORD)result == 18 )
            {
              createitem_result_5 = sr_CreateItem(18, float_buffer, nullptr, (float *)scratch_buffer);
              scaled_index_2 = 1760LL * createitem_result_5;
              dword_140404A6C[scaled_index_2 + 278846062] = *running_total_2;
              dword_140404A6C[scaled_index_2 + 278846063] = running_total_2[1];
              result = sr_item_transfer(createitem_result_5, -1, human, slot);
            }
          }
          else
          {
            createitem_result = (int)sr_CreateItem(result, float_buffer, nullptr, (float *)scratch_buffer);
            scaled_index = (int)*(running_total_2 - 1);
            if ( dword_140404A6C[1268 * scaled_index + 278521289] )
            {
              if ( (int)*running_total_2 > 0 )
              {
                createitem_result_2 = sr_CreateItem((int)scaled_index + 1, float_buffer, nullptr, (float *)scratch_buffer);
                dword_140404A6C[1760 * createitem_result_2 + 278845974] = running_total_2[1];
                sr_item_transfer(createitem_result, createitem_result_2, -1, 0);
              }
            }
            else
            {
              dword_140404A6C[1760 * createitem_result + 278845974] = running_total_2[1];
            }
            result = sr_item_transfer(createitem_result, -1, human, slot);
          }
          ++iteration_count;
          running_total += 3;
          running_total_2 += 3;
        }
        while ( iteration_count < (int)*state_address );
      }
      ++slot;
      state_address += 25;
    }
    while ( slot < 7 );
  }
  return result;
}
#undef float_buffer
#undef scratch_buffer
#undef unused_written_slot
#undef cached_table_value

//----- (0000000140117820) ----------------------------------------------------
void            sub_140117820(unsigned int a1)
{
  __int64 input_value;
  bool comparison_result;
  int iteration_count;
  unsigned int *buffer_cursor;
  signed int state_word;
  signed int iteration_count_2;
  unsigned int scaled_index;
  unsigned int *buffer_cursor_2;

  if ( a1 <= 0xFF )
  {
    input_value = (int)a1;
    comparison_result = dword_140404A6C[a1 + 284023074] == 1;
    dword_140404A6C[a1 + 284023074] ^= 1u;
    if ( comparison_result )
    {
      state_word = g_183F7B2F4;
      iteration_count_2 = 0;
      if ( (int)g_183F7B2F4 > 0 )
      {
        scaled_index = dword_140404A6C[3597 * input_value + 71856265];
        buffer_cursor_2 = &g_183F7B2F8;
        do
        {
          if ( *buffer_cursor_2 == scaled_index )
          {
            g_183F7B2F4 = state_word - 1;
            *buffer_cursor_2 = dword_140404A6C[state_word + 284023330];
            state_word = g_183F7B2F4;
          }
          else
          {
            ++iteration_count_2;
            ++buffer_cursor_2;
          }
        }
        while ( iteration_count_2 < state_word );
      }
    }
    else
    {
      iteration_count = 0;
      if ( (int)g_183F7B2F4 <= 0 )
      {
LABEL_7:
        if ( (int)g_183F7B2F4 < 1024 )
        {
          dword_140404A6C[g_183F7B2F4 + 284023331] = dword_140404A6C[3597 * a1 + 71856265];
          ++g_183F7B2F4;
        }
      }
      else
      {
        buffer_cursor = &g_183F7B2F8;
        while ( *buffer_cursor != dword_140404A6C[3597 * a1 + 71856265] )
        {
          ++iteration_count;
          ++buffer_cursor;
          if ( iteration_count >= (int)g_183F7B2F4 )
            goto LABEL_7;
        }
      }
    }
  }
}

//----- (00000001401189F0) ----------------------------------------------------
__int64            sub_1401189F0(int a1, int a2)
{
    extern void player_buy_shares(int player, int count);
    player_buy_shares(a1, a2);
    return 0; /* no result: rax is residue at the exit */
}

//----- (000000014011AF80) ----------------------------------------------------
__int64            sub_14011AF80(int a1, int a2)
{
  __int64 player_record_offset;
  __int64 result;
  signed int table_value;
  __int64 scaled_index;
  __int64 remaining_count;
  float scaled_ratio;
  unsigned int *state_address;
  int scaled_index_2;
  int scaled_index_3;
  int scaled_index_4;
  int cached_scaled_index;
  int scaled_index_5;
  signed int scaled_index_6;
  int table_value_2;
  int scaled_index_7;
  int scaled_index_8;
  int cached_scaled_index_2;
  int table_value_3;
  int scaled_index_9;
  int scaled_index_10;
  int cached_scaled_index_3;
  int table_value_4;
  int scaled_index_11;
  int scaled_index_12;
  int cached_scaled_index_4;
  int table_value_5;
  int scaled_index_13;
  int scaled_index_14;
  int cached_scaled_index_5;
  int table_value_6;
  int scaled_index_15;
  int scaled_index_16;
  int cached_scaled_index_6;
  int table_value_7;
  int scaled_index_17;
  int scaled_index_18;
  int cached_scaled_index_7;
  float selected_scalar;
  __m128i converted_vector;

  player_record_offset = 3597LL * a1;
  result = (int)dword_140404A6C[player_record_offset + 71856286];
  if ( (unsigned int)result <= 5 )
  {
    table_value = dword_140404A6C[player_record_offset + 71856288];
    if ( table_value >= a2 )
    {
      scaled_index = 3 * result;
      remaining_count = 2;
      scaled_ratio = *(float *)&dword_140404A6C[6 * result + 335047062];
      state_address = &dword_140404A6C[5873 * result + 283831886];
      do
      {
        if ( *(state_address - 298) )
        {
          scaled_index_2 = *(state_address - 279);
          if ( scaled_index_2 > 0 )
          {
            scaled_index_3 = scaled_index_2 - dword_140404A6C[2 * scaled_index + 335047066];
            scaled_index_4 = dword_140404A6C[2 * scaled_index + 335047061];
            if ( scaled_index_4 > 0 )
            {
              cached_scaled_index = 0;
              if ( scaled_index_3 >= 0 )
                cached_scaled_index = scaled_index_3;
              scaled_ratio = scaled_ratio - (float)((float)cached_scaled_index / (float)scaled_index_4);
            }
          }
        }
        if ( *(state_address - 19) )
        {
          if ( (int)*state_address > 0 )
          {
            scaled_index_5 = dword_140404A6C[2 * scaled_index + 335047061];
            if ( scaled_index_5 > 0 )
            {
              scaled_index_6 = 0;
              if ( (int)(*state_address - dword_140404A6C[2 * scaled_index + 335047066]) >= 0 )
                scaled_index_6 = *state_address - dword_140404A6C[2 * scaled_index + 335047066];
              scaled_ratio = scaled_ratio - (float)((float)scaled_index_6 / (float)scaled_index_5);
            }
          }
        }
        if ( state_address[260] )
        {
          table_value_2 = state_address[279];
          if ( table_value_2 > 0 )
          {
            scaled_index_7 = table_value_2 - dword_140404A6C[2 * scaled_index + 335047066];
            scaled_index_8 = dword_140404A6C[2 * scaled_index + 335047061];
            if ( scaled_index_8 > 0 )
            {
              cached_scaled_index_2 = 0;
              if ( scaled_index_7 >= 0 )
                cached_scaled_index_2 = scaled_index_7;
              scaled_ratio = scaled_ratio - (float)((float)cached_scaled_index_2 / (float)scaled_index_8);
            }
          }
        }
        if ( state_address[539] )
        {
          table_value_3 = state_address[558];
          if ( table_value_3 > 0 )
          {
            scaled_index_9 = table_value_3 - dword_140404A6C[2 * scaled_index + 335047066];
            scaled_index_10 = dword_140404A6C[2 * scaled_index + 335047061];
            if ( scaled_index_10 > 0 )
            {
              cached_scaled_index_3 = 0;
              if ( scaled_index_9 >= 0 )
                cached_scaled_index_3 = scaled_index_9;
              scaled_ratio = scaled_ratio - (float)((float)cached_scaled_index_3 / (float)scaled_index_10);
            }
          }
        }
        if ( state_address[818] )
        {
          table_value_4 = state_address[837];
          if ( table_value_4 > 0 )
          {
            scaled_index_11 = table_value_4 - dword_140404A6C[2 * scaled_index + 335047066];
            scaled_index_12 = dword_140404A6C[2 * scaled_index + 335047061];
            if ( scaled_index_12 > 0 )
            {
              cached_scaled_index_4 = 0;
              if ( scaled_index_11 >= 0 )
                cached_scaled_index_4 = scaled_index_11;
              scaled_ratio = scaled_ratio - (float)((float)cached_scaled_index_4 / (float)scaled_index_12);
            }
          }
        }
        if ( state_address[1097] )
        {
          table_value_5 = state_address[1116];
          if ( table_value_5 > 0 )
          {
            scaled_index_13 = table_value_5 - dword_140404A6C[2 * scaled_index + 335047066];
            scaled_index_14 = dword_140404A6C[2 * scaled_index + 335047061];
            if ( scaled_index_14 > 0 )
            {
              cached_scaled_index_5 = 0;
              if ( scaled_index_13 >= 0 )
                cached_scaled_index_5 = scaled_index_13;
              scaled_ratio = scaled_ratio - (float)((float)cached_scaled_index_5 / (float)scaled_index_14);
            }
          }
        }
        if ( state_address[1376] )
        {
          table_value_6 = state_address[1395];
          if ( table_value_6 > 0 )
          {
            scaled_index_15 = table_value_6 - dword_140404A6C[2 * scaled_index + 335047066];
            scaled_index_16 = dword_140404A6C[2 * scaled_index + 335047061];
            if ( scaled_index_16 > 0 )
            {
              cached_scaled_index_6 = 0;
              if ( scaled_index_15 >= 0 )
                cached_scaled_index_6 = scaled_index_15;
              scaled_ratio = scaled_ratio - (float)((float)cached_scaled_index_6 / (float)scaled_index_16);
            }
          }
        }
        if ( state_address[1655] )
        {
          table_value_7 = state_address[1674];
          if ( table_value_7 > 0 )
          {
            scaled_index_17 = table_value_7 - dword_140404A6C[2 * scaled_index + 335047066];
            scaled_index_18 = dword_140404A6C[2 * scaled_index + 335047061];
            if ( scaled_index_18 > 0 )
            {
              cached_scaled_index_7 = 0;
              if ( scaled_index_17 >= 0 )
                cached_scaled_index_7 = scaled_index_17;
              scaled_ratio = scaled_ratio - (float)((float)cached_scaled_index_7 / (float)scaled_index_18);
            }
          }
        }
        state_address += 2232;
        --remaining_count;
      }
      while ( remaining_count );
      selected_scalar = 0.94999999;
      if ( game_type == 3 )
        selected_scalar = 0.98000002;
      converted_vector = _mm_cvtsi32_si128(dword_140404A6C[player_record_offset + 71856272]);
      dword_140404A6C[2 * scaled_index + 335047061] -= a2;
      dword_140404A6C[player_record_offset + 71856288] = table_value - a2;
      result = (unsigned int)(int)(float)((float)((float)(selected_scalar * scaled_ratio) * (float)a2) + SR_VEC_READ_LANES(128, _mm_cvtepi32_ps(converted_vector), f32)[0]);
      dword_140404A6C[player_record_offset + 71856272] = result;
    }
  }
  return result;
}

//----- (000000014011B7F0) ----------------------------------------------------
__int64            sub_14011B7F0(int a1, int a2)
{
  __int64 player_record_offset;
  int table_value;
  /* Stack locals keep their original frame adjacency (see frameify.py). */
  _Alignas(16) unsigned char sr_frame_14011B7F0[576];
#define unused_frame_slot_0 (*(__int64 (*))(void *)(sr_frame_14011B7F0 + 0)) /* [rsp+0h] */
#define scratch_buffer (*(_BYTE (*)[512])(void *)(sr_frame_14011B7F0 + 48)) /* [rsp+30h] */
#define unused_frame_slot_560 (*(__int64 (*))(void *)(sr_frame_14011B7F0 + 560)) /* [rsp+230h] */

  if ( (unsigned int)a1 <= 0xFF )
  {
    player_record_offset = 3597LL * a1;
    if ( !dword_140404A6C[player_record_offset + 71856277] && a2 > 0 && game_type - 4 > 1 )
    {
      crt_sprintf(
        scratch_buffer,
        "%s(%d) team damage: %d",
        (     char *)&dword_140404A6C[player_record_offset + 71856254],
        dword_140404A6C[player_record_offset + 71856265],
        a2);
      table_value = dword_140404A6C[player_record_offset + 71856292];
      if ( table_value != -1 )
        sub_1400A9760(table_value, 3u, 0, (signed int)(a2 * g_183EBFCE8) / 100);
      sr_event_player_update(a1);
      sr_event_player_finance(a1);
    }
  }
  return 0; /* compatibility result discarded by all reviewed callers */
}
#undef unused_frame_slot_0
#undef scratch_buffer
#undef unused_frame_slot_560

//----- (000000014011BD10) ----------------------------------------------------
__int64 sub_14011BD10(     char *a1, ...)
{
  char *returned_pointer;
  __int64 *returned_pointer_2;
  va_list va;

  va_start(va, a1);
  returned_pointer = sub_14020B528(1u);
  returned_pointer_2 = (__int64 *)sub_140001BB0();
  return sub_140224AEC(*returned_pointer_2, (__int64)returned_pointer, (__int64)a1, 0, (__int64)va);
}

//----- (000000014011BD70) ----------------------------------------------------
__int64            sub_14011BD70(signed int a1)
{
  int byte2_result;
  char hibyte_result;
  int masked_bits;
  signed int saved_masked_bits;
  __int64 scaled_index;
  __int64 scaled_index_2;
  int byte_count;
  signed int shifted_bits;
  unsigned int shifted_bits_2;

  crt_memcpy((__m128i *)&g_185A2D7F0, (     __m128i *)&packet_in_data, a1);
  byte2_result = BYTE2(g_185A2D7F4);
  hibyte_result = HIBYTE(g_185A2D7F4);
  g_185A2D7EC = 1;
  *(_QWORD *)&g_185A2D7E0 = 8;
  g_185A2D7E8 = a1;
  if ( BYTE2(g_185A2D7F4) >= 0x10u || HIBYTE(g_185A2D7F4) > 0x10u )
    return 0;
  masked_bits = g_1853BD428;
  saved_masked_bits = -1;
  while ( masked_bits != g_1853BD42C )
  {
    if ( dword_140404A6C[16387 * masked_bits + 289333873] == LOWORD(g_185A2D7F4) )
      saved_masked_bits = masked_bits;
    else
      masked_bits = ((_BYTE)masked_bits + 1) & 0x3F;
    if ( saved_masked_bits != -1 )
      goto LABEL_12;
  }
  scaled_index = 16387LL * (int)g_1853BD42C;
  saved_masked_bits = g_1853BD42C;
  dword_140404A6C[scaled_index + 289333873] = LOWORD(g_185A2D7F4);
  *(_QWORD *)&dword_140404A6C[scaled_index + 289333874] = 0;
  g_1853BD42C = (LOBYTE(g_1853BD42C) + 1) & 0x3F;
  if ( g_1853BD428 == g_1853BD42C )
    g_1853BD428 = (LOBYTE(g_1853BD428) + 1) & 0x3F;
LABEL_12:
  scaled_index_2 = 16387LL * saved_masked_bits;
  byte_count = a1 - 8;
  crt_memcpy(
    (__m128i *)((char *)&dword_140404A6C[scaled_index_2 + 289333876] + (unsigned int)(byte2_result << 10)),
    (     __m128i *)&g_185A2D7F8,
    byte_count);
  shifted_bits = byte_count + (byte2_result << 10);
  if ( (int)dword_140404A6C[scaled_index_2 + 289333875] < shifted_bits )
    dword_140404A6C[scaled_index_2 + 289333875] = shifted_bits;
  shifted_bits_2 = dword_140404A6C[scaled_index_2 + 289333874] | (1 << byte2_result);
  dword_140404A6C[scaled_index_2 + 289333874] = shifted_bits_2;
  if ( (((1 << hibyte_result) - 1) & shifted_bits_2) != (1 << hibyte_result) - 1 )
    return 0;
  *(_QWORD *)&packet_in_byte = 4;
  crt_memcpy(
    (__m128i *)&packet_in_data,
    (     __m128i *)&dword_140404A6C[scaled_index_2 + 289333876],
    (int)dword_140404A6C[scaled_index_2 + 289333875]);
  return dword_140404A6C[scaled_index_2 + 289333875];
}

//----- (000000014011C730) ----------------------------------------------------
__int64            sub_14011C730(__int64 a1, __int64 a2, __int64 a3)
{
  (void)a1;
  (void)a2;
  (void)a3;
  return renderer_restore_targets();
}

//----- (000000014011C950) ----------------------------------------------------
double sub_14011C950()
{
  gpu_draw_block_shadows();
  return 0.0;
}

//----- (000000014011CC30) ----------------------------------------------------
__int64            sub_14011CC30(int a1)
{
  render_world_prepare_stream(a1);
  return 0;
}

//----- (000000014011E730) ----------------------------------------------------
double            sub_14011E730(int a1, int a2)
{
  model_skin_vertices(a1, a2);
  return 0.0;
}

//----- (000000014011E9B0) ----------------------------------------------------
__int64 sub_14011E9B0()
{
  render_world_debug();
  return 0;
}
