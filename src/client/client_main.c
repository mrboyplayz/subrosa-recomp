#include "shared_client.h"
#include "../engine/client_loop.h"

//----- (0000000140096440) ----------------------------------------------------
// Main frame/update hub candidate: polls input, handles connection/game state, invokes UI/menu draw, render uniform cache, and gameplay mouse/camera state.
void sr_ClientMain()
{
  #ifdef SR_CLIENT_DEBUG_CONSOLE
  client_run((ClientLoopHooks){sr_debug_autostart, sr_debug_autostart_mode, sr_debug_stage, sr_debug_log});
  #else
  client_run((ClientLoopHooks){0});
  #endif
}
