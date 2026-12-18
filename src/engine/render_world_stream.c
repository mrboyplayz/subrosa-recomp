#include "render_world_stream.h"
#include <string.h>
#include "arith.h"
#include "gl.h"
#include "model_draw.h"
#include "renderer.h"
#include "terrain.h"
#include "terrain_render.h"
#include "texture_solid.h"
#include "world.h"

extern char slot_glVertexAttrib4f[] __asm__("glVertexAttrib4f");
extern void *unk_140404808;
#define glVertexAttrib4f SR_GL_SLOT(slot_glVertexAttrib4f, void (*)(GLuint, GLfloat, GLfloat, GLfloat, GLfloat))
#define glMultiDrawElementsBaseVertex SR_GL_SLOT(&unk_140404808, void (*)(GLenum, const GLsizei *, GLenum, const void *const *, GLsizei, const GLint *))

enum {
    WORLD_STREAM_MATERIALS = 256,
    WORLD_STREAM_DRAWS_PER_MATERIAL = 16384,
    WORLD_STREAM_VERTEX_BYTES = 64,
};

typedef struct WorldStreamMaterial {
    int32_t color_texture;
    int32_t detail_texture;
    int32_t unknown[2];
} WorldStreamMaterial;

typedef struct WorldStreamProgram {
    GLuint program;
    GLint view_position, light_direction, ambient, diffuse, matrix, flags;
} WorldStreamProgram;

#define world_stream_counts (&SR_GLOBAL(GLsizei, 0x149F54C20ULL))
#define world_stream_element_counts (&SR_GLOBAL(GLsizei, 0x149F55020ULL))
#define world_stream_element_offsets (&SR_GLOBAL(const void *, 0x14DF55020ULL))
#define world_stream_base_vertices (&SR_GLOBAL(GLint, 0x14FF55020ULL))
#define world_stream_materials (&SR_GLOBAL(WorldStreamMaterial, 0x183EBC404ULL))
#define world_stream_arrays_material SR_GLOBAL(int32_t, 0x1A4CFF7E4ULL)
#define world_stream_index_buffer_slot SR_GLOBAL(int32_t, 0x183E98C0CULL)
#define world_stream_vertex_buffer_slot SR_GLOBAL(int32_t, 0x183E98C08ULL)
#define world_stream_index_error SR_GLOBAL(int32_t, 0x18C434FDCULL)
#define world_stream_vertex_error SR_GLOBAL(int32_t, 0x18B7D2FBCULL)
#define world_stream_shading_texture SR_GLOBAL(int32_t, 0x183EBE408ULL)
#define world_stream_shading_cubemap SR_GLOBAL(int32_t, 0x183EBE42CULL)
#define world_stream_detail_array SR_GLOBAL(int32_t, 0x183EBC41CULL)
#define world_stream_blend_array SR_GLOBAL(int32_t, 0x183EBC420ULL)
#define world_stream_view_position (&SR_GLOBAL(float, 0x183F7C544ULL))

static WorldStreamProgram stream_program(int uses_arrays)
{
    if (uses_arrays) {
        return (WorldStreamProgram){
            SR_GLOBAL(GLuint, 0x1515AD0B0ULL), SR_GLOBAL(GLint, 0x1515AD0C8ULL),
            SR_GLOBAL(GLint, 0x1515AD0D8ULL), SR_GLOBAL(GLint, 0x1515AD0ECULL),
            SR_GLOBAL(GLint, 0x1515AD0F0ULL), SR_GLOBAL(GLint, 0x1515AD0E8ULL),
            SR_GLOBAL(GLint, 0x1515AD104ULL),
        };
    }
    return (WorldStreamProgram){
        SR_GLOBAL(GLuint, 0x1515ACFC0ULL), SR_GLOBAL(GLint, 0x1515ACFD8ULL),
        SR_GLOBAL(GLint, 0x1515ACFE8ULL), SR_GLOBAL(GLint, 0x1515ACFFCULL),
        SR_GLOBAL(GLint, 0x1515AD000ULL), SR_GLOBAL(GLint, 0x1515ACFF8ULL),
        SR_GLOBAL(GLint, 0x1515ACFE0ULL),
    };
}

