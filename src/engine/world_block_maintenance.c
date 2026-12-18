#include "world_block_maintenance.h"
#include "math3d.h"

#include <math.h>
#include <string.h>

/* Existing client boundaries. Keep the lookup's full return on the setter's
 * missing-record path; only its low word identifies a valid record. */
extern int64_t sr_world_block_record_at(uint32_t layer, uint32_t x, uint32_t y, uint32_t z);
extern void sub_1401941F0(int channel, int mesh);
extern void sub_14000C4C0(uint32_t record);

/* 0x140012F30 */
uint32_t world_block_unknown_808_at(uint32_t layer, uint32_t x, uint32_t y, uint32_t z)
{
    int32_t record = (int32_t)sr_world_block_record_at(layer, x, y, z);
    if (record == -1)
        return 0;
    return world_block_records[record].unknown_808[WORLD_CELL_INDEX(x, y, z)];
}

/* 0x140017C40 */
uint64_t world_set_block_unknown_808(uint32_t layer, uint32_t x, uint32_t y, uint32_t z, uint32_t value)
{
    uint64_t result = (uint64_t)sr_world_block_record_at(layer, x, y, z);
    if ((int32_t)result == -1)
        return result;
    world_block_records[(int32_t)result].unknown_808[WORLD_CELL_INDEX(x, y, z)] = value;
    return value;
}

/* 0x140012940. Quarter is 0..3 at the callers. Detach both links before
 * releasing channels 0, 3 and 5, in that order. Invalid mesh IDs still
 * clear the record's link but do not release any channel. */
void world_release_block_mesh(uint32_t record, int32_t quarter)
{
    if (record >= WORLD_BLOCK_RECORD_CAPACITY)
        return;
    int32_t mesh = world_block_records[record].meshes[quarter];
    world_block_records[record].meshes[quarter] = -1;
    if ((uint32_t)mesh < 1024) {
        world_mesh_record_link((uint32_t)mesh) = -1;
        sub_1401941F0(0, mesh);
        sub_1401941F0(3, mesh);
        sub_1401941F0(5, mesh);
    }
}

/* 0x140017890. Preparation may change the record, so mesh links are read
 * afterwards. The active flag is checked only before preparation. */
void world_invalidate_block_meshes(uint32_t record)
{
    if (record >= WORLD_BLOCK_RECORD_CAPACITY || !world_block_records[record].active)
        return;
    sub_14000C4C0(record);
    for (int32_t quarter = 0; quarter < 4; ++quarter)
        world_release_block_mesh(record, quarter);
    world_block_records[record].unknown_6024 = 0;
    if (record == 1008)
        ++world_record_1008_counter;
}

/* 0x14012AF00. Clear per-round voxel damage and detach all cached meshes. */
void world_reset_block_meshes(void)
{
    for (uint32_t i = 0; i < WORLD_BLOCK_RECORD_CAPACITY; ++i) {
        WorldBlockRecord *record = &world_block_records[i];
        if (!record->active)
            continue;
        for (int cell = 0; cell < 512; ++cell) {
            uint32_t tag = record->unknown_3008[cell];
            if ((tag & 0xe0000000u) == 0x80000000u)
                record->unknown_3008[cell] = tag & 0xff00ffffu;
            record->gone[cell] = 0;
        }
        for (int quarter = 0; quarter < 4; ++quarter)
            world_release_block_mesh(i, quarter);
    }
}

void world_group_voxel_triangles(uint32_t *range_count)
{
    const int32_t triangle_count = SR_GLOBAL(int32_t, 0x15138B768ULL);
    const int32_t (*triangles)[3] =
        (const void *)&SR_GLOBAL(int32_t, 0x15138B76CULL);
    const int32_t *materials = &SR_GLOBAL(int32_t, 0x1513EB770ULL);
    int32_t (*sorted)[3] = (void *)&SR_GLOBAL(int32_t, 0x1513BB770ULL);
    uint32_t *sorted_count = &SR_GLOBAL(uint32_t, 0x1513BB76CULL);
    uint32_t (*ranges)[3] = (void *)(range_count + 1);

    *range_count = 0;
    *sorted_count = 0;
    for (int32_t material = 0; material < 256; ++material) {
        uint32_t *range = ranges[*range_count];
        /* Only the low byte is material; preserve the other record bytes. */
        *(uint8_t *)&range[0] = (uint8_t)material;
        range[1] = 0;
        range[2] = *sorted_count;
        for (int32_t triangle = 0; triangle < triangle_count; ++triangle) {
            if (materials[triangle] != material)
                continue;
            for (int axis = 0; axis < 3; ++axis)
                sorted[*sorted_count][axis] = triangles[triangle][axis];
            ++*sorted_count;
            ++range[1];
        }
        if (range[1])
            ++*range_count;
    }
}

