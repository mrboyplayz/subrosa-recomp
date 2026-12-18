// NC_WRAPPERS: 14011E9B0
#include "debug_capture.h"
#include "world_streets.h"
#include "human.h"
#include "world.h"
#include "physics.h"

extern char slot_glVertexAttrib3f[] __asm__("glVertexAttrib3f");
extern char slot_glVertexAttrib3fv[] __asm__("glVertexAttrib3fv");
static void rgb(GLuint i, float x, float y, float z) { attrib(i, x, y, z, 1); }
static void rgbv(GLuint i, const float *v) { rgb(i, v[0], v[1], v[2]); }

static void fill(float *p, int count)
{
    for (int i = 0; i < count; i++)
        p[i] = nc_float_plain(-2, 2);
}

static void seed_vehicle(int n)
{
    physics_vehicles[0].active = n % 3 != 0;
    fill(physics_vehicles[0].position, 3);
    fill(physics_vehicles[0].rotation, 9);
    WORD(0x19028EC54) = 4 + n % 5;
    fill(&SR_GLOBAL(float, 0x19028EC58), 24);
    WORD(0x190291C58) = 2;
    WORD(0x190291C60) = 4;
    for (int i = 0; i < 4; i++)
        WORD(0x190291C64ULL + 4*i) = (i + n % 5);
    physics_points_no_gravity = n % 2;
    world_vehicle_wheel_count(0) = 1;
    fill(&SR_GLOBAL(float, 0x15F2DCB78), 9);
    physics_bodies[0].active = n % 4;
    physics_bodies[0].type = 1;
    fill(physics_bodies[0].position, 3);
    fill(physics_bodies[0].rotation, 9);
    fill(&SR_GLOBAL(float, 0x14498178C), 3);
}

int main(void)
{
    setup();
    *(void **)slot_glVertexAttrib3f = rgb;
    *(void **)slot_glVertexAttrib3fv = rgbv;
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n + 1);
        nc_line("case %d", n);
        renderer_white_texture = nc_rand();
        WORD(0x16B165F68) = n % 2;
        WORD(0x16B265F7C) = n % 3;
        fill(&SR_GLOBAL(float, 0x16B265F80), 6);
        world_train_stop_count = n % 4;
        fill(world_train_stops[0].position, 3);
        WORD(0x16B1F5F74) = n % 3;
        WORD(0x16B22DF78) = n % 4;
        fill(&SR_GLOBAL(float, 0x16B1F5F78), 14);
        fill(&SR_GLOBAL(float, 0x16B22DF7C), 21);
        world_humans[0].active = n % 17 == 0;
        for (int j = 0; j < 16; j++) {
            fill(world_humans[0].bones[j].position, 3);
            fill(world_humans[0].bones[j].rotation, 9);
            human_skeleton[j].axis_row = j % 3;
            human_skeleton[j].length = nc_float_plain(0, 1);
            human_skeleton[j].radius = nc_float_plain(0, 1);
        }
        world_unknown_15fd16260_count = n % 3;
        WORD(0x16B2A2220) = n % 3 ? 0 : -1;
        fill(&SR_GLOBAL(float, 0x15FD16270), 7);
        WORD(0x15FD162E8) = 1;
        WORD(0x15FD16310) = n % 5 - 2;
        WORD(0x175FF3490) = 1;
        fill(&SR_GLOBAL(float, 0x175FD1470), 3);
        fill(&SR_GLOBAL(float, 0x175FD14F8), 3);
        WORD(0x175FF3464) = n % 4;
        WORD(0x175FF34A0) = 2;
        fill(&SR_GLOBAL(float, 0x175FF34A8), 13);
        WORD(0x1B4287C80) = 1;
        WORD(0x1B4287C84) = n % 3;
        fill(&SR_GLOBAL(float, 0x151A84934), 3);
        WORD(0x16B165F70) = n % 5;
        fill(&SR_GLOBAL(float, 0x16B165F74), 36);
        world_items[0].active = n % 4;
        world_items[0].physics_simulated = n % 2;
        fill(world_items[0].position, 3);
        fill(world_items[0].rotation, 9);
        fill(&SR_GLOBAL(float, 0x182A7E284), 3);
        fill(&SR_GLOBAL(float, 0x18417DE78), 3);
        world_street_count = n % 3;
        for (int i = 0; i < world_street_count; i++) {
            Street *s = &world_streets[i];
            s->triangle_count = 5;
            for (int j = 0; j < 5; j++) {
                fill(s->vertex[j], 3);
                for (int k = 0; k < 3; k++)
                    s->triangle[j][k] = nc_rand_below(5);
            }
        }
        seed_vehicle(n);
#ifdef NC_NATIVE
        ((void (*)(void))NC_ADDR(0x14011E9B0))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_14011E9B0(void);
        sub_14011E9B0();
#else
        render_world_debug();
#endif
    }
    return 0;
}
