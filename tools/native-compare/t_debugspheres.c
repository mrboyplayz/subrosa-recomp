// NC_WRAPPERS: 14014CBE0
#include <stdlib.h>
#include "gl.h"
#include "model_draw.h"
#include "nc.h"

static GLuint next_buffer;

#ifndef NC_NATIVE
int64_t sr_path_malloc(uint64_t size)
{
    return (intptr_t)malloc(size);
}
#endif

static void create(GLsizei count, GLuint *out)
{
    nc_line("allocate %d %td", count, (char *)out - (char *)indexed_meshes);
    for (int i = 0; i < count; i++)
        out[i] = next_buffer++;
}
static void bind(GLenum target, GLuint buffer) { nc_line("bind %x %u", target, buffer); }
static void upload(GLenum target, GLsizeiptr size, const void *data, GLenum hint)
{
    nc_line("upload %x %lld %x %016llx", target, (long long)size, hint,
            (unsigned long long)nc_hash(data, size));
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    nc_map_image();
    nc_redirect(0x14023ACF8, malloc);
    nc_redirect(0x14023ACE4, free);
    *(void **)slot_glGenBuffers = create;
    *(void **)slot_glBindBuffer = bind;
    *(void **)slot_glBufferData = upload;
    for (int i = 0; i < 7; i++) {
        indexed_meshes[i] = (IndexedMesh){
            .unknown_c = 0x31514100u + i,
            .unknown_1c = 0xC1335600u + i,
            .vertices = i & 1 ? malloc(4) : NULL,
            .indices = i & 2 ? malloc(4) : NULL,
        };
    }
    for (int n = 0; n < nc_cases(1000); n++) {
        nc_seed(n + 1);
        next_buffer = (GLuint)nc_rand();
        nc_line("case %d", n);
#ifdef NC_NATIVE
        ((void (*)(void))NC_ADDR(0x14014CBE0))();
#elif defined(NC_CLIENT_WRAPPERS)
        extern void sub_14014CBE0(void);
        sub_14014CBE0();
#else
        model_build_debug_spheres();
#endif
        for (int i = 0; i < 7; i++) {
            const IndexedMesh *mesh = &indexed_meshes[i];
            nc_line("mesh %d %u %u %d %d %08x %08x", i, mesh->vertex_buffer, mesh->index_buffer,
                    mesh->vertex_count, mesh->triangle_count, mesh->unknown_c, mesh->unknown_1c);
        }
    }
    for (int i = 0; i < 7; i++) {
        free(indexed_meshes[i].vertices);
        free(indexed_meshes[i].indices);
    }
    return 0;
}
