#include <stdlib.h>
#include <string.h>
#include "arith.h"
#include "camera.h"
#include "gl.h"
#include "math3d.h"
#include "renderer.h"
#include "texture_solid.h"
#include "render_scene_hud.h"
#include "frame.h"
#include "crt.h"
#include "text.h"

extern __m128d sub_1401F8A50(double angle, long long unused, double unused_2);

typedef struct SpeechMessage {
    int32_t type, reserved, ticks, active, speaker, mode;
    char text[128];
} SpeechMessage;
_Static_assert(sizeof(SpeechMessage) == 152, "speech message stride");

#define speech_messages (&SR_GLOBAL(SpeechMessage, 0x192E8F660ULL))
#define speech_head SR_GLOBAL(int32_t, 0x192E98E60ULL)
#define speech_eye (&SR_GLOBAL(float, 0x183F7C544ULL))
#define speech_basis (&SR_GLOBAL(float, 0x183F7C550ULL))
#define speech_zoom SR_GLOBAL(float, 0x183F7C574ULL)
#define team_marker (&SR_GLOBAL(float, 0x183F7A570ULL))
#define team_marker_texture SR_GLOBAL(int32_t, 0x183EBF984ULL)
#define human_line_count(i) SR_GLOBAL(int32_t, 0x1832A5054ULL + 0x6FF8ULL * (i))
#define object_line_count(i) SR_GLOBAL(int32_t, 0x182BBB41CULL + 0x1B80ULL * (i))

typedef struct ProjectedLabel {
    float x, y, depth;
} ProjectedLabel;

static float label_dot(const float delta[3], const float axis[3])
{
    return (delta[1] * axis[1] + delta[0] * axis[0]) + delta[2] * axis[2];
}

static ProjectedLabel project_label(const float delta[3], float width, int allow_behind)
{
    float x = label_dot(delta, speech_basis);
    float y = label_dot(delta, speech_basis + 3);
    float depth = -label_dot(delta, speech_basis + 6);
    float angle = crt_atan2f(y, x);
    float offset = (float)(sqrt_double((double)(y * y + x * x)) * 512.0);
    if (depth > 1.0f)
        offset /= depth * speech_zoom;
    else if (allow_behind && depth < -1.0f)
        offset *= -1.0f / (depth * speech_zoom);
    double radial = min_float(512.0f - width * 0.5f, offset);
    __m128d pair = sub_1401F8A50(angle, 0, 0);
    float screen_x = (float)(_mm_cvtsd_f64(_mm_unpackhi_pd(pair, pair)) * radial + 512.0);
    float screen_y = (float)(288.0 - _mm_cvtsd_f64(pair) * radial);
    return (ProjectedLabel){screen_x, min_float(max_float(screen_y, 24.0f), 552.0f), depth};
}

static void draw_team_marker(void)
{
    if (game_type != 5 || local_player == -1)
        return;
    int team = SR_GLOBAL(int32_t, 0x151620CE4ULL + 14388ULL * local_player);
    if ((uint32_t)team - 1u > 1 || team_marker[0] == 0.0f)
        return;
    glDisable(GL_DEPTH_TEST);
    float delta[3];
    for (int i = 0; i < 3; i++)
        delta[i] = team_marker[i] - speech_eye[i];
    float distance = sqrt_float(label_dot(delta, delta));
    float size = 192.0f / ((distance * 0.0625f) * speech_zoom) + 4.0f;
    size = max_float(min_float(size, 192.0f), 8.0f);
    ProjectedLabel marker = project_label(delta, size, 0);
    glBindTexture(GL_TEXTURE_2D, texture_records[team_marker_texture].gl_name);
    renderer_draw_textured_rect(marker.x, marker.y, size, size, 133,
                                team == 1, team == 2, 0.0f, 0.75f);
}

static void draw_speech_message(const SpeechMessage *message)
{
    int speaker = message->speaker;
    if (message->ticks <= 0 || message->active <= 0 || speaker == -1 ||
        (uint32_t)message->type - 1u > 1)
        return;
    int object = message->type == 2;
    const float *position = object ? &SR_GLOBAL(float, 0x184386D30ULL + 52ULL * speaker)
                                   : &SR_GLOBAL(float, 0x18430A648ULL + 1376ULL * speaker);
    int *lines = object ? &object_line_count(speaker) : &human_line_count(speaker);
    float delta[3];
    for (int i = 0; i < 3; i++)
        delta[i] = (speech_basis[3 + i] * 0.5f + position[i]) - speech_eye[i];
    float size = 256.0f / sqrt_float(label_dot(delta, delta));
    if (message->mode == 2)
        size += size;
    if (message->mode == 0)
        size *= 0.25f;
    if (object)
        size *= 0.125f;
    size = min_float(size, 32.0f);
    if (size <= 4.0f)
        return;
    float alpha = message->ticks * 0.005f;
    if (size < 8.0f)
        alpha *= (size - 4.0f) * 0.25f;
    float width = text_width(renderer_current_font, message->text, size);
    ProjectedLabel label = project_label(delta, width, 1);
    label.y -= *lines * size;
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    float shade = label.depth > -0.125f ? 1.0f : 0.75f;
    renderer_draw_textured_rect(label.x, label.y, width + 4.0f, size * 0.875f, 5,
                                shade, shade, shade, alpha * 0.75f);
    float base = object ? 0.5f : 0.0f;
    text_draw(message->text, label.x, label.y, size, TEXT_CENTER_X | TEXT_CENTER_Y | TEXT_UNFORMATTED,
              base + (message->mode == 2 ? 0.5f : 0.0f), base,
              base + (message->mode == 0 ? 0.5f : 0.0f), alpha, NULL);
    ++*lines;
}

