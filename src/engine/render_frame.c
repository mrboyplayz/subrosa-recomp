/* Larger renderer passes. See render_frame.h. */
#include <string.h>
#include "camera.h"
#include "gl.h"
#include "arith.h"
#include "item.h"
#include "math3d.h"
#include "model_draw.h"
#include "render_frame.h"
#include "renderer.h"
#include "scene_queue.h"
#include "terrain_render.h"
#include "texture_solid.h"

#define frame_texture_lod_program SR_GLOBAL(uint32_t, 0x1515AD920ULL)
#define frame_texture_lod_mvp SR_GLOBAL(int32_t, 0x1515AD944ULL)
#define frame_texture_lod_lod SR_GLOBAL(int32_t, 0x1515AD954ULL)
#define frame_framebuffer_names (&SR_GLOBAL(uint32_t, 0x183E990C0ULL))
#define frame_filter_level_buffers (&SR_GLOBAL(int32_t, 0x183E97754ULL))
#define frame_cube_mesh_buffer SR_GLOBAL(int32_t, 0x183E98C44ULL)
#define frame_mesh_buffer_names (&SR_GLOBAL(uint32_t, 0x183E9B0C0ULL))

static const float frame_identity[16] = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f
};

static void cube_face_rotation(float rotation[9], int face)
{
    static const float identity[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    memcpy(rotation, identity, sizeof identity);
    static const float half_pi = 0x1.921fb6p+0f;
    static const float minus_half_pi = -0x1.921fb6p+0f;
    static const float pi = 0x1.921fb6p+1f;
    switch (face) {
    case 0: math_mat3_rotate_rows(rotation, rotation + 3, half_pi); break;
    case 1: math_mat3_rotate_rows(rotation, rotation + 3, minus_half_pi); break;
    case 2: math_mat3_rotate_rows(rotation, rotation, half_pi); break;
    case 3: math_mat3_rotate_rows(rotation, rotation, minus_half_pi); break;
    case 5: math_mat3_rotate_rows(rotation, rotation + 3, pi); break;
    default: break;
    }
}

/* 0x14001B6A0. Builds each cubemap mip by drawing a direction quad into all six faces. */
void render_frame_filter_cubemap(void)
{
    static const float projection[16] = {
        2.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 2.0f, 0.0f, 0.0f,
        0.0f, 0.0f, -1.0f, 0.0f,
        -1.0f, -1.0f, -0.0f, 1.0f
    };
    RendererCamera *camera = renderer_camera;

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_BLEND);
    memcpy(camera->projection, projection, sizeof projection);
    memcpy(camera->view, frame_identity, sizeof frame_identity);
    memcpy(camera->model, frame_identity, sizeof frame_identity);
    math_mat4_multiply(camera->model_view, camera->model, camera->view);
    math_mat4_multiply(camera->view_projection, camera->view, camera->projection);
    math_mat4_multiply(camera->model_view_projection, camera->model_view, camera->projection);
    glUseProgram(frame_texture_lod_program);
    glUniformMatrix4fv(frame_texture_lod_mvp, 1, GL_FALSE, camera->model_view_projection);

    int size = 256;
    for (int level = 1; level < 10; level++) {
        glBindTexture(GL_TEXTURE_CUBE_MAP, texture_records[render_frame_shading_cubemap].gl_name);
        glBindFramebuffer(GL_FRAMEBUFFER,
            frame_framebuffer_names[2 * (int64_t)frame_filter_level_buffers[level - 1]]);
        glUniform1f(frame_texture_lod_lod, (float)(level - 1));
        for (int face = 0; face < 6; face++) {
            float rotation[9];
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                GL_TEXTURE_CUBE_MAP_POSITIVE_X + face,
                texture_records[render_frame_shading_cubemap].gl_name, level);
            glViewport(0, 0, size, size);
            cube_face_rotation(rotation, face);

            /* Four vertices, each position xyz followed by direction xyz.
               The -1 products are separate multiplies in the original. */
            float negative_x = rotation[0] * -1.0f;
            float negative_y = rotation[1] * -1.0f;
            float negative_z = rotation[2] * -1.0f;
            float upload[24] = {
                0.0f, 1.0f, 0.0f,
                (rotation[3] + negative_x) - rotation[6],
                (rotation[4] + negative_y) - rotation[7],
                (rotation[5] + negative_z) - rotation[8],
                1.0f, 1.0f, 0.0f,
                (rotation[3] + rotation[0]) - rotation[6],
                (rotation[4] + rotation[1]) - rotation[7],
                (rotation[5] + rotation[2]) - rotation[8],
                1.0f, 0.0f, 0.0f,
                (rotation[0] - rotation[3]) - rotation[6],
                (rotation[1] - rotation[4]) - rotation[7],
                (rotation[2] - rotation[5]) - rotation[8],
                0.0f, 0.0f, 0.0f,
                (negative_x - rotation[3]) - rotation[6],
                (negative_y - rotation[4]) - rotation[7],
                (negative_z - rotation[5]) - rotation[8]
            };
            glBindBuffer(GL_ARRAY_BUFFER,
                frame_mesh_buffer_names[2 * (int64_t)frame_cube_mesh_buffer]);
            glBufferSubData(GL_ARRAY_BUFFER, 0, 96, upload);
            glEnableVertexAttribArray(0);
            glEnableVertexAttribArray(1);
            glEnableVertexAttribArray(2);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 24, (const void *)(uintptr_t)0);
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 24, (const void *)(uintptr_t)12);
            glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 24, (const void *)(uintptr_t)24);
            glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
            glDisableVertexAttribArray(0);
            glDisableVertexAttribArray(1);
            glDisableVertexAttribArray(2);
        }
        size >>= 1;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
}

