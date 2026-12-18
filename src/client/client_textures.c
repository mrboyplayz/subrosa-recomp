#include "shared_client.h"
#include "../engine/texture_load.h"
#include "../engine/texture_solid.h"
#include "../engine/menu.h"
#include "../engine/audio.h"
#include "../engine/math3d.h"
#include "../engine/collision.h"
#include "../engine/net_bits.h"
#include "../engine/text_helpers.h"

//----- (0000000140079840) ----------------------------------------------------
__int64            sr_texture_load_pixels(char *a1)
{
  return texture_read_client_pixels(a1);
}

//----- (0000000140079AA0) ----------------------------------------------------
__int64            sub_140079AA0(
        int a1,
        char *a2,
        int a3,
        unsigned int a4,
        unsigned int a5,
        unsigned int a6,
        unsigned int a7,
        int a8)
{
  return texture_load_client(a1, a2, a3, a4, a5, a6, a7, a8);
}

//----- (000000014007BCB0) ----------------------------------------------------
void sr_texture_upload(int index, int generate_mipmaps, int free_pixels)
{
  texture_upload_with_mipmaps(index, generate_mipmaps, free_pixels);
}