void world_pack_voxel_vertices(int32_t vertex_count)
{
    uint32_t (*packed)[16] = (void *)&SR_GLOBAL(uint32_t, 0x1510AB764ULL);
    const uint32_t (*const attributes[4])[3] = {
        (const void *)&SR_GLOBAL(uint32_t, 0x1511AB764ULL),
        (const void *)&SR_GLOBAL(uint32_t, 0x1511DB764ULL),
        (const void *)&SR_GLOBAL(uint32_t, 0x15120B764ULL),
        (const void *)&SR_GLOBAL(uint32_t, 0x15123B764ULL),
    };
    for (int32_t vertex = 0; vertex < vertex_count; ++vertex) {
        /* The last four words belong to other stages of the builder. */
        for (int attribute = 0; attribute < 4; ++attribute)
            for (int component = 0; component < 3; ++component)
                packed[vertex][3 * attribute + component] = attributes[attribute][vertex][component];
    }
}

void world_pack_voxel_adjacency(void)
{
    const int32_t triangle_count = SR_GLOBAL(int32_t, 0x15138B768ULL);
    const uint32_t (*indices)[3] = (const void *)&SR_GLOBAL(uint32_t, 0x15138B76CULL);
    const int32_t (*neighbors)[3] = (const void *)&SR_GLOBAL(int32_t, 0x15143B770ULL);
    uint32_t (*packed)[6] = (void *)&SR_GLOBAL(uint32_t, 0x15146B770ULL);

    for (int32_t triangle = 0; triangle < triangle_count; ++triangle) {
        for (int edge = 0; edge < 3; ++edge) {
            const uint32_t vertex = indices[triangle][edge];
            uint32_t opposite = vertex;
            int32_t neighbor = neighbors[triangle][edge];
            if (neighbor != -1) {
                uint32_t corner = packed[triangle][2 * edge + 1];
                if (corner > 2)
                    corner = 0;
                opposite = indices[neighbor][corner];
            }
            packed[triangle][2 * edge] = vertex;
            packed[triangle][2 * edge + 1] = opposite;
        }
    }
}

void world_store_voxel_mesh_parts(uint32_t *part_count)
{
    const int32_t count = SR_GLOBAL(int32_t, 0x15155CFB4ULL);
    const uint32_t (*scratch)[20] = (const void *)&SR_GLOBAL(uint32_t, 0x15155CFB8ULL);
    uint32_t (*parts)[21] = (void *)(part_count + 1);

    *part_count = (uint32_t)count;
    for (int32_t part = 0; part < count; ++part) {
        parts[part][0] = 1;
        for (int word = 0; word < 20; ++word)
            parts[part][word + 1] = scratch[part][word];
    }
}

/* The comparison uses a float subtraction followed by a double threshold. */
static int voxel_vertices_match(const float a[3], const float b[3])
{
    return fabs((double)(a[0] - b[0])) < 0.000099999997 &&
           fabs((double)(a[1] - b[1])) < 0.000099999997 &&
           fabs((double)(a[2] - b[2])) < 0.000099999997;
}