static void bind_lit_stream_material(int material, const WorldStreamMaterial *textures)
{
    WorldStreamProgram shader = stream_program(material == world_stream_arrays_material);
    glUseProgram(shader.program);
    glUniform3fv(shader.view_position, 1, world_stream_view_position);
    glUniform3fv(shader.light_direction, 1, terrain_light_direction);
    glUniform3fv(shader.ambient, 1, terrain_light_ambient);
    glUniform3fv(shader.diffuse, 1, terrain_light_diffuse);
    glUniformMatrix4fv(shader.matrix, 1, GL_FALSE, renderer_ui_matrix);
    glUniform1i(shader.flags, 0);

    GLenum target = material == world_stream_arrays_material ? GL_TEXTURE_2D_ARRAY : GL_TEXTURE_2D;
    glBindTexture(target, texture_records[textures->color_texture].gl_name);
    glActiveTexture(GL_TEXTURE0 + 1);
    glBindTexture(GL_TEXTURE_2D, texture_records[world_stream_shading_texture].gl_name);
    target = material == world_stream_arrays_material ? GL_TEXTURE_2D_ARRAY : GL_TEXTURE_2D;
    glActiveTexture(GL_TEXTURE0 + 2);
    glBindTexture(target, texture_records[textures->detail_texture].gl_name);
    glActiveTexture(GL_TEXTURE0 + 3);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture_records[world_stream_shading_cubemap].gl_name);
    glActiveTexture(GL_TEXTURE0 + 4);
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture_records[world_stream_detail_array].gl_name);
    glActiveTexture(GL_TEXTURE0 + 5);
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture_records[world_stream_blend_array].gl_name);
}

void render_world_draw_stream(int mode)
{
    if (world_stream_vertex_error || world_stream_index_error)
        return;

    glBindBuffer(GL_ARRAY_BUFFER, model_buffers[2 * (int64_t)world_stream_vertex_buffer_slot]);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, model_buffers[2 * (int64_t)world_stream_index_buffer_slot]);
    glEnableVertexAttribArray(0);
    if (mode != 1)
        glEnableVertexAttribArray(1);
    if (mode == 0)
        glEnableVertexAttribArray(2);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, WORLD_STREAM_VERTEX_BYTES, NULL);
    if (mode != 1)
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, WORLD_STREAM_VERTEX_BYTES, (const void *)(uintptr_t)36);
    if (mode == 0)
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, WORLD_STREAM_VERTEX_BYTES, (const void *)(uintptr_t)12);
    else if (mode == 2)
        glVertexAttrib4f(2, 1.0f, 1.0f, 1.0f, 1.0f);

    for (int material = 0; material < WORLD_STREAM_MATERIALS; material++) {
        if (world_stream_counts[material] <= 0)
            continue;

        const WorldStreamMaterial *textures = &world_stream_materials[material];
        if (mode == 0) {
            bind_lit_stream_material(material, textures);
        } else if (mode == 2) {
            glUseProgram(renderer_ui_program);
            glUniformMatrix4fv(renderer_ui_matrix_uniform, 1, GL_FALSE, renderer_ui_matrix);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, texture_records[textures->color_texture].gl_name);
        }

        size_t first = (size_t)material * WORLD_STREAM_DRAWS_PER_MATERIAL;
        glMultiDrawElementsBaseVertex(GL_TRIANGLES, world_stream_element_counts + first,
                                      GL_UNSIGNED_INT, world_stream_element_offsets + first,
                                      world_stream_counts[material], world_stream_base_vertices + first);
        if (mode == 0)
            glActiveTexture(GL_TEXTURE0);
    }

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    if (mode != 1)
        glDisableVertexAttribArray(1);
    if (mode == 0)
        glDisableVertexAttribArray(2);
    glDisableVertexAttribArray(0);
    if (mode == 0)
        glUseProgram(0);
}

extern int64_t sub_140198F9B(void); /* SDL_GetTicks */
extern int64_t sub_14001FD20(float box_min[3], float box_max[3]); /* frustum intersection */
extern int64_t sub_140013120(int record, int quarter); /* rebuild one quarter's mesh */

typedef struct WorldBlockMaterialDraw {
    uint8_t material;
    uint8_t unknown[3];
    int32_t triangles, first_triangle;
} WorldBlockMaterialDraw;

typedef struct WorldBlockDistance {
    int32_t block;
    float distance;
} WorldBlockDistance;

typedef struct WorldStreamAllocation {
    int32_t page, entry;
    int32_t unknown[4];
} WorldStreamAllocation;

enum {
    WORLD_BLOCK_VOXELS_PER_AXIS = 8,
    WORLD_STREAM_INDEX_BYTES = 4,
    WORLD_STREAM_GPU_PAGE_BYTES = 0x3008,
    WORLD_STREAM_GPU_ENTRY_BYTES = 12,
};

_Static_assert(sizeof(WorldBlockMaterialDraw) == 12, "block material draw stride");
_Static_assert(sizeof(WorldStreamAllocation) == 24, "mesh allocation stride");

