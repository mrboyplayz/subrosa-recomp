// NC_WRAPPERS: 14011DA50 14011DDB0
#include <string.h>

#include "gl.h"
#include "gpu_buffers.h"
#include "nc.h"
#include "renderer.h"
#include "texture_solid.h"

#ifdef NC_NATIVE
#define queue_marks(record) ((void (*)(int))NC_ADDR(0x14011DA50))(record)
#define draw_materials(record, mode) ((void (*)(int, int))NC_ADDR(0x14011DDB0))(record, mode)
#elif defined(NC_CLIENT_WRAPPERS)
void sub_14011DA50(int);
long long sub_14011DDB0(int, int);
#define queue_marks sub_14011DA50
#define draw_materials sub_14011DDB0
#else
#define queue_marks gpu_queue_block_marks
#define draw_materials gpu_draw_block_materials
#endif

#define word(address) SR_GLOBAL(int32_t, address)
#define texture_slot(material, channel) word(0x183EBC404ULL + 16ULL * (material) + 4ULL * (channel))
#define channel(c, offset) word(0x189F0EF80ULL + 0xC62020ULL * (c) + (offset))
#define mesh_block(mesh, start) (&word((start) + 0x8C24ULL * (mesh)))
#define mark_count word(0x1841FA224ULL)
#define mark_queue ((uint8_t *)&word(0x1841FA228ULL))

static void texture(GLenum target, GLuint id) { nc_line("texture %x %u", target, id); }
static void active(GLenum texture_unit) { nc_line("active %x", texture_unit); }
static void attrib(GLuint id, GLint size, GLenum type, GLboolean norm, GLsizei stride, const void *offset)
{
    nc_line("attribute %u %d %x %u %d %p", id, size, type, norm, stride, offset);
}
static void draw(GLenum mode, GLsizei count, GLenum type, const void *offset, GLint base)
{
    nc_line("draw %x %d %x %p %d", mode, count, type, offset, base);
}

static void init_mesh(int mesh, int n)
{
    int32_t *materials = mesh_block(mesh, 0x151E48E3CULL);
    materials[0] = nc_rand_below(8);
    for (int i = 0; i < materials[0]; i++) {
        materials[1 + 3 * i] = (int32_t)(0x88122100u | nc_rand_below(12));
        materials[2 + 3 * i] = nc_rand();
        materials[3 + 3 * i] = nc_rand();
    }
    int32_t *marks = mesh_block(mesh, 0x151E49A44ULL);
    marks[0] = nc_rand_below(8);
    for (int i = 0; i < marks[0]; i++) {
        int32_t *mark = &marks[1 + 21 * i];
        mark[0] = nc_rand_below(4);
        for (int k = 0; k < 12; k++) {
            float value = nc_float_plain(-1000, 1000);
            memcpy(mark + 6 + k, &value, sizeof value);
        }
    }
    for (int c = 0; c <= 3; c += 3) {
        int page = c == 0 && n % 5 == 0 ? -1 : nc_rand_below(10);
        int entry = nc_rand_below(40);
        channel(c, 0xC02018ULL + 24 * mesh) = page;
        channel(c, 0xC0201CULL + 24 * mesh) = entry;
        if (page >= 0)
            channel(c, 0x3008ULL * page + 0x1CULL + 12 * entry) = nc_rand();
    }
}

int main(void)
{
    nc_map_image();
    *(void **)slot_glBindTexture = texture;
    *(void **)slot_glActiveTexture = active;
    *(void **)slot_glVertexAttribPointer = attrib;
    *(void **)slot_glDrawElementsBaseVertex = draw;
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n);
        for (int i = 0; i < 12; i++) {
            texture_slot(i, 0) = 2 * i;
            texture_slot(i, 1) = 2 * i + 1;
            word(0x1A4CFFCF4ULL + 0xB8ULL * i) = n % 5 == 0 || nc_rand_below(4) == 0;
        }
        for (int i = 0; i < 24; i++)
            texture_records[i].gl_name = nc_rand();
        word(0x1A4CFF820ULL) = n % 12;
        channel(0, 0xC6201C) = n % 9 == 0;
        channel(3, 0xC6201C) = n % 7 == 0;
        channel(0, 12) = nc_rand();
        channel(3, 12) = nc_rand();
        for (int mesh = 0; mesh < 7; mesh++)
            init_mesh(mesh, n + mesh);
        int record = n % 8;
        int32_t *slots = &word(0x154167248ULL + 0x6C48ULL * record);
        for (int i = 0; i < 4; i++) {
            slots[i] = (int32_t)nc_rand_below(8) - 1;
            slots[780 + i] = nc_rand_below(4);
        }

        for (int i = 0; i < 3; i++)
            SR_GLOBAL(float, 0x183F7C544ULL + 4 * i) = nc_float_plain(-2000, 2000);
        renderer_batch->vertex_count = nc_rand();
        renderer_batch->floats_per_vertex = nc_rand();
        int start = n % 7 == 0 ? 0x4000 - n % 4 : nc_rand_below(70);
        mark_count = start;
        memset(mark_queue + 68 * start, 0x45, 68 * 30);
        nc_line("case %d", n);
        queue_marks(record);
        nc_line("queue %d %d %d %016llx", mark_count, renderer_batch->vertex_count, renderer_batch->floats_per_vertex,
                (unsigned long long)nc_hash(mark_queue + 68 * start, 68 * 30));
        draw_materials(record, n % 3 - 1);
    }
    return 0;
}
