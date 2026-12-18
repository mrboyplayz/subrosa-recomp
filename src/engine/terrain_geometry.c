#include "terrain_geometry.h"
#include "arith.h"
#include "gl.h"
#include "memory.h"
#include "model_draw.h"
#include "terrain_render.h"

extern double sub_1400D0C10(int tile, int subdivision, int lod);

enum {
    TERRAIN_TILE_COUNT = 64,
    TERRAIN_SUBDIVISION_COUNT = 16 * 16,
    TERRAIN_LOD_COUNT = 7,
    TERRAIN_LOD_RECORD_BYTES = 0x18018,
    TERRAIN_TILE_SIZE = 2048,
    TERRAIN_GRID_STRIDE = TERRAIN_TILE_SIZE + 1,
    TERRAIN_COARSE_STEP = 128,
};

typedef struct TerrainSubdivision {
    uint32_t unknown_00[3];
    int32_t x, z;
    uint32_t unknown_14[8];
} TerrainSubdivision;

typedef struct TerrainGeometryTile {
    float origin[3];
    int32_t grid_x, grid_z;
    uint32_t unknown_14;
    const float *heights;
    TerrainSubdivision subdivisions[TERRAIN_SUBDIVISION_COUNT];
} TerrainGeometryTile;

typedef struct TerrainTileSelection {
    uint32_t visible;
    uint32_t lod[TERRAIN_SUBDIVISION_COUNT];
} TerrainTileSelection;

typedef struct TerrainLodEntry {
    int32_t tile;
    int32_t subdivision;
    int32_t remaining_frames;
} TerrainLodEntry;

typedef struct TerrainTileVertex {
    float position[3];
    float normal[3];
} TerrainTileVertex;

_Static_assert(sizeof(TerrainSubdivision) == 0x34, "Terrain subdivision stride");
_Static_assert(sizeof(TerrainGeometryTile) == 0x3420, "Terrain tile stride");
_Static_assert(sizeof(TerrainTileSelection) == 0x404, "Terrain tile selection stride");
_Static_assert(sizeof(TerrainLodEntry) == 0xc, "Terrain cache entry stride");

#define terrain_geometry_tiles (&SR_GLOBAL(TerrainGeometryTile, 0x1811BF840ULL))
#define terrain_tile_selection (&SR_GLOBAL(TerrainTileSelection, 0x180E6F620ULL))
#define terrain_lod_usage (&SR_GLOBAL(int32_t, 0x180E6F600ULL))
#define terrain_lod_capacity(lod) SR_GLOBAL(int32_t, 0x1810FF788ULL + (lod) * TERRAIN_LOD_RECORD_BYTES)
#define terrain_lod_entries(lod) (&SR_GLOBAL(TerrainLodEntry, 0x1810FF798ULL + (lod) * TERRAIN_LOD_RECORD_BYTES))
#define terrain_tile_vertex_scratch (&SR_GLOBAL(TerrainTileVertex, 0x180E7F720ULL))

static void age_terrain_cache(void)
{
    for (int lod = 0; lod < TERRAIN_LOD_COUNT; lod++) {
        terrain_lod_usage[lod] = 0;
        TerrainLodEntry *entries = terrain_lod_entries(lod);
        for (int i = 0; i < terrain_lod_capacity(lod); i++) {
            if (entries[i].tile < 0)
                entries[i].remaining_frames = 0;
            else if (entries[i].remaining_frames > 0)
                entries[i].remaining_frames--;
        }
    }
}

static int terrain_distance_lod(float distance_squared)
{
    static const float limits[] = {262144.0f, 589824.0f, 1048576.0f,
                                   2359296.0f, 4194304.0f, 9437184.0f};
    int lod = 0;
    while (lod < TERRAIN_LOD_COUNT - 1 && distance_squared >= limits[lod])
        lod++;
    return lod;
}