#define world_block_draw_near(block) (*(int32_t *)(void *)((block)->unknown_6034 + 0xc00))
#define world_block_dirty_quarters(block) ((int32_t *)(void *)((block)->unknown_6034 + 0xc04))
#define world_block_material_draws(block) ((const WorldBlockMaterialDraw *)(const void *)(block)->unknown_6034)
#define world_block_voxel_size SR_GLOBAL(float, 0x15ADA9280ULL)
#define world_near_block_count SR_GLOBAL(int32_t, 0x150F55020ULL)
#define world_near_blocks (&SR_GLOBAL(int32_t, 0x150F55024ULL))
#define world_near_block_distances (&SR_GLOBAL(WorldBlockDistance, 0x150F59024ULL))
#define world_block_rebuild_count SR_GLOBAL(int32_t, 0x150F61024ULL)
#define world_block_rebuild_start SR_GLOBAL(uint32_t, 0x150F61028ULL)
#define world_stream_vertex_allocations (&SR_GLOBAL(WorldStreamAllocation, 0x18B772FB8ULL))
#define world_stream_index_allocations (&SR_GLOBAL(WorldStreamAllocation, 0x18C3D4FD8ULL))
#define world_stream_vertex_page_capacity SR_GLOBAL(int32_t, 0x18AB70FACULL)
#define world_stream_index_page_capacity SR_GLOBAL(int32_t, 0x18B7D2FCCULL)
#define world_stream_vertex_page_entries 0x18AB70FBCULL
#define world_stream_index_page_entries 0x18B7D2FDCULL
#define world_stream_element_offset_words (&SR_GLOBAL(int32_t, 0x14CF55020ULL))
#define world_stream_signed_element_offsets (&SR_GLOBAL(int64_t, 0x14AF55020ULL))
#define world_material_near_mesh(material) SR_GLOBAL(int32_t, 0x1A4CFFCF4ULL + 0xb8ULL * (material))

static void block_bounds(const WorldBlockRecord *block, float voxel_size, float min[3], float max[3])
{
    for (int axis = 0; axis < 3; axis++) {
        float base = (float)block->cell[axis] * WORLD_BLOCK_VOXELS_PER_AXIS;
        float edge = (float)add_int(block->cell[axis], 1) * WORLD_BLOCK_VOXELS_PER_AXIS;
        min[axis] = base * voxel_size - WORLD_BLOCK_VOXELS_PER_AXIS;
        max[axis] = edge * voxel_size + WORLD_BLOCK_VOXELS_PER_AXIS;
    }
}

static float block_distance_squared(const WorldBlockRecord *block, float voxel_size, const float view[3])
{
    float delta[3];
    for (int axis = 0; axis < 3; axis++)
        delta[axis] = view[axis] - (((float)block->cell[axis] * WORLD_BLOCK_VOXELS_PER_AXIS + 4.0f) * voxel_size);
    return (delta[1] * delta[1] + delta[0] * delta[0]) + delta[2] * delta[2];
}

static void mark_near_blocks(void)
{
    float voxel_size = world_block_voxel_size;
    float view[3] = {world_stream_view_position[0], world_stream_view_position[1], world_stream_view_position[2]};
    uint32_t near_without_frustum = terrain_frozen;
    for (int i = 0; i < WORLD_BLOCK_RECORD_CAPACITY; i++) {
        WorldBlockRecord *block = &world_block_records[i];
        if (!block->active)
            continue;
        world_block_draw_near(block) = 0;
        int32_t *quarters = world_block_dirty_quarters(block);
        for (int j = 0; j < 4; j++)
            quarters[j] = 0;
        float squared = block_distance_squared(block, voxel_size, view);
        if (!near_without_frustum || squared > 4096.0f) {
            float min[3], max[3];
            block_bounds(block, voxel_size, min, max);
            if (!(uint32_t)sub_14001FD20(min, max))
                continue;
        }
        if (squared >= 36864.0f)
            continue;
        world_block_draw_near(block) = 1;
        for (int j = 0; j < 4; j++)
            quarters[j] = 1;
    }
}

static void refresh_near_block_meshes(void)
{
    for (int i = 0; i < WORLD_BLOCK_RECORD_CAPACITY; i++) {
        WorldBlockRecord *block = &world_block_records[i];
        if (!block->active || !world_block_draw_near(block))
            continue;
        const int32_t *quarters = world_block_dirty_quarters(block);
        for (int j = 0; j < 4; j++) {
            if (quarters[j])
                sub_140013120(i, j);
        }
    }
}

