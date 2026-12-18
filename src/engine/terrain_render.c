#include "arith.h"
#include "gl.h"
#include "model_draw.h"
#include "renderer.h"
#include "terrain_render.h"
#include "texture_solid.h"

void terrain_draw_tile(int tile)
{
    const float color[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    glVertexAttrib4fv(2, color);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, model_buffers[2 * (int64_t)terrain_tile_index_slot + 1]);
    glBindBuffer(GL_ARRAY_BUFFER, model_buffers[2 * (int64_t)terrain_tile_vertex_slots[tile]]);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 24, NULL);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 24, (const void *)(uintptr_t)12);
    glDrawElements(GL_TRIANGLES, multiply_int(3, terrain_tile_triangle_count), GL_UNSIGNED_INT, NULL);
}

static void upload_terrain_uniforms(float light_scale)
{
    const TerrainProgram *shader = terrain_shader;
    glUseProgram(shader->program);
    glUniform3fv(shader->light_direction, 1, terrain_light_direction);
    if (light_scale == 1.0f) {
        glUniform3fv(shader->ambient, 1, terrain_light_ambient);
        glUniform3fv(shader->diffuse, 1, terrain_light_diffuse);
    } else {
        float light[3];
        for (int i = 0; i < 3; i++)
            light[i] = terrain_light_ambient[i] * light_scale;
        glUniform3fv(shader->ambient, 1, light);
        for (int i = 0; i < 3; i++)
            light[i] = terrain_light_diffuse[i] * light_scale;
        glUniform3fv(shader->diffuse, 1, light);
    }
    glUniformMatrix4fv(shader->model_view_projection, 1, GL_FALSE, renderer_ui_matrix);
}

void terrain_draw_reflection(int shader_already_bound)
{
    if (!shader_already_bound) {
        upload_terrain_uniforms(0.5f);
        glBindTexture(GL_TEXTURE_2D, texture_records[terrain_reflection_texture].gl_name);
        glActiveTexture(GL_TEXTURE0 + 1);
        glBindTexture(GL_TEXTURE_2D, texture_records[terrain_detail_texture].gl_name);
        glActiveTexture(GL_TEXTURE0 + 2);
        glBindTexture(GL_TEXTURE_2D, texture_records[terrain_reflection_texture].gl_name);
        glActiveTexture(GL_TEXTURE0 + 4);
        glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    }
    glActiveTexture(GL_TEXTURE0 + 3);
    glBindTexture(GL_TEXTURE_2D, texture_records[terrain_mask_texture].gl_name);
    glEnableVertexAttribArray(0);
    for (int tile = 0; tile < 64; tile++)
        terrain_draw_tile(tile);
    glDisableVertexAttribArray(0);
    if (!shader_already_bound) {
        glActiveTexture(GL_TEXTURE0);
        glUseProgram(0);
    }
    glDisable(GL_POLYGON_OFFSET_FILL);
}

void terrain_polygon_offset_state(int shader_already_bound)
{
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0f, 1.0f);
    if (!shader_already_bound) {
        upload_terrain_uniforms(1.0f);
        glBindTexture(GL_TEXTURE_2D, texture_records[terrain_normal_texture].gl_name);
        glActiveTexture(GL_TEXTURE0 + 1);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texture_records[terrain_detail_texture].gl_name);
        glActiveTexture(GL_TEXTURE0 + 2);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texture_records[terrain_color_texture].gl_name);
        glDisable(GL_TEXTURE_2D);
        glActiveTexture(GL_TEXTURE0 + 1);
        glDisable(GL_TEXTURE_2D);
        glActiveTexture(GL_TEXTURE0);
        glUseProgram(0);
    }
    glDisable(GL_POLYGON_OFFSET_FILL);
}

enum {
    TERRAIN_LOD_COUNT = 7,
    TERRAIN_LOD_RECORD_BYTES = 0x18018,
    TERRAIN_TILE_COUNT = 64,
    TERRAIN_SUBDIVISIONS_PER_TILE = 16 * 16,
};

#define terrain_lod_words(lod) (&SR_GLOBAL(int32_t, 0x1810FF780ULL + TERRAIN_LOD_RECORD_BYTES * (int64_t)(lod)))
#define terrain_lod_index_buffers (&SR_GLOBAL(int32_t, 0x183E98C4CULL))
#define terrain_lod_vertex_buffers (&SR_GLOBAL(int32_t, 0x183E9908CULL))
#define terrain_index_count SR_GLOBAL(int32_t, 0x180FFF760ULL)
#define terrain_index_data (&SR_GLOBAL(uint32_t, 0x180FFF764ULL))
#define terrain_view_position (&SR_GLOBAL(float, 0x183F7C544ULL))
#define terrain_use_mask_uniform SR_GLOBAL(int32_t, 0x1515AD7E0ULL)
#define terrain_shading_texture SR_GLOBAL(int32_t, 0x183EBE408ULL)
#define terrain_subdivision_slots(tile, section) \
    (&SR_GLOBAL(int32_t, 0x1811BF874ULL + 0x3420ULL * (tile) + 52ULL * (section)))

