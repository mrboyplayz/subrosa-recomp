#include <math.h>
#include <string.h>
#include "human.h"
#include "physics.h"
#include "renderer_shapes.h"
#include "world.h"
#include "world_streets.h"

#include "gl.h"
#include "math3d.h"
#include "model_draw.h"
#include "render_debug.h"
#include "renderer.h"
#include "renderer_boxes.h"

extern char slot_glVertexAttrib4f[] __asm__("glVertexAttrib4f");
#define glVertexAttrib4f SR_GL_SLOT(slot_glVertexAttrib4f, void (*)(GLuint, float, float, float, float))

#define editor_mode SR_GLOBAL(int, 0x189F0EEA4ULL)
#define grid_center (&SR_GLOBAL(float, 0x189F0EEDCULL))
#define cursor_cell (&SR_GLOBAL(int, 0x189F0EEF4ULL))

static void color(float r, float g, float b, float a)
{
    memcpy(renderer_batch->color, (float[]){r, g, b, a}, 4 * sizeof(float));
}

static void begin_debug_batch(int primitive)
{
    renderer_batch->primitive = primitive;
    renderer_batch->vertex_count = 0;
    renderer_batch->floats_per_vertex = 9;
}

static void grid_lines(int fixed, int along, int horizontal)
{
    float point[3];
    memcpy(point, grid_center, sizeof point);
    int center = (int)(point[fixed] * 0.25f);
    for (int i = center - 64 - horizontal; i < center + 64; i++) {
        int line = i < center - 64 ? 0 : i;
        if (!(line & 255))
            color(1, 1, 0.5f, 1);
        else if (!(line & 7))
            color(1, 1, 1, 0.5f);
        else if (!(line & 3))
            color(0.875f, 0.875f, 0.875f, 0.375f);
        else
            color(0.75f, 0.75f, 0.75f, 0.25f);
        point[fixed] = line * 4.0f;
        point[along] = grid_center[along] - 256;
        renderer_batch_vertex3fv(point);
        point[along] = grid_center[along] + 256;
        renderer_batch_vertex3fv(point);
    }
}

static void draw_grid(void)
{
    int normal = grid_center[3] != 0 ? 0 : grid_center[5] != 0 ? 2 : 1;
    int u = normal == 0 ? 2 : 0;
    int v = normal == 1 ? 2 : 1;
    color(0.25f, 0.25f, 0.25f, 0.5f);
    begin_debug_batch(RENDERER_BATCH_QUADS);
    for (int i = 0; i < 4; i++) {
        float point[3];
        memcpy(point, grid_center, sizeof point);
        point[u] += i == 0 || i == 3 ? -256 : 256;
        point[v] += i < 2 ? 256 : -256;
        renderer_batch_vertex3fv(point);
    }
    renderer_batch_flush();
    begin_debug_batch(RENDERER_BATCH_LINES);
    int first = normal == 0 ? v : u;
    int second = normal == 0 ? u : v;
    grid_lines(first, second, normal == 1);
    grid_lines(second, first, normal == 1);
    renderer_batch_flush();
}

static void block_bounds(const int *cell, int turn, int width, int depth, int height,
                         int base, float blue)
{
    int dx = turn == 1 ? depth - 1 : turn == 2 ? width - 1 : 0;
    int dz = turn == 2 ? depth - 1 : turn == 3 ? width - 1 : 0;
    float corner[] = {(cell[0] - dx) * 4.0f, (cell[1] - base) * 4.0f, (cell[2] - dz) * 4.0f};
    int swap = turn > 0 && (turn & 1);
    renderer_draw_wire_box_sized(corner, (swap ? depth : width) * 4.0f, height * 4.0f,
                                 (swap ? width : depth) * 4.0f, 1, 1, blue);
}