static void find_voxel_neighbors(int quarter)
{
    const int32_t count = SR_GLOBAL(int32_t, 0x15138B768ULL);
    const uint32_t (*indices)[3] = (const void *)&SR_GLOBAL(uint32_t, 0x15138B76CULL);
    const float (*positions)[3] = (const void *)&SR_GLOBAL(float, 0x1511AB764ULL);
    const uint32_t *x_cells = &SR_GLOBAL(uint32_t, 0x15129B764ULL);
    const uint32_t (*triangle_normals)[3] = (const void *)&SR_GLOBAL(uint32_t, 0x15140B770ULL);
    int32_t (*neighbors)[3] = (void *)&SR_GLOBAL(int32_t, 0x15143B770ULL);
    uint32_t (*corners)[6] = (void *)&SR_GLOBAL(uint32_t, 0x15146B770ULL);
    uint32_t (*edge_normals)[3][3] = (void *)&SR_GLOBAL(uint32_t, 0x1514CB770ULL);

    if (!quarter && count > 0)
        memset(neighbors, 0xff, (size_t)count * sizeof *neighbors);

    for (int32_t a = 0; a < count; ++a) {
        for (int32_t b = quarter ? a + 1 : 0; b < count; ++b) {
            if (a == b)
                continue;
            for (int edge_a = 0; edge_a < 3; ++edge_a) {
                if (neighbors[a][edge_a] != -1)
                    continue;
                uint32_t a0 = indices[a][edge_a];
                uint32_t a1 = indices[a][(edge_a + 1) % 3];
                for (int edge_b = 0; edge_b < 3; ++edge_b) {
                    if (neighbors[b][edge_b] != -1)
                        continue;
                    uint32_t b0 = indices[b][edge_b];
                    uint32_t b1 = indices[b][(edge_b + 1) % 3];
                    if (quarter && (x_cells[a0] != x_cells[b1] || x_cells[a1] != x_cells[b0]))
                        continue;
                    if (!voxel_vertices_match(positions[a0], positions[b1]) ||
                        !voxel_vertices_match(positions[a1], positions[b0]))
                        continue;

                    neighbors[a][edge_a] = b;
                    neighbors[b][edge_b] = a;
                    corners[a][2 * edge_a + 1] = (edge_b + 2) % 3;
                    corners[b][2 * edge_b + 1] = (edge_a + 2) % 3;
                    if (!quarter)
                        break;
                    /* The quarter builder continues through repeated edges in this pair. */
                    memcpy(edge_normals[a][edge_a], triangle_normals[b], sizeof triangle_normals[b]);
                    memcpy(edge_normals[b][edge_b], triangle_normals[a], sizeof triangle_normals[a]);
                }
            }
        }
    }
}

void world_find_voxel_neighbors(void)
{
    find_voxel_neighbors(0);
}

void world_find_voxel_quarter_neighbors(void)
{
    find_voxel_neighbors(1);
}

void world_triangulate_voxel_quads(void)
{
    const int32_t count = SR_GLOBAL(int32_t, 0x1512DB764ULL);
    const uint32_t (*quads)[4] = (const void *)&SR_GLOBAL(uint32_t, 0x1512DB768ULL);
    const uint32_t *quad_materials = &SR_GLOBAL(uint32_t, 0x15131B768ULL);
    const uint32_t (*vertex_normals)[3] = (const void *)&SR_GLOBAL(uint32_t, 0x1511DB764ULL);
    uint32_t (*triangles)[3] = (void *)&SR_GLOBAL(uint32_t, 0x15138B76CULL);
    uint32_t (*triangle_normals)[3] = (void *)&SR_GLOBAL(uint32_t, 0x15140B770ULL);
    uint32_t *materials = &SR_GLOBAL(uint32_t, 0x1513EB770ULL);
    uint32_t *triangle_count = &SR_GLOBAL(uint32_t, 0x15138B768ULL);

    for (int32_t quad = 0; quad < count; ++quad) {
        for (int side = 0; side < 2; ++side) {
            const uint32_t triangle = (*triangle_count)++;
            const uint32_t first = quads[quad][0];
            triangles[triangle][0] = first;
            triangles[triangle][1] = quads[quad][side + 1];
            triangles[triangle][2] = quads[quad][side + 2];
            memcpy(triangle_normals[triangle], vertex_normals[first], sizeof vertex_normals[first]);
            materials[triangle] = quad_materials[quad];
        }
    }
}

