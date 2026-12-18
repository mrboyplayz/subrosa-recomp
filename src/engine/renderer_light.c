/* Directional sky color and the ambient and diffuse light bake. */
#include <math.h>

#include "arith.h"
#include "memory.h"
#include "renderer_light.h"

extern const float light_red __asm__("dword_1402B23D0");
extern const float light_green __asm__("dword_1402B23D4");
extern const float light_blue __asm__("dword_1402B23D8");
extern const float bake_axes[3][4] __asm__("dword_1402F6178");

#define light_direction (&SR_GLOBAL(float, 0x18417DE78ULL))
#define light_ambient (&SR_GLOBAL(float, 0x184178D40ULL))
#define light_diffuse (&SR_GLOBAL(float, 0x184178D50ULL))

static float radial_distance(float y)
{
    float square = y * y;
    float remaining = 246016.0f - square * 246016.0f;
    return sqrt_float(262144.0f - remaining) - y * 496.0f;
}

/* 0x1400A5890. Integrate the direction through the two sky radii. */
void renderer_compute_light_color(float out[3])
{
    const float colors[] = {light_red, light_green, light_blue};
    float x = light_direction[0], y = light_direction[1], z = light_direction[2];
    float distance = radial_distance(y);
    float scaled_x = x * distance, scaled_y = y * distance, scaled_z = z * distance;
    float shifted_x = scaled_x * 0.375f;
    float shifted_y = scaled_y * 0.375f + 496.0f;
    float shifted_z = scaled_z * 0.375f;
    float length = sqrt_float((scaled_y * scaled_y + scaled_x * scaled_x) + scaled_z * scaled_z);
    float projection = (shifted_x * x + shifted_y * y) + shifted_z * z;
    float discriminant = shifted_y * shifted_y
                         + (scaled_x * scaled_x + scaled_z * scaled_z) * 0.140625f;
    float side_distance = (sqrt_float(262144.0f - (discriminant - projection * projection))
                           - projection) * 0.0390625f;
    float falloff[3];
    for (int channel = 0; channel < 3; channel++)
        falloff[channel] = expf(-(colors[channel] * side_distance));

    float normal_x = 0.0f, normal_y = 0.0f, normal_z = 0.0f;
    if (!is_zero_or_nan_quiet(length)) {
        float inverse = 1.0f / length;
        normal_x = scaled_x * inverse;
        normal_y = inverse * scaled_y;
        normal_z = scaled_z * inverse;
    }

    float dot = (x * normal_x + y * normal_y) + z * normal_z;
    float near_scale = length * 0.0390625f;
    float far_scale = length * 0.0146484375f;
    float facing = dot * dot + 1.0f;
    for (int channel = 0; channel < 3; channel++) {
        float color = colors[channel];
        float intensity = expf(-(color * far_scale)) * ((near_scale * falloff[channel] * facing) * color);
        out[channel] = intensity > 1.0f ? 1.0f : intensity;
    }
}

static float axis_path(const float axis[4])
{
    float distance = radial_distance(axis[1]);
    float y_squared = ((distance * distance) * axis[1]) * axis[1];
    float z = distance * axis[2];
    float yz_squared = (y_squared + z * z) * 0.09765625f;
    float x_squared = ((distance * 0.09765625f) * distance) * (axis[0] * axis[0]);
    return sqrt_float(yz_squared + x_squared) * 0.029296875f;
}

// The two opposite horizontal axes use different evaluation orders.
static float opposite_x_path(const float axis[4])
{
    float x = -axis[0], y = -axis[1], z = -axis[2];
    float distance = radial_distance(y);
    float weighted = distance * 0.09765625f;
    float squared = weighted * distance;
    float y_squared = (weighted * y) * (distance * y);
    return sqrt_float((y_squared + squared * (x * x)) + squared * (z * z)) * 0.029296875f;
}

static float opposite_z_path(const float axis[4])
{
    float x = -axis[0], y = -axis[1], z = -axis[2];
    float distance = radial_distance(y);
    float squared = (distance * 0.09765625f) * distance;
    float y_squared = ((y * y) * 0.09765625f) * (distance * distance);
    return sqrt_float((squared * (x * x) + y_squared) + squared * (z * z)) * 0.029296875f;
}

/* 0x1400A5D30. Bake ambient light from five axes and diffuse light from the sun direction. */
void renderer_compute_light_levels(void)
{
    const float colors[] = {light_red, light_green, light_blue};
    float distance = radial_distance(light_direction[1]);
    float x = light_direction[0] * distance;
    float y = light_direction[1] * distance;
    float z = light_direction[2] * distance;
    float sun_path = sqrt_float((y * y + x * x) + z * z) * 0.029296875f;

    float up = axis_path(bake_axes[1]);
    float positive_x = axis_path(bake_axes[0]), negative_x = opposite_x_path(bake_axes[0]);
    float positive_z = axis_path(bake_axes[2]), negative_z = opposite_z_path(bake_axes[2]);
    float missing = 1.0f - light_direction[1];
    float missing_squared = missing * missing;
    float occlusion = 1.0f - missing_squared * missing_squared;
    for (int channel = 0; channel < 3; channel++) {
        float color = colors[channel];
        float x_light = expf(-(positive_x * color)) + expf(-(negative_x * color));
        float z_light = expf(-(positive_z * color)) + expf(-(negative_z * color));
        float ambient = (x_light + z_light) * 0.5f + expf(-(color * up)) * 0.75f;
        light_ambient[channel] = ambient * occlusion * 0.75f;
    }
    for (int channel = 0; channel < 3; channel++)
        light_diffuse[channel] = expf(-(colors[channel] * sun_path)) * 1.125f;
}
