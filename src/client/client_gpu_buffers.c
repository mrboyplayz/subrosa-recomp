#include "shared_client.h"
#include "../engine/gpu_buffers.h"

//----- (00000001400817C0) ----------------------------------------------------
__int64 sub_1400817C0()
{
  gpu_draw_page_usage();
  return 0;
}

//----- (000000014011E090) ----------------------------------------------------
void            sub_14011E090(int a1)
{
  gpu_draw_block_meshes(a1);
}

//----- (0000000140193FE0) ----------------------------------------------------
__int64            sub_140193FE0(int a1, int a2, __int64 a3, int a4)
{
  return gpu_mesh_append(a1, a2, (const void *)(uintptr_t)a3, a4);
}

//----- (00000001401941F0) ----------------------------------------------------
void            sub_1401941F0(int a1, int a2)
{
  gpu_mesh_release(a1, a2);
}

#undef saved_masked_bits_3
#undef scaled_index_7

