#ifndef SR_RENDER_SUPPORT_H
#define SR_RENDER_SUPPORT_H
int render_copy_diagnostics(void);
void render_capsule(float x0, float y0, float x1, float y1, float radius);
void render_capsule_outline(float x0, float y0, float x1, float y1, float radius);
void render_health(int human, float x, float y);
void hud_damage_color(int health, int bleeding, float rgba[4]);
#endif
