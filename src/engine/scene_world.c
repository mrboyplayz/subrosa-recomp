#include <string.h>
#include "arith.h"
#include "bullet.h"
#include "frame.h"
#include "math3d.h"
#include "model_draw.h"
#include "physics.h"
#include "renderer.h"
#include "scene_queue.h"
#include "world.h"

extern double sub_140022DF0(int human, int output_model);
extern void sub_14012BD30(int64_t matrix, float *axis, double angle_lane);

#define body_models (&SR_GLOBAL(int32_t, 0x183EBBBC4ULL))
#define head_models (&SR_GLOBAL(int32_t, 0x183EBC244ULL))
#define hair_models (&SR_GLOBAL(int32_t, 0x183EBC2C4ULL))
#define vehicle_models (&SR_GLOBAL(int32_t, 0x183EBB0C4ULL))
#define parked_models (&SR_GLOBAL(int32_t, 0x183EBB1C4ULL))
#define wheel_models (&SR_GLOBAL(int32_t, 0x183EBBAC4ULL))
#define item_models (&SR_GLOBAL(int32_t, 0x183EBB6C4ULL))
#define item_textures (&SR_GLOBAL(uint32_t, 0x183EBF580ULL))
#define scene_eye (&SR_GLOBAL(float, 0x183F7C544ULL))
#define panel_color SR_GLOBAL(uint32_t, 0x183EBF0F4ULL)
#define vehicle_color SR_GLOBAL(uint32_t, 0x183EBF050ULL)
#define wheel_color SR_GLOBAL(uint32_t, 0x183EBF0F0ULL)
#define detail_color SR_GLOBAL(uint32_t, 0x183EBF10CULL)
#define resting_color SR_GLOBAL(uint32_t, 0x183EBF118ULL)
#define vehicle_display(i) (&SR_GLOBAL(float, 0x184360530ULL + 308ULL * (i)))
#define vehicle_definition(type) (0x192EB1EF8ULL + 99776ULL * (type))

static const float identity[9] = {1,0,0, 0,1,0, 0,0,1};

static SceneEntry *submit(int model, uint32_t texture, int flags, const float *position, const float *rotation)
{
    /* Only the first two texture words are initialized by the original caller. */
    uint32_t textures[4] = {texture, texture, 0, 0};
    scene_queue_add(model, textures, flags, position, rotation);
    return &scene_queue[scene_queue_count - 1];
}

static float palette(int value)
{
    return (float)value * 0.0625f + 0.03125f;
}

static void queue_people(void)
{
    for (int i = 0; i < WORLD_HUMAN_CAPACITY; i++)
        if (world_humans[i].active)
            sub_140022DF0(i, body_models[i]);

    for (int i = 0; i < WORLD_HUMAN_CAPACITY; i++) {
        if (!world_humans[i].active)
            continue;
        uint64_t human = 0x18329E308ULL + 0x6FF8ULL * i;
        const int32_t *style = &SR_GLOBAL(int32_t, human + 0x6F80);
        const float *rotation = &SR_GLOBAL(float, 0x18430A654ULL + 1376ULL * i);
        float position[3] = {0};
        int model = body_models[i];
        SceneEntry *body = submit(model, SR_GLOBAL(uint32_t, 0x183EBF174ULL), 1, position, identity);
        body->model_copy = SR_GLOBAL(int32_t, 0x16AD0BE5CULL + MODEL_MESH_STRIDE * model);
        body->unknown_68[0] = palette(style[2]);
        body->unknown_68[1] = palette(style[7]);
        if (style[8] > 0)
            body->unknown_68[2] = palette(style[8] - 1);
        int flags = 1;
        if (!SR_GLOBAL(int, 0x183F7C2F8ULL) && local_player != -1 &&
            SR_GLOBAL(int, 0x151620CFCULL + 14388ULL * local_player) == i &&
            !SR_GLOBAL(int, 0x16B165F6CULL) &&
            (SR_GLOBAL(int, human + 0x3C) > 0 || SR_GLOBAL(int, 0x183F79DE8ULL) > 0))
            flags = 3;
        for (int k = 0; k < 3; k++)
            position[k] = rotation[3 + k] * 0.125f + SR_GLOBAL(float, human + 0x6EC + 4 * k);
        int row = 16 * style[0];
        int parts[] = {head_models[row + style[1]], hair_models[row + style[4]]};
        for (int part = 0; part < 2; part++) {
            SceneEntry *entry = submit(parts[part], SR_GLOBAL(uint32_t, 0x183EBF17CULL), flags, position, rotation);
            entry->unknown_68[0] = palette(style[2]);
            entry->unknown_68[1] = palette(style[3]);
            entry->unknown_68[2] = palette(style[5]);
        }
        if (style[9]) {
            for (int k = 0; k < 3; k++)
                position[k] -= SR_GLOBAL(float, human + 0x608 + 4 * k) * 0.046875f;
            submit(SR_GLOBAL(int, 0x183EBC3CCULL), panel_color, flags, position, rotation);
        }
    }
}

