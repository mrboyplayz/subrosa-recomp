#include <emmintrin.h>
#include <stdbool.h>
#include "arith.h"
#include "camera.h"
#include "gl.h"
#include "renderer.h"
#include "renderer_shapes.h"

/* The original math routine returns sine and cosine in the two XMM0 lanes. */
extern __m128d sub_1401F8A50(double angle, long long unused, double unused_2);

typedef struct Point2 {
    float x, y;
} Point2;

static void begin_shape(int primitive, float red, float green, float blue, float alpha)
{
    RendererBatch *batch = renderer_batch;
    batch->primitive = primitive;
    batch->vertex_count = 0;
    batch->floats_per_vertex = RENDERER_BATCH_FLOATS_PER_VERTEX;
    batch->color[0] = red;
    batch->color[1] = green;
    batch->color[2] = blue;
    batch->color[3] = alpha;
}

static void sine_cosine(double angle, double *sine, double *cosine)
{
    __m128d pair = sub_1401F8A50(angle, 0, 0.0);
    *sine = _mm_cvtsd_f64(pair);
    *cosine = _mm_cvtsd_f64(_mm_unpackhi_pd(pair, pair));
}

/* 0x14007E2A0. The original emits every edge of each cell, including the
   shared ones. Alternating vertices have different addition order. */
void renderer_draw_capsule_lines(const float position[3], const float rotation[9],
                                 int axis, float length, float radius)
{
    enum { RINGS = 8, SIDES = 16 };
    float points[RINGS][SIDES][3];
    const float *along = rotation + 3 * axis;
    const float *across = rotation + (axis == 0 ? 3 : 0);
    const float *up = rotation + (axis == 2 ? 3 : 6);
    float half_length = length * 0.5f;
    for (int ring = 0; ring < RINGS; ring++) {
        double sine, cosine;
        int latitude = ring < 4 ? ring : 7 - ring;
        sine_cosine(latitude * 0x1.0c152382d749cp-1, &sine, &cosine);
        float width = (float)sine * radius;
        float cap = (float)cosine * radius;
        float axial = ring < 4 ? half_length + cap : -cap - half_length;
        float angle = 0.0f;
        for (int side = 0; side < SIDES; side++) {
            sine_cosine(angle, &sine, &cosine);
            float x = (float)(cosine * width);
            float y = (float)(sine * width);
            for (int k = 0; k < 3; k++) {
                float center = position[k] + along[k] * axial;
                if (side & 1)
                    points[ring][side][k] = (across[k] * x + center) + up[k] * y;
                else
                    points[ring][side][k] = (up[k] * y + across[k] * x) + center;
            }
            angle += 0x1.921fb6p-2f;
        }
    }
    camera_reset_model();
    begin_shape(RENDERER_BATCH_LINES, 0.0f, 1.0f, 0.0f, 1.0f);
    for (int ring = 0; ring < RINGS - 1; ring++) {
        for (int side = 0; side < SIDES; side++) {
            int next = (side + 1) % SIDES;
            renderer_batch_vertex3fv(points[ring][side]);
            renderer_batch_vertex3fv(points[ring][next]);
            renderer_batch_vertex3fv(points[ring][next]);
            renderer_batch_vertex3fv(points[ring + 1][next]);
            renderer_batch_vertex3fv(points[ring + 1][next]);
            renderer_batch_vertex3fv(points[ring + 1][side]);
            renderer_batch_vertex3fv(points[ring + 1][side]);
            renderer_batch_vertex3fv(points[ring][side]);
        }
    }
    renderer_batch_flush();
    camera_reset_model();
}

static Point2 point_at_angle(Point2 center, double radius, double angle)
{
    double sine, cosine;
    sine_cosine(angle, &sine, &cosine);
    return (Point2){(float)(sine * radius + center.x), (float)(center.y - cosine * radius)};
}

static void append_point(Point2 point)
{
    renderer_batch_vertex3f(point.x, point.y, 0.0f);
}

static void append_circle(Point2 center, double radius, Point2 first, double angle_step, bool filled)
{
    float angle = 0.0f;
    Point2 edge = first;
    for (int segment = 0; segment < 64; segment++) {
        if (filled)
            append_point(center);
        append_point(edge);
        angle = (float)(angle + angle_step);
        edge = point_at_angle(center, radius, angle);
        append_point(edge);
    }
}

void renderer_draw_circle_outline(float x, float y, float radius,
                                  float red, float green, float blue, float alpha)
{
    Point2 center = {x, y};
    begin_shape(RENDERER_BATCH_LINES, red, green, blue, alpha);
    append_circle(center, radius, point_at_angle(center, radius, 0.0), 0x1.921fb6p-4f, false);
    renderer_batch_flush();
}