#define highlight_mesh_vertices SR_GLOBAL(const float *, 0x1665C4A10ULL)
#define highlight_mesh_triangle_count SR_GLOBAL(int32_t, 0x1665C4A18ULL)
#define highlight_mesh_indices SR_GLOBAL(const int32_t *, 0x1665C4A20ULL)
#define highlight_type_offset(type) \
    SR_GLOBAL(float, 0x182A7E1F8ULL + 0x13D0ULL * (int64_t)(type))

/* 0x1401253C0. Draw the additive marker on each item whose timer is positive. */
void render_frame_draw_item_highlights(void)
{
    static const float color[4] = {1.0f, 0.75f, 0.125f, 0.25f};

    glDepthMask(GL_FALSE);
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    RendererBatch *batch = renderer_batch;
    memcpy(batch->color, color, sizeof color);
    batch->primitive = RENDERER_BATCH_TRIANGLES;
    batch->vertex_count = 0;
    batch->floats_per_vertex = RENDERER_BATCH_FLOATS_PER_VERTEX;

    for (int item_index = 0; item_index < WORLD_ITEM_CAPACITY; item_index++) {
        const WorldItem *item = &world_items[item_index];
        int ticks = item_unknown_158(item_index);
        if (!item->active || ticks <= 0)
            continue;

        const float size = (float)ticks * 0.015625f + 0.125f;
        for (int triangle = 0; triangle < highlight_mesh_triangle_count; triangle++) {
            for (int corner = 0; corner < 3; corner++) {
                int vertex = highlight_mesh_indices[3 * triangle + corner];
                int offset = multiply_int(3, vertex);
                const float *points = highlight_mesh_vertices;
                float local_x = size * points[offset];
                float local_y = size * points[(ptrdiff_t)offset + 1];
                float local_z = size * points[add_int(offset, 2)];
                local_z *= vertex == 1 ? 1.5f : 3.0f;
                float depth = highlight_type_offset(item->type) - size;
                const float *rotation = item->rotation;
                float position[3];
                for (int axis = 0; axis < 3; axis++) {
                    float xy = (local_x * rotation[axis] + item->position[axis])
                             + local_y * rotation[3 + axis];
                    position[axis] = (rotation[6 + axis] * local_z + xy)
                                   + rotation[6 + axis] * depth;
                }
                renderer_batch_vertex3fv(position);
            }
        }
    }
    renderer_batch_flush();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_TRUE);
}

