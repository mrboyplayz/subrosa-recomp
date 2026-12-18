// NC_WRAPPERS: 14011E090 140193FE0 1401941F0
/* Block mesh drawing and stream allocation. Every GL call records its
 * arguments. Small mesh/page/entry indices exercise the success and failure
 * branches; the surrounding words are hashed to catch wrong offsets. */
#include <string.h>
#include "nc.h"
#include "gl.h"
#include "gpu_buffers.h"

#define GPU_CHANNEL_BYTES 0xC62020ULL
#define GPU_PAGE_BYTES 0x3008ULL
#define GPU_RECORD_BYTES 0x6C48ULL

static void gl_vertex_attrib_pointer(GLuint i, GLint size, GLenum type, GLboolean norm, GLsizei stride, const void *p)
{
    nc_line("glVertexAttribPointer %u %d %#x %u %d %lld", i, size, type, norm, stride, (long long)(intptr_t)p);
}
static void gl_draw_elements(GLenum mode, GLsizei count, GLenum type, const void *p)
{
    nc_line("glDrawElements %#x %d %#x %lld", mode, count, type, (long long)(intptr_t)p);
}
static void gl_bind_buffer(GLenum target, GLuint name) { nc_line("glBindBuffer %#x %u", target, name); }
static void gl_buffer_sub_data(GLenum target, GLintptr offset, GLsizeiptr size, const void *data)
{
    nc_line("glBufferSubData %#x %lld %lld %016llx", target, (long long)offset, (long long)size,
            (unsigned long long)nc_hash(data, (size_t)size));
}
static void gl_copy_buffer_sub_data(GLenum read, GLenum write, GLintptr ro, GLintptr wo, GLsizeiptr size)
{
    nc_line("glCopyBufferSubData %#x %#x %lld %lld %lld", read, write, (long long)ro, (long long)wo, (long long)size);
}

#ifdef NC_NATIVE
#define draw(r) ((void (*)(int))NC_ADDR(0x14011E090))(r)
#define append(c,m,p,s) ((int64_t (*)(int,int,const void *,int32_t))NC_ADDR(0x140193FE0))(c,m,p,s)
#define release(c,m) ((void (*)(int,int))NC_ADDR(0x1401941F0))(c,m)
#elif defined(NC_CLIENT_WRAPPERS)
void sub_14011E090(int);
int64_t sub_140193FE0(int,int,int64_t,int);
void sub_1401941F0(int,int);
#define draw sub_14011E090
#define append(c,m,p,s) sub_140193FE0(c,m,(int64_t)(p),s)
#define release sub_1401941F0
#else
#define draw gpu_draw_block_meshes
#define append gpu_mesh_append
#define release gpu_mesh_release
#endif

extern char slot_glBindBuffer[] __asm__("glBindBuffer");
extern char slot_glBufferSubData[] __asm__("glBufferSubData");
extern char slot_glCopyBufferSubData[] __asm__("glCopyBufferSubData");
extern char slot_glVertexAttribPointer[] __asm__("glVertexAttribPointer");
static void install_gl(void)
{
    *(void **)slot_glBindBuffer = (void *)gl_bind_buffer;
    *(void **)slot_glBufferSubData = (void *)gl_buffer_sub_data;
    *(void **)slot_glCopyBufferSubData = (void *)gl_copy_buffer_sub_data;
    *(void **)slot_glVertexAttribPointer = (void *)gl_vertex_attrib_pointer;
    SR_GLOBAL(void *, 0x1404044A8ULL) = gl_vertex_attrib_pointer;
    SR_GLOBAL(void *, 0x140404010ULL) = gl_draw_elements;
    SR_GLOBAL(void *, 0x140404170ULL) = gl_bind_buffer;
    SR_GLOBAL(void *, 0x140404198ULL) = gl_buffer_sub_data;
    SR_GLOBAL(void *, 0x1404047B0ULL) = gl_copy_buffer_sub_data;
}

