// NC_WRAPPERS: 1400212E0
#include <string.h>
#include "bullet.h"
#include "frame.h"
#include "nc.h"
#include "physics.h"
#include "renderer.h"
#include "scene_queue.h"
#include "world.h"

static void prepare(int human, int model) { nc_line("prepare %d %d", human, model); }
static void seed_floats(uint64_t address, int length)
{
    for (int i = 0; i < length; i++)
        SR_GLOBAL(float, address + 4 * i) = nc_float_plain(-2, 2);
}

static void seed_scene(int n)
{
    uint64_t human = 0x18329E308ULL;
    memset(world_humans, 0, sizeof *world_humans);
    world_humans[0].active = n % 7 != 0;
    SR_GLOBAL(int, 0x183EBBBC4ULL) = 7;
    SR_GLOBAL(int, 0x16AD0BE5CULL + 0xE30 * 7) = 18;
    SR_GLOBAL(int, human + 0x3C) = 1;
    local_player = n & 1 ? 0 : -1;
    SR_GLOBAL(int, 0x151620CFCULL) = 0;
    for (int i = 0; i < 10; i++)
        SR_GLOBAL(int, human + 0x6F80 + 4 * i) = nc_rand_below(i == 0 || i == 9 ? 2 : 16);
    seed_floats(human + 0x608, 3);
    seed_floats(human + 0x6EC, 3);
    seed_floats(0x18430A654ULL, 9);
    seed_floats(0x183F7C544ULL, 3);
    for (int i = 0; i < 1024; i++)
        SR_GLOBAL(int, 0x183EBB0C4ULL + 4 * i) = nc_rand_below(75);
    for (int i = 0; i < 720; i++)
        SR_GLOBAL(int, 0x183EBF050ULL + 4 * i) = n & 1 ? 0xF050 + 4 * i : (int)nc_rand_below(32);
    world_unknown_15fd16260_count = (n >> 1) & 1;
    SR_GLOBAL(int, 0x15FD16260ULL) = 0;
    SR_GLOBAL(int, 0x15FD16268ULL) = -1;
    seed_floats(0x15FD16270ULL, 3);
    seed_floats(0x15FD1628CULL, 9);
    SR_GLOBAL(int, 0x15FD16838ULL) = 7;
    SR_GLOBAL(int, 0x192EB1EF8ULL) = 1;
    seed_floats(0x192EB1F1CULL, 3);
    SR_GLOBAL(int, 0x192EB1F3CULL) = 4;
    physics_vehicles[0].active = (n >> 2) & 1;
    int type = n % 3 == 0 ? 12 : n % 3 == 1 ? 17 : 2;
    physics_vehicles[0].type = type;
    SR_GLOBAL(int, 0x15F2D9208ULL) = n % 9 == 0 ? 3 : 0;
    SR_GLOBAL(int, 0x15F2D920CULL) = n & 1;
    SR_GLOBAL(int, 0x15F2D9218ULL) = 3;
    SR_GLOBAL(int, 0x15F2D9200ULL + 0x4EC4) = 1;
    SR_GLOBAL(int, 0x15F2D9200ULL + 0x4EC8) = 0;
    SR_GLOBAL(int, 0x18436052CULL) = 1;
    seed_floats(0x184360530ULL, 28);
    SR_GLOBAL(int, 0x192EB1EF8ULL + 99776 * type) = 2;
    SR_GLOBAL(uint8_t, 0x192E9A680ULL + 99776 * type) = 1;
    SR_GLOBAL(int, 0x1902B4C64ULL + 180288 * type) = 2;
    seed_floats(0x1902B4C6CULL + 180288 * type, 26);
    for (int i = 0; i < 2; i++) {
        seed_floats(0x192EB1F1CULL + 99776 * type + 80 * i, 3);
        SR_GLOBAL(int, 0x15F2D9200ULL + 0x3950 + 172 * i) = i;
    }
    world_bullet_count = n % 3;
    for (int i = 0; i < 2; i++) {
        world_bullets[i].type = i;
        seed_floats(0x1A8A879D4ULL + 92 * i, 18);
    }
    for (int i = 0; i < 4; i++) {
        WorldItem *item = &world_items[i];
        item->active = 1;
        item->type = (n + 11 * i) % 46;
        item->holder = n & 1 ? -1 : 0;
        item->parent = -1;
        item->slot = i;
        seed_floats(0x184386D30ULL + 52 * i, 12);
        uint64_t base = 0x182BBB180ULL + 0x1B80 * i;
        SR_GLOBAL(int, base + 0x2A0) = 2;
        SR_GLOBAL(int, base + 0x2A4) = 4;
        SR_GLOBAL(int, base + 0x2A8) = nc_rand();
        SR_GLOBAL(int, base + 0x278) = 1;
        SR_GLOBAL(int, base + 0x33C) = 2;
    }
    SR_GLOBAL(int, 0x150F55020ULL) = (n >> 3) & 1;
    SR_GLOBAL(int, 0x150F55024ULL) = 0;
    for (int k = 0; k < 4; k++)
        SR_GLOBAL(int, 0x154167248ULL + 4 * k) = k ? -1 : 0;
    SR_GLOBAL(int, 0x151E48038ULL) = 1;
    SR_GLOBAL(int, 0x151E4803CULL) = 0;
    SR_GLOBAL(int, 0x151E48044ULL) = n & 1;
    SR_GLOBAL(int, 0x151E48048ULL) = n % 4;
    seed_floats(0x151E4804CULL, 3);
    SR_GLOBAL(int, 0x1812C20CCULL) = 2;
    for (int k = 0; k < 2; k++) {
        SR_GLOBAL(int, 0x1812C2110ULL + 116 * k) = (n + k) % 46;
        seed_floats(0x1812C2114ULL + 116 * k, 12);
    }
    SR_GLOBAL(int, 0x151E46234ULL) = 1;
    SR_GLOBAL(int, 0x151E46238ULL) = n % 3;
    SR_GLOBAL(int, 0x151E4623CULL) = 0;
    SR_GLOBAL(int, 0x151E46240ULL) = 0;
    SR_GLOBAL(int, 0x175FD14B4ULL) = (n / 3) % 3;
    seed_floats(0x151E46244ULL, 12);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    nc_redirect(0x140022DF0, prepare);
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n + 5);
        seed_scene(n);
        nc_line("case %d", n);
#ifdef NC_NATIVE
        ((void (*)(void))NC_ADDR(0x1400212E0))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern int64_t sub_1400212E0(void);
        sub_1400212E0();
#else
        scene_build_world_queue();
#endif
        nc_line("counts %d %d %d", scene_queue_count, scene_mark_count, renderer_sort_count);
        for (int i = 0; i < scene_queue_count; i++) {
            SceneEntry *entry = &scene_queue[i];
            nc_line("entry %d %d %d %d %u %u %d", i, entry->model, entry->model_copy, entry->flags,
                    entry->textures[0], entry->textures[1], scene_order[i]);
            nc_floats("position", entry->position, 3);
            nc_floats("rotation", entry->rotation, 9);
            nc_floats("attributes", entry->unknown_68, 4);
        }
        for (int i = 0; i < scene_mark_count; i++)
            nc_bytes("mark", &scene_marks[i], sizeof(SceneMark));
    }
    return 0;
}