#define water_shader SR_GLOBAL(uint32_t, 0x1515ADB00ULL)
#define water_mvp_uniform SR_GLOBAL(int32_t, 0x1515ADB94ULL)
#define water_flags_uniform SR_GLOBAL(int32_t, 0x1515ADBA4ULL)
#define water_texture_matrix_uniform SR_GLOBAL(int32_t, 0x1515ADBE8ULL)
#define water_angle_uniform SR_GLOBAL(int32_t, 0x1515ADBECULL)
#define water_view_option SR_GLOBAL(uint8_t, 0x183F7C96AULL)
#define water_surface_texture SR_GLOBAL(int32_t, 0x183EBE428ULL)
#define water_surface_min SR_GLOBAL(float, 0x16D482820ULL)
#define water_surface_max SR_GLOBAL(float, 0x16D482828ULL)
#define water_spin_angle SR_GLOBAL(float, 0x18402CCA0ULL)

/* 0x1401945F0. Draw the water quadrilateral using projected screen coordinates. */
void render_frame_draw_water(void)
{
    static const float screen_bias[16] = {
        0.5f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.5f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.5f, 0.5f, 0.0f, 1.0f,
    };

    glUseProgram(water_shader);
    const float spin = water_spin_angle;
    const float angles[3] = {spin, spin, spin};
    glUniformMatrix4fv(water_mvp_uniform, 1, GL_FALSE, renderer_ui_matrix);
    glUniform3fv(water_angle_uniform, 1, angles);
    glUniform1i(water_flags_uniform, water_view_option != 0);
    float matrix[16];
    math_mat4_multiply(matrix, renderer_ui_matrix, screen_bias);
    glUniformMatrix4fv(water_texture_matrix_uniform, 1, GL_FALSE, matrix);

    glBindTexture(GL_TEXTURE_2D, texture_records[water_surface_texture].gl_name);
    float near = water_surface_min;
    float far = water_surface_max;
    const float height = 23.0f, edge = 2048.0f;
    const float vertices[4][3] = {
        {near, height, far},
        {edge, height, far},
        {edge, height, edge},
        {near, height, edge},
    };
    glBindBuffer(GL_ARRAY_BUFFER, frame_mesh_buffer_names[2 * (int64_t)frame_cube_mesh_buffer]);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof vertices, vertices);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof vertices[0], NULL);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    glDisableVertexAttribArray(0);
}

#define sky_program SR_GLOBAL(uint32_t, 0x1515AD560ULL)
#define sky_world_uniform SR_GLOBAL(int32_t, 0x1515AD57CULL)
#define sky_light_uniform SR_GLOBAL(int32_t, 0x1515AD584ULL)
#define sky_matrix_uniform SR_GLOBAL(int32_t, 0x1515AD588ULL)
#define sky_flags_uniform SR_GLOBAL(int32_t, 0x1515AD604ULL)
#define sky_world_position (&SR_GLOBAL(float, 0x1841FA1C8ULL))
#define frame_light_direction (&SR_GLOBAL(float, 0x18417DE78ULL))
#define sky_view_size (&SR_GLOBAL(float, 0x184178D08ULL))
#define sky_view_axes (&SR_GLOBAL(float, 0x183F7C550ULL))
#define sky_view_offset (&SR_GLOBAL(float, 0x183F7C568ULL))
#define sky_view_distance SR_GLOBAL(float, 0x183F7C574ULL)
#define sky_screen_texture SR_GLOBAL(int32_t, 0x183EBE414ULL)
#define sky_cube_texture SR_GLOBAL(int32_t, 0x183EBF170ULL)

static const float sky_corners[4][2] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}};

static void begin_sky_pass(int cubemap)
{
    static const float projections[2][16] = {
        {2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f,
         0.0f, 0.0f, -0x1.0001p-13f, 0.0f, -1.0f, -1.0f, -0x1.0002p+0f, 1.0f},
        {2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f,
         0.0f, 0.0f, -1.0f, 0.0f, -1.0f, -1.0f, -0.0f, 1.0f},
    };
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    glDepthMask(GL_FALSE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    if (cubemap)
        glDisable(GL_BLEND);
    else
        glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_SRC_ALPHA);
    if (cubemap)
        glViewport(0, 0, 512, 512);
    else
        glViewport(0, 0, truncate_float(sky_view_size[0]), truncate_float(sky_view_size[1]));

    RendererCamera *camera = renderer_camera;
    memcpy(camera->projection, projections[cubemap], sizeof camera->projection);
    memcpy(camera->view, frame_identity, sizeof frame_identity);
    memcpy(camera->model, frame_identity, sizeof frame_identity);
    math_mat4_multiply(camera->model_view, camera->model, camera->view);
    math_mat4_multiply(camera->view_projection, camera->view, camera->projection);
    math_mat4_multiply(camera->model_view_projection, camera->model_view, camera->projection);
    glUseProgram(sky_program);
    glUniform3fv(sky_world_uniform, 1, sky_world_position);
    glUniform3fv(sky_light_uniform, 1, frame_light_direction);
    glUniformMatrix4fv(sky_matrix_uniform, 1, GL_FALSE, camera->model_view_projection);
    if (!cubemap)
        glUniform1i(sky_flags_uniform, 0);
    int texture = cubemap ? sky_cube_texture : sky_screen_texture;
    glBindTexture(GL_TEXTURE_2D, texture_records[texture].gl_name);
}

