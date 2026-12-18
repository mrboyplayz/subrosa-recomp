// NC_WRAPPERS: 1400D4360
/* Terrain texture generation: all 1,048,576 scratch pixels, the texture record,
 * its allocated pixel copy, and the malloc/free/mipmap/upload calls. Channel
 * order, the optional mipmaps, all three procedural modes and an unrelated
 * texture are covered. Allocation returns one fixed arena in both builds. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include "nc.h"
#include "render_maps.h"

#define ARENA ((unsigned char *)0x100000000ULL)
#define IMAGE_BYTES (1024 * 1024 * 4)

static int logging;

static void *stub_malloc(unsigned long long size);
static void stub_free(void *block);

#ifndef NC_NATIVE
long long sr_path_malloc(unsigned long long size) { return (long long)(intptr_t)stub_malloc(size); }
void free(void *block) { stub_free(block); }
#endif

static void *stub_malloc(unsigned long long size)
{
    if (logging) nc_line("malloc %llu", size);
    return ARENA;
}

static void stub_free(void *block)
{
    if (logging && (block == NULL || block == ARENA))
        nc_line("free %llx", (unsigned long long)(uintptr_t)block);
}

static void stub_mipmaps(int texture)
{
    nc_line("mipmaps %d", texture);
}

static void stub_upload(int texture, int free_pixels)
{
    nc_line("upload %d %d", texture, free_pixels);
}

#ifdef NC_NATIVE
#define generate(t,m,a,b,c,d) ((void (*)(int,int,uint32_t,uint32_t,uint32_t,uint32_t))NC_ADDR(0x1400D4360))(t,m,a,b,c,d)
#elif defined(NC_CLIENT_WRAPPERS)
double sub_1400D4360(int, int, unsigned, unsigned, unsigned, unsigned);
#define generate(t,m,a,b,c,d) (void)sub_1400D4360(t,m,a,b,c,d)
#else
#define generate render_map_terrain_texture
#endif

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_set_mxcsr(0x1F80);
    nc_map_image();
#ifdef NC_NATIVE
    nc_redirect(0x14023ACF8, (void *)stub_malloc);
    nc_redirect(0x14023ACE4, (void *)stub_free);
#endif
    nc_redirect(0x14009A370, (void *)stub_mipmaps);
#ifdef NC_NATIVE
    nc_redirect(0x14014D3E0, (void *)stub_upload);
#else
    DWORD old;
    VirtualProtect((void *)texture_upload, 16, PAGE_EXECUTE_READWRITE, &old);
    nc_redirect((uintptr_t)texture_upload, (void *)stub_upload);
#endif
    if (!VirtualAlloc(ARENA, IMAGE_BYTES + 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)) {
        nc_line("arena reserve failed %lu", GetLastError());
        return 2;
    }
    render_map_terrain_detail = 0;
    render_map_terrain = 1;
    render_map_reflection = 2;
    nc_save(&texture_records[0], sizeof(TextureRecord) * 4);
    nc_save(&render_map_channel_order, 4);
    nc_save(&render_map_scratch_width, 8);
    logging = 1;

    for (int n = 0; n < nc_cases(96); n++) {
        nc_seed((uint64_t)n);
        nc_restore();
        render_map_terrain_detail = 0;
        render_map_terrain = 1;
        render_map_reflection = 2;
        render_map_channel_order = (n / 4) & 1;
        int texture = n % 4;
        TextureRecord *record = &texture_records[texture];
        for (size_t k = 0; k < sizeof(TextureRecord) * 4; k++)
            ((uint8_t *)texture_records)[k] = (uint8_t)nc_rand();
        record->pixels[0] = nc_chance(25) ? 0 : (uint64_t)(uintptr_t)ARENA;
        uint32_t args[4];
        for (int k = 0; k < 4; k++)
            args[k] = nc_chance(30) ? (uint32_t)nc_rand() : nc_rand_below(0x10000);
        int mipmaps = n % 3 == 0 ? 0 : (n % 3 == 1 ? 1 : -7);
        nc_line("case %d texture %d mipmaps %d order %d", n, texture, mipmaps, render_map_channel_order);
        generate(texture, mipmaps, args[0], args[1], args[2], args[3]);
        nc_line("scratch %016llx pixels %016llx records %016llx",
                (unsigned long long)nc_hash(render_map_scratch_pixels, IMAGE_BYTES),
                (unsigned long long)nc_hash(ARENA, IMAGE_BYTES),
                (unsigned long long)nc_hash(texture_records, sizeof(TextureRecord) * 4));
    }
    return 0;
}
