#include <string.h>
#include "arith.h"
#include "frame.h"
#include "math3d.h"
#include "render_scene_motion.h"

extern int64_t sub_140198F9B(void); /* SDL_GetTicks */

enum {
    SNAPSHOT_COUNT = 64,
    SNAPSHOT_BYTES = 0x89880,
    HUMAN_COUNT = 256,
    VEHICLE_COUNT = 512,
    OBJECT_COUNT = 1024,
    HUMAN_POSE_FLOATS = 344,
    VEHICLE_POSE_FLOATS = 77,
    OBJECT_POSE_FLOATS = 13,
    HUMAN_BONE_FLOATS = 21,
    HUMAN_BONES = 16,
};

#define timeline_previous_clock SR_GLOBAL(uint32_t, 0x1A4D3BD20ULL)
#define timeline_display_time SR_GLOBAL(int32_t, 0x1A4D3BD24ULL)
#define timeline_delay_ticks SR_GLOBAL(float, 0x1A4D3BD28ULL)
#define timeline_interpolation_enabled SR_GLOBAL(int32_t, 0x151E46204ULL)
#define timeline_scene_disabled SR_GLOBAL(int32_t, 0x16B165F68ULL)

typedef struct SnapshotBlend {
    uint32_t first, second;
    float fraction;
} SnapshotBlend;

typedef struct RestJoint {
    int32_t parent;
    float child_pivot[3];
    float parent_pivot[3];
    uint8_t unknown_1c[72];
} RestJoint;

_Static_assert(sizeof(RestJoint) == 100, "rest joint stride");

static SnapshotBlend advance_snapshot_clock(void)
{
    int32_t step = frame_slow_pacing ? 100 : 16;
    int32_t elapsed = (int32_t)((uint32_t)sub_140198F9B() - timeline_previous_clock);
    timeline_previous_clock = (uint32_t)sub_140198F9B();

    if (elapsed < 0)
        elapsed = 0;
    if (elapsed > 4 * step)
        elapsed = 4 * step;

    int32_t tick = game_tick;
    int32_t target = multiply_int(tick, step);
    int32_t display = add_int(timeline_display_time, elapsed);
    float step_ms = (float)step;
    float target_ms = (float)target;
    if ((float)display > target_ms - step_ms * 0.125f)
        display = subtract_int(display, step >> 3);
    if (!((float)display >= target_ms - (timeline_delay_ticks + 0.125f) * step_ms))
        display = add_int(display, step >> 4);
    if (display > target)
        display = target;
    if (display < multiply_int(subtract_int(tick, 20), step))
        display = truncate_float(target_ms - step_ms * 20.0f);
    if (replay_active && display < multiply_int(subtract_int(tick, 1), step))
        display = truncate_float(target_ms - step_ms);
    timeline_display_time = display;

    int32_t older_tick = display / step;
    if (older_tick > tick)
        older_tick = tick;
    float fraction = (float)subtract_int(display, multiply_int(step, older_tick)) / step_ms;
    fraction = min_float(max_float(fraction, 0), 1);
    uint32_t first = (uint32_t)older_tick & (SNAPSHOT_COUNT - 1);
    uint32_t second = ((uint32_t)older_tick + 1) & (SNAPSHOT_COUNT - 1);
    if (!timeline_interpolation_enabled || timeline_scene_disabled) {
        first = second = (uint32_t)tick & (SNAPSHOT_COUNT - 1);
        fraction = 1;
    }
    return (SnapshotBlend){first, second, fraction};
}

static float blend_channel(float from, float to, float fraction)
{
    return (to - from) * fraction + from;
}

static float blend_angle(float from, float to, float fraction)
{
    const double half_turn = 0x1.921fb54442eeap+1;
    const double full_turn = 0x1.921fb54442eeap+2;
    float start = from;
    if ((double)(from - to) >= half_turn)
        to = (float)((double)to + full_turn);
    if ((double)(to - from) >= half_turn)
        from = (float)((double)from + full_turn);
    return (to - from) * fraction + start;
}