static void draw_sky_quad(GLuint buffer, int cubemap)
{
    RendererBatch *batch = renderer_batch;
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferSubData(GL_ARRAY_BUFFER, 0, multiply_int(4, multiply_int(batch->vertex_count, batch->floats_per_vertex)),
                    batch->vertex_data);
    if (!cubemap)
        glVertexAttrib2f(1, 0.5f, 0.5f);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, multiply_int(4, batch->floats_per_vertex), NULL);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, multiply_int(4, batch->floats_per_vertex),
                          (const void *)(uintptr_t)12);
    glDrawArrays(GL_TRIANGLE_FAN, 0, batch->vertex_count);
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    if (!cubemap)
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    glUseProgram(0);
    glEnable(GL_DEPTH_TEST);
    if (!cubemap) {
        glDepthFunc(GL_LEQUAL);
        if (renderer_reverse_depth)
            glDepthFunc(GL_GEQUAL);
    }
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CW);
    if (cubemap)
        glDisable(GL_BLEND);
}

/* 0x140122690. Draw the sky quad at the far depth of the main view. */
void render_frame_draw_sky(float aspect)
{
    begin_sky_pass(0);
    RendererBatch *batch = renderer_batch;
    batch->floats_per_vertex = 6;
    float *out = batch->vertex_data;
    float distance = sky_view_distance;
    float vertical = distance * aspect;
    for (int vertex = 0; vertex < 4; vertex++) {
        out[0] = sky_corners[vertex][0];
        out[1] = sky_corners[vertex][1];
        out[2] = -0x1.ffff8p+13f;
        for (int axis = 0; axis < 3; axis++) {
            float horizontal = sky_view_axes[axis] * (out[0] == 1.0f ? distance : -distance);
            float height = sky_view_axes[3 + axis] * vertical;
            out[3 + axis] = (horizontal + (out[1] == 1.0f ? height : -height)) - sky_view_offset[axis];
        }
        out += 6;
    }
    batch->vertex_count = 4;
    draw_sky_quad(frame_mesh_buffer_names[2 * (int64_t)frame_cube_mesh_buffer], 0);
}

/* 0x140122CA0. Draw the direction quad for one sky cubemap face. */
void render_frame_draw_sky_face(float aspect, const float rotation[9])
{
    begin_sky_pass(1);
    RendererBatch *batch = renderer_batch;
    batch->vertex_count = 0;
    batch->floats_per_vertex = 6;
    GLuint buffer = frame_mesh_buffer_names[2 * (int64_t)frame_cube_mesh_buffer];
    float *out = batch->vertex_data;
    for (int vertex = 0; vertex < 4; vertex++) {
        out[0] = sky_corners[vertex][0];
        out[1] = sky_corners[vertex][1];
        out[2] = 0.0f;
        float vertical = out[1] == 1.0f ? aspect : -aspect;
        for (int axis = 0; axis < 3; axis++) {
            float direction = vertical * rotation[3 + axis];
            out[3 + axis] = (out[0] == 1.0f ? direction + rotation[axis] : direction - rotation[axis])
                          - rotation[6 + axis];
        }
        out += 6;
        batch->vertex_count++;
    }
    draw_sky_quad(buffer, 1);
}

