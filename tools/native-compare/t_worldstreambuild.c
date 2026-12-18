// NC_WRAPPERS: 14011CC30
#include <math.h>
#include <string.h>
#include "nc.h"
#include "render_world_stream.h"
#include "renderer.h"
#include "terrain.h"
#include "world.h"

#define block_count SR_GLOBAL(int32_t, 0x150F55020ULL)
#define block_order (&SR_GLOBAL(int32_t, 0x150F55024ULL))
#define block_distances (&SR_GLOBAL(float, 0x150F59024ULL))
#define stream_counts (&SR_GLOBAL(int32_t, 0x149F54C20ULL))
#define rebuild_count SR_GLOBAL(int32_t, 0x150F61024ULL)
#define rebuild_start SR_GLOBAL(uint32_t, 0x150F61028ULL)
#define voxel_size SR_GLOBAL(float, 0x15ADA9280ULL)
#define view (&SR_GLOBAL(float, 0x183F7C544ULL))
#define DRAW_VALUES 48

#ifdef NC_NATIVE
#define prepare ((void (*)(int))NC_ADDR(0x14011CC30))
#elif defined(NC_CLIENT_WRAPPERS)
long long sub_14011CC30(int);
#define prepare sub_14011CC30
#else
#define prepare render_world_prepare_stream
#endif

static int test_case;
static int frustum_calls;
static const int blocks[] = {0, 1, 2, 5, 7, 4, 112, 4095};
static const int used_materials[] = {0, 175, 255};

static int64_t ticks(void)
{
    nc_line("ticks %d %d %d", stream_counts[0], block_count, rebuild_count);
    return UINT64_C(0xabcd00000000) | (uint32_t)(UINT32_C(0xf0918765) + test_case);
}

static int64_t frustum(float min[3], float max[3])
{
    nc_line("frustum %d", frustum_calls);
    nc_floats("min", min, 3);
    nc_floats("max", max, 3);
    return ((frustum_calls++ & 3) + test_case) % 3 != 0;
}

static int64_t rebuild(int record, int quarter)
{
    WorldBlockRecord *block = &world_block_records[record];
    nc_line("rebuild %u %u %u %u", record, quarter, rebuild_count, rebuild_start);
    if ((record + quarter + test_case) % 8 != 1)
        block->meshes[quarter] = record * 4 + quarter;
    rebuild_count++;
    return 0;
}

static void seed_allocation(uint64_t channel, int slot, int page, int entry, int32_t offset)
{
    int32_t *range = &SR_GLOBAL(int32_t, channel + 0xc02018ULL + 24ULL * slot);
    range[0] = page;
    range[1] = entry;
    if (page >= 0)
        SR_GLOBAL(int32_t, channel + (uint64_t)page * 0x3008 + 0x1c + (uint64_t)entry * 12) = offset;
}

static void seed_blocks(int n)
{
    for (size_t i = 0; i < sizeof blocks / sizeof *blocks; i++) {
        int record = blocks[i];
        WorldBlockRecord *block = &world_block_records[record];
        block->active = n % 19 != 0 && (n + i) % 9 != 1;
        block->cell[0] = 0;
        block->cell[1] = i % 4;
        block->cell[2] = (int)i * 6 - 5;
        if (n % 5 == 2)
            block->cell[0] = (int)nc_rand_below(16) - 8;
        if (n % 5 == 3)
            block->cell[1] = (int)nc_rand_below(16) - 8;
        for (int j = 0; j < 4; j++)
            block->meshes[j] = -1;
        block->unknown_6030 = (n + i) % 5 == 1 ? 0 : 4;
        int32_t *materials = (int32_t *)(void *)block->unknown_6034;
        for (int j = 0; j < block->unknown_6030; j++) {
            materials[j * 3] = (int32_t)(nc_rand() & 0xffffff00u) | used_materials[(n + i + j) % 3];
            materials[j * 3 + 1] = (n + i + j) % 7 == 0 ? 0 : (int32_t)nc_rand_below(120) - 60;
            materials[j * 3 + 2] = (int32_t)nc_rand_below(1000) - 600;
        }
        uint32_t *flags = (uint32_t *)(void *)(block->unknown_6034 + 0xc00);
        for (int j = 0; j < 5; j++)
            flags[j] = (uint32_t)nc_rand();

        int page = (int)i;
        int entry = (n + i) % 9;
        seed_allocation(0x18AB70FA0ULL, record, (n + i) % 6 == 1 ? -1 : page, entry,
                        (int32_t)nc_rand_below(1000) - 600);
        seed_allocation(0x18B7D2FC0ULL, record, (n + i) % 6 == 2 ? -1 : page, entry,
                        (int32_t)nc_rand_below(1000) - 600);
    }
    for (int i = 0; i < 3; i++)
        SR_GLOBAL(int32_t, 0x1A4CFFCF4ULL + 0xb8ULL * used_materials[i]) = (n + i) % 2;
}