static void update_human_bones(float *pose, const float *from, const float *to, float fraction)
{
    const RestJoint *rest = &SR_GLOBAL(RestJoint, 0x18399DF44ULL);
    const int root_rotation = 11;
    const int root_position = 8;
    math_mat3_nlerp(pose + root_rotation, from + root_rotation, to + root_rotation, fraction);
    for (int i = 1; i < HUMAN_BONES; i++) {
        int local_rotation = root_rotation + i * HUMAN_BONE_FLOATS + 9;
        math_mat3_nlerp(pose + local_rotation, from + local_rotation, to + local_rotation, fraction);
    }

    for (int i = 1; i < HUMAN_BONES; i++) {
        const RestJoint *joint = &rest[i - 1];
        float *position = pose + root_position + i * HUMAN_BONE_FLOATS;
        float *rotation = pose + root_rotation + i * HUMAN_BONE_FLOATS;
        const float *parent_position = pose + root_position + joint->parent * HUMAN_BONE_FLOATS;
        const float *parent_rotation = pose + root_rotation + joint->parent * HUMAN_BONE_FLOATS;
        for (int k = 0; k < 3; k++) {
            float p = joint->parent_pivot[0] * parent_rotation[k] + parent_position[k];
            p = joint->parent_pivot[1] * parent_rotation[k + 3] + p;
            position[k] = joint->parent_pivot[2] * parent_rotation[k + 6] + p;
        }
        math_mat3_multiply(rotation, rotation + 9, parent_rotation);
        float pivot_offset[3];
        for (int k = 0; k < 3; k++)
            pivot_offset[k] = joint->child_pivot[k] - joint->parent_pivot[k];
        for (int k = 0; k < 3; k++) {
            float p = pivot_offset[0] * rotation[k] + position[k];
            p = pivot_offset[1] * rotation[k + 3] + p;
            position[k] = pivot_offset[2] * rotation[k + 6] + p;
        }
    }
}

static void interpolate_humans(SnapshotBlend blend)
{
    for (int i = 0; i < HUMAN_COUNT; i++) {
        if (!SR_GLOBAL(int32_t, 0x18329E308ULL + 0x6FF8ULL * i))
            continue;
        float *pose = &SR_GLOBAL(float, 0x18430A52CULL) + HUMAN_POSE_FLOATS * i;
        const float *from = &SR_GLOBAL(float, 0x1A4D3BD38ULL + SNAPSHOT_BYTES * blend.first)
                            + HUMAN_POSE_FLOATS * i;
        const float *to = &SR_GLOBAL(float, 0x1A4D3BD38ULL + SNAPSHOT_BYTES * blend.second)
                          + HUMAN_POSE_FLOATS * i;
        pose[1] = blend_angle(from[1], to[1], blend.fraction);
        pose[3] = blend_angle(from[3], to[3], blend.fraction);
        for (int k = 5; k <= 10; k++)
            pose[k] = blend_channel(from[k], to[k], blend.fraction);
        update_human_bones(pose, from, to, blend.fraction);
    }
}

static void interpolate_vehicles(SnapshotBlend blend)
{
    for (int i = 0; i < VEHICLE_COUNT; i++) {
        if (!SR_GLOBAL(int32_t, 0x15F2D9200ULL + 0x5168ULL * i))
            continue;
        float *pose = &SR_GLOBAL(float, 0x18436052CULL) + VEHICLE_POSE_FLOATS * i;
        const float *from = &SR_GLOBAL(float, 0x1A4D91D38ULL + SNAPSHOT_BYTES * blend.first)
                            + VEHICLE_POSE_FLOATS * i;
        const float *to = &SR_GLOBAL(float, 0x1A4D91D38ULL + SNAPSHOT_BYTES * blend.second)
                          + VEHICLE_POSE_FLOATS * i;
        memcpy(pose, from, sizeof *pose);
        math_vec3_lerp(pose + 1, from + 1, to + 1, blend.fraction);
        math_mat3_nlerp(pose + 4, from + 4, to + 4, blend.fraction);
        for (int wheel = 0; wheel < 4; wheel++) {
            int offset = 13 + 4 * wheel;
            /* The destination snapshot stores a rotation delta for the first wheel channel. */
            pose[offset] = blend.fraction * to[offset + 3] + from[offset];
            pose[offset + 1] = blend_channel(from[offset + 1], to[offset + 1], blend.fraction);
            pose[offset + 2] = blend_channel(from[offset + 2], to[offset + 2], blend.fraction);
        }
    }
}

static void interpolate_objects(SnapshotBlend blend)
{
    for (int i = 0; i < OBJECT_COUNT; i++) {
        if (!SR_GLOBAL(int32_t, 0x182BBB180ULL + 0x1B80ULL * i))
            continue;
        float *pose = &SR_GLOBAL(float, 0x184386D30ULL) + OBJECT_POSE_FLOATS * i;
        const float *from = &SR_GLOBAL(float, 0x1A4DB853CULL + SNAPSHOT_BYTES * blend.first)
                            + OBJECT_POSE_FLOATS * i;
        const float *to = &SR_GLOBAL(float, 0x1A4DB853CULL + SNAPSHOT_BYTES * blend.second)
                          + OBJECT_POSE_FLOATS * i;
        math_vec3_lerp(pose, from, to, blend.fraction);
        math_mat3_nlerp(pose + 3, from + 3, to + 3, blend.fraction);
    }
}

float *render_scene_interpolate(void)
{
    SnapshotBlend blend = advance_snapshot_clock();
    interpolate_humans(blend);
    interpolate_vehicles(blend);
    interpolate_objects(blend);

    const float *from = &SR_GLOBAL(float, 0x1A4DC553CULL + SNAPSHOT_BYTES * blend.first);
    const float *to = &SR_GLOBAL(float, 0x1A4DC553CULL + SNAPSHOT_BYTES * blend.second);
    float *position = &SR_GLOBAL(float, 0x183F7C58CULL);
    float *rotation = &SR_GLOBAL(float, 0x183F7C5A4ULL);
    math_vec3_lerp(position, from, to, blend.fraction);
    math_mat3_nlerp(rotation, from + 6, to + 6, blend.fraction);
    return rotation;
}