#define world_program SR_GLOBAL(uint32_t, 0x1515ACFC0ULL)
#define world_view_uniform SR_GLOBAL(int32_t, 0x1515ACFD8ULL)
#define world_light_uniform SR_GLOBAL(int32_t, 0x1515ACFE8ULL)
#define world_matrix_uniform SR_GLOBAL(int32_t, 0x1515ACFF8ULL)
#define world_ambient_uniform SR_GLOBAL(int32_t, 0x1515ACFFCULL)
#define world_diffuse_uniform SR_GLOBAL(int32_t, 0x1515AD000ULL)
#define land_mask_matrix_uniform SR_GLOBAL(int32_t, 0x1515AD484ULL)
#define world_buffer_slots (&SR_GLOBAL(int32_t, 0x183E977A4ULL))
#define world_vertex_data (&SR_GLOBAL(int32_t, 0x195AD08C0ULL))

static void bind_world_texture(GLenum target, uint64_t slot_address)
{
    int32_t slot = SR_GLOBAL(int32_t, slot_address);
    glBindTexture(target, texture_records[slot].gl_name);
}

static void prepare_world_materials(void)
{
    static const struct {
        GLenum target;
        uint64_t slot_address;
    } samplers[] = {
        {GL_TEXTURE_2D, 0x183EBC404ULL}, {GL_TEXTURE_2D, 0x183EBE408ULL},
        {GL_TEXTURE_2D, 0x183EBC408ULL}, {GL_TEXTURE_CUBE_MAP, 0x183EBE42CULL},
        {GL_TEXTURE_2D_ARRAY, 0x183EBC41CULL}, {GL_TEXTURE_2D_ARRAY, 0x183EBC420ULL},
    };

    glUseProgram(world_program);
    glUniform3fv(world_view_uniform, 1, &SR_GLOBAL(float, 0x183F7C544ULL));
    glUniform3fv(world_light_uniform, 1, frame_light_direction);
    glUniform3fv(world_ambient_uniform, 1, &SR_GLOBAL(float, 0x184178D40ULL));
    glUniform3fv(world_diffuse_uniform, 1, &SR_GLOBAL(float, 0x184178D50ULL));
    glUniformMatrix4fv(world_matrix_uniform, 1, GL_FALSE, renderer_ui_matrix);
    for (size_t i = 0; i < sizeof samplers / sizeof samplers[0]; i++) {
        glActiveTexture(GL_TEXTURE0 + i);
        bind_world_texture(samplers[i].target, samplers[i].slot_address);
    }
    glActiveTexture(GL_TEXTURE0);
}

static void world_vertex_attributes(GLsizei stride, int mode)
{
    if (mode != 0 && mode != 1)
        return;

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, NULL);
    if (mode == 0) {
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (const void *)(uintptr_t)12);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, (const void *)(uintptr_t)20);
    }
}

