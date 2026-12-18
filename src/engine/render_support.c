#include "render_support.h"
#include "renderer.h"
#include "math3d.h"
#include "gl.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

extern char slot_glGetString[] __asm__("glGetString");
typedef const char *(*QueryString)(unsigned);
extern const char *SDL_GetPlatform(void);
extern int SDL_GetSystemRAM(void);
extern int SDL_HasSSE2(void);
extern int SDL_SetClipboardText(const char *);

/* 0x1400A63E0 */
int render_copy_diagnostics(void)
{
    char *report = &SR_GLOBAL(char, 0x154151240ULL);
    report[0] = 0;
    strcpy(report, SDL_GetPlatform());
    strcat(report, " 64-bit\n\n");
    QueryString query = *(QueryString *)(void *)slot_glGetString;
    const char *vendor = query(0x1f00);
    const char *renderer = query(0x1f01);
    const char *version = query(0x1f02);
    sprintf(report + strlen(report), "GL_VENDOR: %s\nGL_RENDERER: %s\nGL_VERSION: %s\n\n",
            vendor, renderer, version);
    sprintf(report + strlen(report), "RAM: %d MB\n", SDL_GetSystemRAM());
    if (SDL_HasSSE2())
        strcat(report, "SSE2\n");
    return SDL_SetClipboardText(report);
}

/* 0x1400A77C0. The two semicircles use opposite endpoints as their origins. */
static void capsule(float x0, float y0, float x1, float y1, float radius, int outline)
{
    float dx = x1-x0, dy = y1-y0;
    float length = sqrtf(dy*dy + dx*dx);
    float scale = length == 0 ? 0 : 1.f/length;
    float u = dx*scale, v = dy*scale;
    const float *circle = &SR_GLOBAL(float, 0x192E8F454ULL);
    float center[] = {(x0+x1)*.5f, (y0+y1)*.5f, 0};
    renderer_batch->primitive = outline ? 2 : 0;
    renderer_batch->floats_per_vertex = 9;
    renderer_batch->vertex_count = 0;
    for (int i = 0; i < 64; ++i) {
        if (!outline)
            renderer_batch_vertex3fv(center);
        for (int end = 0; end < 2; ++end) {
            int j = (i+end)&63;
            float a = radius*circle[2*j], b = radius*circle[2*j+1];
            float vertex[] = {
                (u*b + v*a) + (j < 32 ? x1 : x0),
                (-u*a + v*b) + (j < 32 ? y1 : y0),
                0
            };
            renderer_batch_vertex3fv(vertex);
        }
    }
    renderer_batch_flush();
}

void render_capsule(float x0, float y0, float x1, float y1, float radius)
{
    capsule(x0, y0, x1, y1, radius, 0);
}

void render_capsule_outline(float x0, float y0, float x1, float y1, float radius)
{
    capsule(x0, y0, x1, y1, radius, 1);
}

typedef struct HealthJoint {
    int parent;
    float center[3], pivot[3];
} HealthJoint;

static void health_pose(int human, float rotation[16][9], float position[16][3])
{
    float basis[9] = {1,0,0, 0,1,0, 0,0,1};
    math_mat3_rotate_rows(basis, basis+3, SR_GLOBAL(float, 0x18329E3A0ULL + 28664LL*human));
    math_mat3_multiply_transposed(rotation[0], basis, &SR_GLOBAL(float, 0x18430A558ULL + 1376LL*human));
    for (int i = 1; i < 16; ++i) {
        HealthJoint *joint = &SR_GLOBAL(HealthJoint, 0x18399DF44ULL + 100*(i-1));
        float *parent = rotation[joint->parent];
        float *local = &SR_GLOBAL(float, 0x18430A5D0ULL + 1376LL*human + 84*(i-1));
        math_mat3_multiply(rotation[i], local, parent);
        for (int c = 0; c < 3; ++c) {
            float p = position[joint->parent][c];
            for (int axis = 0; axis < 3; ++axis)
                p += joint->pivot[axis] * parent[3*axis+c];
            for (int axis = 0; axis < 3; ++axis)
                p += (joint->center[axis]-joint->pivot[axis]) * rotation[i][3*axis+c];
            position[i][c] = p;
        }
    }
}

/* 0x1400A7C70. Keep the client's existing high-visibility damage fill. */
void render_health(int human, float x, float y)
{
    static const int region[] = {0,0,0,1,2,2,2,3,3,3,4,4,4,5,5,5};
    float rotation[16][9], position[16][3] = {{0}};
    health_pose(human, rotation, position);
    for (int i = 0; i < 16; ++i) {
        int axis = SR_GLOBAL(int, 0x18399DF38ULL + 100*i);
        float half = SR_GLOBAL(float, 0x18399DF3CULL + 100*i)*.5f;
        float radius = SR_GLOBAL(float, 0x18399DF40ULL + 100*i)*64;
        float *dir = rotation[i] + 3*axis;
        float x0 = x + (dir[0]*-half + position[i][0])*64;
        float y0 = y - (dir[1]*-half + position[i][1])*64;
        float x1 = x + (dir[0]*half + position[i][0])*64;
        float y1 = y - (dir[1]*half + position[i][1])*64;
        int health = SR_GLOBAL(int, 0x1832A5064ULL + 28664LL*human + 8*region[i]);
        glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
        float *color = renderer_batch->color;
        color[0] = 1;
        color[1] = health >= 50 ? 1 : health*.02f;
        color[2] = health >= 50 ? (health-50)*.02f : 0;
        color[3] = .5f;
        capsule(x0, y0, x1, y1, radius, 1);
        float damage[4];
        hud_damage_color(health, SR_GLOBAL(int, 0x1832A5060ULL + 28664LL*human) != 0, damage);
        if (damage[3] > 0) {
            memcpy(color, damage, sizeof damage);
            render_capsule(x0, y0, x1, y1, radius);
        }
    }
}