static void transform_point(float out[3], const float point[3], const float origin[3], const float basis[9])
{
    for (int k = 0; k < 3; k++)
        out[k] = ((point[0] * basis[k] + origin[k]) + point[1] * basis[k + 3]) + point[2] * basis[k + 6];
}

static void queue_parked_vehicles(void)
{
    for (int i = 0; i < world_unknown_15fd16260_count; i++) {
        uint64_t record = 0x15FD16260ULL + 0x5FCULL * i;
        int attached = SR_GLOBAL(int, record + 8);
        if (attached != -1 && SR_GLOBAL(int, 0x18436052CULL + 308ULL * attached) &&
            SR_GLOBAL(int, 0x15F2DC848ULL + 0x5168ULL * attached) == i)
            continue;
        int type = SR_GLOBAL(int, record);
        const float *basis = &SR_GLOBAL(float, record + 0x2C);
        float origin[3];
        for (int k = 0; k < 3; k++)
            origin[k] = SR_GLOBAL(float, record + 0x10 + 4 * k) - basis[6 + k] * 1.5f;
        SceneEntry *body = submit(parked_models[type], vehicle_color, 1, origin, basis);
        body->unknown_68[0] = palette(SR_GLOBAL(int, record + 0x5D8));
        uint64_t definition = vehicle_definition(type);
        for (int j = 0; j < SR_GLOBAL(int, definition); j++) {
            uint64_t wheel = definition + 0x24 + 80 * j;
            float position[3];
            transform_point(position, &SR_GLOBAL(float, wheel), origin, basis);
            submit(wheel_models[SR_GLOBAL(int, wheel + 32)], wheel_color, 0, position, basis);
        }
    }
}

static void queue_vehicle_marks(int type, uint64_t record, const float *position, const float *basis)
{
    if (!SR_GLOBAL(uint8_t, 0x192E9A680ULL + 99776ULL * type))
        return;
    uint64_t shapes = 0x1902B4C64ULL + 180288ULL * type;
    for (int i = 0; i < SR_GLOBAL(int, shapes); i++) {
        if (SR_GLOBAL(int, record + 0x27FC + 4 * i) || scene_mark_count >= 0x4000)
            continue;
        SceneMark *mark = &scene_marks[scene_mark_count++];
        float sum[3] = {0};
        for (int corner = 0; corner < 4; corner++) {
            const float *p = &SR_GLOBAL(float, shapes + 8 + 52 * i + 12 * corner);
            for (int k = 0; k < 3; k++) {
                float value = (p[2] * basis[6 + k] + p[0] * basis[k]) + (p[1] * basis[3 + k] + position[k]);
                mark->corners[corner][k] = value;
                sum[k] += value;
            }
        }
        float dx = scene_eye[0] - sum[0] * 0.25f;
        float dy = scene_eye[1] - sum[1] * 0.25f;
        float dz = scene_eye[2] - sum[2] * 0.25f;
        mark->distance = sqrt_float((dy * dy + dx * dx) + dz * dz);
        math_triangle_normal(mark->normal, mark->corners[0], mark->corners[1], mark->corners[2]);
        const float *a = mark->corners[0], *normal = mark->normal;
        mark->facing = ((scene_eye[1] - a[1]) * normal[1] + (scene_eye[0] - a[0]) * normal[0])
                       + (scene_eye[2] - a[2]) * normal[2] >= 0.0f;
    }
}

static void turn_vehicle_part(float matrix[9], float *axis, float angle)
{
    double lane = 0;
    memcpy(&lane, &angle, sizeof angle);
    sub_14012BD30((intptr_t)matrix, axis, lane);
}