void world_emit_voxel_template_triangles(uint32_t count, uint32_t vertex_base,
                                         const uint32_t (*indices)[3],
                                         const int32_t *material_slots,
                                         const uint8_t material_lookup[8])
{
    uint32_t (*triangles)[3] = (void *)&SR_GLOBAL(uint32_t, 0x15138B76CULL);
    uint32_t *materials = &SR_GLOBAL(uint32_t, 0x1513EB770ULL);
    uint32_t *triangle_flags = &SR_GLOBAL(uint32_t, 0x1513FB770ULL);
    uint32_t *triangle_count = &SR_GLOBAL(uint32_t, 0x15138B768ULL);

    for (uint32_t i = 0; i < count; ++i) {
        const uint32_t triangle = (*triangle_count)++;
        for (int corner = 0; corner < 3; ++corner)
            triangles[triangle][corner] = vertex_base + indices[i][corner];
        int32_t slot = material_slots[i];
        materials[triangle] = slot >= 8 ? 0 : material_lookup[slot];
        triangle_flags[triangle] = 0;
    }
}

static int voxel_vertex_used(const uint32_t (*indices)[3], int32_t count, uint32_t vertex)
{
    for (int32_t i = 0; i < count; ++i)
        for (int corner = 0; corner < 3; ++corner)
            if (indices[i][corner] == vertex)
                return 1;
    return 0;
}

int32_t world_compact_voxel_vertices(int quarter)
{
    uint32_t (*const attributes[5])[3] = {
        (void *)&SR_GLOBAL(uint32_t, 0x1511AB764ULL),
        (void *)&SR_GLOBAL(uint32_t, 0x1511DB764ULL),
        (void *)&SR_GLOBAL(uint32_t, 0x15120B764ULL),
        (void *)&SR_GLOBAL(uint32_t, 0x15123B764ULL),
        (void *)&SR_GLOBAL(uint32_t, 0x15126B764ULL),
    };
    uint32_t (*indices)[3] = (void *)&SR_GLOBAL(uint32_t, 0x15138B76CULL);
    const int32_t triangle_count = SR_GLOBAL(int32_t, 0x15138B768ULL);
    int32_t *count = &SR_GLOBAL(int32_t, 0x1510AB760ULL);
    uint32_t *x_cells = &SR_GLOBAL(uint32_t, 0x15129B764ULL);
    uint32_t *used = &SR_GLOBAL(uint32_t, 0x1512CB764ULL);
    if (quarter) {
        if (*count > 0)
            memset(used, 0, (size_t)*count * sizeof *used);
        for (int32_t i = 0; i < triangle_count; ++i)
            for (int corner = 0; corner < 3; ++corner)
                used[indices[i][corner]] = 1;
    }

    for (int32_t vertex = 0; vertex < *count;) {
        if (quarter ? used[vertex] != 0 : voxel_vertex_used(indices, triangle_count, vertex)) {
            ++vertex;
            continue;
        }
        const int32_t last = --*count;
        if (vertex == last)
            break;
        for (int attribute = 0; attribute < 5; ++attribute)
            memcpy(attributes[attribute][vertex], attributes[attribute][last],
                   sizeof attributes[attribute][last]);
        if (quarter) {
            x_cells[vertex] = x_cells[last];
            used[vertex] = used[last];
        }
        for (int32_t i = 0; i < triangle_count; ++i)
            for (int corner = 0; corner < 3; ++corner)
                if (indices[i][corner] == (uint32_t)last)
                    indices[i][corner] = vertex;
    }
    return *count;
}

void world_record_voxel_vertex_count(int32_t vertex_count)
{
    int32_t *high_water = &SR_GLOBAL(int32_t, 0x16B27E3B8ULL);
    if (vertex_count > *high_water)
        *high_water = vertex_count;
}

