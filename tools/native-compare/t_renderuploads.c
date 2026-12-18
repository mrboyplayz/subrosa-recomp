// NC_WRAPPERS: 14009A370 14004CE30 14011C950 1400946D0 1401449C0
#include <string.h>

#include "camera.h"
#include "gl.h"
#include "gpu_buffers.h"
#include "model_draw.h"
#include "nc.h"
#include "scene_queue.h"
#include "texture_solid.h"
#include "world.h"

#ifdef NC_NATIVE
#define mipmaps(i) ((uint32_t (*)(int))NC_ADDR(0x14009A370))(i)
#define upload(i) ((void (*)(int))NC_ADDR(0x14004CE30))(i)
#define shadows() ((void (*)(void))NC_ADDR(0x14011C950))()
#define draw_shadow_pass() ((void (*)(void))NC_ADDR(0x1400946D0))()
#elif defined(NC_CLIENT_WRAPPERS)
long long sub_14009A370(int);
double sub_14004CE30(int), sub_14011C950(void), sub_1400946D0(void);
#define mipmaps(i) ((uint32_t)sub_14009A370(i))
#define upload(i) sub_14004CE30(i)
#define shadows() sub_14011C950()
#define draw_shadow_pass() sub_1400946D0()
#else
#define mipmaps texture_build_mipmaps
#define upload model_upload_built_mesh
#define shadows gpu_draw_block_shadows
#define draw_shadow_pass gpu_draw_world_shadows
#endif

static unsigned char pool[16][32768];
static uint32_t image[512 * 64];
static unsigned alloc_count;
static int recording;

static int pointer_id(const void *pointer)
{
    if (!pointer) return 0;
    if (pointer == image) return 20;
    for (int i = 0; i < 16; i++)
        if (pointer == pool[i]) return i + 1;
    uintptr_t value = (uintptr_t)pointer;
    return value >= 0x50000u && value < 0x50100u ? (int)(value - 0x50000u) + 40 : -1;
}

static long long allocate(unsigned long long bytes)
{
    if (alloc_count >= 16 || bytes > sizeof pool[0]) {
        nc_line("bad allocation %llu", bytes);
        return 0;
    }
    nc_line("alloc %u %llu", alloc_count + 1, bytes);
    return (long long)(uintptr_t)pool[alloc_count++];
}

static void release(void *pointer)
{
    if (recording)
        nc_line("free %d", pointer_id(pointer));
}

#ifndef NC_NATIVE
long long sr_path_malloc(unsigned long long bytes) { return allocate(bytes); }
void free(void *pointer) { release(pointer); }
#endif

static void bind_buffer(GLenum target, GLuint name) { nc_line("bind %#x %u", target, name); }
static void buffer_data(GLenum target, GLsizeiptr size, const void *data, GLenum usage)
{
    nc_line("buffer %#x %lld %d %#x %016llx", target, (long long)size, pointer_id(data), usage,
            (unsigned long long)nc_hash(data, size));
}
static void program(GLuint name) { nc_line("program %u", name); }
static void matrix(GLint loc, GLsizei count, GLboolean transpose, const GLfloat *v)
{
    nc_line("matrix %d %d %u", loc, count, transpose);
    nc_floats("  words", v, 16);
}
static void uniform3(GLint loc, GLsizei count, const GLfloat *v)
{
    nc_line("uniform3 %d %d", loc, count);
    nc_floats("  words", v, 3);
}
static void uniform1(GLint loc, GLfloat v)
{
    nc_line("uniform1 %d", loc);
    nc_floats("  value", &v, 1);
}
static void enable(GLuint id) { nc_line("enable %u", id); }
static void disable(GLuint id) { nc_line("disable %u", id); }
static void attrib(GLuint id, GLint count, GLenum type, GLboolean norm, GLsizei stride, const void *offset)
{
    nc_line("attrib %u %d %#x %u %d %lld", id, count, type, norm, stride, (long long)(intptr_t)offset);
}
static void draw(GLenum mode, GLsizei count, GLenum type, const void *indices)
{
    nc_line("draw %#x %d %#x %lld", mode, count, type, (long long)(intptr_t)indices);
}
static void fake_gl(void)
{
    *(void **)slot_glBindBuffer = bind_buffer;
    *(void **)slot_glBufferData = buffer_data;
    *(void **)slot_glUseProgram = program;
    *(void **)slot_glUniformMatrix4fv = matrix;
    *(void **)slot_glUniform3fv = uniform3;
    *(void **)slot_glUniform1f = uniform1;
    *(void **)slot_glEnableVertexAttribArray = enable;
    *(void **)slot_glDisableVertexAttribArray = disable;
    *(void **)slot_glVertexAttribPointer = attrib;
    *(void **)&flt_140384000[131076] = draw;
    SR_GLOBAL(void *, 0x144980D60ULL) = disable;
    SR_GLOBAL(void *, 0x144980D68ULL) = enable;
}