static void queue_vehicles(void)
{
    for (int i = 0; i < PHYSICS_VEHICLE_CAPACITY; i++) {
        uint64_t record = 0x15F2D9200ULL + 0x5168ULL * i;
        if (!physics_vehicles[i].active || !SR_GLOBAL(int, 0x18436052CULL + 308ULL * i) ||
            SR_GLOBAL(int, record + 8) == 3)
            continue;
        int type = SR_GLOBAL(int, record + 4);
        const float *position = vehicle_display(i);
        const float *basis = position + 3;
        float dx = position[0] - scene_eye[0], dy = position[1] - scene_eye[1], dz = position[2] - scene_eye[2];
        float distance2 = (dy * dy + dx * dx) + dz * dz;
        SceneEntry *entry = submit(vehicle_models[type], vehicle_color, 1, position, basis);
        entry->unknown_68[0] = SR_GLOBAL(int, record + 12) > 0 ? palette(SR_GLOBAL(int, record + 24)) : 0.40625f;
        if (type == 17 && SR_GLOBAL(int, record + 0x4EC4) > 0) {
            int body = SR_GLOBAL(int, record + 0x4EC8);
            submit(SR_GLOBAL(int, 0x183EBB3D4ULL), vehicle_color, 1,
                   physics_bodies[body].position, physics_bodies[body].rotation);
        }
        uint64_t definition = vehicle_definition(type);
        for (int j = 0; j < SR_GLOBAL(int, definition); j++) {
            const float *point = &SR_GLOBAL(float, definition + 0x24 + 80 * j);
            const float *wheel = position + 12 + 4 * j;
            float center[3], rotation[9];
            memcpy(rotation, basis, sizeof rotation);
            for (int k = 0; k < 3; k++)
                center[k] = (point[2] * basis[6 + k] + (wheel[2] + point[1]) * basis[3 + k])
                          + (point[0] * basis[k] + position[k]);
            turn_vehicle_part(rotation, rotation + 3, wheel[1]);
            turn_vehicle_part(rotation, rotation, wheel[0]);
            int wheel_model = SR_GLOBAL(int, record + 0x3950 + 172 * j);
            submit(wheel_models[wheel_model], wheel_color, distance2 < 16384.0f, center, rotation);
        }
        if (type == 12) {
            float center[3], rotation[9];
            memcpy(rotation, basis, sizeof rotation);
            for (int k = 0; k < 3; k++)
                center[k] = basis[3 + k] * 1.5f + position[k];
            turn_vehicle_part(rotation, rotation + 3, SR_GLOBAL(float, record + 0x3988));
            submit(SR_GLOBAL(int, 0x183EBC3DCULL), wheel_color, 1, center, rotation);
            turn_vehicle_part(rotation, rotation + 3, 0x1.921fb6p+1f);
            submit(SR_GLOBAL(int, 0x183EBC3DCULL), wheel_color, 1, center, rotation);
        }
        queue_vehicle_marks(type, record, position, basis);
    }
}

static uint32_t item_color(int type, int variant)
{
    if (type == 6)
        return resting_color;
    if ((unsigned)type <= 12)
        return SR_GLOBAL(uint32_t, 0x183EBF178ULL);
    if ((unsigned)type <= 45 && ((0x200800002000ULL >> type) & 1))
        return item_textures[type];
    if (type >= 19 && type <= 24)
        return panel_color + type - 19;
    switch (type) {
    case 14: return SR_GLOBAL(uint32_t, 0x183EBC404ULL);
    case 17: return SR_GLOBAL(uint32_t, 0x183EBF148ULL);
    case 25: case 33: case 37: case 38: case 43: case 44:
        return detail_color;
    case 26: return SR_GLOBAL(uint32_t, 0x183EBF110ULL);
    case 27: case 28: return panel_color;
    case 30: return SR_GLOBAL(uint32_t, 0x183EBF16CULL);
    case 29: case 34: case 39: case 40:
        if (SR_GLOBAL(int, 0x182A7D580ULL + 12ULL * variant))
            return SR_GLOBAL(uint32_t, 0x183EBF180ULL + 4ULL * variant);
        return type >= 39 ? SR_GLOBAL(uint32_t, 0x183EBF57CULL) : SR_GLOBAL(uint32_t, 0x183EBF168ULL);
    default:
        return SR_GLOBAL(uint32_t, 0x183EBF114ULL);
    }
}