void world_prepare_voxel_quarter_triangles(void)
{
    const int32_t quad_count = SR_GLOBAL(int32_t, 0x1512DB764ULL);
    const int32_t first_quad = SR_GLOBAL(int32_t, 0x15138B768ULL);
    const uint32_t (*indices)[3] = (const void *)&SR_GLOBAL(uint32_t, 0x15138B76CULL);
    const uint32_t (*vertex_normals)[3] = (const void *)&SR_GLOBAL(uint32_t, 0x1511DB764ULL);
    uint32_t (*triangle_normals)[3] = (void *)&SR_GLOBAL(uint32_t, 0x15140B770ULL);
    const uint32_t *quad_flags = &SR_GLOBAL(uint32_t, 0x15133B768ULL);
    uint32_t *triangle_flags = &SR_GLOBAL(uint32_t, 0x1513FB770ULL);
    int32_t (*neighbors)[3] = (void *)&SR_GLOBAL(int32_t, 0x15143B770ULL);
    uint32_t (*corners)[6] = (void *)&SR_GLOBAL(uint32_t, 0x15146B770ULL);
    uint32_t (*edge_normals)[3][3] = (void *)&SR_GLOBAL(uint32_t, 0x1514CB770ULL);
    int32_t *high_water = &SR_GLOBAL(int32_t, 0x151A84860ULL);

    if (quad_count > *high_water)
        *high_water = quad_count;
    world_triangulate_voxel_quads();
    const int32_t triangle_count = SR_GLOBAL(int32_t, 0x15138B768ULL);
    for (int32_t triangle = 0; triangle < triangle_count; ++triangle) {
        memset(neighbors[triangle], 0xff, sizeof neighbors[triangle]);
        memset(edge_normals[triangle], 0, sizeof edge_normals[triangle]);
        if (triangle < first_quad) {
            memcpy(triangle_normals[triangle], vertex_normals[indices[triangle][0]],
                   sizeof triangle_normals[triangle]);
            continue;
        }
        const int32_t quad_triangle = triangle - first_quad;
        const int second = quad_triangle & 1;
        const int edge = second ? 0 : 2;
        triangle_flags[triangle] = quad_flags[quad_triangle / 2];
        neighbors[triangle][edge] = triangle + (second ? -1 : 1);
        corners[triangle][2 * edge + 1] = second ? 1 : 2;
        memcpy(edge_normals[triangle][edge], triangle_normals[triangle],
               sizeof triangle_normals[triangle]);
    }
}

void world_commit_voxel_mesh_slot(int64_t slot_offset, int64_t record_link_index,
                                  uint32_t record, uint32_t quarter, uint32_t slot,
                                  int32_t vertex_count)
{
    int32_t *owner = &SR_GLOBAL(int32_t, 0x151E46224ULL + slot_offset);
    int32_t *owner_quarter = &SR_GLOBAL(int32_t, 0x151E46228ULL + slot_offset);
    int32_t *links = &SR_GLOBAL(int32_t, 0x154167248ULL);
    if (*owner != -1)
        links[6930LL * *owner + *owner_quarter] = -1;

    ++SR_GLOBAL(uint32_t, 0x16B27E3A8ULL);
    SR_GLOBAL(uint32_t, 0x16B27E3A4ULL) += vertex_count;
    *owner = record;
    *owner_quarter = quarter;
    links[record_link_index] = slot;
    uint32_t *next_slot = &SR_GLOBAL(uint32_t, 0x151E46220ULL);
    *next_slot = (*next_slot + 1) & 0x3ffu;

    int32_t *min_vertices = &SR_GLOBAL(int32_t, 0x16B27E3B0ULL);
    int32_t *max_vertices = &SR_GLOBAL(int32_t, 0x16B27E3ACULL);
    if (vertex_count > 0 && (!*min_vertices || *min_vertices > vertex_count))
        *min_vertices = vertex_count;
    if (*max_vertices < vertex_count)
        *max_vertices = vertex_count;

    uint32_t *x_cells = &SR_GLOBAL(uint32_t, 0x15129B764ULL);
    int32_t *vertex_links = &SR_GLOBAL(int32_t, 0x1512BB764ULL);
    for (int32_t vertex = 0; vertex < vertex_count; ++vertex) {
        x_cells[vertex] &= 0x00ffffffu;
        vertex_links[vertex] = -1;
    }
}