static void test_mipmaps(int n)
{
    int width = n % 9 == 0 ? 512 : (int)nc_rand_below(64);
    int height = (int)nc_rand_below(64);
    TextureRecord *record = &texture_records[n % 4];
    record->width = width;
    record->height = height;
    record->levels = -1;
    record->pixel_format = n % 5 == 0 ? -67 : (n % 7 == 0 ? 0x1907 : 0x1908);
    record->pixels[0] = (uintptr_t)image;
    for (int i = 1; i < 16; i++)
        record->pixels[i] = 0x50000u + i;
    for (int i = 0; i < width * height; i++)
        image[i] = (uint32_t)nc_rand();
    uint32_t result = mipmaps(n % 4);
    nc_line("mips %u %d", result, record->levels);
    for (int i = 0; i < 16; i++)
        nc_line("  level %d %d", i, pointer_id((void *)(uintptr_t)record->pixels[i]));
}

static void finalize_mesh(int n, int index)
{
    const float bands[] = {0.5f, 0.75f, 0.8125f, 0.875f, 0.9375f, 1.0f};
    int triangles = (n / 4) % 13;
    SR_GLOBAL(int32_t, 0x16A91BDA8ULL) = triangles;
    SR_GLOBAL(int32_t, 0x16A7DBDA0ULL) = 12;
    SR_GLOBAL(int32_t, 0x183EBC244ULL) = 0;
    SR_GLOBAL(int32_t, 0x183EBC2C0ULL) = 1;
    SR_GLOBAL(int32_t, 0x183EBC2C4ULL) = 3;
    SR_GLOBAL(int32_t, 0x183EBC340ULL) = 3;
    SR_GLOBAL(int32_t, 0x183EBB728ULL) = 4;
    for (int i = 0; i < 36; i++) {
        SR_GLOBAL(float, 0x16A7DBDA8ULL + 4 * i) = nc_float_plain(-8, 8);
        SR_GLOBAL(float, 0x16A82BDA8ULL + 4 * i) = nc_float_plain(-1, 1);
    }
    for (int i = 0; i < triangles; i++) {
        SR_GLOBAL(int, 0x16ABD3DB0ULL + 4 * i) = (int)nc_rand_below(5) - 2;
        for (int k = 0; k < 3; k++) {
            int corner = i * 3 + k;
            SR_GLOBAL(int, 0x16A91BDACULL + 4 * corner) = nc_rand_below(6);
            SR_GLOBAL(float, 0x16AB13DB0ULL + 8 * corner) = nc_float_plain(-1, 1);
            SR_GLOBAL(float, 0x16AB13DB4ULL + 8 * corner) = bands[nc_rand_below(6)];
        }
    }
    int flat = (n >> 3) & 1;
#ifdef NC_NATIVE
    ((void (*)(int, int))NC_ADDR(0x1401449C0))(index, flat);
#elif defined(NC_CLIENT_WRAPPERS)
    extern double sub_1401449C0(int, int);
    sub_1401449C0(index, flat);
#else
    model_finalize_mesh(index, flat);
#endif
    const uint64_t scratch[] = {0x16A88BDA8ULL, 0x16A91BDACULL, 0x16AB73DB0ULL,
                               0x16AA53DB0ULL, 0x16ABA3DB0ULL, 0x16ABE3DB0ULL};
    for (size_t i = 0; i < sizeof scratch / sizeof *scratch; i++)
        nc_line("scratch %zu %016llx", i, (unsigned long long)nc_hash(&SR_GLOBAL(uint8_t, scratch[i]), 2048));
}