static void queue_stack(const WorldItem *item, uint64_t record, const float *pose)
{
    int count = SR_GLOBAL(int, record + 0x2A4);
    uint64_t pattern = SR_GLOBAL(uint32_t, record + 0x2A8);
    float position[3], rotation[9];
    memcpy(rotation, pose + 3, sizeof rotation);
    for (int k = 0; k < 3; k++)
        position[k] = rotation[3 + k] * count * 0.0068359375f + pose[k];
    for (int i = 0; i <= count; i++) {
        int color = (pattern >> ((3u * i) & 63)) & 7;
        submit(item_models[18], SR_GLOBAL(uint32_t, 0x183EBF134ULL + 4 * color), 1, position, rotation);
        for (int k = 0; k < 3; k++)
            position[k] -= rotation[3 + k] * 0.013671875f;
        if (item->holder == -1)
            continue;
        float fan = item->slot == 0 ? -0.03125f : item->slot == 1 ? 0.03125f : 0.0f;
        float angle = (float)(fan * 1.570796326795);
        math_mat3_rotate_rows(rotation, rotation + 3, angle);
        if (i == SR_GLOBAL(int, record + 0x2A0) - 1) {
            math_mat3_rotate_rows(rotation, rotation + 3, angle);
            for (int k = 0; k < 3; k++)
                position[k] += rotation[k] * fan;
        }
    }
}

static void queue_items(void)
{
    for (int i = 0; i < WORLD_ITEM_CAPACITY; i++) {
        const WorldItem *item = &world_items[i];
        if (!item->active || (item->holder != -1 && item->slot >= 3))
            continue;
        if (item->parent != -1 && world_items[item->parent].holder != -1 && world_items[item->parent].slot >= 3)
            continue;
        const float *pose = &SR_GLOBAL(float, 0x184386D30ULL + 52ULL * i);
        uint64_t record = 0x182BBB180ULL + 0x1B80ULL * i;
        if (item->type == 18) {
            queue_stack(item, record, pose);
            continue;
        }
        int variant = SR_GLOBAL(int, record + 0x33C);
        SceneEntry *entry = submit(item_models[item->type], item_color(item->type, variant), 1, pose, pose + 3);
        if (item->type == 25 && SR_GLOBAL(int, record + 0x278) == 1)
            entry->unknown_68[0] = 0.21875f;
    }
}

static void queue_block_parts(uint64_t block)
{
    static const float up[3] = {0,1,0};
    for (int set = 0; set < SR_GLOBAL(int, block + 0x1E04); set++) {
        uint64_t instance = block + 0x1E08 + 28 * set;
        int type = SR_GLOBAL(int, instance);
        uint64_t definition = 0x1812C20CCULL + 0xED0ULL * type;
        uint32_t hidden = SR_GLOBAL(uint32_t, instance + 8);
        for (int i = 0; i < SR_GLOBAL(int, definition); i++) {
            if (hidden & (1u << (i & 31)))
                continue;
            uint64_t part = definition + 0x44 + 116 * i;
            int kind = SR_GLOBAL(int, part);
            uint32_t color = item_textures[kind];
            if (kind == 37 || kind == 38 || kind == 43 || kind == 44)
                color = detail_color;
            else if (kind == 39 || kind == 40)
                color = SR_GLOBAL(uint32_t, 0x183EBF57CULL);
            float position[3], rotation[9];
            memcpy(rotation, identity, sizeof rotation);
            float angle = (float)((double)(float)SR_GLOBAL(int, instance + 12) * 1.570796326795);
            math_mat3_rotate_rows(rotation, up, angle);
            transform_point(position, &SR_GLOBAL(float, part + 4), &SR_GLOBAL(float, instance + 16), rotation);
            memcpy(rotation, &SR_GLOBAL(float, part + 16), sizeof rotation);
            math_mat3_rotate_rows(rotation, up, angle);
            submit(item_models[kind], color, 1, position, rotation);
        }
    }
}

