/* Wireframe boxes drawn as line batches. See renderer_boxes.c. */
#ifndef SR_ENGINE_RENDERER_BOXES_H
#define SR_ENGINE_RENDERER_BOXES_H

/* The box with opposite corners a and b, in white. 0x14007DDF0 */
void renderer_draw_wire_box(const float a[3], const float b[3]);

/* The box from corner to corner + size, in (red, green, blue, 1). 0x14008D280 */
void renderer_draw_wire_box_sized(const float corner[3], float size_x, float size_y, float size_z,
                                  float red, float green, float blue);

/* The cube from corner to corner + size on every axis. 0x14008D560 */
void renderer_draw_wire_cube(const float corner[3], float size, float red, float green, float blue);

/* A box with local coordinates ±(half_x, half_y, half_z) and a model transform. 0x14007E010 */
void renderer_draw_wire_box_transformed(const float position[3], const float rotation[9],
                                       float half_x, float half_y, float half_z,
                                       float red, float green, float blue);

#endif