void world_emit_voxel_template_vertices(const WorldVoxelTemplateVertices *source, uint32_t count,
                                         const int32_t cell[3], const float block_origin[3],
                                         const float layer_origin[3], float scale, int quarter)
{
    float (*positions)[3] = (void *)&SR_GLOBAL(float, 0x1511AB764ULL);
    float (*normals)[3] = (void *)&SR_GLOBAL(float, 0x1511DB764ULL);
    float (*tangents)[3] = (void *)&SR_GLOBAL(float, 0x15120B764ULL);
    float (*texture)[3] = (void *)&SR_GLOBAL(float, 0x15123B764ULL);
    float (*colors)[3] = (void *)&SR_GLOBAL(float, 0x15126B764ULL);
    uint32_t *vertex_keys = &SR_GLOBAL(uint32_t, 0x15129B764ULL);
    uint32_t *vertex_count = &SR_GLOBAL(uint32_t, 0x1510AB760ULL);
    const int coordinate_bits = quarter ? 8 : 10;

    for (uint32_t i = 0; i < count; ++i) {
        const uint32_t vertex = (*vertex_count)++;
        uint32_t key = 0;
        for (int axis = 0; axis < 3; ++axis) {
            const float local = ((float)cell[axis] + source->positions[i][axis]) * scale;
            positions[vertex][axis] = layer_origin[axis] + (block_origin[axis] + local);
            key |= (uint32_t)(int32_t)local << (axis * coordinate_bits);
            if (quarter)
                key |= (uint32_t)(int32_t)(float)(source->normals[i][axis] + 1.0) << (24 + axis * 2);
            colors[vertex][axis] = 1.0f;
        }
        vertex_keys[vertex] = key;
        memcpy(normals[vertex], source->normals[i], sizeof normals[vertex]);
        memcpy(tangents[vertex], source->tangents[i], sizeof tangents[vertex]);
        memcpy(texture[vertex], source->uv[i], sizeof source->uv[i]);
        texture[vertex][2] = 0.0f;
    }
}

typedef struct VoxelModelInstance {
    uint32_t model;
    uint32_t parameter;
    uint32_t orientation;
    float position[3];
    float rotation[9];
} VoxelModelInstance;

typedef struct VoxelShapeInstance {
    uint32_t shape;
    uint32_t cell;
    uint32_t mask;
    uint32_t orientation;
    float position[3];
} VoxelShapeInstance;

_Static_assert(sizeof(VoxelModelInstance) == 60, "voxel model instance stride");
_Static_assert(sizeof(VoxelShapeInstance) == 28, "voxel shape instance stride");

uint32_t world_collect_voxel_quarter_objects(int64_t record_offset, int64_t slot_offset,
                                             int32_t first_y, const float block_origin[3],
                                             const float layer_origin[3], float scale)
{
    const int32_t *model_words = &SR_GLOBAL(int32_t, 0x154165A48ULL + record_offset);
    const uint32_t *shape_words = &SR_GLOBAL(uint32_t, 0x154166248ULL + record_offset);
    const uint32_t *shape_masks = &SR_GLOBAL(uint32_t, 0x154166A48ULL + record_offset);
    uint32_t *model_count = &SR_GLOBAL(uint32_t, 0x151E46234ULL + slot_offset);
    uint32_t *shape_count = &SR_GLOBAL(uint32_t, 0x151E48038ULL + slot_offset);
    VoxelModelInstance *models = (void *)&SR_GLOBAL(uint32_t, 0x151E46238ULL + slot_offset);
    VoxelShapeInstance *shapes = (void *)&SR_GLOBAL(uint32_t, 0x151E4803CULL + slot_offset);
    const float up[3] = {0.0f, 1.0f, 0.0f};
    const union { uint32_t bits; float radians; } angles[4] = {
        {.bits = 0}, {.bits = 1070141403}, {.bits = 1078530011}, {.bits = 1083624420},
    };
    *model_count = 0;
    for (int32_t y = first_y; y < first_y + 2; ++y) {
        for (int32_t z = 0; z < 8; ++z) {
            for (int32_t x = 0; x < 8; ++x) {
                const int32_t cell = x + 8 * (z + 8 * y);
                if (model_words[cell] <= 0)
                    continue;
                const uint32_t word = (uint32_t)model_words[cell];
                const uint32_t model = word & 0x7fu;
                const uint32_t turn = (word >> 10) & 3u;
                const float *pivot = &SR_GLOBAL(float, 0x1A7600B8CULL + 9240ULL * model);
                VoxelModelInstance *instance = &models[(*model_count)++];
                float offset[3] = {pivot[0], pivot[1], pivot[2]};
                if (turn)
                    math_vec3_rotate(offset, up, angles[turn].radians);
                instance->model = model;
                instance->parameter = (word >> 12) & 0xfffu;
                instance->orientation = (turn + 2) & 3u;
                const float cell_position[3] = {(float)x + 0.5f, (float)y, (float)z + 0.5f};
                for (int axis = 0; axis < 3; ++axis)
                    instance->position[axis] = ((cell_position[axis] * scale + offset[axis])
                                                 + block_origin[axis]) + layer_origin[axis];
                memset(instance->rotation, 0, sizeof instance->rotation);
                for (int axis = 0; axis < 3; ++axis)
                    instance->rotation[axis * 4] = 1.0f;
                if (turn)
                    math_mat3_rotate_rows(instance->rotation, up, angles[turn].radians);
            }
        }
    }

    *shape_count = 0;
    for (int32_t y = first_y; y < first_y + 2; ++y) {
        for (int32_t z = 0; z < 8; ++z) {
            for (int32_t x = 0; x < 8; ++x) {
                const int32_t cell = x + 8 * (z + 8 * y);
                const uint32_t word = shape_words[cell];
                if (!word)
                    continue;
                VoxelShapeInstance *instance = &shapes[(*shape_count)++];
                instance->shape = word & 0x3ffu;
                instance->cell = cell;
                instance->mask = shape_masks[cell];
                instance->orientation = (word >> 24) & 3u;
                const float cell_position[3] = {(float)x + 0.5f, (float)y, (float)z + 0.5f};
                for (int axis = 0; axis < 3; ++axis)
                    instance->position[axis] = cell_position[axis] * scale
                                               + (block_origin[axis] + layer_origin[axis]);
            }
        }
    }
    return *shape_count;
}