uint32_t *terrain_select_subdivisions(const float view_position[3])
{
    age_terrain_cache();
    for (int i = 0; i < TERRAIN_TILE_COUNT; i++) {
        const TerrainGeometryTile *tile = &terrain_geometry_tiles[i];
        TerrainTileSelection *selection = &terrain_tile_selection[i];
        float dx = view_position[0] - (tile->origin[0] + 1024.0f);
        float dy = view_position[1] - tile->origin[1];
        float dz = view_position[2] - (tile->origin[2] + 1024.0f);
        float distance_squared = (dy * dy + dx * dx) + dz * dz;
        if (distance_squared >= 16777216.0f) {
            selection->visible = 0;
            continue;
        }

        selection->visible = 1;
        for (int j = 0; j < TERRAIN_SUBDIVISION_COUNT; j++) {
            const TerrainSubdivision *subdivision = &tile->subdivisions[j];
            float x = ((float)multiply_int(subdivision->x, 128) + tile->origin[0]) + 64.0f;
            float z = ((float)multiply_int(subdivision->z, 128) + tile->origin[2]) + 64.0f;
            dx = view_position[0] - x;
            dy = view_position[1] - tile->origin[1];
            dz = view_position[2] - z;
            distance_squared = (dx * dx + dy * dy) + dz * dz;
            int lod = terrain_distance_lod(distance_squared);
            while (lod < TERRAIN_LOD_COUNT - 1 && terrain_lod_usage[lod] >= terrain_lod_capacity(lod))
                lod++;
            if (terrain_lod_usage[lod] < terrain_lod_capacity(lod)) {
                terrain_lod_usage[lod]++;
                selection->lod[j] = (uint32_t)lod;
                sub_1400D0C10(i, j, lod);
            }
        }
    }
    return (uint32_t *)(terrain_tile_selection + TERRAIN_TILE_COUNT);
}

static float terrain_height_at_world_cell(int32_t x, int32_t z)
{
    unsigned tile_x = (unsigned)x / TERRAIN_TILE_SIZE;
    unsigned tile_z = (unsigned)z / TERRAIN_TILE_SIZE;
    if (tile_x >= 8 || tile_z >= 8)
        return 0.0f;
    unsigned local_x = (unsigned)x % TERRAIN_TILE_SIZE;
    unsigned local_z = (unsigned)z % TERRAIN_TILE_SIZE;
    return terrain_geometry_tiles[tile_x + 8 * tile_z].heights[local_x + TERRAIN_GRID_STRIDE * local_z];
}

static int next_terrain_sample(int coordinate)
{
    if (coordinate < 0 || coordinate >= TERRAIN_TILE_SIZE)
        return coordinate + 1;
    return coordinate + TERRAIN_COARSE_STEP;
}

void terrain_upload_tile_mesh(int index)
{
    const TerrainGeometryTile *tile = &terrain_geometry_tiles[index];
    const float origin[3] = {tile->origin[0], tile->origin[1], tile->origin[2]};
    const float *heights = tile->heights;
    int32_t first_x = multiply_int(tile->grid_x, TERRAIN_TILE_SIZE);
    int32_t first_z = multiply_int(tile->grid_z, TERRAIN_TILE_SIZE);
    TerrainTileVertex *vertex = terrain_tile_vertex_scratch;
    for (int z = -1; z <= TERRAIN_TILE_SIZE + 1; z = next_terrain_sample(z)) {
        int local_z = z < 0 ? 0 : z > TERRAIN_TILE_SIZE ? TERRAIN_TILE_SIZE : z;
        int32_t world_z = add_int(first_z, local_z);
        for (int x = -1; x <= TERRAIN_TILE_SIZE + 1; x = next_terrain_sample(x)) {
            int local_x = x < 0 ? 0 : x > TERRAIN_TILE_SIZE ? TERRAIN_TILE_SIZE : x;
            int32_t world_x = add_int(first_x, local_x);
            float height = heights[local_x + TERRAIN_GRID_STRIDE * local_z];
            if ((unsigned)x > TERRAIN_TILE_SIZE || (unsigned)z > TERRAIN_TILE_SIZE)
                height -= 16.0f;
            vertex->position[0] = origin[0] + (float)local_x;
            vertex->position[1] = height + origin[1];
            vertex->position[2] = (float)local_z + origin[2];

            float left = terrain_height_at_world_cell(subtract_int(world_x, TERRAIN_COARSE_STEP), world_z);
            float right = terrain_height_at_world_cell(add_int(world_x, TERRAIN_COARSE_STEP), world_z);
            float back = terrain_height_at_world_cell(world_x, subtract_int(world_z, TERRAIN_COARSE_STEP));
            float front = terrain_height_at_world_cell(world_x, add_int(world_z, TERRAIN_COARSE_STEP));
            float dx = left - right;
            float dz = back - front;
            float length = sqrt_float((dz * dz + dx * dx) * 0x1p-14f + 1.0f);
            if (is_zero_or_nan_quiet(length)) {
                vertex->normal[0] = vertex->normal[1] = vertex->normal[2] = 0.0f;
            } else {
                float inverse = 1.0f / length;
                vertex->normal[0] = inverse * (dx * 0x1p-7f);
                vertex->normal[1] = inverse;
                vertex->normal[2] = inverse * (dz * 0x1p-7f);
            }
            vertex++;
        }
    }
    glBindBuffer(GL_ARRAY_BUFFER, model_buffers[2 * (int64_t)terrain_tile_vertex_slots[index]]);
    glBufferData(GL_ARRAY_BUFFER, (vertex - terrain_tile_vertex_scratch) * (GLsizeiptr)sizeof *vertex,
                 terrain_tile_vertex_scratch, GL_DYNAMIC_DRAW);
}