static void draw_blocks(const float *cursor)
{
    renderer_draw_wire_cube(cursor, 4, 1, 1, 1);
    int type = SR_GLOBAL(int, 0x189F0EF4CULL);
    const int *shape = &SR_GLOBAL(int, 0x175FBB3E0ULL + 88 * type);
    block_bounds(cursor_cell, SR_GLOBAL(int, 0x189F0EF50ULL), shape[0] - shape[3],
                 shape[1] - shape[5], shape[2], shape[4], 0);
    for (int i = 0; i < SR_GLOBAL(int, 0x175EFB090ULL); i++) {
        const int *block = &SR_GLOBAL(int, 0x175EFB0D8ULL + 96 * i);
        float origin[] = {block[0] * 4.0f, block[1] * 4.0f, block[2] * 4.0f};
        renderer_draw_wire_box_sized(origin, 4, 4, 4, 1, 0, 1);
        block_bounds(block, block[3], block[4], block[5], block[6], 0, 1);
    }
}

static void selected_cell(int x, int y, int z)
{
    float corner[] = {x * 4.0f - 0.125f, y * 4.0f - 0.125f, z * 4.0f - 0.125f};
    renderer_draw_wire_cube(corner, 4.25f, 1, 1, 1);
}

static void draw_spawns(void)
{
    selected_cell(cursor_cell[0], cursor_cell[1], cursor_cell[2]);
    for (int i = 0; i < SR_GLOBAL(int, 0x1B4277C40ULL); i++) {
        const float *spawn = &SR_GLOBAL(float, 0x1B4277C44ULL + 16 * i);
        glVertexAttrib4f(2, 1.5f, 0.5f, 0, 1);
        model_draw_indexed_at(spawn, 0.5f, 2);
        float basis[] = {1,0,0, 0,1,0, 0,0,1};
        math_mat3_rotate_rows(basis, basis + 3, spawn[3]);
        float front[] = {spawn[0] - basis[6], spawn[1] - basis[7], spawn[2] - basis[8]};
        model_draw_indexed_at(front, 0.5f, 2);
    }
}

static const int *road_node(int index)
{
    return &SR_GLOBAL(int, 0x16E48687CULL + 12 * index);
}

static void draw_road(const int *road)
{
    const int *a = road_node(road[0]), *b = road_node(road[1]);
    float dx = b[0] - a[0], dz = a[2] - b[2];
    float length = sqrtf(dx * dx + dz * dz);
    float inverse = length == 0 ? 0 : 1.0f / length;
    float nx = dz * inverse, nz = dx * inverse;
    float start[] = {a[0] * 4.0f, a[1] * 4.0f + 0.25f, a[2] * 4.0f};
    float end[] = {b[0] * 4.0f, b[1] * 4.0f + 0.25f, b[2] * 4.0f};
    renderer_batch_vertex3fv(start);
    renderer_batch_vertex3fv(end);
    for (int side = 0; side < 2; side++) {
        float x = side ? nx : -nx, z = side ? nz : -nz;
        float p[] = {start[0] + 2*x, start[1], start[2] + 2*z};
        float q[] = {end[0] + 2*x, end[1], end[2] + 2*z};
        for (int lane = 0; lane < road[3 + side]; lane++) {
            renderer_batch_vertex3fv(p);
            renderer_batch_vertex3fv(q);
            p[0] += 4*x;
            q[0] += 4*x;
            p[2] += 4*z;
            q[2] += 4*z;
        }
    }
}

static void draw_roads(const float *cursor)
{
    color(1, 0, 1, 1);
    begin_debug_batch(RENDERER_BATCH_LINES);
    for (int i = 0; i < SR_GLOBAL(int, 0x16E48987CULL); i++) {
        color(1, i == SR_GLOBAL(int, 0x189F0EF5CULL), 1, 1);
        draw_road(&SR_GLOBAL(int, 0x16E489880ULL + 52 * i));
    }
    renderer_batch_flush();
    color(1, 1, 0, 1);
    model_draw_indexed_at(cursor, 1, 2);
    for (int i = 0; i < SR_GLOBAL(int, 0x16E486878ULL); i++) {
        const int *node = road_node(i);
        color(0.5f, 0.5f, 0.5f, 1);
        if (i == SR_GLOBAL(int, 0x189F0EF54ULL))
            color(1, 1, 1, 1);
        if (i == SR_GLOBAL(int, 0x189F0EF58ULL))
            color(1, 0.75f, 0.75f, 1);
        float point[] = {node[0] * 4.0f, node[1] * 4.0f, node[2] * 4.0f};
        model_draw_indexed_at(point, 1, 2);
    }
}

