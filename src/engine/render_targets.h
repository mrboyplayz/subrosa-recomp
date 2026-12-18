#ifndef SR_ENGINE_RENDER_TARGETS_H
#define SR_ENGINE_RENDER_TARGETS_H

#include <stdint.h>

/* Restore mouse capture as needed, then rebuild render targets and uniforms. */
int64_t renderer_restore_targets(void); /* 0x14011C730 */

/* Update the blur weights, render textures and framebuffer attachments.
   0x14013D1B0 */
void renderer_allocate_targets(void);

/* Draw a 512 by 512 orthographic view into the practice map texture.
   0x140124320 */
void renderer_render_practice_map(void);

#endif