static void test_mesh(int n, int finalize)
{
    int index = n % 5;
    uint8_t *mesh = &SR_GLOBAL(uint8_t, 0x16AD0BE00ULL + 0xE30ULL * index);
    for (int i = 0; i < 0x60; i++)
        mesh[i] = (unsigned char)nc_rand();
    static const int pointer_offsets[] = {8, 0x18, 0x20, 0x28, 0x30, 0x40, 0x50};
    for (int i = 0; i < 7; i++) {
        uintptr_t value = n % 4 == 0 ? 0 : (uintptr_t)(0x50000u + i);
        memcpy(mesh + pointer_offsets[i], &value, sizeof value);
    }
    SR_GLOBAL(int32_t, 0x16A7DBDA0ULL) = nc_rand_below(64);
    SR_GLOBAL(int32_t, 0x16A7DBDA4ULL) = nc_rand_below(12);
    SR_GLOBAL(int32_t, 0x16A91BDA8ULL) = nc_rand_below(12);
    SR_GLOBAL(int32_t, 0x16AD03DB4ULL) = nc_rand_below(24);
    model_table[index] = (int32_t)nc_rand_below(16);
    for (int i = 0; i < 32; i++)
        model_buffers[i] = nc_rand_below(3000);
    static const uint64_t sources[] = {0x16A88BDA8ULL, 0x16A91BDACULL, 0x16AB73DB0ULL, 0x16AA53DB0ULL,
                                       0x16ABA3DB0ULL, 0x16ABE3DB0ULL, 0x16AD03DB8ULL};
    for (size_t s = 0; s < sizeof sources / sizeof sources[0]; s++)
        for (int i = 0; i < 2048; i++)
            SR_GLOBAL(uint8_t, sources[s] + i) = (unsigned char)nc_rand();
    if (finalize)
        finalize_mesh(n, index);
    else
        upload(index);
    for (int i = 0; i < 7; i++) {
        uintptr_t value;
        memcpy(&value, mesh + pointer_offsets[i], sizeof value);
        value = (uintptr_t)pointer_id((void *)value);
        memcpy(mesh + pointer_offsets[i], &value, sizeof value);
    }
    nc_line("mesh %016llx", (unsigned long long)nc_hash(mesh, 0x60));
}

#define channel_base(c) (0x189F0EF80ULL + 0xC62020ULL * (c))
#define channel_int(c, off) SR_GLOBAL(int32_t, channel_base(c) + (off))

static void test_shadows(int n)
{
    static const int blocks[] = {0, 16, 127, 2001, 4095};
    static const int channels[] = {1, 4};
    for (size_t i = 0; i < sizeof blocks / sizeof blocks[0]; i++) {
        WorldBlockRecord *block = &world_block_records[blocks[i]];
        block->active = nc_rand_below(4);
        block->layer = nc_rand_below(4);
        block->cell[1] = (int32_t)nc_rand();
        block->cell[2] = (int32_t)nc_rand();
        block->unknown_602c = (int32_t)nc_rand();
        for (size_t c = 0; c < sizeof channels / sizeof channels[0]; c++) {
            int channel = channels[c];
            int page = (int)nc_rand_below(4);
            int entry = (int)nc_rand_below(200);
            uint64_t alloc = 0xC02018ULL + 24 * blocks[i];
            channel_int(channel, alloc) = page;
            channel_int(channel, alloc + 4) = entry;
            channel_int(channel, 0x3008ULL * page + 0x1C + 12 * entry) = (int32_t)nc_rand();
        }
    }
    for (size_t c = 0; c < sizeof channels / sizeof channels[0]; c++) {
        int channel = channels[c];
        channel_int(channel, 0xC6201C) = n % 10 == channel;
        channel_int(channel, 0xC) = (int32_t)nc_rand();
        SR_GLOBAL(int32_t, 0x183E98C04ULL + 4 * channel) = nc_rand_below(16);
    }
    for (int i = 0; i < 32; i++)
        model_buffers[i] = nc_rand_below(4000);
    for (int i = 0; i < 4; i++)
        SR_GLOBAL(float, 0x15ADA9280ULL + 0x100D70ULL * i) = nc_float_plain(-5, 5);
    for (int i = 0; i < 3; i++) model_light_direction[i] = nc_float_plain(-1, 1);
    for (int i = 0; i < 96; i++) ((float *)renderer_camera)[i] = nc_float_plain(-1, 1);
    *shadow_volume_program = (ShadowProgram){.program = nc_rand_below(50), .model = 31, .projection = 33,
        .view = 71, .model_view_projection = 19, .light_direction = 32, .length = 37};
    shadows();
    nc_line("camera %016llx", (unsigned long long)nc_hash(renderer_camera, sizeof(RendererCamera)));
}