static void log_stream(void)
{
    nc_line("block count %d", block_count);
    nc_bytes("block order", block_order, 12 * 4);
    nc_floats("block distances", block_distances, 12 * 2);
    nc_bytes("sort keys", renderer_sort_keys, 12 * 4);
    nc_bytes("sort order", renderer_sort_order, 12 * 4);
    nc_bytes("batch counts", stream_counts, 256 * 4);
    for (int i = 0; i < 3; i++) {
        int material = used_materials[i];
        uint64_t dst = (uint64_t)material * 16384;
        nc_line("material %d", material);
        nc_bytes("triangles", &SR_GLOBAL(int32_t, 0x149F55020ULL + 4 * dst), DRAW_VALUES * 4);
        nc_bytes("raw offsets", &SR_GLOBAL(int32_t, 0x14CF55020ULL + 4 * dst), DRAW_VALUES * 4);
        nc_bytes("signed offsets", &SR_GLOBAL(int64_t, 0x14AF55020ULL + 8 * dst), DRAW_VALUES * 8);
        nc_bytes("unsigned offsets", &SR_GLOBAL(int64_t, 0x14DF55020ULL + 8 * dst), DRAW_VALUES * 8);
        nc_bytes("base vertices", &SR_GLOBAL(int32_t, 0x14FF55020ULL + 4 * dst), DRAW_VALUES * 4);
    }
    for (size_t i = 0; i < sizeof blocks / sizeof *blocks; i++)
        nc_bytes("mesh flags", world_block_records[blocks[i]].unknown_6034 + 0xc00, 20);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    nc_redirect(0x140198F9B, (void *)ticks);
    nc_redirect(0x14001FD20, (void *)frustum);
    nc_redirect(0x140013120, (void *)rebuild);
    for (int n = 0; n < nc_cases(1000); n++) {
        test_case = n;
        frustum_calls = 0;
        nc_seed(n);
        seed_blocks(n);
        voxel_size = n % 4 == 0 ? 0.5f : n % 4 == 1 ? 1.0f : nc_float_plain(1, 4);
        view[0] = n % 16 == 3 ? NAN : nc_float_plain(-32, 32);
        view[1] = nc_float_plain(-10, 10);
        view[2] = nc_float_plain(-30, 150);
        if (n % 32 == 1 || n % 32 == 2) {
            voxel_size = 1.0f;
            view[0] = 4.0f;
            view[1] = 4.0f;
            view[2] = -36.0f - (n % 32 == 1 ? 64.0f : 192.0f);
        }
        terrain_frozen = (n / 2) % 3 != 0;
        SR_GLOBAL(int32_t, 0x18AB70FACULL) = 4096 + (n % 16);
        SR_GLOBAL(int32_t, 0x18B7D2FCCULL) = 4096 - (n % 16);
        rebuild_count = block_count = -99;
        memset(stream_counts, 6, 256 * 4);
        nc_line("case %d", n);
        prepare(n % 2);
        log_stream();
    }
    return 0;
}
