// NC_WRAPPERS: 140092D70
#include <windows.h>
#include "camera.h"
#include "nc.h"
#include "render_scene_hud.h"
#include "renderer.h"
#include "texture_solid.h"

#ifdef NC_NATIVE
#define draw_indicators ((void (*)(void))NC_ADDR(0x140092D70))
#elif defined(NC_CLIENT_WRAPPERS)
long long sub_140092D70(void);
#define draw_indicators sub_140092D70
#else
#define draw_indicators render_scene_voice_indicators
#endif

static void bind_texture(unsigned target, unsigned texture)
{
    nc_line("texture %x %u", target, texture);
}
static void draw_rect(float x, float y, float width, float height, int flags,
                      float r, float g, float b, float alpha)
{
    float rect[] = {x,y,width,height,r,g,b,alpha};
    nc_line("rect %u", (unsigned)(uint8_t)flags);
    nc_floats("geometry and rgba", rect, 8);
    nc_floats("model", renderer_camera->model, 16);
    nc_floats("model view", renderer_camera->model_view, 16);
    nc_floats("model view projection", renderer_camera->model_view_projection, 16);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    SR_GLOBAL(void *, 0x140404050ULL) = bind_texture;
    nc_redirect(0x14006cff0, draw_rect);
#ifndef NC_NATIVE
    DWORD protection;
    VirtualProtect((void *)renderer_draw_textured_rect, 16, PAGE_EXECUTE_READWRITE, &protection);
    nc_redirect((uintptr_t)renderer_draw_textured_rect, draw_rect);
    VirtualProtect((void *)renderer_draw_textured_rect, 16, protection, &protection);
#endif

    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n + 1);
        SR_GLOBAL(int32_t, 0x183EBF120ULL) = n & 3;
        texture_records[n & 3].gl_name = nc_rand_below(2048) + 1;
        float *orientation = &SR_GLOBAL(float, 0x183F7C550ULL);
        for (int i = 0; i < 9; i++)
            orientation[i] = nc_float_plain(-4, 4);
        float *camera = (float *)renderer_camera;
        for (int i = 0; i < sizeof(RendererCamera) / sizeof(float); i++)
            camera[i] = nc_float_plain(-4, 4);

        for (int slot = 0; slot < 8; slot++) {
            uint64_t base = 0x189C1DC80ULL + 0x5E244ULL * slot;
            SR_GLOBAL(int32_t, base) = (n + slot) % 5 != 0;
            SR_GLOBAL(int32_t, base + 0x10) = (n + slot) % 7 != 0 ? slot : -1;
            int cursor = (n + slot * 7) & 63;
            SR_GLOBAL(int32_t, base + 0x1E03C) = cursor;
            int16_t *samples = &SR_GLOBAL(int16_t, base + 0x38 + 1920ULL * ((cursor + 63) & 63));
            for (int i = 0; i < 960; i++) {
                int range = n % 6 ? 65536 : 32;
                samples[i] = (int)nc_rand_below(range) - range / 2;
            }
            if (n % 6)
                samples[0] = INT16_MIN;
            float *position = &SR_GLOBAL(float, 0x18430A54CULL + 0x560ULL * slot);
            for (int i = 0; i < 3; i++)
                position[i] = nc_float_plain(-128, 128);
        }
        nc_line("case %d", n);
        draw_indicators();
        nc_floats("final camera", (float *)renderer_camera, 96);
    }
    return 0;
}