static void test_shadow_pass(int n)
{
    const int count = 6;
    shadow_volume_program->program = nc_rand_below(50) + 10;
    shadow_volume_program->length = nc_rand_below(200);
    for (int i = 0; i < 8; i++) {
        model_table[i] = nc_rand_below(16);
        model_meshes[i].stride = nc_rand_below(25);
        model_meshes[i].triangle_count = nc_rand_below(60);
        model_meshes[i].adjacency_triangle_count = nc_rand_below(80);
    }
    for (int i = 0; i < 32; i++)
        model_buffers[i] = nc_rand_below(4000);
    for (int i = 0; i < count; i++) {
        SceneEntry *entry = &scene_queue[i];
        entry->model = nc_rand_below(8);
        entry->model_copy = nc_rand_below(8);
        entry->flags = nc_rand_below(8);
        for (int axis = 0; axis < 3; axis++)
            entry->position[axis] = nc_float_plain(-40, 40);
        for (int axis = 0; axis < 9; axis++)
            entry->rotation[axis] = nc_float_plain(-2, 2);
    }
    scene_queue_count = n % 7 - 1;
    SR_GLOBAL(int32_t, 0x183EBBBC4ULL) = nc_rand_below(5);
    SR_GLOBAL(int32_t, 0x183EBBFC0ULL) = 3 + nc_rand_below(5);
    SR_GLOBAL(int32_t, 0x16B165F68ULL) = n % 5 == 0;
    SR_GLOBAL(int32_t, 0x150F55020ULL) = count - n % 7;
    for (int i = 0; i < count; i++) {
        int32_t *record = &SR_GLOBAL(int32_t, 0x154167248ULL + 0x6C48ULL * i);
        SR_GLOBAL(int32_t, 0x150F55024ULL + i * 4) = i;
        for (int j = 0; j < 4; j++) {
            record[j] = (int32_t)nc_rand_below(9) - 1;
            record[780 + j] = nc_rand_below(4);
        }
    }
    for (int i = 0; i < 8; i++) {
        SR_GLOBAL(int32_t, 0x151E46230ULL + 0x8C24ULL * i) = nc_rand_below(80);
        for (int channel = 0; channel <= 5; channel += 5) {
            int page = (int)nc_rand_below(7) - 1;
            int entry = nc_rand_below(9);
            uint64_t slot = 0xC02018ULL + 24 * i;
            channel_int(channel, slot) = page;
            channel_int(channel, slot + 4) = entry;
            if (page >= 0)
                channel_int(channel, 0x3008ULL * page + 0x1C + 12 * entry) = (int32_t)nc_rand();
        }
    }
    for (int channel = 0; channel <= 5; channel += 5) {
        channel_int(channel, 0xC6201C) = n % 13 == channel;
        channel_int(channel, 0xC) = (int32_t)nc_rand();
        SR_GLOBAL(int32_t, 0x183E98C04ULL + 4 * channel) = nc_rand_below(16);
    }

    draw_shadow_pass();
    nc_line("camera %016llx", (unsigned long long)nc_hash(renderer_camera, sizeof(RendererCamera)));
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    for (int i = 0; i < WORLD_BLOCK_RECORD_CAPACITY; i++)
        world_block_records[i].active = 0;
#ifdef NC_NATIVE
    nc_redirect(0x140253F60, (void *)allocate);
    nc_redirect(0x14023ACE4, (void *)release);
#endif
    fake_gl();
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed((uint64_t)n * 19 + 11);
        memset(pool, 0x99, sizeof pool);
        alloc_count = 0;
        nc_line("case %d", n);
        recording = 1;
        switch (n % 4) {
        case 0: test_mipmaps(n); break;
        case 1: test_mesh(n, 0); break;
        case 2: test_shadows(n); break;
        case 3: test_shadow_pass(n); break;
        }
        for (unsigned i = 0; i < alloc_count; i++)
            nc_line("  bytes %u %016llx", i + 1, (unsigned long long)nc_hash(pool[i], sizeof pool[0]));
        alloc_count = 0;
        memset(pool, 0x99, sizeof pool);
        test_mesh(n, 1);
        recording = 0;
        for (unsigned i = 0; i < alloc_count; i++)
            nc_line("  bytes %u %016llx", i + 1, (unsigned long long)nc_hash(pool[i], sizeof pool[0]));
    }
    return 0;
}