static uint32_t *allocation(int channel, int mesh)
{
    return (uint32_t *)NC_ADDR(0x18AB10F98ULL + GPU_CHANNEL_BYTES * (uint64_t)channel + 24ULL * (uint64_t)mesh);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    nc_save(NC_ADDR(0x189F0EF80ULL), GPU_CHANNEL_BYTES * 4);
    nc_save(NC_ADDR(0x154167248ULL), GPU_RECORD_BYTES * 2);
    nc_save(NC_ADDR(0x151E46230ULL), 0x8C24ULL * 32);
    nc_save(NC_ADDR(0x183E98C00ULL), 0x2600);
    nc_save(NC_ADDR(0x18E8FB038ULL), 24 * 8);
    nc_save(NC_ADDR(0x18DCF9020ULL), GPU_CHANNEL_BYTES);
    install_gl();
    for (int n = 0; n < nc_cases(2000); n++) {
        nc_seed((uint64_t)n);
        nc_restore();
        install_gl();
        uint8_t payload[256];
        for (int k = 0; k < 256; k++) payload[k] = (uint8_t)nc_rand();

        for (int c = 0; c < 4; c++) {
            uint32_t *mesh = (uint32_t *)NC_ADDR(0x189F0EF80ULL + GPU_CHANNEL_BYTES * c);
            mesh[4] = 3;
            int stride = (n % 9 == 0) ? 0x100 : 0x100 + (int)nc_rand_below(0x100);
            if (n == 1 || n == 2) stride = 0x100;
            if (n == 3 || n == 4) stride = 0x400;
            mesh[2] = 2 + (int)nc_rand_below(4);
            for (int p = 0; p < 8; p++) {
                uint32_t *page = mesh + p * (GPU_PAGE_BYTES / 4);
                /* Only the channel header carries the GL target. Later
                   pages have an unused word at the same relative offset. */
                page[0] = p ? 0 : c < 3 ? GL_ARRAY_BUFFER : GL_ELEMENT_ARRAY_BUFFER;
                page[1] = 3;
                page[2] = 2 + (int)nc_rand_below(4);
                page[3] = (n == 1 || n == 2) ? 0x100 : 0x100 + (int)nc_rand_below(0x100);
                page[4] = (n == 1) ? 0 : (n == 2) ? 20 : (n == 3 && p == 0) ? 1000 : (n == 3) ? 0 : (n == 5 && p == 0) ? 1000 : (n == 5) ? 0 : (int32_t)nc_rand_below(200);
                page[5] = (n == 1) ? 0 : (n == 2) ? 20 : (n == 3 && p == 0) ? 1000 : (n == 3) ? 0 : (n == 4 && p == 4) ? 1 : (n == 5 && p == 0) ? 1000 : (n == 5) ? 0 : nc_rand_below(5);
                page[6] = (n == 1 || n == 2) ? 0 : (n == 3 && p == 0) ? 1 : (n == 3) ? 0 : (n == 4 && p == 4) ? 1 : (n == 5 && p == 0) ? 1 : (n == 5) ? 0 : nc_rand_below(3);
                for (int e = 0; e < 6; e++) {
                    page[7 + 3 * e] = (n == 1) ? 10 + e : (n == 2) ? 20 + e : (int32_t)nc_rand_below(100);
                    page[8 + 3 * e] = (n == 1 || n == 2) ? 5 + e : 1 + (int32_t)nc_rand_below(50);
                    page[9 + 3 * e] = (n == 3 && p == 0 && e == 0) ? 0 : (n == 3 && p == 0 && e == 1) ? 1 : e / 2;
                }
            }
            mesh[3] = stride;
            if (n == 2 || n == 3 || n == 4 || n == 5) mesh[2] = 2;
            for (int m = 0; m < 8; m++) {
                allocation(c,m)[0] = (n % 13 == 0 && m == 2) ? 4 : nc_chance(50) ? (uint32_t)-1 : nc_rand_below(2);
                allocation(c,m)[1] = (n % 13 == 0 && m == 2) ? 5 : nc_chance(50) ? (uint32_t)-1 : nc_rand_below(4);
                if (n == 1 || n == 3 || n == 5) { allocation(c,m)[0] = 0; allocation(c,m)[1] = 0; }
                if (n == 5) { allocation(c,m)[0] = 1; allocation(c,m)[1] = 0; }
                if (n == 2) { allocation(c,m)[0] = -1; allocation(c,m)[1] = -1; }
                if (n == 4) { allocation(c,m)[0] = 4; allocation(c,m)[1] = 5; }
            }
            if (n == 5 || n == 6) {
                /* Replace a mesh on page 1 while another follows it. Page 0
                   is full, and these cases select the two copy paths. */
                uint32_t *page = mesh + GPU_PAGE_BYTES / 4;
                mesh[2] = 3;
                mesh[5] = mesh[3] - 1;
                page[5] = 40;
                page[6] = 2;
                for (int entry = 0; entry < 2; entry++) {
                    page[7 + 3 * entry] = 20 * entry;
                    page[8 + 3 * entry] = 20;
                    page[9 + 3 * entry] = 1 + entry;
                    allocation(c, 1 + entry)[0] = 1;
                    allocation(c, 1 + entry)[1] = entry;
                }
            }
            *(int32_t *)NC_ADDR(0x18AB70F98ULL + GPU_CHANNEL_BYTES * c) = (int32_t)nc_rand_below(1000);
            *(int32_t *)NC_ADDR(0x18AB70F9CULL + GPU_CHANNEL_BYTES * c) = nc_chance(10);
            *(int32_t *)NC_ADDR(0x183E98C04ULL + 4ULL * c) = c;
        }
        SR_GLOBAL(int32_t, 0x183F7CBF4ULL) = (n % 3 == 0) ? 1 : 0;
        SR_GLOBAL(int32_t, 0x183E98C20ULL) = 3;
        for (int k = 0; k < 16; k++) SR_GLOBAL(int32_t, 0x183E9B0C0ULL + 8ULL * k) = 100 + k;
        SR_GLOBAL(int32_t, 0x18E95B038ULL) = (int32_t)nc_rand();
        SR_GLOBAL(int32_t, 0x18E95B03CULL) = 0;
        uint32_t *element_mesh = (uint32_t *)NC_ADDR(0x18DCF9020ULL);
        element_mesh[3] = 0x100 + (int)nc_rand_below(0x100);
        for (int p = 0; p < 3; p++) {
            uint32_t *page = element_mesh + p * (GPU_PAGE_BYTES / 4);
            page[0] = 0x8893;
            page[1] = 3;
            page[2] = 2 + (int)nc_rand_below(4);
            page[3] = 0x100 + (int)nc_rand_below(0x100);
            page[4] = (int32_t)nc_rand_below(200);
            page[5] = nc_rand_below(5);
            for (int e = 0; e < 6; e++) {
                page[7 + 3 * e] = (int32_t)nc_rand_below(100);
                page[8 + 3 * e] = 1 + (int32_t)nc_rand_below(50);
                page[9 + 3 * e] = e / 2;
            }
        }
        for (int m = 0; m < 8; m++) {
            uint32_t *a = (uint32_t *)NC_ADDR(0x18E8FB038ULL + 24ULL * m);
            a[0] = (n == 3 || m == 0) ? 0 : nc_chance(50) ? (uint32_t)-1 : nc_rand_below(2);
            a[1] = (n == 3 || m == 0) ? 0 : nc_rand_below(4);
        }
        for (int r = 0; r < 2; r++) {
            int32_t *words = (int32_t *)NC_ADDR(0x154167248ULL + GPU_RECORD_BYTES * r);
            for (int i = 0; i < 4; i++) {
                words[i] = (int32_t)nc_rand_below(8) - 1;
                words[780 + i] = nc_chance(80);
            }
        }
        for (int m = 0; m < 32; m++)
            *(int32_t *)NC_ADDR(0x151E46230ULL + 0x8C24ULL * m) = (int32_t)nc_rand_below(30) - 5;

        nc_line("n%d draw", n);
        draw((n & 1));
        int channel = n % 4;
        int mesh = (n / 4) % 8;
        int32_t size = (int32_t)nc_rand_below(80);
        if (n % 11 == 0) size = 0;
        if (n % 17 == 0) size = 0x100;
        if (n % 19 == 0) size = 0;
        if (n == 1) size = 0x100;
        if (n == 2 || n == 3) size = 236;
        if (n == 4) size = 2;
        if (n == 5 || n == 6) { mesh = 1; size = 16; }
        int64_t result = append(channel, mesh, payload, size);
        nc_line("append c%d m%d s%d -> %lld", channel, mesh, size, (long long)result);
        release(channel, mesh);
        nc_line("state %016llx %016llx %016llx %016llx %08x", (unsigned long long)nc_hash(NC_ADDR(0x189F0EF80ULL), GPU_CHANNEL_BYTES),
                (unsigned long long)nc_hash(NC_ADDR(0x189F0EF80ULL + GPU_CHANNEL_BYTES), GPU_CHANNEL_BYTES),
                (unsigned long long)nc_hash(NC_ADDR(0x189F0EF80ULL + GPU_CHANNEL_BYTES * 2), GPU_CHANNEL_BYTES),
                (unsigned long long)nc_hash(NC_ADDR(0x189F0EF80ULL + GPU_CHANNEL_BYTES * 3), GPU_CHANNEL_BYTES),
                (unsigned)SR_GLOBAL(int32_t, 0x183E98C20ULL));
    }
    return 0;
}
