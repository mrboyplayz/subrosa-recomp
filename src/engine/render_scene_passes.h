#ifndef SR_ENGINE_RENDER_SCENE_PASSES_H
#define SR_ENGINE_RENDER_SCENE_PASSES_H

void render_scene_reflection(void); /* 0x140094A90 */
void render_scene_land_mask(void); /* 0x140123190 */

void render_scene_world_frame(void (*observe_frame)(void)); /* 0x14011FD00 */

#endif
