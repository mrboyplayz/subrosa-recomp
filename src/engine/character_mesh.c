#include <string.h>
#include "arith.h"
#include "character_mesh.h"
#include "gl.h"
#include "math3d.h"
#include "model_draw.h"

extern int64_t crt_sprintf(char *output, const char *format, ...);
extern int64_t crt_fopen(const char *path, const char *mode);
extern int64_t crt_fclose(int64_t file);
extern double sub_1401449C0(int model, int flat);

typedef struct MeshBone {
    float offset[3], position[3], origin[3], rotation[9];
} MeshBone;

typedef struct SourceVertex {
    float position[3], offsets[16][3], weights[16], uv[2];
} SourceVertex;

typedef struct WeightedVertex {
    float position[3];
    int32_t count, bones[4];
    float offsets[4][3], weights[4], uv[2];
} WeightedVertex;

typedef struct SkinVertex {
    float position[3], uv[2], normal[3];
    int32_t bones[4];
    float weights[4];
} SkinVertex;

_Static_assert(sizeof(MeshBone) == 72, "bone stride");
_Static_assert(sizeof(SourceVertex) == 276, "source vertex stride");
_Static_assert(sizeof(WeightedVertex) == 104, "weighted vertex stride");
_Static_assert(sizeof(SkinVertex) == 64, "skin vertex stride");

#define read_mesh ((size_t (*)(void *, size_t, size_t, int64_t))SR_GLOBAL(void *, 0x1862AE008ULL))
#define bone_count SR_GLOBAL(int32_t, 0x169CBACC8ULL)
#define bones_table (&SR_GLOBAL(MeshBone, 0x169CBACCCULL))
#define source_count SR_GLOBAL(int32_t, 0x1699AACC0ULL)
#define source_vertices (&SR_GLOBAL(SourceVertex, 0x1699AACC4ULL))
#define weighted_vertices (&SR_GLOBAL(WeightedVertex, 0x169BD2CC4ULL))
#define face_count SR_GLOBAL(int32_t, 0x169CA2CC4ULL)
#define corners (&SR_GLOBAL(int32_t, 0x169CA2CC8ULL))

static void read_character_vertices(int64_t file)
{
    read_mesh(&bone_count, 4, 1, file);
    for (int i = 0; i < bone_count; i++) {
        float *offset = bones_table[i].offset;
        read_mesh(offset, 4, 3, file);
        for (int k = 0; k < 3; k++)
            offset[k] *= 1.125f;
    }
    read_mesh(&source_count, 4, 1, file);
    for (int i = 0; i < source_count; i++) {
        SourceVertex *source = &source_vertices[i];
        read_mesh(source->position, 4, 3, file);
        for (int j = 0; j < bone_count; j++) {
            read_mesh(source->offsets[j], 4, 3, file);
            for (int k = 0; k < 3; k++)
                source->offsets[j][k] *= 1.125f;
            read_mesh(&source->weights[j], 4, 1, file);
        }
        read_mesh(source->uv, 4, 2, file);
        WeightedVertex *vertex = &weighted_vertices[i];
        memcpy(vertex->position, source->position, sizeof vertex->position);
        memcpy(vertex->uv, source->uv, sizeof vertex->uv);
        vertex->count = 0;
        float sum = 0.0f;
        for (int j = 0; j < bone_count && vertex->count < 4; j++) {
            if (!(source->weights[j] > 0.0f))
                continue;
            int slot = vertex->count++;
            vertex->bones[slot] = j;
            memcpy(vertex->offsets[slot], source->offsets[j], sizeof vertex->offsets[slot]);
            vertex->weights[slot] = source->weights[j];
            sum += vertex->weights[slot];
        }
        if (vertex->count) {
            float inverse = 1.0f / sum;
            for (int slot = 0; slot < vertex->count; slot++)
                vertex->weights[slot] *= inverse;
        }
    }
    read_mesh(&face_count, 4, 1, file);
    for (int i = 0; i < face_count; i++)
        for (int j = 0; j < 3; j++)
            read_mesh(&corners[3 * i + j], 4, 1, file);
}

static float bone_coordinate(const MeshBone *bone, const float offset[3], int k)
{
    const float *r = bone->rotation;
    return (offset[2] * r[k + 6] + offset[0] * r[k]) + (offset[1] * r[k + 3] + bone->position[k]);
}

static void prepare_bind_pose(void)
{
    static const float identity[] = {1,0,0, 0,1,0, 0,0,1};
    bones_table[0].position[0] = 0;
    bones_table[0].position[1] = -0.1875f;
    bones_table[0].position[2] = 0.0625f;
    for (int i = 0; i < 16; i++) {
        MeshBone *bone = &bones_table[i];
        memcpy(&SR_GLOBAL(float, 0x18329E55CULL + 312 * i), identity, sizeof identity);
        memcpy(bone->rotation, identity, sizeof identity);
        /* The shipping binary anchors both shoulders to the live pose. */
        if (i == 4 || i == 7) {
            const float *pose = &SR_GLOBAL(float, 0x18329E52CULL + 312 * i);
            for (int k = 0; k < 3; k++)
                bone->position[k] = pose[k] + identity[3 + k] * 0.1640625f;
        }
        if (!i || i == 4 || i == 7) {
            memcpy(bone->origin, bone->position, sizeof bone->origin);
            continue;
        }
        int parent = SR_GLOBAL(int, 0x18399DEE0ULL + 100 * i);
        float offset[3];
        memcpy(offset, bone->offset, sizeof offset);
        if (i == 5 || i == 6 || i == 8 || i == 9) {
            math_vec3_normalize(offset, offset);
            for (int k = 0; k < 3; k++)
                offset[k] *= 0.328125f;
        }
        for (int k = 0; k < 3; k++)
            bone->position[k] = bone_coordinate(&bones_table[parent], offset, k);
        memcpy(bone->origin, bone->position, sizeof bone->origin);
    }
    for (int i = 0; i < source_count; i++) {
        WeightedVertex *vertex = &weighted_vertices[i];
        float position[3] = {0};
        for (int j = 0; j < vertex->count; j++) {
            const MeshBone *bone = &bones_table[vertex->bones[j]];
            for (int k = 0; k < 3; k++)
                position[k] += bone_coordinate(bone, vertex->offsets[j], k) * vertex->weights[j];
        }
        memcpy(vertex->position, position, sizeof position);
    }
}

