#include <string.h>
#include "arith.h"
#include "crt.h"
#include "gl.h"
#include "model_draw.h"

enum { SPHERE_LEVELS = 7 };

static void upload_sphere(IndexedMesh *mesh)
{
    glGenBuffers(1, &mesh->vertex_buffer);
    glGenBuffers(1, &mesh->index_buffer);
    glBindBuffer(GL_ARRAY_BUFFER, mesh->vertex_buffer);
    glBufferData(GL_ARRAY_BUFFER, mesh->vertex_count * sizeof *mesh->vertices, mesh->vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh->index_buffer);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh->triangle_count * sizeof *mesh->indices, mesh->indices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

static void sphere_edge_midpoint(float out[3], const float a[3], const float b[3])
{
    float x = a[0] + b[0], y = a[1] + b[1], z = a[2] + b[2];
    float length = sqrt_float((y * y + x * x) + z * z);
    if (is_zero_or_nan_quiet(length)) {
        out[0] = out[1] = out[2] = 0.0f;
        return;
    }
    float inverse = 1.0f / length;
    out[0] = x * inverse;
    out[1] = y * inverse;
    out[2] = z * inverse;
}

static void subdivide_sphere(IndexedMesh *mesh, const IndexedMesh *previous)
{
    crt_free(mesh->vertices);
    mesh->vertices = crt_malloc((previous->vertex_count + 3 * previous->triangle_count) * sizeof *mesh->vertices);
    crt_free(mesh->indices);
    mesh->indices = crt_malloc(4 * previous->triangle_count * sizeof *mesh->indices);
    mesh->vertex_count = previous->vertex_count;
    memcpy(mesh->vertices, previous->vertices, mesh->vertex_count * sizeof *mesh->vertices);
    mesh->triangle_count = 0;
    for (int triangle = 0; triangle < previous->triangle_count; triangle++) {
        const uint32_t *corners = previous->indices[triangle];
        const float *a = previous->vertices[corners[0]];
        const float *b = previous->vertices[corners[1]];
        const float *c = previous->vertices[corners[2]];
        uint32_t ab = mesh->vertex_count++;
        uint32_t bc = mesh->vertex_count++;
        uint32_t ca = mesh->vertex_count++;
        sphere_edge_midpoint(mesh->vertices[ab], a, b);
        sphere_edge_midpoint(mesh->vertices[bc], b, c);
        sphere_edge_midpoint(mesh->vertices[ca], c, a);
        const uint32_t faces[4][3] = {
            {corners[0], ab, ca}, {ca, bc, corners[2]}, {ca, ab, bc}, {ab, corners[1], bc},
        };
        memcpy(&mesh->indices[mesh->triangle_count], faces, sizeof faces);
        mesh->triangle_count += 4;
    }
}

/* 0x14014CBE0 */
void model_build_debug_spheres(void)
{
    static const float octahedron_vertices[][3] = {
        {0,1,0}, {0,0,1}, {-1,0,0}, {0,0,-1}, {1,0,0}, {0,-1,0},
    };
    static const uint32_t octahedron_indices[][3] = {
        {0,1,2}, {0,2,3}, {0,3,4}, {0,4,1},
        {2,1,5}, {3,2,5}, {4,3,5}, {1,4,5},
    };
    IndexedMesh *base = &indexed_meshes[0];
    base->vertex_count = sizeof octahedron_vertices / sizeof *octahedron_vertices;
    base->triangle_count = sizeof octahedron_indices / sizeof *octahedron_indices;
    crt_free(base->vertices);
    base->vertices = crt_malloc(sizeof octahedron_vertices);
    crt_free(base->indices);
    base->indices = crt_malloc(sizeof octahedron_indices);
    memcpy(base->vertices, octahedron_vertices, sizeof octahedron_vertices);
    memcpy(base->indices, octahedron_indices, sizeof octahedron_indices);
    upload_sphere(base);

    for (int level = 1; level < SPHERE_LEVELS; level++) {
        subdivide_sphere(&indexed_meshes[level], &indexed_meshes[level - 1]);
        upload_sphere(&indexed_meshes[level]);
    }
}
