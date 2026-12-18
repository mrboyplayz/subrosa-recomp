#include "shared_client.h"
#include "../engine/hud_status.h"
#include "../engine/render_support.h"

//----- (0000000140086000) ----------------------------------------------------
void            ui_draw_hud_menu_prompt_candidate(int a1)
{
  hud_status(a1);
}

//----- (00000001400A77C0) ----------------------------------------------------
void sub_1400A77C0(float a1, float a2, float a3, float a4, float a5)
{
  render_capsule(a1, a2, a3, a4, a5);
}

//----- (00000001400A7C70) ----------------------------------------------------
__int64            sub_1400A7C70(int a1, float a2, float a3)
{
  render_health(a1, a2, a3);
  return 0;
}
