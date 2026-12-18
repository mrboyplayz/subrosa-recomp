#include "shared_client.h"
#include "../engine/world_assets.h"

//----- (0000000140139E90) ----------------------------------------------------
void            sub_140139E90(__int64 a1, __int64 a2, double a3)
{
  (void)a1;
  (void)a2;
  world_assets_init(a3);
}

//----- (000000014013DCD0) ----------------------------------------------------
__int64 sub_14013DCD0()
{
  __int64 allocation_size;
  __int64 result;
  int iteration_count;
  unsigned int *saved_allocated_buffer;
  __int64 allocated_buffer;
       char *literal_text;
  unsigned int *buffer_cursor;
  unsigned int integer_sum;
  unsigned int *buffer_cursor_2;
  unsigned int *record_byte_offset;
  unsigned int *buffer_cursor_3;
  unsigned int *buffer_cursor_4;
  unsigned int *buffer_cursor_5;
  unsigned int *buffer_cursor_6;
  unsigned int *buffer_cursor_7;
  unsigned int *buffer_cursor_8;
  unsigned int *buffer_cursor_9;
  unsigned int *buffer_cursor_10;
  unsigned int integer_sum_2;
  unsigned int *buffer_cursor_11;
  unsigned int integer_sum_3;
  unsigned int *record_byte_offset_2;
  unsigned int integer_sum_4;
  unsigned int *buffer_cursor_12;
  unsigned int integer_sum_5;
  unsigned int *buffer_cursor_13;
  unsigned int integer_sum_6;
  unsigned int *buffer_cursor_14;
  unsigned int *buffer_cursor_15;
  unsigned int integer_sum_7;
  unsigned int *buffer_cursor_16;
  unsigned int integer_sum_8;
  unsigned int *buffer_cursor_17;
  unsigned int integer_sum_9;
  unsigned int *state_address;
  int iteration_count_2;
  unsigned int *saved_iteration_count;
  float product_difference;
  unsigned int *state_address_2;
  int iteration_count_3;
  _DWORD *saved_iteration_count_2;

  allocation_size = 138412032;
  if ( g_183F7CBF0 )
    allocation_size = 553648128;
  g_1A4CF0928 = sr_path_malloc(allocation_size);
  if ( !g_1A4CF0928 )
  {
    result = sub_140198F95(16, (__int64)"Error", (__int64)"Colgrid malloc failed");
    g_160FC47C0 = 1;
    return result;
  }
  iteration_count = 0;
  saved_allocated_buffer = &g_1811BF858;
  do
  {
    allocated_buffer = sr_path_malloc(16793604);
    *(_QWORD *)saved_allocated_buffer = allocated_buffer;
    if ( !allocated_buffer )
    {
      literal_text = "Land malloc failed";
      goto LABEL_56;
    }
    ++iteration_count;
    saved_allocated_buffer += 3336;
  }
  while ( iteration_count < 64 );
  g_181290050 = sr_path_malloc(0x200000);
  if ( !g_181290050 )
  {
    literal_text = "Landmask malloc failed";
LABEL_56:
    result = sub_140198F95(16, (__int64)"Error", (__int64)literal_text);
    g_160FC47C0 = 1;
    return result;
  }
  physics_points_no_gravity = 1;
  g_16B27ECC4 = 1;
  replay_buffer_capacity = 0x400000;
  replay_buffer = sr_path_malloc(0x400000);
  if ( !replay_buffer )
  {
    literal_text = "Replay malloc failed";
    goto LABEL_56;
  }
  buffer_cursor = &g_183EBB0C4;
  strcpy((char *)(unsigned int *)&g_183EBFAB0, "test2");
  integer_sum = 0;
  g_183EBB0C0 = 0;
  do
  {
    *buffer_cursor++ = integer_sum;
    integer_sum = ++g_183EBB0C0;
  }
  while ( (__int64)buffer_cursor < (__int64)&g_183EBB144 );
  buffer_cursor_2 = &g_183EBB1C4;
  do
  {
    *buffer_cursor_2++ = integer_sum;
    integer_sum = ++g_183EBB0C0;
  }
  while ( (__int64)buffer_cursor_2 < (__int64)&g_183EBB244 );
  record_byte_offset = &g_183EBB2C8;
  do
  {
    *(record_byte_offset - 1) = integer_sum;
    *record_byte_offset = ++g_183EBB0C0;
    record_byte_offset[1] = ++g_183EBB0C0;
    record_byte_offset[2] = ++g_183EBB0C0;
    record_byte_offset += 4;
    integer_sum = ++g_183EBB0C0;
  }
  while ( (__int64)record_byte_offset < (__int64)&g_183EBB4C8 );
  buffer_cursor_3 = &g_183EBB6C4;
  buffer_cursor_4 = &g_183EBBAC4;
  do
  {
    *buffer_cursor_3++ = integer_sum;
    integer_sum = ++g_183EBB0C0;
  }
  while ( (__int64)buffer_cursor_3 < (__int64)&g_183EBBAC4 );
  do
  {
    *buffer_cursor_4++ = integer_sum;
    integer_sum = ++g_183EBB0C0;
  }
  while ( (__int64)buffer_cursor_4 < (__int64)&g_183EBBB44 );
  buffer_cursor_5 = &g_183EBBBC4;
  do
  {
    *buffer_cursor_5++ = integer_sum;
    integer_sum = ++g_183EBB0C0;
  }
  while ( (__int64)buffer_cursor_5 < (__int64)&g_183EBBFC4 );
  buffer_cursor_6 = &g_183EBC144;
  buffer_cursor_7 = &g_183EBC244;
  do
  {
    *buffer_cursor_6++ = integer_sum;
    integer_sum = ++g_183EBB0C0;
  }
  while ( (__int64)buffer_cursor_6 < (__int64)&g_183EBC244 );
  buffer_cursor_8 = &world_particle_mesh_0;
  buffer_cursor_9 = &g_183EBC0C4;
  do
  {
    *(buffer_cursor_8 - 32) = integer_sum;
    *buffer_cursor_8++ = ++g_183EBB0C0;
    integer_sum = ++g_183EBB0C0;
  }
  while ( (__int64)buffer_cursor_8 < (__int64)&g_183EBC0C4 );
  do
  {
    *buffer_cursor_9++ = integer_sum;
    integer_sum = ++g_183EBB0C0;
  }
  while ( (__int64)buffer_cursor_9 < (__int64)&g_183EBC144 );
  g_183EBC3CC = integer_sum;
  buffer_cursor_10 = &g_183EBC2C4;
  integer_sum_2 = integer_sum + 1;
  g_183EBB0C0 = integer_sum_2;
  do
  {
    *buffer_cursor_7++ = integer_sum_2;
    integer_sum_2 = ++g_183EBB0C0;
  }
  while ( (__int64)buffer_cursor_7 < (__int64)&g_183EBC2C4 );
  do
  {
    *buffer_cursor_10++ = integer_sum_2;
    integer_sum_2 = ++g_183EBB0C0;
  }
  while ( (__int64)buffer_cursor_10 < (__int64)&g_183EBC344 );
  g_183EBC344 = integer_sum_2;
  buffer_cursor_11 = &g_183EBC34C;
  g_183EBC348 = integer_sum_2 + 1;
  integer_sum_3 = integer_sum_2 + 2;
  g_183EBB0C0 = integer_sum_3;
  do
  {
    *buffer_cursor_11++ = integer_sum_3;
    integer_sum_3 = ++g_183EBB0C0;
  }
  while ( (__int64)buffer_cursor_11 < (__int64)&g_183EBC3CC );
  g_183EBC3DC = integer_sum_3;
  record_byte_offset_2 = &g_183EBC408;
  g_183EBC3E0 = integer_sum_3 + 1;
  g_183EBC3E4 = integer_sum_3 + 2;
  g_183EBB0C0 = integer_sum_3 + 3;
  integer_sum_4 = 0;
  g_183EBC400 = 0;
  do
  {
    *(record_byte_offset_2 - 1) = integer_sum_4;
    *record_byte_offset_2 = ++g_183EBC400;
    record_byte_offset_2[1] = ++g_183EBC400;
    record_byte_offset_2[2] = ++g_183EBC400;
    record_byte_offset_2 += 4;
    integer_sum_4 = ++g_183EBC400;
  }
  while ( (__int64)record_byte_offset_2 < (__int64)&g_183EBD408 );
  g_183EBE404 = integer_sum_4;
  buffer_cursor_12 = &g_183EBE850;
  shading_texture = integer_sum_4 + 1;
  g_183EBE40C = integer_sum_4 + 2;
  g_183EBE410 = integer_sum_4 + 3;
  g_183EBE414 = integer_sum_4 + 4;
  g_183EBE418 = integer_sum_4 + 5;
  g_183EBE41C = integer_sum_4 + 6;
  g_183EBE420 = integer_sum_4 + 7;
  g_183EBE424 = integer_sum_4 + 8;
  g_183EBE428 = integer_sum_4 + 9;
  shading_cube_map = integer_sum_4 + 10;
  g_183EBE430 = integer_sum_4 + 11;
  g_183EBE438 = integer_sum_4 + 12;
  effect_texture = integer_sum_4 + 13;
  g_183EBE434 = integer_sum_4 + 14;
  g_183EBF050 = integer_sum_4 + 15;
  g_183EBF054 = integer_sum_4 + 16;
  g_183EBF058 = integer_sum_4 + 17;
  g_183EBF05C = integer_sum_4 + 18;
  g_183EBF060 = integer_sum_4 + 19;
  g_183EBF064 = integer_sum_4 + 20;
  g_183EBF068 = integer_sum_4 + 21;
  g_183EBF06C = integer_sum_4 + 22;
  integer_sum_5 = integer_sum_4 + 23;
  g_183EBC400 = integer_sum_5;
  do
  {
    *buffer_cursor_12++ = integer_sum_5;
    integer_sum_5 = ++g_183EBC400;
  }
  while ( (__int64)buffer_cursor_12 < (__int64)&g_183EBEC50 );
  g_183EBF0F0 = integer_sum_5;
  buffer_cursor_13 = &g_183EBF070;
  g_183EBF134 = integer_sum_5 + 1;
  g_183EBF138 = integer_sum_5 + 2;
  g_183EBF13C = integer_sum_5 + 3;
  g_183EBF140 = integer_sum_5 + 4;
  g_183EBF144 = integer_sum_5 + 5;
  g_183EBF148 = integer_sum_5 + 6;
  g_183EBF14C = integer_sum_5 + 7;
  g_183EBF150 = integer_sum_5 + 8;
  integer_sum_6 = integer_sum_5 + 9;
  g_183EBC400 = integer_sum_6;
  do
  {
    *buffer_cursor_13++ = integer_sum_6;
    integer_sum_6 = ++g_183EBC400;
  }
  while ( (__int64)buffer_cursor_13 < (__int64)&g_183EBF0F0 );
  g_183EBF0F4 = integer_sum_6;
  buffer_cursor_14 = &g_183EBF180;
  buffer_cursor_15 = &g_183EBF580;
  g_183EBF0F8 = integer_sum_6 + 1;
  g_183EBF0FC = integer_sum_6 + 2;
  g_183EBF100 = integer_sum_6 + 3;
  g_183EBF104 = integer_sum_6 + 4;
  g_183EBF108 = integer_sum_6 + 5;
  g_183EBF10C = integer_sum_6 + 6;
  g_183EBF110 = integer_sum_6 + 7;
  g_183EBF114 = integer_sum_6 + 8;
  resting_texture_0 = integer_sum_6 + 9;
  g_183EBF11C = integer_sum_6 + 10;
  g_183EBF120 = integer_sum_6 + 11;
  g_183EBF124 = integer_sum_6 + 12;
  g_183EBF128 = integer_sum_6 + 13;
  g_183EBF12C = integer_sum_6 + 14;
  g_183EBF130 = integer_sum_6 + 15;
  g_183EBF154 = integer_sum_6 + 16;
  g_183EBF158 = integer_sum_6 + 17;
  g_183EBF15C = integer_sum_6 + 18;
  g_183EBF160 = integer_sum_6 + 19;
  g_183EBF164 = integer_sum_6 + 20;
  g_183EBF168 = integer_sum_6 + 21;
  g_183EBF16C = integer_sum_6 + 22;
  g_183EBF170 = integer_sum_6 + 23;
  g_183EBF174 = integer_sum_6 + 24;
  g_183EBF178 = integer_sum_6 + 25;
  g_183EBF17C = integer_sum_6 + 26;
  integer_sum_7 = integer_sum_6 + 27;
  g_183EBC400 = integer_sum_7;
  do
  {
    *buffer_cursor_14++ = integer_sum_7;
    integer_sum_7 = ++g_183EBC400;
  }
  while ( (__int64)buffer_cursor_14 < (__int64)&g_183EBF580 );
  do
  {
    *buffer_cursor_15++ = integer_sum_7;
    integer_sum_7 = ++g_183EBC400;
  }
  while ( (__int64)buffer_cursor_15 < (__int64)&g_183EBF780 );
  g_183EBF980 = integer_sum_7;
  buffer_cursor_16 = &g_183EBF988;
  g_183EBF984 = integer_sum_7 + 1;
  integer_sum_8 = integer_sum_7 + 2;
  g_183EBC400 = integer_sum_8;
  do
  {
    *buffer_cursor_16++ = integer_sum_8;
    integer_sum_8 = ++g_183EBC400;
  }
  while ( (__int64)buffer_cursor_16 < (__int64)&g_183EBFA88 );
  g_183EBFA88 = integer_sum_8;
  g_183EBC400 = integer_sum_8 + 1;
  strcpy((char *)&g_1A4CFFCF8, "concrete");
  g_1A4CFF7E4 = 3;
  g_1A4CFF560 = 4;
  g_1A4CFF8D0 = 4;
  sub_140138770();
  g_1A8A873C0 = 1008981770;
  g_1A8A873C4 = 999649058;
  g_1A8A873E0 = 1001795753;
  __builtin_memcpy((void *)&g_1A8A873E4, (const void *)&xmmword_140279270, 16);
  g_1A8A87418 = 0;
  g_1A8A873F8 = 1007908028;
  g_1A8A873C8 = 1006219569;
  __builtin_memcpy((void *)&g_1A8A873FC, (const void *)&xmmword_140279280, 16);
  __builtin_memcpy((void *)&g_1A8A873CC, (const void *)&xmmword_140279260, 16);
  g_1A8A87410 = 1009948138;
  g_1A8A873DC = 998265388;
  g_1A8A87414 = 1023611503;
  g_1A8A873F4 = 1006782914;
  g_1A8A8741C = 1069547520;
  g_1A8A8740C = 1002380023;
  sr_SetupItemTypes();
  buffer_cursor_17 = &g_183E936F8;
  _mm_storeu_si128((__m128i *)(void *)&g_183E935A4, _mm_load_si128((     __m128i *)&xmmword_140278F50));
  integer_sum_9 = 55;
  g_183E935C4 = 8;
  _mm_storeu_si128((__m128i *)(void *)&g_183E935D4, _mm_load_si128((     __m128i *)&xmmword_140279030));
  g_183E935C8 = 9;
  _mm_storeu_si128((__m128i *)(void *)&item_event_ring_back, _mm_load_si128((     __m128i *)&xmmword_1402790A0));
  g_183E935F4 = 18;
  _mm_storeu_si128((__m128i *)(void *)&g_183E935B4, _mm_load_si128((     __m128i *)&xmmword_140278FB0));
  g_183E93618 = 19;
  _mm_storeu_si128((__m128i *)(void *)&g_183E93688, _mm_load_si128((     __m128i *)&xmmword_1402790C0));
  g_183E9361C = 20;
  _mm_storeu_si128((__m128i *)(void *)&g_183E935E4, _mm_load_si128((     __m128i *)&xmmword_140279050));
  g_183E93628 = 21;
  _mm_storeu_si128((__m128i *)(void *)&g_183E936DC, _mm_load_si128((     __m128i *)&xmmword_1402790E0));
  game_unknown_183e9362c = 22;
  _mm_storeu_si128((__m128i *)(void *)&g_183E93678, _mm_load_si128((     __m128i *)&xmmword_1402790B0));
  g_183E93638 = 23;
  _mm_storeu_si128((__m128i *)(void *)&g_183E93648, _mm_load_si128((     __m128i *)&xmmword_140279100));
  g_183E9363C = 24;
  g_183E93658 = 25;
  g_183E9365C = 26;
  g_183E936AC = 39;
  _mm_storeu_si128((__m128i *)(void *)&particle_landing_sound, _mm_load_si128((     __m128i *)&xmmword_1402790D0));
  g_183E936EC = 48;
  g_183E936F0 = 49;
  g_183E936F4 = 50;
  g_183E935A0 = 55;
  do
  {
    *buffer_cursor_17++ = integer_sum_9;
    integer_sum_9 = ++g_183E935A0;
  }
  while ( (__int64)buffer_cursor_17 < (__int64)&g_183E93738 );
  g_183E93778 = integer_sum_9;
  g_183E9377C = integer_sum_9 + 1;
  g_183E93780 = integer_sum_9 + 2;
  g_183E93784 = integer_sum_9 + 3;
  g_183E93788 = integer_sum_9 + 4;
  g_183E9378C = integer_sum_9 + 5;
  g_183E937F8 = integer_sum_9 + 6;
  g_183E937FC = integer_sum_9 + 7;
  g_183E93800 = integer_sum_9 + 8;
  g_183E93804 = integer_sum_9 + 9;
  g_183E93808 = integer_sum_9 + 10;
  g_183E9380C = integer_sum_9 + 11;
  g_183E938F8 = integer_sum_9 + 12;
  g_183E938FC = integer_sum_9 + 13;
  g_183E93900 = integer_sum_9 + 14;
  g_183E93904 = integer_sum_9 + 15;
  g_183E93908 = integer_sum_9 + 16;
  g_183E9390C = integer_sum_9 + 17;
  g_183E93978 = integer_sum_9 + 18;
  g_183E9397C = integer_sum_9 + 19;
  g_183E93980 = integer_sum_9 + 20;
  g_183E93984 = integer_sum_9 + 21;
  g_183E93988 = integer_sum_9 + 22;
  g_183E9398C = integer_sum_9 + 23;
  g_183E939F8 = integer_sum_9 + 24;
  g_183E939FC = integer_sum_9 + 25;
  g_183E93A00 = integer_sum_9 + 26;
  g_183E93A04 = integer_sum_9 + 27;
  g_183E93A08 = integer_sum_9 + 28;
  g_183E93A0C = integer_sum_9 + 29;
  g_183E935A0 = integer_sum_9 + 30;
  sr_SetupVehicleTypes();
  sub_14003FB90(6, 0.0, 2.0, -1.625, 4.0, 4.0, 0.25);
  g_1A760C010 = 1080033280;
  sub_14003FB90(1, 0.0, 0.0, 0.0, 0.375, 6.0, 0.375);
  sub_14003FB90(1, 0.0, 3.0, -5.0, 0.25, 0.25, 10.0);
  sub_14003FB90(1, 0.0, 3.0, -6.0, 0.3125, 1.0, 0.5);
  sub_14003FB90(1, 0.0, 3.0, -10.0, 0.3125, 1.0, 0.5);
  g_1A7602FA8 = 1078984704;
  g_1A7602FAC = -1082130432;
  g_1A7602FA4 = 0;
  g_1A7600B98 = 1077936128;
  sub_14003FB90(4, 0.0, 2.625, -8.0, 0.0625, 0.5, 2.0);
  asset_scan_itemsets_sis_candidate();
  state_address = &g_1A4CFFCE4;
  do
  {
    *state_address = 1048576000;
    state_address[1] = 1048576000;
    state_address[2] = 1065353216;
    state_address[3] = 1067030938;
    state_address += 46;
  }
  while ( (__int64)state_address < (__int64)&g_1A4D0B4E4 );
  *(unsigned int *)&g_181290040 = -981467136;
  g_181290044 = 0;
  *(unsigned int *)&g_181290048 = -981467136;
  dword_140404A6C[46 * g_1A4CFF7E4 + 421784738] = 1;
  iteration_count_2 = 0;
  saved_iteration_count = &g_1811BF850;
  do
  {
    *saved_iteration_count = iteration_count_2;
    *(saved_iteration_count - 1) = 0;
    *(saved_iteration_count - 4) = -981467136;
    *(saved_iteration_count - 3) = 0;
    product_difference = (float)((float)iteration_count_2 * 2048.0) - 4096.0;
    *((float *)saved_iteration_count - 2) = product_difference;
    saved_iteration_count[3336] = iteration_count_2;
    saved_iteration_count[3335] = 1;
    *((float *)saved_iteration_count + 3334) = product_difference;
    saved_iteration_count[3332] = -989855744;
    saved_iteration_count[3333] = 0;
    saved_iteration_count[6672] = iteration_count_2;
    saved_iteration_count[6671] = 2;
    *((float *)saved_iteration_count + 6670) = product_difference;
    *((_QWORD *)saved_iteration_count + 3334) = 0;
    saved_iteration_count[10008] = iteration_count_2;
    saved_iteration_count[10007] = 3;
    *((float *)saved_iteration_count + 10006) = product_difference;
    *((_QWORD *)saved_iteration_count + 5002) = 1157627904;
    saved_iteration_count[13344] = iteration_count_2;
    saved_iteration_count[13343] = 4;
    *((float *)saved_iteration_count + 13342) = product_difference;
    *((_QWORD *)saved_iteration_count + 6670) = 1166016512;
    saved_iteration_count[16680] = iteration_count_2;
    saved_iteration_count[16679] = 5;
    *((float *)saved_iteration_count + 16678) = product_difference;
    *((_QWORD *)saved_iteration_count + 8338) = 1170210816;
    saved_iteration_count[20016] = iteration_count_2;
    saved_iteration_count[20015] = 6;
    *((float *)saved_iteration_count + 20014) = product_difference;
    *((_QWORD *)saved_iteration_count + 10006) = 1174405120;
    saved_iteration_count[23352] = iteration_count_2++;
    saved_iteration_count[23351] = 7;
    *((float *)saved_iteration_count + 23350) = product_difference;
    *((_QWORD *)saved_iteration_count + 11674) = 1176502272;
    saved_iteration_count += 26688;
  }
  while ( iteration_count_2 < 8 );
  state_address_2 = &g_1811BF870;
  do
  {
    iteration_count_3 = 0;
    saved_iteration_count_2 = state_address_2;
    do
    {
      *saved_iteration_count_2 = iteration_count_3;
      saved_iteration_count_2[13] = iteration_count_3;
      saved_iteration_count_2[26] = iteration_count_3;
      saved_iteration_count_2[39] = iteration_count_3;
      saved_iteration_count_2[52] = iteration_count_3;
      saved_iteration_count_2[65] = iteration_count_3;
      saved_iteration_count_2[78] = iteration_count_3;
      saved_iteration_count_2[91] = iteration_count_3;
      saved_iteration_count_2[104] = iteration_count_3;
      saved_iteration_count_2[117] = iteration_count_3;
      saved_iteration_count_2[130] = iteration_count_3;
      saved_iteration_count_2[143] = iteration_count_3;
      saved_iteration_count_2[156] = iteration_count_3;
      saved_iteration_count_2[169] = iteration_count_3;
      saved_iteration_count_2[182] = iteration_count_3;
      saved_iteration_count_2[195] = iteration_count_3++;
      *(saved_iteration_count_2 - 1) = 0;
      saved_iteration_count_2[12] = 1;
      saved_iteration_count_2[25] = 2;
      saved_iteration_count_2[38] = 3;
      saved_iteration_count_2[51] = 4;
      saved_iteration_count_2[64] = 5;
      saved_iteration_count_2[77] = 6;
      saved_iteration_count_2[90] = 7;
      saved_iteration_count_2[103] = 8;
      saved_iteration_count_2[116] = 9;
      saved_iteration_count_2[129] = 10;
      saved_iteration_count_2[142] = 11;
      saved_iteration_count_2[155] = 12;
      saved_iteration_count_2[168] = 13;
      saved_iteration_count_2[181] = 14;
      saved_iteration_count_2[194] = 15;
      saved_iteration_count_2 += 208;
    }
    while ( iteration_count_3 < 16 );
    state_address_2 += 3336;
  }
  while ( (__int64)state_address_2 < (__int64)&g_181290070 );
  return sub_1400D3190();
}