/* 0x140189E80. Draw the base, overlay and detail meshes of the static world. */
void render_frame_draw_world_geometry(int mode)
{
    if (mode == 0)
        prepare_world_materials();
    else if (mode == 1)
        glUniformMatrix4fv(land_mask_matrix_uniform, 1, GL_FALSE, renderer_ui_matrix);

    glBindBuffer(GL_ARRAY_BUFFER, frame_mesh_buffer_names[2 * (int64_t)world_buffer_slots[0]]);
    int attributes = mode == 0 ? 3 : mode == 1 ? 1 : 0;
    for (int i = 0; i < attributes; i++)
        glEnableVertexAttribArray(i);
    world_vertex_attributes(multiply_int(4, world_vertex_data[0]), mode);
    glDrawArrays(GL_TRIANGLES, 0, world_vertex_data[1]);

    glBindBuffer(GL_ARRAY_BUFFER, frame_mesh_buffer_names[2 * (int64_t)world_buffer_slots[1]]);
    world_vertex_attributes(multiply_int(4, world_vertex_data[0]), mode);
    bind_world_texture(GL_TEXTURE_2D, 0x183EBC424ULL);
    glDrawArrays(GL_TRIANGLES, 0, world_vertex_data[3]);

    glBindBuffer(GL_ARRAY_BUFFER, frame_mesh_buffer_names[2 * (int64_t)world_buffer_slots[2]]);
    world_vertex_attributes(multiply_int(4, world_vertex_data[4]), mode);
    glActiveTexture(GL_TEXTURE0);
    bind_world_texture(GL_TEXTURE_2D, 0x183EBC414ULL);
    glActiveTexture(GL_TEXTURE0 + 2);
    bind_world_texture(GL_TEXTURE_2D, 0x183EBC418ULL);
    glActiveTexture(GL_TEXTURE0);
    glDrawArrays(GL_TRIANGLES, 0, world_vertex_data[5]);

    for (int i = 0; i < attributes; i++)
        glDisableVertexAttribArray(i);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

#define draw_scene_disabled SR_GLOBAL(int32_t, 0x16B165F68ULL)
#define draw_scene_order (&SR_GLOBAL(int32_t, 0x18417E1B8ULL))
#define draw_scene_view_position (&SR_GLOBAL(float, 0x183F7C544ULL))
#define draw_scene_view_direction (&SR_GLOBAL(float, 0x183F7C568ULL))
#define draw_scene_shading_texture SR_GLOBAL(int32_t, 0x183EBE408ULL)

typedef struct SceneModelUniforms {
    GLint view_position;
    GLint object_position;
    GLint object_orientation;
    GLint model_view_projection;
    GLint light_direction;
    GLint light_ambient;
    GLint light_diffuse;
    GLint view_direction;
} SceneModelUniforms;
#define scene_model_uniforms (&SR_GLOBAL(SceneModelUniforms, 0x1515AD2A8ULL))

typedef struct PreviewSelection {
    int32_t style, first_mesh;
    int32_t color_0, color_1, second_mesh, color_2;
} PreviewSelection;

#define preview_selection (&SR_GLOBAL(PreviewSelection, 0x151E461E8ULL))
#define preview_first_meshes (&SR_GLOBAL(int32_t, 0x183EBC244ULL))
#define preview_second_meshes (&SR_GLOBAL(int32_t, 0x183EBC2C4ULL))
#define preview_material SR_GLOBAL(int32_t, 0x183EBF17CULL)
#define preview_shadow SR_GLOBAL(int32_t, 0x183EBF170ULL)
#define preview_hdr_program SR_GLOBAL(GLuint, 0x1515ADA10ULL)
#define preview_model_program SR_GLOBAL(GLuint, 0x1515AD290ULL)
#define preview_source SR_GLOBAL(int32_t, 0x183EBE404ULL)
#define preview_destination SR_GLOBAL(int32_t, 0x183EBE430ULL)
#define preview_framebuffer SR_GLOBAL(int32_t, 0x183E97744ULL)

static void preview_mesh(int model, const float position[3], const float rotation[9], const float colors[4])
{
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture_records[preview_material].gl_name);
    glActiveTexture(GL_TEXTURE0 + 2);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture_records[render_frame_shading_cubemap].gl_name);
    camera_set_model(position, rotation);
    glUniformMatrix4fv(scene_model_uniforms->model_view_projection, 1, GL_FALSE, renderer_ui_matrix);
    for (int i = 0; i < 3; i++)
        glEnableVertexAttribArray(i);
    glBindBuffer(GL_ARRAY_BUFFER, model_vertex_buffer(model));
    world_vertex_attributes(multiply_int(4, model_meshes[model].stride), 0);
    glVertexAttrib4fv(3, colors);
    glDrawArrays(GL_TRIANGLES, 0, multiply_int(3, model_meshes[model].triangle_count));
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    for (int i = 0; i < 3; i++)
        glDisableVertexAttribArray(i);
    camera_reset_model();
    glActiveTexture(GL_TEXTURE0);
}

/* 0x1400FBA50 */
void render_frame_resolve_hdr(void)
{
    glDepthMask(GL_TRUE);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, frame_framebuffer_names[2 * preview_framebuffer]);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           client_texture_records[preview_destination].gl_name, 0);
    glUseProgram(preview_hdr_program);
    glBindTexture(GL_TEXTURE_2D, client_texture_records[preview_source].gl_name);
    glActiveTexture(GL_TEXTURE0 + 1);
    glBindTexture(GL_TEXTURE_2D, client_texture_records[preview_source].gl_name);
    glActiveTexture(GL_TEXTURE0);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