/* 0x140092370 */
unsigned render_scene_speech_labels(void)
{
    draw_team_marker();
    renderer_current_font = 2;
    for (int i = 0; i < 256; i++)
        human_line_count(i) = 0;
    for (int i = 0; i < 1024; i++)
        object_line_count(i) = 0;
    for (int i = speech_head; i != (uint8_t)(speech_head + 1); i = (uint8_t)(i - 1))
        draw_speech_message(&speech_messages[i]);
    return (unsigned)speech_head + 1;
}

enum { VOICE_SLOTS = 8, VOICE_BLOCKS = 64, VOICE_SAMPLES = 960 };

typedef struct VoiceIndicatorChannel {
    int32_t active;
    uint8_t unknown_04[12];
    int32_t human;
    uint8_t unknown_14[0x24];
    int16_t decoded[VOICE_BLOCKS * VOICE_SAMPLES];
    uint8_t unknown_1e038[4];
    int32_t next_decode_block;
    uint8_t unknown_1e040[0x5E244 - 0x1E040];
} VoiceIndicatorChannel;

_Static_assert(sizeof(VoiceIndicatorChannel) == 0x5E244, "voice slot size");
_Static_assert(offsetof(VoiceIndicatorChannel, decoded) == 0x38, "PCM offset");
_Static_assert(offsetof(VoiceIndicatorChannel, next_decode_block) == 0x1e03c, "cursor offset");

#define voice_channels (&SR_GLOBAL(VoiceIndicatorChannel, 0x189C1DC80ULL))
#define voice_icon_texture SR_GLOBAL(int32_t, 0x183EBF120ULL)

static float indicator_level(const VoiceIndicatorChannel *channel)
{
    int32_t current = subtract_int(channel->next_decode_block, 1);
    if (current == -1)
        current = VOICE_BLOCKS - 1;
    int32_t start = multiply_int(current, VOICE_SAMPLES);
    int32_t end = add_int(start, VOICE_SAMPLES);
    float level = 0;
    if (start < end) {
        const int16_t *samples = channel->decoded + start;
        for (int i = 0; i < VOICE_SAMPLES; i += 4) {
            float left = (float)abs(samples[i]) * 0x1p-10f;
            float left_next = (float)abs(samples[i + 1]) * 0x1p-10f;
            float right = (float)abs(samples[i + 2]) * 0x1p-10f;
            float right_next = (float)abs(samples[i + 3]) * 0x1p-10f;
            level += (right_next + right) + (left + left_next);
        }
    }
    return max_float(level * 0x1.111112p-10f, 0.25f);
}

/* Place a screen-facing square above the speaking human using the main camera axes. */
static void place_voice_indicator(const float position[3])
{
    const float *orientation = &SR_GLOBAL(float, 0x183F7C550ULL);
    const float rotation[16] = {
        orientation[0], orientation[1], orientation[2], 0,
        orientation[3], orientation[4], orientation[5], 0,
        orientation[6], orientation[7], orientation[8], 0,
        0,0,0,1
    };
    const float placed[16] = {
        1,0,0,0, 0,1,0,0, 0,0,1,0, position[0],position[1] + 1.125f,position[2],1
    };
    float *model = renderer_camera->model;
    for (int row = 0; row < 4; row++) {
        const float *r = rotation + row * 4;
        for (int col = 0; col < 4; col++) {
            model[row * 4 + col] = (r[3] * placed[12 + col] + r[2] * placed[8 + col])
                                  + (r[0] * placed[col] + r[1] * placed[4 + col]);
        }
    }
    math_mat4_multiply(renderer_camera->model_view, model, renderer_camera->view);
    math_mat4_multiply(renderer_camera->model_view_projection,
                       renderer_camera->model_view, renderer_camera->projection);
}

void render_scene_voice_indicators(void)
{
    for (int slot = 0; slot < VOICE_SLOTS; slot++) {
        const VoiceIndicatorChannel *channel = &voice_channels[slot];
        if (!channel->active || channel->human == -1)
            continue;
        float level = indicator_level(channel);
        const float *position = &SR_GLOBAL(float, 0x18430A54CULL + 0x560LL * channel->human);
        place_voice_indicator(position);
        glBindTexture(GL_TEXTURE_2D, texture_records[voice_icon_texture].gl_name);
        renderer_draw_textured_rect(0, 0, 0.1640625f, 0.1640625f,
                                    RENDERER_ANCHOR_CENTER_X | RENDERER_ANCHOR_CENTER_Y
                                    | RENDERER_RECT_FLIP_V,
                                    1, 1, 1, level * 0.75f);
        camera_reset_model();
    }
}
