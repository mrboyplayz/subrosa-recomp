#include "shared_client.h"
#include "../engine/texture_atlas_pack.h"
#include "../engine/menu.h"
#include "../engine/audio.h"
#include "../engine/math3d.h"
#include "../engine/collision.h"
#include "../engine/net_bits.h"
#include "../engine/text_helpers.h"

//----- (0000000140068FC0) ----------------------------------------------------
__int64            sub_140068FC0(int a1, char *a2)
{
  return texture_atlas_add_image(a1, a2);
}

//----- (000000014006CA30) ----------------------------------------------------
__int64            sub_14006CA30(unsigned int a1, unsigned int a2)
{
    extern long long atlas_create(unsigned width, unsigned height);
    return atlas_create(a1, a2);
}

