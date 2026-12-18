#ifndef SR_ENGINE_RENDERER_SHAPES_H
#define SR_ENGINE_RENDERER_SHAPES_H

/* Circle outline with the caller's texture. 0x140081DA0 */
void renderer_draw_circle_outline(float x, float y, float radius,
                                  float red, float green, float blue, float alpha);

/* Solid circle with the white texture. 0x140081F20 */
void renderer_draw_circle_filled(float x, float y, float radius,
                                 float red, float green, float blue, float alpha);

/* Translucent fill, outline and direction marker. 0x140082110 */
void renderer_draw_direction_circle(float x, float y, float radius, float angle);

/* A line from (x, y), with zero angle pointing up in canvas space. 0x140088000 */
void renderer_draw_direction_line(float x, float y, float length, float angle,
                                  float red, float green, float blue, float alpha);

/* A stepped-radius circle fan for the map direction marker. 0x1400891B0 */
void renderer_draw_spiked_circle(float x, float y, float radius,
                                 float red, float green, float blue, float alpha, float start_angle);

/* Draw a wireframe cylinder around the local X axis. 0x14007E9D0 */
void renderer_draw_cylinder_lines(const float position[3], const float rotation[9],
                                  float radius, float half_height);

/* 0x14007E2A0. The axis selects a row of the local orientation. */
void renderer_draw_capsule_lines(const float position[3], const float rotation[9],
                                 int axis, float length, float radius);

#endif