void world_project_voxel_quad(const float block_origin[3], const float layer_origin[3],
                              const float u[3], const float v[3], float scale, int quarter)
{
    const uint32_t quad = SR_GLOBAL(uint32_t, 0x1512DB764ULL);
    const uint32_t (*quads)[4] = (const void *)&SR_GLOBAL(uint32_t, 0x1512DB768ULL);
    const float (*positions)[3] = (const void *)&SR_GLOBAL(float, 0x1511AB764ULL);
    float (*texture)[3] = (void *)&SR_GLOBAL(float, 0x15123B764ULL);
    const float *const basis[2] = { u, v };
    for (int corner = 0; corner < 4; ++corner) {
        const uint32_t vertex = quads[quad][corner];
        float local[3];
        for (int axis = 0; axis < 3; ++axis)
            local[axis] = (positions[vertex][axis] - block_origin[axis]) - layer_origin[axis];
        for (int axis = 0; axis < 2; ++axis) {
            const float x = local[0] * basis[axis][0];
            const float y = local[1] * basis[axis][1];
            texture[vertex][axis] = ((quarter ? y + x : x + y) + local[2] * basis[axis][2]) * scale;
        }
    }
}

void world_update_voxel_quad_normal(void)
{
    const uint32_t quad = SR_GLOBAL(uint32_t, 0x1512DB764ULL);
    const uint32_t (*quads)[4] = (const void *)&SR_GLOBAL(uint32_t, 0x1512DB768ULL);
    const float (*positions)[3] = (const void *)&SR_GLOBAL(float, 0x1511AB764ULL);
    float (*normals)[3] = (void *)&SR_GLOBAL(float, 0x15134B768ULL);
    const float *first = positions[quads[quad][0]];
    const float *second = positions[quads[quad][1]];
    const float *third = positions[quads[quad][2]];
    float a[3], b[3];
    for (int axis = 0; axis < 3; ++axis) {
        a[axis] = second[axis] - first[axis];
        b[axis] = third[axis] - first[axis];
    }
    float *normal = normals[quad];
    normal[0] = b[1] * a[2] - b[2] * a[1];
    normal[1] = a[0] * b[2] - b[0] * a[2];
    normal[2] = b[0] * a[1] - a[0] * b[1];
    math_vec3_normalize(normal, normal);
}

/* Contiguous geometry tables exported by client_data.c. */
extern const float dword_1402B34F0[][3];
extern const float dword_1402B3550[][3];
extern const float unk_1402B35A0[][3];
extern const float unk_1402B35F0[][3];
extern const uint32_t dword_1402B3660[][4];