void renderer_draw_circle_filled(float x, float y, float radius,
                                 float red, float green, float blue, float alpha)
{
    Point2 center = {x, y};
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    begin_shape(RENDERER_BATCH_TRIANGLES, red, green, blue, alpha);
    append_circle(center, radius, point_at_angle(center, radius, 0.0), 0x1.921fb6p-4f, true);
    renderer_batch_flush();
}

void renderer_draw_direction_circle(float x, float y, float radius, float angle)
{
    /* This variant keeps the full double step and rounds the angle to float
       after each addition. The solid and outline routines round the step too. */
    const double step = 0x1.921fb54442eeap-4;
    Point2 center = {x, y};
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    begin_shape(RENDERER_BATCH_TRIANGLES, 0.0f, 0.0f, 0.0f, 0.25f);
    Point2 first = point_at_angle(center, radius, 0.0);
    append_circle(center, radius, first, step, true);
    renderer_batch_flush();

    glLineWidth(2.0f);
    begin_shape(RENDERER_BATCH_LINES, 0.0f, 0.0f, 0.0f, 1.0f);
    append_circle(center, radius, first, step, false);
    for (int channel = 0; channel < 3; channel++)
        renderer_batch->color[channel] = 0.75f;
    append_point(center);
    append_point(point_at_angle(center, radius, angle));
    renderer_batch_flush();
    glLineWidth(1.0f);
}

void renderer_draw_direction_line(float x, float y, float length, float angle,
                                  float red, float green, float blue, float alpha)
{
    Point2 start = {x, y};
    begin_shape(RENDERER_BATCH_LINES, red, green, blue, alpha);
    append_point(start);
    append_point(point_at_angle(start, length, angle));
    renderer_batch_flush();
}

static float shell_scale(int index)
{
    int distance = index < 32 ? index : 64 - index;
    return max_float(1.75f - (float)distance * 0.25f, 1.0f);
}

/* 0x1400891B0. Each slice emits a triangle; the marker broadens near its heading. */
void renderer_draw_spiked_circle(float x, float y, float radius,
                                 float red, float green, float blue, float alpha,
                                 float start_angle)
{
    float angle = start_angle;
    double sine, cosine;
    float point[3] = {0.0f, 0.0f, 0.0f};

    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    begin_shape(RENDERER_BATCH_TRIANGLES, red, green, blue, alpha);
    for (int i = 0; i < 64; i++) {
        double scale = (double)shell_scale(i);
        point[0] = x;
        point[1] = y;
        renderer_batch_vertex3fv(point);
        sine_cosine((double)angle, &sine, &cosine);
        point[0] = (float)(sine * (double)radius * scale + (double)x);
        point[1] = (float)((double)y - cosine * (double)radius * scale);
        renderer_batch_vertex3fv(point);
        angle += 0x1.921fb6p-4f;
        scale = (double)shell_scale(i + 1);
        sine_cosine((double)angle, &sine, &cosine);
        point[0] = (float)(sine * (double)radius * scale + (double)x);
        point[1] = (float)((double)y - cosine * (double)radius * scale);
        renderer_batch_vertex3fv(point);
    }
    renderer_batch_flush();
}

/* 0x14007E9D0. Two end rings and sixteen lines joining them. */
void renderer_draw_cylinder_lines(const float position[3], const float rotation[9],
                                  float radius, float half_height)
{
    float point[3];
    float first_y, first_z;
    double sine, cosine;

    camera_set_model(position, rotation);
    begin_shape(RENDERER_BATCH_LINES, 1.0f, 0.0f, 0.0f, 1.0f);
    sine_cosine(0.0, &sine, &cosine);
    first_y = (float)(sine * (double)radius);
    first_z = (float)(cosine * (double)radius);
    for (int cap = 0; cap < 2; cap++) {
        float angle = 0.0f;
        point[0] = cap ? half_height : -half_height;
        point[1] = 0.0f;
        point[2] = 0.0f;
        renderer_batch_vertex3fv(point);
        point[2] = radius;
        renderer_batch_vertex3fv(point);
        point[1] = first_y;
        point[2] = first_z;
        for (int i = 0; i < 32; i++) {
            renderer_batch_vertex3fv(point);
            angle += 0x1.921fb6p-3f;
            sine_cosine((double)angle, &sine, &cosine);
            point[1] = (float)(sine * (double)radius);
            point[2] = (float)(cosine * (double)radius);
            renderer_batch_vertex3fv(point);
        }
    }
    float angle = 0.0f;
    for (int i = 0; i < 16; i++) {
        point[0] = -half_height;
        sine_cosine((double)angle, &sine, &cosine);
        point[1] = (float)(sine * (double)radius);
        point[2] = (float)(cosine * (double)radius);
        renderer_batch_vertex3fv(point);
        point[0] = half_height;
        renderer_batch_vertex3fv(point);
        angle += 0x1.921fb6p-2f;
    }
    renderer_batch_flush();
    camera_reset_model();
}