static void queue_block_signs(uint64_t block)
{
    for (int i = 0; i < SR_GLOBAL(int, block); i++) {
        uint64_t record = block + 4 + 60 * i;
        int type = SR_GLOBAL(int, record);
        int junction = SR_GLOBAL(int, record + 4);
        int side = SR_GLOBAL(int, record + 8);
        const float *pose = &SR_GLOBAL(float, record + 12);
        uint32_t color = panel_color;
        if (type == 1) {
            int state = SR_GLOBAL(int, 0x175FD14B4ULL + 136ULL * junction + 4 * side);
            color = SR_GLOBAL(uint32_t, 0x183EBF074ULL + ((state == 1 || state == 2) ? 4 * state : 0));
        }
        submit(SR_GLOBAL(int, 0x183EBC0C4ULL + 4 * type), color, 1, pose, pose + 3);
        if (type != 1)
            continue;
        const int *roads = &SR_GLOBAL(int, 0x175FD147CULL + 136ULL * junction);
        int road = roads[(side + 1) & 3];
        if (road == -1)
            road = roads[(side - 1) & 3];
        if (road == -1)
            road = 0;
        unsigned name = SR_GLOBAL(uint32_t, 0x175FF3488ULL + 0x630ULL * road);
        if (name > 16)
            name = 0;
        submit(SR_GLOBAL(int, 0x183EBC0D4ULL), SR_GLOBAL(uint32_t, 0x183EBF988ULL + 4 * name), 1, pose, pose + 3);
    }
}

/* 0x1400212E0. Material order is kept separately from the insertion order. */
void scene_build_world_queue(void)
{
    scene_queue_count = 0;
    scene_mark_count = 0;
    extern float cryptic[180];
    if(!cryptic[0]) queue_people();
    else {
        int i=255;
        while(i>0 && world_humans[i].active) --i;
        int *style=&SR_GLOBAL(int,0x1832A5288ULL+0x6ff8ULL*i);
        int old[11], outfit[]={1,3,0,6,6,5,1,(int)cryptic[4],(int)cryptic[5],0,0};
        memcpy(old,style,sizeof old);memcpy(style,outfit,sizeof old);
        float *pose=&SR_GLOBAL(float,0x18430A54CULL+1376ULL*i);
        memcpy(pose,cryptic+1,12);
        for(int j=0;j<16;j++)memcpy(pose+3+21*j,cryptic+30+9*j,36);
        int model=body_models[i];
        sub_140022DF0(i,model);
        memcpy(style,old,sizeof old);
        SceneEntry *body=submit(model,SR_GLOBAL(uint32_t,0x183EBF174ULL),1,(float[3]){0},identity);
        body->model_copy=SR_GLOBAL(int32_t,0x16AD0BE5CULL+MODEL_MESH_STRIDE*model);
        body->unknown_68[0]=palette(0);body->unknown_68[1]=palette(outfit[7]);body->unknown_68[2]=palette(outfit[8]-1);
        float head[3],*r=pose+66;
        for(int k=0;k<3;k++)head[k]=r[3+k]*.125f+SR_GLOBAL(float,0x18329E9F4ULL+0x6ff8ULL*i+4*k);
        for(int j=0;j<2;j++){
            SceneEntry *part=submit(j?hair_models[22]:head_models[19],SR_GLOBAL(uint32_t,0x183EBF17CULL),1,head,r);
            part->unknown_68[0]=palette(0);part->unknown_68[1]=palette(outfit[5]);part->unknown_68[2]=palette(outfit[3]);
        }
    }
    queue_parked_vehicles();
    queue_vehicles();
    for (int i = 0; i < world_bullet_count; i++) {
        const Bullet *piece = &world_bullets[i];
        submit(SR_GLOBAL(int, 0x183EBBFC4ULL + 4 * piece->type), resting_color, 0,
               piece->previous_position, &SR_GLOBAL(float, 0x1A8A879F8ULL + 92ULL * i));
    }
    queue_items();
    for (int i = 0; i < SR_GLOBAL(int, 0x150F55020ULL); i++) {
        int region = SR_GLOBAL(int, 0x150F55024ULL + 4 * i);
        for (int corner = 0; corner < 4; corner++) {
            int slot = SR_GLOBAL(int, 0x154167248ULL + 27720ULL * region + 4 * corner);
            if (slot < 0)
                continue;
            uint64_t block = 0x151E46234ULL + 35876ULL * slot;
            queue_block_parts(block);
            queue_block_signs(block);
        }
    }
    for (int i = 0; i < scene_queue_count; i++)
        renderer_sort_keys[i] = scene_queue[i].textures[0];
    renderer_sort_count = scene_queue_count;
    renderer_sort();
    for (int i = 0; i < scene_queue_count; i++)
        scene_order[i] = renderer_sort_order[i];
}