static void collect_near_blocks(float voxel_size, const float view[3])
{
    for (int i = 0; i < WORLD_BLOCK_RECORD_CAPACITY; i++) {
        WorldBlockRecord *block = &world_block_records[i];
        if (!block->active || !world_block_draw_near(block))
            continue;
        if (block->meshes[0] == -1 || block->meshes[1] == -1 ||
            block->meshes[2] == -1 || block->meshes[3] == -1) {
            world_block_draw_near(block) = 0;
            continue;
        }
        WorldBlockDistance *entry = &world_near_block_distances[world_near_block_count++];
        entry->block = i;
        entry->distance = sqrt_float(block_distance_squared(block, voxel_size, view));
    }
}

static int32_t stream_mesh_offset(const WorldStreamAllocation *alloc, uint64_t entries, int32_t capacity)
{
    int32_t offset = SR_GLOBAL(int32_t, entries + WORLD_STREAM_GPU_PAGE_BYTES * (int64_t)alloc->page
                                    + WORLD_STREAM_GPU_ENTRY_BYTES * (int64_t)alloc->entry);
    return add_int(multiply_int(alloc->page, capacity), offset);
}

static void collect_block_materials(int cull_far_blocks, float voxel_size)
{
    for (int i = 0; i < WORLD_BLOCK_RECORD_CAPACITY; i++) {
        WorldBlockRecord *block = &world_block_records[i];
        if (!block->active)
            continue;
        if (cull_far_blocks) {
            float min[3], max[3];
            block_bounds(block, voxel_size, min, max);
            if (!(uint32_t)sub_14001FD20(min, max) && !world_block_draw_near(block))
                continue;
        }
        const WorldStreamAllocation *indices = &world_stream_index_allocations[i];
        const WorldStreamAllocation *vertices = &world_stream_vertex_allocations[i];
        const WorldBlockMaterialDraw *materials = world_block_material_draws(block);
        int draw_count = block->unknown_6030;
        for (int j = 0; j < draw_count; j++) {
            const WorldBlockMaterialDraw *draw = &materials[j];
            int material = draw->material;
            if ((world_block_draw_near(block) && world_material_near_mesh(material))
                || indices->page == -1 || vertices->page == -1 || !draw->triangles)
                continue;

            int64_t dest = (int64_t)material * WORLD_STREAM_DRAWS_PER_MATERIAL + world_stream_counts[material];
            world_stream_element_counts[dest] = multiply_int(draw->triangles, 3);
            int32_t index_bytes = stream_mesh_offset(indices, world_stream_index_page_entries,
                                                     world_stream_index_page_capacity);
            int32_t first_element = add_int(index_bytes / WORLD_STREAM_INDEX_BYTES,
                                           multiply_int(draw->first_triangle, 3));
            int32_t index_offset = multiply_int(first_element, WORLD_STREAM_INDEX_BYTES);
            world_stream_element_offset_words[dest] = index_offset;
            world_stream_signed_element_offsets[dest] = index_offset;
            world_stream_element_offsets[dest] = (const void *)(uintptr_t)(uint32_t)index_offset;

            int32_t vertex_bytes = stream_mesh_offset(vertices, world_stream_vertex_page_entries,
                                                      world_stream_vertex_page_capacity);
            world_stream_base_vertices[dest] = vertex_bytes / WORLD_STREAM_VERTEX_BYTES;
            world_stream_counts[material]++;
        }
    }
}

void render_world_prepare_stream(int cull_far_blocks)
{
    memset(world_stream_counts, 0, WORLD_STREAM_MATERIALS * sizeof *world_stream_counts);
    world_near_block_count = 0;
    world_block_rebuild_count = 0;
    world_block_rebuild_start = (uint32_t)sub_140198F9B();
    mark_near_blocks();
    refresh_near_block_meshes();
    float voxel_size = world_block_voxel_size;
    float view[3] = {world_stream_view_position[0], world_stream_view_position[1], world_stream_view_position[2]};
    collect_near_blocks(voxel_size, view);
    collect_block_materials(cull_far_blocks, voxel_size);

    int count = world_near_block_count;
    for (int i = 0; i < count; i++)
        renderer_sort_keys[i] = (uint32_t)_mm_cvttss_si64(
            _mm_set_ss(16777216.0f - world_near_block_distances[i].distance * 256.0f));
    renderer_sort_count = count;
    renderer_sort();
    for (int i = 0; i < world_near_block_count; i++)
        world_near_blocks[i] = world_near_block_distances[renderer_sort_order[i]].block;
}