typedef struct FollowView {
    int32_t human;
    float position[3], velocity[3], orientation[9], angular_velocity[3];
} FollowView;

#define follow_view (&SR_GLOBAL(FollowView, 0x183F7C588ULL))

static float follow_heading(float input, float reference, float heading)
{
    const double pi = 3.14159265359;
    if ((double)(heading - reference) >= pi)
        reference = (float)(reference + 2 * pi);
    if ((double)(reference - heading) >= pi)
        heading = (float)(heading + 2 * pi);
    float angle = input - (reference - heading);
    if (angle < -pi)
        return (float)(angle + 2 * pi);
    if (angle > pi)
        return (float)(angle - 2 * pi);
    return angle;
}

static float magnitude_squared(const float v[3])
{
    return (v[1] * v[1] + v[0] * v[0]) + v[2] * v[2];
}

static void rotate_follow_view(float rotation[9], const float delta[3], float angle, double limit)
{
    if (angle > 0x1p-16f) {
        float inverse = 1.0f / angle;
        float axis[] = {delta[0] * inverse, delta[1] * inverse, delta[2] * inverse};
        if ((double)angle > limit)
            angle = (float)limit;
        math_mat3_rotate_rows(rotation, axis, angle);
    }
}

/* 0x14002FA00 */
void render_scene_follow_view(void)
{
    static const float identity[9] = {1,0,0, 0,1,0, 0,0,1};
    FollowView *view = follow_view;
    if (local_player == -1) {
        view->human = -1;
        return;
    }
    uint64_t player_offset = 0x3834ULL * local_player;
    int human = SR_GLOBAL(int32_t, 0x151620CFCULL + player_offset);
    if (human == -1) {
        view->human = -1;
        return;
    }
    const float *input = &SR_GLOBAL(float, 0x151620D10ULL + player_offset);
    const float *pose = &SR_GLOBAL(float, 0x18430A52CULL + 1376ULL * human);
    const float *head = pose + 71;
    const int seated = SR_GLOBAL(int32_t, 0x18329E330ULL + 0x6FF8ULL * human) != -1;
    if (view->human != human) {
        memset(view->velocity, 0, sizeof view->velocity);
        memset(view->angular_velocity, 0, sizeof view->angular_velocity);
        memcpy(view->position, head, sizeof view->position);
        memcpy(view->orientation, head + 3, sizeof view->orientation);
    }
    float target[9];
    memcpy(target, head + 3, sizeof target);
    if (sqrt_float(magnitude_squared(view->orientation)) < 0.5f) {
        memcpy(target, identity, sizeof target);
        memcpy(view->orientation, identity, sizeof view->orientation);
    }
    float yaw = follow_heading(input[0], pose[3], input[4]);
    if (seated) {
        for (int i = 0; i < 2; i++) {
            math_mat3_rotate_rows(target, target + 3, (input[0] - pose[5]) * 0.5f);
            math_mat3_rotate_rows(target, target, (input[1] - pose[6]) * 0.5f);
        }
    } else {
        math_mat3_rotate_rows(target, target + 3, yaw - pose[5]);
    }
    math_vec3_lerp(view->position, view->position, head, 0.5f);
    float correction[3];
    math_mat3_relative_rotation_vector(correction, view->orientation, target);
    for (int i = 0; i < 3; i++) {
        correction[i] = correction[i] * 0.125f + view->angular_velocity[i];
        view->angular_velocity[i] = correction[i] * 0.5f;
    }
    float angle = sqrt_float(magnitude_squared(correction) * 0.25f);
    rotate_follow_view(view->orientation, view->angular_velocity, angle, angle);
    if (!seated && pose[7] > 0.0f) {
        float up = view->orientation[4];
        float influence = up > 0.0f ? (up * up) * up * pose[7] : 0.0f;
        memcpy(target, identity, sizeof target);
        math_mat3_rotate_rows(target, target + 3, input[2] * 0.5f + (yaw + pose[1]));
        math_mat3_rotate_rows(target, target, input[3] * 0.75f + input[1] * 0.5f);
        math_mat3_rotate_rows(target, target + 3, input[2] * 0.5f);
        math_mat3_rotate_rows(target, target, input[3] * 0.25f + input[1] * 0.5f);
        math_mat3_relative_rotation_vector(correction, view->orientation, target);
        for (int i = 0; i < 3; i++)
            correction[i] *= influence * 0.5f;
        rotate_follow_view(view->orientation, correction, sqrt_float(magnitude_squared(correction)),
                           influence * 0.39269908169875);
    }
    view->human = human;
}