void render_editor_grid(void)
{
    glEnable(3042);
    glDisable(2884);
    glDepthMask(0);
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    draw_grid();
    float cursor[] = {cursor_cell[0] * 4.0f, cursor_cell[1] * 4.0f, cursor_cell[2] * 4.0f};
    switch (editor_mode) {
    case 0:
        draw_blocks(cursor);
        break;
    case 1: {
        const int *bounds = &SR_GLOBAL(int, 0x189F0EF1CULL);
        for (int y = bounds[1]; y <= bounds[4]; y++)
            for (int z = bounds[2]; z <= bounds[5]; z++)
                for (int x = bounds[0]; x <= bounds[3]; x++)
                    selected_cell(x, y, z);
        break;
    }
    case 2:
        draw_roads(cursor);
        break;
    case 3:
        draw_spawns();
        break;
    }
    glDepthMask(1);
}

extern char slot_glVertexAttrib3f[] __asm__("glVertexAttrib3f");
extern char slot_glVertexAttrib3fv[] __asm__("glVertexAttrib3fv");
#define glVertexAttrib3f SR_GL_SLOT(slot_glVertexAttrib3f, void (*)(GLuint, float, float, float))
#define glVertexAttrib3fv SR_GL_SLOT(slot_glVertexAttrib3fv, void (*)(GLuint, const float *))
#define debug_enabled SR_GLOBAL(int, 0x16B165F68ULL)
#define selected_stop SR_GLOBAL(int, 0x16B2A2220ULL)

static void debug_markers(uint64_t base)
{
    for (int i = 0; i < SR_GLOBAL(int, base); i++) {
        const float *marker = &SR_GLOBAL(float, base + 4 + 28 * i);
        glVertexAttrib3fv(2, marker + 3);
        model_draw_indexed_at(marker, marker[6], 2);
    }
}

static void debug_bounds(void)
{
    for (int i = 0; i < WORLD_HUMAN_CAPACITY; i++) {
        if (!world_humans[i].active)
            continue;
        for (int j = 0; j < HUMAN_BONE_COUNT; j++) {
            const HumanBone *bone = &world_humans[i].bones[j];
            const HumanSkeletonBone *shape = &human_skeleton[j];
            renderer_draw_capsule_lines(bone->position, bone->rotation, shape->axis_row,
                                        shape->length, shape->radius);
        }
    }
    for (int i = 0; i < world_unknown_15fd16260_count; i++) {
        const float *p = &SR_GLOBAL(float, 0x15FD16270ULL + 1532 * i);
        float basis[] = {1,0,0, 0,1,0, 0,0,1};
        math_mat3_rotate_rows(basis, basis + 3, 0x1.921fb6p+0f);
        math_mat3_rotate_rows(basis, basis + 3, p[6]);
        model_draw_indexed_at(p, 0.125f, 1);
        float center[3];
        for (int k = 0; k < 3; k++)
            center[k] = p[k] - basis[6+k] * 1.5f;
        renderer_draw_wire_box_transformed(center, basis, 1, 1, 2, 1, 0, 0);
        if (i == selected_stop)
            renderer_draw_wire_box_transformed(center, basis, 1, 2, 2, 1, 1, 0);
    }
    for (int i = 0; i < 6; i++) {
        const float *bounds = &SR_GLOBAL(float, 0x183EBFD60ULL + 23492 * i);
        renderer_draw_wire_box(bounds, bounds + 3);
        renderer_draw_wire_box(bounds + 6, bounds + 9);
    }
    for (int i = 0; i < 8; i++) {
        glVertexAttrib4f(2, 0.5f, 0.5f, 0, 1);
        model_draw_indexed_at(&SR_GLOBAL(float, 0x1B4657DBCULL + 76 * i), 1, 2);
    }
}