void render_frame_character_preview(void)
{
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           texture_records[preview_source].gl_name, 0);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);
    glClearColor(0.125f, 0.125f, 0.125f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    camera_begin_perspective(0, 0, 1024, 640, 0.125f, 1024.0f, 1.0f);
    static const float view[12] = {0,0,1, 1,0,0, 0,1,0, 0,0,1};
    memcpy(draw_scene_view_position, view, sizeof view);
    camera_set_view(draw_scene_view_position, draw_scene_view_position + 3);
    glUseProgram(preview_model_program);
    glActiveTexture(GL_TEXTURE0 + 1);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture_records[preview_shadow].gl_name);
    glActiveTexture(GL_TEXTURE0);

    const float position[3] = {0,0,0};
    float rotation[9] = {1,0,0, 0,1,0, 0,0,1};
    const float up[3] = {0,1,0};
    math_mat3_rotate_rows(rotation, up, 0x1.c463acp+1f);
    const float light[3] = {0.0f, 0.7f, 0.7f};
    float *ambient = &SR_GLOBAL(float, 0x184178D40ULL);
    float *diffuse = &SR_GLOBAL(float, 0x184178D50ULL);
    for (int i = 0; i < 3; i++)
        ambient[i] = diffuse[i] = 0.5f;
    const SceneModelUniforms *uniforms = scene_model_uniforms;
    glUniform3fv(uniforms->view_position, 1, draw_scene_view_position);
    glUniform3fv(uniforms->object_position, 1, position);
    glUniformMatrix3fv(uniforms->object_orientation, 1, GL_FALSE, rotation);
    glUniform3fv(uniforms->light_direction, 1, light);
    glUniform3fv(uniforms->light_ambient, 1, ambient);
    glUniform3fv(uniforms->light_diffuse, 1, diffuse);
    const PreviewSelection *selection = preview_selection;
    float colors[4] = {
        (selection->color_0 + 0.5f) * 0.0625f, (selection->color_1 + 0.5f) * 0.0625f,
        (selection->color_2 + 0.5f) * 0.0625f, 0.0f,
    };
    preview_mesh(preview_first_meshes[16 * selection->style + selection->first_mesh], position, rotation, colors);
    preview_mesh(preview_second_meshes[16 * selection->style + selection->second_mesh], position, rotation, colors);
    render_frame_resolve_hdr();
    camera_begin_2d();
}
#define scene_model_flags SR_GLOBAL(int32_t, 0x1515AD2E0ULL)
#define land_mask_model_view_uniform SR_GLOBAL(int32_t, 0x1515AD488ULL)

static void set_scene_lighting(const SceneEntry *entry)
{
    const SceneModelUniforms *uniforms = scene_model_uniforms;
    glUniform3fv(uniforms->view_position, 1, draw_scene_view_position);
    glUniform3fv(uniforms->object_position, 1, entry->position);
    glUniformMatrix3fv(uniforms->object_orientation, 1, GL_FALSE, entry->rotation);
    glUniform3fv(uniforms->light_direction, 1, frame_light_direction);
    glUniform3fv(uniforms->light_ambient, 1, &SR_GLOBAL(float, 0x184178D40ULL));
    glUniform3fv(uniforms->light_diffuse, 1, &SR_GLOBAL(float, 0x184178D50ULL));
    glUniform3fv(uniforms->view_direction, 1, draw_scene_view_direction);
}

/* 0x140124AF0. Submit sorted scene entries with the current pass's shader. */
void render_frame_draw_scene_models(int mode, int include_flagged)
{
    if (draw_scene_disabled)
        return;

    int with_materials = mode == 0;
    int attributes = mode == 0 || mode == 2 ? 3 : 1;
    glUniform1i(scene_model_flags, 0);
    for (int i = 0; i < attributes; i++)
        glEnableVertexAttribArray(i);
    if (with_materials) {
        glActiveTexture(GL_TEXTURE0 + 1);
        glBindTexture(GL_TEXTURE_2D, texture_records[draw_scene_shading_texture].gl_name);
        glActiveTexture(GL_TEXTURE0 + 2);
        glBindTexture(GL_TEXTURE_CUBE_MAP, texture_records[render_frame_shading_cubemap].gl_name);
    }

    int32_t last_texture = -1;
    int32_t last_model = -1;
    for (int i = 0; i < scene_queue_count; i++) {
        const SceneEntry *entry = &scene_queue[draw_scene_order[i]];
        if ((entry->flags & 2) && !include_flagged)
            continue;
        if (with_materials) {
            int32_t texture = (int32_t)entry->textures[0];
            if (texture != last_texture) {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, texture_records[texture].gl_name);
                last_texture = texture;
            }
            set_scene_lighting(entry);
        }

        camera_set_model(entry->position, entry->rotation);
        if (with_materials) {
            glUniformMatrix4fv(scene_model_uniforms->model_view_projection, 1, GL_FALSE, renderer_ui_matrix);
        } else if (mode == 1) {
            glUniformMatrix4fv(land_mask_matrix_uniform, 1, GL_FALSE, renderer_ui_matrix);
            glUniformMatrix4fv(land_mask_model_view_uniform, 1, GL_FALSE, renderer_camera->model_view);
        }

        int model = entry->model;
        if (model != last_model) {
            glBindBuffer(GL_ARRAY_BUFFER, model_vertex_buffer(model));
            world_vertex_attributes(multiply_int(4, model_meshes[model].stride), attributes == 3 ? 0 : 1);
            last_model = model;
        }
        glVertexAttrib4fv(3, entry->unknown_68);
        glDrawArrays(GL_TRIANGLES, 0, multiply_int(3, model_meshes[model].triangle_count));
    }

    camera_reset_model();
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    if (with_materials) {
        glActiveTexture(GL_TEXTURE0 + 2);
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
        glActiveTexture(GL_TEXTURE0);
    }
    for (int i = 0; i < attributes; i++)
        glDisableVertexAttribArray(i);
}