void world_emit_voxel_cube_faces(uint32_t flags, const uint16_t face_words[8],
                                 const int32_t cell[3], const float block_origin[3],
                                 const float layer_origin[3], float scale)
{
    float (*positions)[3] = (void *)&SR_GLOBAL(float, 0x1511AB764ULL);
    float (*normals)[3] = (void *)&SR_GLOBAL(float, 0x1511DB764ULL);
    float (*tangents)[3] = (void *)&SR_GLOBAL(float, 0x15120B764ULL);
    float (*texture)[3] = (void *)&SR_GLOBAL(float, 0x15123B764ULL);
    float (*colors)[3] = (void *)&SR_GLOBAL(float, 0x15126B764ULL);
    uint32_t *keys = &SR_GLOBAL(uint32_t, 0x15129B764ULL);
    uint32_t (*quads)[4] = (void *)&SR_GLOBAL(uint32_t, 0x1512DB768ULL);
    uint32_t *materials = &SR_GLOBAL(uint32_t, 0x15131B768ULL);
    float (*quad_normals)[3] = (void *)&SR_GLOBAL(float, 0x15134B768ULL);
    uint32_t *vertex_count = &SR_GLOBAL(uint32_t, 0x1510AB760ULL);
    uint32_t *quad_count = &SR_GLOBAL(uint32_t, 0x1512DB764ULL);

    for (int face = 0; face < 6; ++face) {
        if (!(flags & (1u << face)))
            continue;
        uint16_t material = face_words[face];
        uint16_t variation = 0;
        if (material & 0x4000u) {
            variation = (material >> 8) & 0x1fu;
            material &= 0xffu;
        }
        if (material & 0x8000u) {
            variation = material & 0x3ffu;
            material = SR_GLOBAL(uint16_t, 0x1A4CFF7E4ULL);
        }
        const float *uv_scale = &SR_GLOBAL(float, 0x1A4CFFCE4ULL + 184ULL * material);
        const uint32_t quad = (*quad_count)++;
        const float *tangent = unk_1402B35A0[face];
        const float *bitangent = unk_1402B35F0[face];
        for (int corner = 0; corner < 4; ++corner) {
            const uint32_t vertex = (*vertex_count)++;
            const float *offset = dword_1402B34F0[dword_1402B3660[face][corner]];
            uint32_t key = 0;
            float local[3];
            for (int axis = 0; axis < 3; ++axis) {
                local[axis] = ((float)cell[axis] + offset[axis]) * scale;
                key |= (uint32_t)(int32_t)local[axis] << (axis * 10);
                positions[vertex][axis] = layer_origin[axis] + (block_origin[axis] + local[axis]);
                colors[vertex][axis] = 1.0f;
            }
            keys[vertex] = key;
            memcpy(normals[vertex], dword_1402B3550[face], sizeof normals[vertex]);
            memcpy(tangents[vertex], tangent, sizeof tangents[vertex]);
            texture[vertex][0] = ((tangent[1] * local[1] + tangent[0] * local[0]) +
                                  tangent[2] * local[2]) * uv_scale[0];
            texture[vertex][1] = ((bitangent[1] * local[1] + bitangent[0] * local[0]) +
                                  bitangent[2] * local[2]) * uv_scale[1];
            texture[vertex][2] = variation;
            quads[quad][corner] = vertex;
        }

        /* The final face cycles its UV pairs once per encoded turn. */
        if (face == 5) {
            for (uint32_t turn = 0; turn < ((flags >> 24) & 3u); ++turn) {
                float first[2];
                memcpy(first, texture[quads[quad][0]], sizeof first);
                memcpy(texture[quads[quad][0]], texture[quads[quad][3]], sizeof first);
                memcpy(texture[quads[quad][3]], texture[quads[quad][2]], sizeof first);
                memcpy(texture[quads[quad][2]], texture[quads[quad][1]], sizeof first);
                memcpy(texture[quads[quad][1]], first, sizeof first);
            }
        }
        materials[quad] = material;
        memcpy(quad_normals[quad], dword_1402B3550[face], sizeof quad_normals[quad]);
    }
}