static void debug_items(void)
{
    for (int i = 0; i < WORLD_ITEM_CAPACITY; i++) {
        const WorldItem *item = &world_items[i];
        if (!item->active)
            continue;
        const float *size = &SR_GLOBAL(float, 0x182A7E284ULL + 5072 * item->type);
        glVertexAttrib4f(2, 0.5f, 0.5f, 0, 0.75f);
        if (item->physics_simulated)
            glVertexAttrib4f(2, 0, 1, 1, 0.75f);
        for (int j = 0; j < 8; j++) {
            float x = (j & 3) == 0 || (j & 3) == 3 ? -size[0] : size[0];
            float y = j < 4 ? -size[1] : size[1];
            float z = (j & 2) ? size[2] : -size[2];
            float corner[3];
            for (int k = 0; k < 3; k++) {
                const float *r = item->rotation + k;
                corner[k] = ((x * r[0] + item->position[k]) + y * r[3]) + z * r[6];
            }
            model_draw_indexed_at(corner, 0.03125f, 1);
        }
    }
}

static void debug_streets(void)
{
    const float *sun = &SR_GLOBAL(float, 0x18417DE78ULL);
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    begin_debug_batch(RENDERER_BATCH_TRIANGLES);
    color(0.24f, 0.25f, 0.25f, 1);
    for (int i = 0; i < world_street_count; i++) {
        const Street *street = &world_streets[i];
        for (int j = 0; j < street->triangle_count; j++) {
            const int *tri = street->triangle[j];
            float normal[3];
            math_triangle_normal(normal, street->vertex[tri[0]], street->vertex[tri[1]], street->vertex[tri[2]]);
            float light = normal[0]*sun[0] + normal[1]*sun[1] + normal[2]*sun[2];
            if (light <= 0)
                light = 0;
            int alternate = (2*i + j) & 2;
            float red = alternate ? light * 0.28049999f + 0.0935f : light * 0.17999999f + 0.06f;
            float gray = alternate ? light * 0.28125f + 0.09375f : light * 0.1875f + 0.0625f;
            color(red, gray, gray, 1);
            for (int k = 0; k < 3; k++)
                renderer_batch_vertex3fv(street->vertex[tri[k]]);
        }
    }
    renderer_batch_flush();
}

static void vehicle_outline(const PhysicsVehicle *vehicle)
{
    float points[256][3];
    uint64_t mesh = 0x19028EC54ULL + 180288 * vehicle->type;
    int count = SR_GLOBAL(int, mesh);
    for (int i = 0; i < count; i++) {
        const float *v = &SR_GLOBAL(float, mesh + 4 + 12 * i);
        for (int k = 0; k < 3; k++) {
            const float *r = vehicle->rotation + k;
            float x = v[0] * r[0] + vehicle->position[k];
            float y = v[1] * r[3], z = v[2] * r[6];
            /* The original's four-at-a-time loop groups the last X differently,
               as does its scalar tail. */
            int grouped = (i & 3) == 3 || i >= (count & ~3);
            points[i][k] = k == 0 && grouped ? (z + y) + x : (x + y) + z;
        }
    }
    for (int j = 0; j < SR_GLOBAL(int, mesh + 0x3004); j++) {
        const int *face = &SR_GLOBAL(int, mesh + 0x300C + 24 * j);
        if (face[0] != 4)
            continue;
        for (int k = 0; k < 4; k++) {
            renderer_batch_vertex3fv(points[face[1 + k]]);
            renderer_batch_vertex3fv(points[face[1 + ((k + 1) & 3)]]);
        }
    }
}

static void debug_vehicles(void)
{
    color(1, 0, 0, 1);
    begin_debug_batch(RENDERER_BATCH_LINES);
    for (int i = 0; i < PHYSICS_VEHICLE_CAPACITY; i++)
        if (physics_vehicles[i].active)
            vehicle_outline(&physics_vehicles[i]);
    renderer_batch_flush();
    for (int i = 0; i < PHYSICS_VEHICLE_CAPACITY; i++) {
        if (!physics_vehicles[i].active)
            continue;
        for (int j = 0; j < world_vehicle_wheel_count(i); j++) {
            const VehicleWheel *wheel = &world_vehicle_wheels(i)[j];
            float basis[9];
            memcpy(basis, physics_vehicles[i].rotation, sizeof basis);
            math_mat3_rotate_rows(basis, basis + 3, wheel->steer);
            float angle = SR_GLOBAL(float, 0x15F2DCB88ULL + 20840 * i + 172 * j);
            math_mat3_rotate_rows(basis, basis, angle);
            if (physics_points_no_gravity) {
                const PhysicsBody *body = &physics_bodies[wheel->body];
                renderer_draw_cylinder_lines(body->position, body->rotation, wheel->radius, 0.125f);
            } else {
                renderer_draw_cylinder_lines(wheel->point, basis, wheel->radius, 0.125f);
            }
        }
    }
}

