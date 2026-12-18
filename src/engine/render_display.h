#ifndef SR_ENGINE_RENDER_DISPLAY_H
#define SR_ENGINE_RENDER_DISPLAY_H
#include <stdint.h>

/* Enumerate SDL display sizes and append the 1024 x 640 fallback. 0x1400E3AB0 */
uint32_t render_display_modes_init(void);

void render_display_capture_tga(void); /* 0x1400FB4D0 */

#endif
