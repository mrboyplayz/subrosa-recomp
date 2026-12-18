#include "shared_client.h"
#include "../engine/character_mesh.h"
#include "../engine/render_frame.h"

//----- (00000001400E8580) ----------------------------------------------------
// Candidate .cmc character clothing/config loader: formats data/model/%s.cmc.
void            asset_load_character_cmc_candidate(int a1,      char *a2)
{
  character_load_mesh(a1, a2);
}

//----- (00000001400FBA50) ----------------------------------------------------
__int64 sub_1400FBA50()
{
  render_frame_character_preview();
  return 0;
}