static void debug_connections(void)
{
    if (selected_stop != -1) {
        uint64_t record = 0x15FD162E8ULL + 1532 * selected_stop;
        for (int i = 0; i < SR_GLOBAL(int, record); i++) {
            int direction = SR_GLOBAL(int, record + 40 + 20 * i);
            color(direction == 1 ? 0 : 1, 0.5f, direction == 1 || direction == -1, 1);
            int route = SR_GLOBAL(int, record + 4 + 20 * i);
            for (int k = 0; k < 2; k++) {
                int node = SR_GLOBAL(int, 0x175FF348CULL + 1584 * route + 4 * k);
                const float *p = &SR_GLOBAL(float, 0x175FD1470ULL + 136 * node);
                renderer_batch_vertex3f(p[0], p[1] + 4, p[2]);
            }
        }
    }
    for (int i = 0; i < SR_GLOBAL(int, 0x175FF3464ULL); i++) {
        uint64_t path = 0x175FF34A0ULL + 1584 * i;
        for (int j = 0; j < SR_GLOBAL(int, path); j++) {
            const float *p = &SR_GLOBAL(float, path + 8 + 28 * j);
            color(0.25f, 0.25f, 0.25f, 1);
            renderer_batch_vertex3fv(p);
            renderer_batch_vertex3fv(p + 3);
        }
    }
    color(1, 1, 0, 1);
    for (int i = 0; i < 16384; i++) {
        const int *link = &SR_GLOBAL(int, 0x1B4287C80ULL + 244 * i);
        if (link[0] && !link[1]) {
            renderer_batch_vertex3fv(&SR_GLOBAL(float, 0x151A84934ULL + 240 * link[6]));
            renderer_batch_vertex3fv(&SR_GLOBAL(float, 0x151A84934ULL + 240 * link[7]));
        }
    }
    for (int i = 0; i < SR_GLOBAL(int, 0x16B165F70ULL); i++) {
        const float *p = &SR_GLOBAL(float, 0x16B165F74ULL + 36 * i);
        color(p[6], p[7], p[8], 1);
        renderer_batch_vertex3fv(p);
        renderer_batch_vertex3fv(p + 3);
    }
}

void render_world_debug(void)
{
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    for (int i = 0; i < SR_GLOBAL(int, 0x16B265F7CULL); i++) {
        glVertexAttrib3f(2, 1, 0, 0.5f);
        model_draw_indexed_at(&SR_GLOBAL(float, 0x16B265F80ULL + 12 * i), 4, 2);
    }
    if (debug_enabled) {
        glVertexAttrib3f(2, 1, 1, 0);
        for (int i = 0; i < world_train_stop_count; i++)
            model_draw_indexed_at(world_train_stops[i].position, 1, 1);
    }
    debug_markers(0x16B1F5F74ULL);
    debug_markers(0x16B22DF78ULL);
    debug_bounds();
    debug_items();
    debug_streets();
    debug_vehicles();
    color(1, 1, 0, 1);
    begin_debug_batch(RENDERER_BATCH_LINES);
    if (debug_enabled)
        debug_connections();
    renderer_batch_flush();
    for (int i = 0; i < PHYSICS_BODY_CAPACITY; i++) {
        const PhysicsBody *body = &physics_bodies[i];
        if (body->active && body->type == 1) {
            const float *half = &SR_GLOBAL(float, 0x14498178CULL + 188 * i);
            renderer_draw_wire_box_transformed(body->position, body->rotation, half[0], half[1], half[2], 0, 1, 0);
        }
    }
}
