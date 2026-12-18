// NC_WRAPPERS: 1400E8580
#include <string.h>
#include "character_mesh.h"
#include "gl.h"
#include "model_draw.h"
#include "nc.h"

static uint32_t file_words[4096];
static int cursor, missing;

static int64_t format_path(char *out, const char *pattern, const char *name)
{ return snprintf(out, 512, pattern, name); }
static int64_t open_file(const char *path, const char *mode)
{
    nc_line("open %s %s", path, mode);
    return missing ? 0 : 75;
}
static int64_t close_file(int64_t handle)
{
    nc_line("close %lld %d", (long long)handle, cursor);
    return 0;
}
static size_t read_file(void *out, size_t size, size_t count, int64_t handle)
{
    nc_line("read %zu %zu %lld", size, count, (long long)handle);
    memcpy(out, &file_words[cursor], size * count);
    cursor += size * count / 4;
    return count;
}
static void finalize(int model, int flat)
{
    nc_line("finalize %d %d", model, flat);
    nc_bytes("source", &SR_GLOBAL(int, 0x16A7DBDA0ULL), 12 * 16 + 8);
    nc_bytes("indices", &SR_GLOBAL(int, 0x16A91BDA8ULL), 12 * 16 + 4);
    nc_bytes("uv", &SR_GLOBAL(int, 0x16AB13DB0ULL), 24 * 16);
    nc_bytes("normals", &SR_GLOBAL(int, 0x16ABD3DB0ULL), 4 * 16);
}
static void bind(GLenum type, GLuint id) { nc_line("bind %x %u", type, id); }
static void upload(GLenum type, GLsizeiptr bytes, const void *data, GLenum usage)
{
    nc_line("upload %x %lld %x", type, (long long)bytes, usage);
    for (int i = 0; i < bytes / 64; i++)
        nc_floats("vertex", (const float *)data + 16 * i, 16);
}
static void put_float(int *at, float value)
{
    memcpy(file_words + *at, &value, sizeof value);
    ++*at;
}

static void seed_file(int n)
{
    cursor = 0;
    missing = n % 19 == 0;
    int bones = n % 17, vertices = n % 15 + 1, faces = n % 13;
    file_words[0] = 0;
    file_words[1] = n % 11 ? 2 : 4;
    file_words[2] = bones;
    int at = 3;
    for (int i = 0; i < 3 * bones; i++)
        put_float(&at, nc_float_plain(-1, 1));
    file_words[at++] = vertices;
    for (int i = 0; i < vertices; i++) {
        for (int k = 0; k < 3; k++)
            put_float(&at, nc_float_plain(-1, 1));
        for (int j = 0; j < bones; j++) {
            for (int k = 0; k < 3; k++)
                put_float(&at, nc_float_plain(-1, 1));
            put_float(&at, nc_float_plain(-1, 2));
        }
        put_float(&at, nc_float_plain(0, 1));
        put_float(&at, (float)nc_rand_below(17) / 16.0f);
    }
    file_words[at++] = faces;
    for (int j = 0; j < 3 * faces; j++)
        file_words[at++] = nc_rand_below(vertices);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    nc_redirect(0x140158AB0, format_path);
    nc_redirect(0x14020B8D8, open_file);
    nc_redirect(0x14020B9E8, close_file);
    nc_redirect(0x1401449C0, finalize);
    SR_GLOBAL(void *, 0x1862AE008ULL) = read_file;
    *(void **)slot_glBindBuffer = bind;
    *(void **)slot_glBufferData = upload;
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n + 1);
        seed_file(n);
        int slot = n % 24;
        uint64_t offset = 0xC018CULL * slot;
        SR_GLOBAL(int, 0x183EBC144ULL + 4 * slot) = n;
        SR_GLOBAL(int, 0x183E987C4ULL + 4 * slot) = 1;
        model_buffers[2] = nc_rand();
        for (int i = 0; i < 16; i++)
            SR_GLOBAL(int, 0x18399DEE0ULL + 100 * i) = i ? nc_rand_below(i) : 0;
        for (int i = 4; i <= 7; i += 3)
            for (int k = 0; k < 3; k++)
                SR_GLOBAL(float, 0x18329E52CULL + 312 * i + 4 * k) = nc_float_plain(-5, 5);
        nc_line("case %d", n);
#ifdef NC_NATIVE
        ((void (*)(int, const char *))NC_ADDR(0x1400E8580))(slot, "mesh");
#elif defined(NC_CLIENT_WRAPPERS)
        extern void asset_load_character_cmc_candidate(int, char *);
        asset_load_character_cmc_candidate(slot, "mesh");
#else
        character_load_mesh(slot, "mesh");
#endif
        if (n < 8)
            for (int j = 0; j < 16; j++)
                nc_floats("bone", &SR_GLOBAL(float, 0x169CBACCCULL + 72 * j), 18);
        const uint64_t areas[] = {0x169CBACC8ULL, 0x1699AACC0ULL, 0x169BD2CC4ULL,
            0x1669A49C0ULL + offset, 0x166A249C8ULL + offset, 0x166A449C8ULL + offset, 0x166A649CCULL + offset};
        const int lengths[] = {16 * 72 + 4, 16 * 276, 16 * 104, 8, 16 * 48, 16 * 48, 16 * 24};
        for (int i = 0; i < 7; i++)
            nc_line("area %d %016llx", i, (unsigned long long)nc_hash(&SR_GLOBAL(uint8_t, areas[i]), lengths[i]));
    }
    return 0;
}