/* 0x1400D0C10. Build one cached LOD mesh including the dropped border. */
void terrain_upload_subdivision(int tile_index, int subdivision, int lod)
{
    const TerrainGeometryTile *tile = &terrain_geometry_tiles[tile_index];
    const TerrainSubdivision *sub = &tile->subdivisions[subdivision];
    int32_t *cached = &SR_GLOBAL(int32_t, 0x1811BF874ULL+0x3420LL*tile_index+52LL*subdivision+4*lod);
    TerrainLodEntry *entries = terrain_lod_entries(lod);
    if (*cached != -1) {
        entries[*cached].remaining_frames = 4;
        return;
    }

    int step = 1<<lod;
    float scale = 1.f/step;
    int start_x = multiply_int(sub->x,128), start_z = multiply_int(sub->z,128);
    int world_start_x = add_int(multiply_int(tile->grid_x,2048),start_x);
    int world_start_z = add_int(multiply_int(tile->grid_z,2048),start_z);
    TerrainTileVertex *vertex = terrain_tile_vertex_scratch;
    SR_GLOBAL(int32_t, 0x1810FF780ULL+TERRAIN_LOD_RECORD_BYTES*lod) = 6;
    for (int z = -1; z <= 129; z += (unsigned)z < 128 ? step : 1) {
        int local_z = z < 0 ? 0 : z > 128 ? 128 : z;
        int world_z = add_int(world_start_z, local_z);
        for (int x = -1; x <= 129; x += (unsigned)x < 128 ? step : 1) {
            int local_x = x < 0 ? 0 : x > 128 ? 128 : x;
            int world_x = add_int(world_start_x, local_x);
            float height = tile->heights[2049*(start_z+local_z)+start_x+local_x];
            if ((unsigned)x > 128 || (unsigned)z > 128) height -= 16;
            vertex->position[0] = tile->origin[0]+(float)(start_x+local_x);
            vertex->position[1] = height+tile->origin[1];
            vertex->position[2] = (float)(start_z+local_z)+tile->origin[2];
            float dx = (terrain_height_at_world_cell(subtract_int(world_x,step),world_z) -
                        terrain_height_at_world_cell(add_int(world_x,step),world_z))*scale;
            float dz = (terrain_height_at_world_cell(world_x,subtract_int(world_z,step)) -
                        terrain_height_at_world_cell(world_x,add_int(world_z,step)))*scale;
            float length = sqrt_float((dx*dx+1)+dz*dz);
            if (is_zero_or_nan_quiet(length)) {
                vertex->normal[0] = vertex->normal[1] = vertex->normal[2] = 0;
            } else {
                float inverse = 1.f/length;
                vertex->normal[0] = inverse*dx;
                vertex->normal[1] = inverse;
                vertex->normal[2] = inverse*dz;
            }
            ++vertex;
        }
    }

    int capacity = terrain_lod_capacity(lod);
    unsigned mask = (unsigned)capacity-1;
    unsigned *cursor = &SR_GLOBAL(unsigned,0x1810FF794ULL+TERRAIN_LOD_RECORD_BYTES*lod);
    *cursor = (*cursor+1)&mask;
    for (int tried = 0; tried < capacity && entries[*cursor].remaining_frames > 0; ++tried)
        *cursor = (*cursor+1)&mask;
    TerrainLodEntry *entry = &entries[*cursor];
    if ((unsigned)entry->tile < TERRAIN_TILE_COUNT &&
        (unsigned)entry->subdivision < TERRAIN_SUBDIVISION_COUNT)
        SR_GLOBAL(int32_t, 0x1811BF874ULL+0x3420LL*entry->tile+52LL*entry->subdivision+4*lod) = -1;
    *entry = (TerrainLodEntry){tile_index,subdivision,4};
    *cached = *cursor;
    int slot = SR_GLOBAL(int,0x183E9908CULL+4*lod);
    int stride = SR_GLOBAL(int,0x1810FF790ULL+TERRAIN_LOD_RECORD_BYTES*lod);
    glBindBuffer(GL_ARRAY_BUFFER, model_buffers[2LL*slot]);
    glBufferSubData(GL_ARRAY_BUFFER, multiply_int((int)*cursor,stride),
                    (vertex-terrain_tile_vertex_scratch)*(GLsizeiptr)sizeof *vertex,
                    terrain_tile_vertex_scratch);
}