typedef struct TerrainTileSubdivisions {
    int32_t active;
    int32_t lod[TERRAIN_SUBDIVISIONS_PER_TILE];
} TerrainTileSubdivisions;
#define terrain_subdivisions (&SR_GLOBAL(TerrainTileSubdivisions, 0x180E6F620ULL))

/* 0x1400D3190. Build and upload the regular grid index lists for seven LODs. */
void terrain_upload_lod_indices(void)
{
    for (int lod = 0; lod < TERRAIN_LOD_COUNT; lod++) {
        int cells = (128 >> lod) + 2;
        int row_stride = cells + 1;
        uint32_t *out = terrain_index_data;
        for (int y = 0; y < cells; y++) {
            for (int x = 0; x < cells; x++) {
                uint32_t corner = y * row_stride + x;
                uint32_t below = corner + row_stride;
                *out++ = corner;
                *out++ = corner + 1;
                *out++ = below + 1;
                *out++ = corner;
                *out++ = below + 1;
                *out++ = below;
            }
        }

        terrain_index_count = cells * cells * 2;
        terrain_lod_words(lod)[1] = terrain_index_count;
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, model_buffers[2 * (int64_t)terrain_lod_index_buffers[lod] + 1]);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, terrain_index_count * 3 * sizeof(uint32_t),
                     terrain_index_data, GL_STATIC_DRAW);
    }
}

/* 0x1400D2C90. The entry index selects a slot inside the shared vertex buffer. */
int64_t terrain_draw_lod_section(int entry, int lod)
{
    if (entry == -1)
        return 0;
    int32_t *level = terrain_lod_words(lod);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, model_buffers[2 * (int64_t)terrain_lod_index_buffers[lod] + 1]);
    glBindBuffer(GL_ARRAY_BUFFER, model_buffers[2 * (int64_t)terrain_lod_vertex_buffers[lod]]);
    GLsizei stride = multiply_int(4, level[0]);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, NULL);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (const void *)(uintptr_t)12);
    glDrawElementsBaseVertex(GL_TRIANGLES, multiply_int(3, level[1]), GL_UNSIGNED_INT,
                             NULL, multiply_int(level[3], entry));
    level[8 + 3 * (int64_t)entry] = 4;
    return 3 * (entry + 8194 * (int64_t)lod);
}

/* 0x1400D22E0. Draw each terrain tile using its selected subdivision records. */
void terrain_draw_main(int shader_already_bound)
{
    if (!shader_already_bound) {
        glUseProgram(terrain_shader->program);
        glUniform3fv(terrain_shader->light_direction, 1, terrain_light_direction);
        glUniform3fv(terrain_shader->ambient, 1, terrain_light_ambient);
        glUniform3fv(terrain_shader->diffuse, 1, terrain_light_diffuse);
        glUniform3fv(terrain_shader->view_position, 1, terrain_view_position);
        glUniformMatrix4fv(terrain_shader->model_view_projection, 1, GL_FALSE, renderer_ui_matrix);
        glUniform1i(terrain_use_mask_uniform, 1);
        glBindTexture(GL_TEXTURE_2D, texture_records[terrain_color_texture].gl_name);
        glActiveTexture(GL_TEXTURE0 + 1);
        glBindTexture(GL_TEXTURE_2D, texture_records[terrain_detail_texture].gl_name);
        glActiveTexture(GL_TEXTURE0 + 2);
        glBindTexture(GL_TEXTURE_2D, texture_records[terrain_color_texture].gl_name);
        glActiveTexture(GL_TEXTURE0 + 4);
        glBindTexture(GL_TEXTURE_2D, texture_records[terrain_shading_texture].gl_name);
    }
    glActiveTexture(GL_TEXTURE0 + 3);
    glBindTexture(GL_TEXTURE_2D, texture_records[terrain_mask_texture].gl_name);
    glActiveTexture(GL_TEXTURE0);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    for (int tile = 0; tile < TERRAIN_TILE_COUNT; tile++) {
        TerrainTileSubdivisions *subdivisions = &terrain_subdivisions[tile];
        if (!subdivisions->active) {
            terrain_draw_tile(tile);
            continue;
        }
        for (int section = 0; section < TERRAIN_SUBDIVISIONS_PER_TILE; section++) {
            int lod = subdivisions->lod[section];
            terrain_draw_lod_section(terrain_subdivision_slots(tile, section)[lod], lod);
        }
    }
    if (!shader_already_bound)
        glUniform1i(terrain_use_mask_uniform, 0);
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    if (!shader_already_bound)
        glUseProgram(0);
}