#define shading_framebuffer_slot SR_GLOBAL(int32_t, 0x183E9774CULL)
#define shade_cube_near SR_GLOBAL(float, 0x184178D6CULL)
#define shade_cube_far SR_GLOBAL(float, 0x184178D70ULL)

static void set_shading_face_camera(const float rotation[9])
{
    RendererCamera *camera = renderer_camera;
    float near = shade_cube_near, far = shade_cube_far;
    float depth = far - near;
    memcpy(camera->projection, frame_identity, sizeof camera->projection);
    camera->projection[10] = (near + far) * (-1.0f / depth);
    camera->projection[11] = -1.0f;
    camera->projection[14] = (far * -2.0f * near) / depth;
    camera->projection[15] = 0.0f;

    float view[16] = {0};
    float translation[16];
    memcpy(translation, frame_identity, sizeof translation);
    for (int axis = 0; axis < 3; axis++) {
        translation[12 + axis] = -draw_scene_view_position[axis];
        for (int column = 0; column < 3; column++)
            view[axis * 4 + column] = rotation[column * 3 + axis];
    }
    view[15] = 1.0f;
    for (int row = 0; row < 4; row++) {
        const float *position = &translation[4 * row];
        for (int column = 0; column < 4; column++)
            camera->view[row * 4 + column] =
                (position[3] * view[12 + column] + position[2] * view[8 + column])
                + (position[1] * view[4 + column] + position[0] * view[column]);
    }
    memcpy(camera->model, frame_identity, sizeof frame_identity);
    math_mat4_multiply(camera->model_view, camera->model, camera->view);
    math_mat4_multiply(camera->view_projection, camera->view, camera->projection);
    math_mat4_multiply(camera->model_view_projection, camera->model_view, camera->projection);
}

/* 0x140093E60. Render the sky and terrain into the shading cubemap and filter its mips. */
void render_frame_update_shading_cubemap(void)
{
    extern int32_t unk_14040488C;
    glDepthFunc(GL_LEQUAL);
    glBindFramebuffer(GL_FRAMEBUFFER, frame_framebuffer_names[2 * (int64_t)shading_framebuffer_slot]);
    for (int face = 0; face < 6; face++) {
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
            GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, texture_records[render_frame_shading_cubemap].gl_name, 0);
        glClearColor(0.125f, 0.125f, 0.125f, 0.0f);
        glStencilMask(UINT32_MAX);
        glClearStencil(0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        glStencilMask(0);

        float rotation[9];
        cube_face_rotation(rotation, face);
        if (face != 2)
            render_frame_draw_sky_face(1.0f, rotation);
        glViewport(0, 0, 512, 512);
        set_shading_face_camera(rotation);
        terrain_draw_reflection(0);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture_records[render_frame_shading_cubemap].gl_name);
    render_frame_filter_cubemap();
    if (renderer_reverse_depth)
        glDepthFunc(GL_GEQUAL);
    if (unk_14040488C && glClipControl)
        glClipControl(GL_LOWER_LEFT, renderer_reverse_depth ? GL_ZERO_TO_ONE : GL_NEGATIVE_ONE_TO_ONE);
}
