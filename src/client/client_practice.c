#include "shared_client.h"
#include "../engine/game_reset.h"

//----- (0000000140127910) ----------------------------------------------------
__int64            sr_ResetGame(__int64 a1, __int64 a2, __int64 a3)
{
  (void)a1;
  (void)a2;
  (void)a3;
  #ifdef SR_CLIENT_DEBUG_CONSOLE
  game_reset((GameResetHooks){sr_debug_stage, sr_debug_log, sr_debug_check_bodies});
  #else
  game_reset((GameResetHooks){0});
  #endif
  return 0;
}

//----- (000000014012CEB0) ----------------------------------------------------
__int64            sub_14012CEB0(int a1, unsigned int a2, signed int a3, int a4, int a5, float a6)
{
  __int64 input_value;
  __int64 record_word_offset;
  int shifted_bits;
  int table_value;
  float weighted_sum;
  float weighted_sum_2;
  float weighted_sum_3;
  __int64 table_value_2;
  int saved_shifted_bits;
  __int64 scaled_index;
  float weighted_sum_4;
  float weighted_sum_5;
  float weighted_sum_6;
  float weighted_sum_7;
  float weighted_sum_8;
  __int64 scaled_index_2;
  float component_delta;
  float square_root;
  float weighted_sum_9;
  float weighted_sum_10;
  float weighted_sum_11;
  float weighted_sum_12;
  float saved_component_sum;
  __int64 scaled_index_3;
  unsigned int masked_bits;
  unsigned int comparison_operand;
  unsigned int table_value_3;
  int integer_difference;
  int rand_result;
  __int64 scaled_index_4;
  char rand_result_2;
  unsigned int *state_address;
  unsigned int cached_world_unknown_15fd16260_count;
  /* Stack locals keep their original frame adjacency (see frameify.py). */
  _Alignas(16) unsigned char sr_frame_14012CEB0[96];
#define unused_frame_slot_0 (*(__int64 (*))(void *)(sr_frame_14012CEB0 + 0)) /* [rsp+0h] */
#define float_word (*(unsigned int (*))(void *)(sr_frame_14012CEB0 + 48)) /* [rsp+30h] */
#define component_sum (*(float (*))(void *)(sr_frame_14012CEB0 + 52)) /* [rsp+34h] */
#define saved_weighted_sum (*(float (*))(void *)(sr_frame_14012CEB0 + 56)) /* [rsp+38h] */
#define float_buffer (*(float (*)[4])(void *)(sr_frame_14012CEB0 + 64)) /* [rsp+40h] */
#define unused_frame_slot_80 (*(__int64 (*))(void *)(sr_frame_14012CEB0 + 80)) /* [rsp+50h] */

  input_value = a1;
  record_word_offset = 396LL * a3;
  shifted_bits = 0;
  table_value = dword_140404A6C[record_word_offset + 225426061];
  weighted_sum = *(float *)&dword_140404A6C[record_word_offset + 225426175];
  weighted_sum_2 = *(float *)&dword_140404A6C[record_word_offset + 225426176];
  weighted_sum_3 = *(float *)&dword_140404A6C[record_word_offset + 225426174];
  table_value_2 = (int)dword_140404A6C[record_word_offset + 225426057];
  if ( (table_value >> 1) - a5 - 1 >= 0 )
    shifted_bits = ((int)dword_140404A6C[record_word_offset + 225426061] >> 1) - a5 - 1;
  saved_shifted_bits = table_value - 1;
  if ( shifted_bits <= table_value - 1 )
    saved_shifted_bits = shifted_bits;
  if ( a4 )
  {
    weighted_sum_3 = -weighted_sum_3;
    weighted_sum = -weighted_sum;
    weighted_sum_2 = -weighted_sum_2;
    scaled_index_2 = record_word_offset * 4 + 28LL * saved_shifted_bits;
    weighted_sum_7 = *(float *)((char *)&g_175FF34A8 + scaled_index_2);
    weighted_sum_8 = *(float *)((char *)&g_175FF34B0 + scaled_index_2);
    weighted_sum_4 = *(float *)((char *)&g_175FF34B4 + scaled_index_2);
    weighted_sum_5 = *(float *)((char *)&g_175FF34B8 + scaled_index_2);
    weighted_sum_6 = *(float *)((char *)&g_175FF34BC + scaled_index_2);
  }
  else
  {
    scaled_index = record_word_offset * 4 + 28LL * (table_value - saved_shifted_bits);
    weighted_sum_4 = *(float *)((char *)&g_175FF348C + scaled_index);
    weighted_sum_5 = *(float *)((char *)&g_175FF3490 + scaled_index);
    weighted_sum_6 = *(float *)((char *)&g_175FF3494 + scaled_index);
    weighted_sum_7 = *(float *)((char *)&g_175FF3498 + scaled_index);
    weighted_sum_8 = *(float *)((char *)&g_175FF34A0 + scaled_index);
  }
  component_delta = -1.5707964;
  square_root = a6 * fsqrt((float)((float)(weighted_sum_8 - weighted_sum_6) * (float)(weighted_sum_8 - weighted_sum_6)) + (float)((float)(weighted_sum_7 - weighted_sum_4) * (float)(weighted_sum_7 - weighted_sum_4)));
  if ( !dword_140404A6C[record_word_offset + 225426058] )
    component_delta = -3.1415927;
  if ( !a4 )
    component_delta = component_delta + 3.14159265359;
  weighted_sum_9 = (float)(weighted_sum * square_root) + weighted_sum_5;
  weighted_sum_10 = (float)(weighted_sum_3 * square_root) + weighted_sum_4;
  weighted_sum_11 = *(float *)&dword_140404A6C[34 * dword_140404A6C[record_word_offset + 225426056] + 225391234];
  weighted_sum_12 = (float)(weighted_sum_2 * square_root) + weighted_sum_6;
  float_word = LODWORD(weighted_sum_10);
  saved_weighted_sum = weighted_sum_12;
  if ( weighted_sum_9 < weighted_sum_11 )
    weighted_sum_9 = weighted_sum_11;
  if ( weighted_sum_9 < *(float *)&dword_140404A6C[34 * table_value_2 + 225391234] )
    weighted_sum_9 = *(float *)&dword_140404A6C[34 * table_value_2 + 225391234];
  component_sum = weighted_sum_9 + 2.0;
  float_buffer[0] = weighted_sum_10 - (float)(*(float *)&dword_1402F6188 * 128.0);
  float_buffer[1] = (float)(weighted_sum_9 + 2.0) - (float)(*(float *)&dword_1402F618C * 128.0);
  float_buffer[2] = weighted_sum_12 - (float)(*(float *)&dword_1402F6190 * 128.0);
  if ( (unsigned int)sub_1400DC050((float *)&float_word, float_buffer, 0) )
    saved_component_sum = (ragdoll_unknown_height);
  else
    saved_component_sum = component_sum;
  scaled_index_3 = 383LL * (int)world_unknown_15fd16260_count;
  *(float *)&masked_bits = saved_component_sum + (float)(0.375 - *(float *)&dword_140404A6C[24944 * input_value + 346731821]);
  crt_memset((void *)(uintptr_t)(&dword_140404A6C[scaled_index_3 + 132400638]), 0, 0x5F8u);
  comparison_operand = LODWORD(saved_weighted_sum);
  table_value_3 = dword_140404A6C[record_word_offset + 225426059];
  dword_140404A6C[scaled_index_3 + 132400641] = float_word;
  dword_140404A6C[scaled_index_3 + 132400643] = comparison_operand;
  dword_140404A6C[scaled_index_3 + 132400642] = masked_bits;
  dword_140404A6C[scaled_index_3 + 132400637] = input_value;
  *(_QWORD *)&dword_140404A6C[scaled_index_3 + 132400638] = -1;
  *(float *)&dword_140404A6C[scaled_index_3 + 132400647] = component_delta;
  dword_140404A6C[scaled_index_3 + 132401011] = a2;
  dword_140404A6C[scaled_index_3 + 132400659] = 1080033280;
  dword_140404A6C[scaled_index_3 + 132400660] = -1090519040;
  dword_140404A6C[scaled_index_3 + 132400661] = 1077936128;
  dword_140404A6C[scaled_index_3 + 132400668] = 1;
  if ( a4 )
    integer_difference = table_value_3 - a5 - 1;
  else
    integer_difference = a5 + table_value_3;
  dword_140404A6C[scaled_index_3 + 132400996] = integer_difference;
  dword_140404A6C[scaled_index_3 + 132400997] = integer_difference;
  dword_140404A6C[scaled_index_3 + 132400993] = a3;
  dword_140404A6C[scaled_index_3 + 132400994] = a4;
  dword_140404A6C[scaled_index_3 + 132400995] = -1;
  dword_140404A6C[scaled_index_3 + 132400999] = 0;
  rand_result = rand() % (signed int)g_175FF3464;
  scaled_index_4 = 383LL * (int)world_unknown_15fd16260_count;
  rand_result_2 = rand();
  sub_140008E40(world_unknown_15fd16260_count, dword_140404A6C[scaled_index_4 + 132400993], a4, rand_result, rand_result_2 & 1);
  state_address = &dword_140404A6C[scaled_index_4 + 132400648];
  *(_QWORD *)state_address = 1065353216;
  *((_QWORD *)state_address + 1) = 0;
  *((_QWORD *)state_address + 2) = 1065353216;
  *((_QWORD *)state_address + 3) = 0;
  state_address[8] = 1065353216;
  sr_math_mat3_rotate_rows(
    (__int64)&dword_140404A6C[scaled_index_4 + 132400648],
    (float *)&dword_140404A6C[scaled_index_4 + 132400651], sr_export_float_lane_container(sr_text_float_bits((float)(component_delta + 1.570796326795))) /* the original converts to float (cvtsd2ss) before this call */);
  cached_world_unknown_15fd16260_count = world_unknown_15fd16260_count;
  ++dword_140404A6C[world_unknown_15fd16260_count + 132792837];
  world_unknown_15fd16260_count = cached_world_unknown_15fd16260_count + 1;
  return (unsigned int)cached_world_unknown_15fd16260_count; /* native pre-increment spawn index */
}
#undef unused_frame_slot_0
#undef float_word
#undef component_sum
#undef saved_weighted_sum
#undef float_buffer
#undef unused_frame_slot_80
