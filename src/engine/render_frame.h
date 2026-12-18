/* Per-frame renderer passes. */
#ifndef SR_ENGINE_RENDER_FRAME_H
#define SR_ENGINE_RENDER_FRAME_H
#include "memory.h"

#define render_frame_shading_cubemap SR_GLOBAL(int32_t, 0x183EBE42CULL)

/* Filters every mip of the shading cubemap. 0x14001B6A0 */
void render_frame_filter_cubemap(void);

/* Draws the additive highlights on active items. 0x1401253C0 */
void render_frame_draw_item_highlights(void);

void render_frame_draw_water(void); /* 0x1401945F0 */

void render_frame_draw_sky(float aspect); /* 0x140122690 */
void render_frame_draw_sky_face(float aspect, const float rotation[9]); /* 0x140122CA0 */

void render_frame_draw_world_geometry(int mode); /* 0x140189E80 */

void render_frame_draw_scene_models(int mode, int include_flagged); /* 0x140124AF0 */

void render_frame_update_shading_cubemap(void); /* 0x140093E60 */
void render_frame_resolve_hdr(void);
void render_frame_character_preview(void); /* 0x1400FBA50 */

#endif