static void prepare_static_mesh(int slot)
{
    SR_GLOBAL(int, 0x16A7DBDA0ULL) = source_count;
    for (int i = 0; i < source_count; i++)
        memcpy(&SR_GLOBAL(float, 0x16A7DBDA8ULL + 12 * i), source_vertices[i].position, 12);
    SR_GLOBAL(int, 0x16A91BDA8ULL) = face_count;
    for (int i = 0; i < face_count; i++) {
        SR_GLOBAL(int, 0x16ABD3DB0ULL + 4 * i) = -2;
        for (int j = 0; j < 3; j++) {
            int corner = 3 * i + j;
            int source = corners[corner];
            SR_GLOBAL(int, 0x16A91BDACULL + 4 * corner) = source;
            memcpy(&SR_GLOBAL(float, 0x16AB13DB0ULL + 8 * corner), source_vertices[source].uv, 8);
        }
    }
    sub_1401449C0(SR_GLOBAL(int, 0x183EBC144ULL + 4 * slot), 0);
}

static void skin_vertex(SkinVertex *out, const WeightedVertex *source, const float normal[3])
{
    memcpy(out->position, source->position, sizeof out->position);
    memcpy(out->uv, source->uv, sizeof out->uv);
    memcpy(out->normal, normal, sizeof out->normal);
    float v = out->uv[1];
    if (v >= 0.9375f && v < 1.0f)
        out->uv[0] = 16.5f;
    if ((v >= 0.625f && v < 0.6875f) || (v >= 0.375f && v < 0.4375f && out->uv[0] < 0.3125f))
        out->uv[0] = 17.5f;
    if (v >= 0.5f && v < 0.5625f)
        out->uv[0] = 18.5f;
    memset(out->bones, 0, sizeof out->bones);
    memset(out->weights, 0, sizeof out->weights);
    out->weights[0] = 1.0f;
    for (int i = 0; i < source->count; i++) {
        out->bones[i] = source->bones[i];
        out->weights[i] = source->weights[i];
    }
}

/* 0x1400E8580 */
void character_load_mesh(int slot, const char *name)
{
    char path[512];
    crt_sprintf(path, "data/model/%s.cmc", name);
    int64_t file = crt_fopen(path, "rb");
    if (file) {
        char magic[4];
        int32_t version = 0;
        read_mesh(magic, 1, 4, file);
        read_mesh(&version, 4, 1, file);
        if (version != 2) {
            crt_fclose(file);
            return;
        }
        read_character_vertices(file);
        crt_fclose(file);
    }
    /* The missing-file path rebuilds the last mesh still in scratch storage. */
    prepare_bind_pose();
    prepare_static_mesh(slot);
    uint64_t offset = 0xC018CULL * slot;
    for (int i = 0; i < 16; i++) {
        float *bind = &SR_GLOBAL(float, 0x166A649CCULL + offset + 24 * i);
        memcpy(bind, bones_table[i].origin, 12);
        memcpy(bind + 3, bones_table[i].offset, 12);
    }
    int *count = &SR_GLOBAL(int, 0x1669A49C0ULL + offset);
    SR_GLOBAL(int, 0x1669A49C4ULL + offset) = 16;
    *count = 0;
    SkinVertex *vertices = &SR_GLOBAL(SkinVertex, 0x1669A49C8ULL + offset);
    for (int i = 0; i < face_count; i++) {
        int *face = corners + 3 * i;
        float normal[3];
        math_triangle_normal(normal, weighted_vertices[face[0]].position,
                             weighted_vertices[face[1]].position, weighted_vertices[face[2]].position);
        for (int j = 0; j < 3; j++) {
            WeightedVertex *source = &weighted_vertices[face[j]];
            if (slot == 22 || slot == 23)
                source->position[2] -= 0.015625f;
            SkinVertex *out = &vertices[*count];
            skin_vertex(out, source, normal);
            memcpy(&SR_GLOBAL(int, 0x166A249C8ULL + offset + 16 * *count), out->bones, sizeof out->bones);
            memcpy(&SR_GLOBAL(float, 0x166A449C8ULL + offset + 16 * *count), out->weights, sizeof out->weights);
            ++*count;
        }
    }
    int buffer = SR_GLOBAL(int, 0x183E987C4ULL + 4 * slot);
    glBindBuffer(GL_ARRAY_BUFFER, model_buffers[2 * buffer]);
    glBufferData(GL_ARRAY_BUFFER, *count * sizeof *vertices, vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}
