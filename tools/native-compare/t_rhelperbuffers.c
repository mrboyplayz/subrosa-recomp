// NC_WRAPPERS: 1400C2DB0
/* Buffer pool reset and GL allocation, with recording GL slots and SDL. */
#include <string.h>
#include "nc.h"
#include "gl.h"
#include "memory.h"
#include "gpu_buffers.h"

#define POOLS (&SR_GLOBAL(unsigned char, 0x189F0EF80ULL))
#define INDICES (&SR_GLOBAL(int32_t, 0x183E98C04ULL))
#define SCRATCH_INDEX SR_GLOBAL(int32_t, 0x183E98C20ULL)
#define HANDLES (&SR_GLOBAL(int32_t, 0x183E9B0C0ULL))
#define FAILED SR_GLOBAL(int32_t, 0x160FC47C0ULL)
#define TARGET SR_GLOBAL(int32_t, 0x18F5BD060ULL)
#define CHANNEL_SIZE 0xC62020
#define ALLOCATION_OFFSET 0xC02018
#define CHANNEL_COUNT 6
#define PAGE_SIZE 0x3008
#define ALLOCATION_SIZE 24
#define ALLOCATION_COUNT 0x4000

static int mismatch;

static void bind_buffer(GLenum target, GLuint buffer)
{
    nc_line("glBindBuffer %08x %u", target, buffer);
}
static void buffer_data(GLenum target, GLsizeiptr size, const void *data, GLenum usage)
{
    nc_line("glBufferData %08x %lld %p %08x", target, (long long)size, data, usage);
}
static void buffer_parameter(GLenum target, GLenum pname, GLint *out)
{
    *out = mismatch ? 12345 : (target == GL_ELEMENT_ARRAY_BUFFER ? 64 * 0x80000 : 128 * 0x80000);
    nc_line("glGetBufferParameteriv %08x %08x -> %d", target, pname, *out);
}
static int message_box(uint32_t flags, const char *title, const char *message, void *window)
{
    nc_line("SDL_ShowSimpleMessageBox %u %s %s %p", flags, title, message, window);
    return 17;
}

static void install(void)
{
    SR_GLOBAL(void *, 0x140404170ULL) = (void *)bind_buffer;
    SR_GLOBAL(void *, 0x140404190ULL) = (void *)buffer_data;
    *(void **)slot_glGetBufferParameteriv = (void *)buffer_parameter;
}

#ifndef NC_NATIVE
int SDL_ShowSimpleMessageBox(uint32_t flags, const char *title, const char *message, void *window)
{
    return message_box(flags, title, message, window);
}
#endif

#ifdef NC_NATIVE
#define call_init() ((void (*)(uintptr_t, uintptr_t, uintptr_t))NC_ADDR(0x1400C2DB0))(0, 0, 0)
#elif defined(NC_CLIENT_WRAPPERS)
long long sub_1400C2DB0(long long, long long, long long);
#define call_init() sub_1400C2DB0(0, 0, 0)
#else
#define call_init() gpu_buffer_pools_init()
#endif

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
#ifdef NC_NATIVE
    nc_bind_import("SDL2.dll", "SDL_ShowSimpleMessageBox", message_box);
#endif
    nc_map_image();
    for (int channel = 0; channel < CHANNEL_COUNT; channel++) {
        unsigned char *pool = POOLS + channel * CHANNEL_SIZE;
        nc_save(pool, 128 * PAGE_SIZE + 0x20);
        nc_save(pool + ALLOCATION_OFFSET, CHANNEL_SIZE - ALLOCATION_OFFSET);
    }
    nc_save(&SCRATCH_INDEX, sizeof SCRATCH_INDEX);
    nc_save(INDICES, 24);
    nc_save(HANDLES, 256);
    nc_save(&FAILED, 4);
    nc_save(&TARGET, 4);
    nc_save((void *)0x140404170ULL, 8);
    nc_save((void *)0x140404190ULL, 8);
    nc_save((void *)0x1404041B8ULL, 8);
    nc_save(slot_glBindBuffer, 8);
    nc_save(slot_glBufferData, 8);
    nc_save(slot_glGetBufferParameteriv, 8);
    for (int n = 0; n < nc_cases(1200); n++) {
        nc_seed((uint64_t)n * 31 + 1);
        nc_restore();
        install();
        int32_t seed = (int32_t)nc_rand();
        for (int channel = 0; channel < CHANNEL_COUNT; channel++) {
            unsigned char *pool = POOLS + channel * CHANNEL_SIZE;
            for (int page = 0; page <= 128; page++) {
                int32_t *state = (int32_t *)(pool + page * PAGE_SIZE + 0x14);
                state[0] = seed;
                state[1] = seed;
                state[2] = seed;
            }
            *(int32_t *)(pool + 4) = n % 3 == 0 ? 1 : (n % 3 == 1 ? 0 : ((n + channel) & 1));
            *(int32_t *)(pool + CHANNEL_SIZE - 4) = seed;
            for (int entry = 0; entry < ALLOCATION_COUNT; entry++) {
                int32_t *allocation = (int32_t *)(pool + ALLOCATION_OFFSET + entry * ALLOCATION_SIZE);
                allocation[0] = seed;
                allocation[1] = seed;
            }
        }
        SCRATCH_INDEX = (int32_t)nc_rand_below(32);
        for (int i = 0; i < CHANNEL_COUNT; ++i)
            INDICES[i] = (int32_t)nc_rand_below(32);
        for (int i = 0; i < 64; ++i)
            HANDLES[i] = (int32_t)nc_rand_below(10000);
        FAILED = (int32_t)nc_rand();
        mismatch = n % 4 == 0;
        call_init();
        nc_line("case %d mismatch %d failed %08x target %08x", n, mismatch, (uint32_t)FAILED, (uint32_t)TARGET);
        for (int channel = 0; channel < CHANNEL_COUNT; channel++) {
            const unsigned char *pool = POOLS + channel * CHANNEL_SIZE;
            uint32_t page_state[129][3];
            for (int page = 0; page <= 128; page++)
                memcpy(page_state[page], pool + page * PAGE_SIZE + 0x14, sizeof page_state[page]);
            nc_line("  pool %d header %016llx pages %016llx allocations %016llx", channel,
                    (unsigned long long)nc_hash(pool, 0x14),
                    (unsigned long long)nc_hash(page_state, sizeof page_state),
                    (unsigned long long)nc_hash(pool + ALLOCATION_OFFSET, CHANNEL_SIZE - ALLOCATION_OFFSET));
        }
    }
    return 0;
}
