/* Wireframe boxes for debug and editor overlays: 12 edges as 24 line
 * vertices through the 2D batch. Each original inlines its edges as a ring,
 * the four uprights and the opposite ring; the corner-sized pair rings at
 * near/far y, the two-corner box at near/far z. The adds are single float adds
 * of size + corner, in that operand order, as each original's addss. */
#include <string.h>
#include "renderer.h"
#include "renderer_boxes.h"

/* Corner selection per vertex: bit 0 picks the far x, bit 1 far y, bit 2
   far z. */
static const unsigned char two_corner_edges[24] = {
    0, 1,  1, 3,  3, 2,  2, 0,     /* near-z ring */
    0, 4,  1, 5,  3, 7,  2, 6,     /* uprights */
    7, 6,  6, 4,  4, 5,  5, 7,     /* far-z ring */
};

static const unsigned char sized_edges[24] = {
    0, 1,  1, 5,  5, 4,  4, 0,     /* near-y ring */
    0, 2,  1, 3,  5, 7,  4, 6,     /* uprights */
    2, 3,  3, 7,  7, 6,  6, 2,     /* far-y ring */
};

static void begin_lines(float red, float green, float blue, float alpha)
{
    RendererBatch *batch = renderer_batch;
    batch->color[0] = red;
    batch->color[1] = green;
    batch->color[2] = blue;
    batch->color[3] = alpha;
    batch->primitive = RENDERER_BATCH_LINES;
    batch->vertex_count = 0;
    batch->floats_per_vertex = RENDERER_BATCH_FLOATS_PER_VERTEX;
}

static void emit_box(const unsigned char edges[24], const float near_corner[3], const float far_corner[3])
{
    for (int i = 0; i < 24; i++) {
        unsigned pick = edges[i];
        renderer_batch_vertex3f(pick & 1 ? far_corner[0] : near_corner[0],
                                pick & 2 ? far_corner[1] : near_corner[1],
                                pick & 4 ? far_corner[2] : near_corner[2]);
    }
    renderer_batch_flush();
}

void renderer_draw_wire_box(const float a[3], const float b[3])
{
    begin_lines(1.0f, 1.0f, 1.0f, 1.0f);
    emit_box(two_corner_edges, a, b);
}

void renderer_draw_wire_box_sized(const float corner[3], float size_x, float size_y, float size_z,
                                  float red, float green, float blue)
{
    /* Each far coordinate is size + corner, read fresh per vertex in the
       original; the corner is not written in between, so once is the same. */
    float far_corner[3] = {size_x + corner[0], size_y + corner[1], size_z + corner[2]};
    begin_lines(red, green, blue, 1.0f);
    emit_box(sized_edges, corner, far_corner);
}

void renderer_draw_wire_cube(const float corner[3], float size, float red, float green, float blue)
{
    renderer_draw_wire_box_sized(corner, size, size, size, red, green, blue);
}

/* The original's eight corner vectors cross the boundary between two
   exported data objects. Only the first eleven words of the second are used. */
extern float flt_1402B2C90[13];
extern unsigned char unk_1402B2CC4[48];

void renderer_draw_wire_box_transformed(const float position[3], const float rotation[9],
                                       float half_x, float half_y, float half_z,
                                       float red, float green, float blue)
{
    float corners[8][3];
    memcpy(corners, flt_1402B2C90, sizeof flt_1402B2C90);
    memcpy((unsigned char *)&corners + sizeof flt_1402B2C90, unk_1402B2CC4,
           sizeof corners - sizeof flt_1402B2C90);

    camera_set_model(position, rotation);
    begin_lines(red, green, blue, 1.0f);
    for (int corner = 0; corner < 4; corner++) {
        int next = (corner + 1) % 4;
        int edge_vertices[] = {corner, next, corner + 4, next + 4, corner, corner + 4};
        for (int vertex = 0; vertex < 6; vertex++) {
            const float *local = corners[edge_vertices[vertex]];
            renderer_batch_vertex3f(half_x * local[0], half_y * local[1], half_z * local[2]);
        }
    }
    renderer_batch_flush();
    camera_reset_model();
}
