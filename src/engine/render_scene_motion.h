#ifndef SR_ENGINE_RENDER_SCENE_MOTION_H
#define SR_ENGINE_RENDER_SCENE_MOTION_H

/* Update the display transforms from the rolling simulation snapshots. 0x1400932D0 */
float *render_scene_interpolate(void);
void render_scene_follow_view(void); /* 0x14002FA00 */

#endif
