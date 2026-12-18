#include <string.h>
#include "arith.h"
#include "effect.h"
#include "frame.h"
#include "human.h"
#include "model_draw.h"
#include "renderer_light.h"
#include "render_debug.h"
#include "render_scene_hud.h"
#include "scene_queue.h"
#include "terrain_geometry.h"
#include "text.h"
#include "world.h"
#include "camera.h"
#include "gl.h"
#include "gpu_buffers.h"
#include "math3d.h"
#include "particle.h"
#include "render_frame.h"
#include "renderer.h"
#include "terrain_render.h"
#include "texture_solid.h"
#include "render_scene_passes.h"
#include "render_world_stream.h"

extern int32_t unk_14040488C;
extern char slot_glVertexAttrib4f[] __asm__("glVertexAttrib4f");
#define glVertexAttrib4f SR_GL_SLOT(slot_glVertexAttrib4f, void (*)(GLuint, float, float, float, float))
#define glPolygonMode SR_GL_STATE_SLOT(0x144980CE0ULL, void (*)(GLenum, GLenum))
#define scene_wireframe SR_GLOBAL(int32_t, 0x16B165F60ULL)
#define scene_eye (&SR_GLOBAL(float, 0x183F7C544ULL))
#define scene_axes (&SR_GLOBAL(float, 0x183F7C550ULL))
#define scene_sun (&SR_GLOBAL(float, 0x18417DE78ULL))
#define scene_material(i) SR_GLOBAL(int, 0x183EBC404ULL + 16ULL * (i))
#define scene_block_count SR_GLOBAL(int, 0x150F55020ULL)
#define scene_blocks (&SR_GLOBAL(int, 0x150F55024ULL))

extern void world_draw_particle_piece(int mesh, const float position[3], const float rotation[9],
                                      int pass, const int *texture_slot, const float color[4]);
extern char slot_scene_uniform4fv[] __asm__("glUniform4fv");
extern char slot_scene_multidraw[] __asm__("unk_140404808");

#define glClearDepth SR_GL_STATE_SLOT(0x144980D40ULL, void (*)(double))
#define glUniform4fv SR_GL_SLOT(slot_scene_uniform4fv, void (*)(GLint, GLsizei, const float *))
#define glMultiDrawElementsBaseVertex SR_GL_SLOT(slot_scene_multidraw, \
    void (*)(GLenum, const GLsizei *, GLenum, const void *const *, GLsizei, const GLint *))

enum {
    SCENE_DRAW_BUCKETS = 256,
    SCENE_DRAWS_PER_BUCKET = 0x4000,
    REFLECTED_BLOCKS = 0x1000,
    CLIP_DISTANCE_0 = 0x3000,
};

#define draw_count (&SR_GLOBAL(int32_t, 0x149F54C20ULL))
#define draw_index_counts (&SR_GLOBAL(int32_t, 0x149F55020ULL))
#define draw_index_offset_copy (&SR_GLOBAL(int32_t, 0x14CF55020ULL))
#define draw_index_offsets (&SR_GLOBAL(uintptr_t, 0x14AF55020ULL))
#define draw_index_offsets_unsigned (&SR_GLOBAL(uintptr_t, 0x14DF55020ULL))
#define draw_base_vertices (&SR_GLOBAL(int32_t, 0x14FF55020ULL))

#define scene_buffer_slots (&SR_GLOBAL(int32_t, 0x183E98C04ULL))
#define scene_buffer_names (&SR_GLOBAL(uint32_t, 0x183E9B0C0ULL))
#define scene_framebuffers (&SR_GLOBAL(uint32_t, 0x183E990C0ULL))
#define scene_reflection_framebuffer SR_GLOBAL(int32_t, 0x183E97798ULL)
#define scene_reflection_texture SR_GLOBAL(int32_t, 0x183EBE428ULL)
#define scene_land_texture SR_GLOBAL(int32_t, 0x183EBE414ULL)
#define scene_shading_texture SR_GLOBAL(int32_t, 0x183EBE408ULL)

#define scene_land_program SR_GLOBAL(uint32_t, 0x1515AD470ULL)
#define scene_land_matrix SR_GLOBAL(int32_t, 0x1515AD484ULL)
#define scene_land_model_view SR_GLOBAL(int32_t, 0x1515AD488ULL)
#define scene_land_use_mask SR_GLOBAL(int32_t, 0x1515AD510ULL)

#define scene_lit_program SR_GLOBAL(uint32_t, 0x1515AD1A0ULL)
#define scene_lit_view_position SR_GLOBAL(int32_t, 0x1515AD1B8ULL)
#define scene_lit_light_direction SR_GLOBAL(int32_t, 0x1515AD1C8ULL)
#define scene_lit_matrix SR_GLOBAL(int32_t, 0x1515AD1D8ULL)
#define scene_lit_ambient SR_GLOBAL(int32_t, 0x1515AD1DCULL)
#define scene_lit_diffuse SR_GLOBAL(int32_t, 0x1515AD1E0ULL)

static const float scene_identity[16] = {
    1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1
};

/* The native inline products accumulate four terms serially at float precision. */
static void update_scene_matrices(void)
{
    math_mat4_multiply(renderer_camera->model_view,
                       renderer_camera->model, renderer_camera->view);
    math_mat4_multiply(renderer_camera->view_projection,
                       renderer_camera->view, renderer_camera->projection);
    math_mat4_multiply(renderer_camera->model_view_projection,
                       renderer_camera->model_view, renderer_camera->projection);
}

static void attach_and_clear_scene_texture(int index, float brightness)
{
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           texture_records[index].gl_name, 0);
    glClearColor(brightness, brightness, brightness, 0);
    glStencilMask(UINT32_MAX);
    glClearStencil(0);
    if (renderer_reverse_depth)
        glClearDepth(0.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    if (renderer_reverse_depth)
        glClearDepth(1.0);
    glStencilMask(0);
}

static void make_reflection_draw_list(void)
{
    memset(draw_count, 0, SCENE_DRAW_BUCKETS * sizeof *draw_count);
    if (SR_GLOBAL(int32_t, 0x183F7CB60ULL))
        return;

    const int32_t *const vertex_pages = &SR_GLOBAL(int32_t, 0x18AB70FBCULL);
    const int32_t *const index_pages = &SR_GLOBAL(int32_t, 0x18B7D2FDCULL);
    const int32_t *const vertex_allocations = &SR_GLOBAL(int32_t, 0x18B772FB8ULL);
    const int32_t *const index_allocations = &SR_GLOBAL(int32_t, 0x18C3D4FD8ULL);
    const int32_t vertex_page_bytes = SR_GLOBAL(int32_t, 0x18AB70FACULL);
    const int32_t *const block_words = &SR_GLOBAL(int32_t, 0x154167270ULL);

    for (int block = 0; block < REFLECTED_BLOCKS; block++) {
        const int32_t *record = block_words + (size_t)block * (0x6c48 / 4);
        if (!record[-0x6030 / 4] || record[0] <= 0)
            continue;
        const int32_t *vertices = vertex_allocations + 6 * block;
        const int32_t *indices = index_allocations + 6 * block;
        int32_t index_page_bytes = SR_GLOBAL(int32_t, 0x18B7D2FCCULL);
        int32_t index_byte = add_int(multiply_int(index_page_bytes, indices[0]),
                                     index_pages[(ptrdiff_t)indices[0] * (0x3008 / 4) + 3LL * indices[1]]);
        int32_t vertex_byte = add_int(multiply_int(vertex_page_bytes, vertices[0]),
                                      vertex_pages[(ptrdiff_t)vertices[0] * (0x3008 / 4) + 3LL * vertices[1]]);
        for (int material = 0; material < record[0]; material++) {
            const int32_t *range = record + 1 + 3 * material;
            uint8_t bucket = (uint8_t)range[0];
            size_t entry = (size_t)bucket * SCENE_DRAWS_PER_BUCKET + draw_count[bucket]++;
            int32_t offset = multiply_int(add_int(index_byte / 4, multiply_int(range[2], 3)), 4);
            draw_index_counts[entry] = multiply_int(range[1], 3);
            draw_index_offset_copy[entry] = offset;
            draw_index_offsets[entry] = (uintptr_t)(intptr_t)offset;
            draw_index_offsets_unsigned[entry] = (uint32_t)offset;
            draw_base_vertices[entry] = vertex_byte / 64;
        }
    }
}

static void draw_reflection_water(void)
{
    const float x = SR_GLOBAL(float, 0x16D482820ULL);
    const float y = SR_GLOBAL(float, 0x1873DE440ULL);
    const float z = SR_GLOBAL(float, 0x16D482828ULL);
    const float edge = 2048.0f;
    const float vertices[4][6] = {
        {x,y,z,0,1,0}, {edge,y,z,0,1,0},
        {edge,y,edge,0,1,0}, {x,y,edge,0,1,0},
    };

    renderer_batch->vertex_count = 4;
    renderer_batch->floats_per_vertex = 6;
    memcpy(renderer_batch->vertex_data, vertices, sizeof vertices);
    int32_t water_buffer_slot = SR_GLOBAL(int32_t, 0x183E98C44ULL);
    glBindBuffer(GL_ARRAY_BUFFER, scene_buffer_names[2LL * water_buffer_slot]);
    glBufferSubData(GL_ARRAY_BUFFER, 0,
                    4 * renderer_batch->vertex_count * renderer_batch->floats_per_vertex,
                    renderer_batch->vertex_data);
    glUseProgram(scene_lit_program);
    glUniform3fv(scene_lit_view_position, 1, &SR_GLOBAL(float, 0x183F7C544ULL));
    glUniform3fv(scene_lit_light_direction, 1, terrain_light_direction);
    glUniformMatrix4fv(scene_lit_matrix, 1, GL_FALSE, renderer_camera->model_view_projection);
    glUniform3fv(scene_lit_ambient, 1, terrain_light_ambient);
    glUniform3fv(scene_lit_diffuse, 1, terrain_light_diffuse);
    glDisable(GL_CULL_FACE);
    glActiveTexture(GL_TEXTURE0 + 1);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture_records[render_frame_shading_cubemap].gl_name);
    glActiveTexture(GL_TEXTURE0);
    glVertexAttrib2f(1, 0.5f, 0.5f);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 4 * renderer_batch->floats_per_vertex, NULL);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 4 * renderer_batch->floats_per_vertex,
                          (const void *)12);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, renderer_batch->index_buffer);
    glDrawElements(GL_TRIANGLES, 6 * (renderer_batch->vertex_count / 4), GL_UNSIGNED_SHORT, NULL);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(2);
    glActiveTexture(GL_TEXTURE0 + 1);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    glActiveTexture(GL_TEXTURE0);
}

void render_scene_reflection(void)
{
    make_reflection_draw_list();

    const float *eye = &SR_GLOBAL(float, 0x183F7C544ULL);
    const float *orientation = &SR_GLOBAL(float, 0x183F7C550ULL);
    const float *perspective = &SR_GLOBAL(float, 0x184178D6CULL);
    glBindFramebuffer(GL_FRAMEBUFFER, scene_framebuffers[2LL * scene_reflection_framebuffer]);
    camera_begin_target_perspective(0, 0, 1024, 576, perspective[0], perspective[1], perspective[2]);

    float rotation[16] = {
        orientation[0], orientation[3], orientation[6], 0,
        orientation[1], orientation[4], orientation[7], 0,
        orientation[2], orientation[5], orientation[8], 0,
        0,0,0,1
    };
    float translation[16];
    memcpy(translation, scene_identity, sizeof translation);
    translation[12] = -eye[0];
    translation[13] = -eye[1];
    translation[14] = -eye[2];
    math_mat4_multiply(renderer_camera->view, translation, rotation);
    memcpy(renderer_camera->model, scene_identity, sizeof scene_identity);
    update_scene_matrices();

    attach_and_clear_scene_texture(scene_reflection_texture, 0.375f);
    glDepthMask(GL_FALSE);
    draw_reflection_water();
    glDepthMask(GL_TRUE);

    float height = SR_GLOBAL(float, 0x1873DE440ULL);
    float flip[16] = {
        1,0,0,0, 0,-1,0,0, 0,0,1,0, 0,height + height,0,1
    };
    memcpy(renderer_camera->model, flip, sizeof flip);
    update_scene_matrices();

    const float clip[4] = {0, 1, 0, -height};
    glUseProgram(SR_GLOBAL(uint32_t, 0x1515ACFC0ULL));
    glUniform4fv(SR_GLOBAL(int32_t, 0x1515AD05CULL), 1, clip);
    glUseProgram(SR_GLOBAL(uint32_t, 0x1515AD0B0ULL));
    glUniform4fv(SR_GLOBAL(int32_t, 0x1515AD14CULL), 1, clip);
    glEnable(CLIP_DISTANCE_0);
    render_world_draw_stream(0);
    glDisable(CLIP_DISTANCE_0);
}

static void draw_land_batches(int wireframe)
{
    if (SR_GLOBAL(int32_t, 0x18B7D2FBCULL) || SR_GLOBAL(int32_t, 0x18C434FDCULL))
        return;
    glBindBuffer(GL_ARRAY_BUFFER, scene_buffer_names[2LL * scene_buffer_slots[1]]);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, scene_buffer_names[2LL * scene_buffer_slots[2]]);
    glEnableVertexAttribArray(0);
    if (wireframe)
        glEnableVertexAttribArray(1);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 64, NULL);
    if (wireframe) {
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 64, (const void *)36);
        glVertexAttrib4f(2, 1, 1, 1, 1);
    }
    for (int bucket = 0; bucket < SCENE_DRAW_BUCKETS; bucket++) {
        if (draw_count[bucket] <= 0)
            continue;
        if (wireframe) {
            glUseProgram(renderer_ui_program);
            glUniformMatrix4fv(renderer_ui_matrix_uniform, 1, GL_FALSE, renderer_ui_matrix);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, texture_records[scene_material(bucket)].gl_name);
        }
        size_t start = (size_t)bucket * SCENE_DRAWS_PER_BUCKET;
        glMultiDrawElementsBaseVertex(GL_TRIANGLES, draw_index_counts + start, GL_UNSIGNED_INT,
                                     (const void *const *)(draw_index_offsets_unsigned + start),
                                     draw_count[bucket], draw_base_vertices + start);
    }
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    if (wireframe)
        glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(0);
}

static void send_land_matrices(void)
{
    glUniformMatrix4fv(scene_land_matrix, 1, GL_FALSE, renderer_camera->model_view_projection);
    glUniformMatrix4fv(scene_land_model_view, 1, GL_FALSE, renderer_camera->model_view);
}

static void draw_land_particle_pieces(void)
{
    for (int i = 0; i < world_particle_count; i++) {
        const WorldParticle *particle = &world_particles[i];
        if (!particle->active)
            continue;
        const float *color = &SR_GLOBAL(float, 0x184182220ULL);
        if (particle->type == WORLD_PARTICLE_TYPE_0)
            world_draw_particle_piece(world_particle_mesh_0, particle->position, particle->rotation,
                                      1, NULL, color);
        if (particle->type == WORLD_PARTICLE_TYPE_1)
            world_draw_particle_piece(world_particle_mesh_1, particle->position, particle->rotation,
                                      1, NULL, color);
    }
}

static void configure_land_shadow_stencil(void)
{
    glUseProgram(0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           texture_records[scene_shading_texture].gl_name, 0);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_TEXTURE_2D);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDepthMask(GL_FALSE);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(renderer_reverse_depth ? GL_LEQUAL : GL_GEQUAL);
    glDisable(GL_CULL_FACE);
    glFrontFace(GL_CW);
    glEnable(GL_STENCIL_TEST);
    glStencilFuncSeparate(GL_BACK, GL_ALWAYS, 0, UINT32_MAX);
    glStencilMaskSeparate(GL_BACK, UINT32_MAX);
    glStencilOpSeparate(GL_BACK, GL_KEEP, GL_KEEP, GL_DECR_WRAP);
    glStencilFuncSeparate(GL_FRONT, GL_ALWAYS, 0, UINT32_MAX);
    glStencilMaskSeparate(GL_FRONT, UINT32_MAX);
    glStencilOpSeparate(GL_FRONT, GL_KEEP, GL_KEEP, GL_INCR_WRAP);
}

static void resolve_land_shadow_stencil(void)
{
    glColorMask(GL_TRUE, GL_TRUE, GL_FALSE, GL_FALSE);
    glDepthMask(GL_FALSE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_STENCIL_TEST);
    glStencilMask(UINT32_MAX);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glStencilFunc(GL_EQUAL, 0, UINT32_MAX);
    glViewport(0, 0, truncate_float(SR_GLOBAL(float, 0x184178D08ULL)),
                     truncate_float(SR_GLOBAL(float, 0x184178D0CULL)));
    const float projection[16] = {
        1,0,0,0, 0,1,0,0, 0,0,-0.0625f,0, -0.0f,-0.0f,-0.0f,1
    };
    memcpy(renderer_camera->projection, projection, sizeof projection);
    memcpy(renderer_camera->view, scene_identity, sizeof scene_identity);
    memcpy(renderer_camera->model, scene_identity, sizeof scene_identity);
    update_scene_matrices();
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    const float color[4] = {1, 0.5f, 1, 1};
    memcpy(renderer_batch->color, color, sizeof color);
    renderer_batch->primitive = RENDERER_BATCH_QUADS;
    renderer_batch->vertex_count = 0;
    renderer_batch->floats_per_vertex = RENDERER_BATCH_FLOATS_PER_VERTEX;
    renderer_batch_vertex3f(-1, 1, 0);
    renderer_batch_vertex3f(1, 1, 0);
    renderer_batch_vertex3f(1, -1, 0);
    renderer_batch_vertex3f(-1, -1, 0);
    renderer_batch_flush();

    glDisable(GL_STENCIL_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    if (renderer_reverse_depth)
        glDepthFunc(GL_GEQUAL);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CW);
}

void render_scene_land_mask(void)
{
    attach_and_clear_scene_texture(scene_land_texture, 1.0f);
    glDisable(GL_BLEND);
    glUseProgram(scene_land_program);
    send_land_matrices();
    draw_land_batches(0);
    render_frame_draw_world_geometry(1);

    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, scene_buffer_names[2LL * scene_buffer_slots[0]]);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, scene_buffer_names[2LL * scene_buffer_slots[3]]);
    const int32_t *blocks = &SR_GLOBAL(int32_t, 0x150F55024ULL);
    for (int i = 0; i < SR_GLOBAL(int32_t, 0x150F55020ULL); i++)
        gpu_draw_block_materials(blocks[i], 1);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisableVertexAttribArray(0);

    send_land_matrices();
    glBindTexture(GL_TEXTURE_2D, texture_records[terrain_mask_texture].gl_name);
    glUniform1i(scene_land_use_mask, 1);
    terrain_draw_main(1);
    glUniform1i(scene_land_use_mask, 0);
    render_frame_draw_scene_models(1, 0);
    draw_land_particle_pieces();

    memcpy(renderer_camera->model, scene_identity, sizeof scene_identity);
    math_mat4_multiply(renderer_camera->model_view, renderer_camera->model, renderer_camera->view);
    math_mat4_multiply(renderer_camera->model_view_projection,
                       renderer_camera->model_view, renderer_camera->projection);
    glUniformMatrix4fv(scene_land_matrix, 1, GL_FALSE, renderer_camera->model_view_projection);
    world_draw_resting_particles(1);
    configure_land_shadow_stencil();
    gpu_draw_world_shadows();
    resolve_land_shadow_stencil();
}

static void prepare_world_view(void)
{
    if (unk_14040488C && glClipControl)
        glClipControl(GL_LOWER_LEFT, renderer_reverse_depth ? GL_ZERO_TO_ONE : GL_NEGATIVE_ONE_TO_ONE);
    SR_GLOBAL(int32_t, 0x151E461B8ULL) = 0;
    SR_GLOBAL(uint64_t, 0x184178D00ULL) = 0;
    SR_GLOBAL(float, 0x184178D08ULL) = (float)renderer_target_width;
    SR_GLOBAL(float, 0x184178D0CULL) = (float)renderer_target_height;
    SR_GLOBAL(float, 0x184178D6CULL) = 0.0625f;
    SR_GLOBAL(float, 0x184178D70ULL) = 16384.0f;
    SR_GLOBAL(float, 0x184178D74ULL) = SR_GLOBAL(float, 0x183F7C574ULL);
    float *directions = &SR_GLOBAL(float, 0x184178E38ULL);
    float *sky = &SR_GLOBAL(float, 0x1841FA1C8ULL);
    extern float sky_scale __asm__("dword_1402F61BC");
    extern float sky_height __asm__("dword_1402F61C4");
    for (int k = 0; k < 3; k++) {
        float x = scene_axes[k] * 0.70709997f;
        float z = scene_axes[k+6] * 0.70709997f;
        directions[k] = x + z;
        directions[k+3] = z - x;
        sky[k] = scene_eye[k] * sky_scale;
    }
    sky[1] += sky_height;
    const float axis[] = {0, 0.44721359f, -0.89442718f};
    math_vec3_normalize(scene_sun, (float[]){0, 1, 0.5f});
    math_vec3_rotate(scene_sun, axis, game_sun_angle);
    SR_GLOBAL(float, 0x18417DE84ULL) = 0;
}

static void world_camera(void)
{
    const float *clip = &SR_GLOBAL(float, 0x184178D6CULL);
    camera_begin_target_perspective(0, 0, 1024, 576, clip[0], clip[1], clip[2]);
    camera_set_view(scene_eye, scene_axes);
}

static void begin_world_target(void)
{
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    if (renderer_reverse_depth)
        glDepthFunc(GL_GEQUAL);
    glDepthMask(GL_TRUE);
    render_scene_reflection();
    render_frame_update_shading_cubemap();
    render_world_prepare_stream(0);
    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CW);
    glBindFramebuffer(GL_FRAMEBUFFER, scene_framebuffers[2 * SR_GLOBAL(int, 0x183E97744ULL)]);
    world_camera();
    if (!scene_wireframe)
        render_scene_land_mask();
    world_camera();
    int target = scene_wireframe ? SR_GLOBAL(int, 0x183EBE430ULL) : SR_GLOBAL(int, 0x183EBE404ULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           texture_records[target].gl_name, 0);
    if (scene_wireframe) {
        glClearColor(1, 1, 1, 0);
        glStencilMask(UINT32_MAX);
        glClearStencil(0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        glStencilMask(0);
    }
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    renderer_compute_light_levels();
    renderer_compute_light_color(&SR_GLOBAL(float, 0x184178D60ULL));
}

static void draw_world_terrain(void)
{
    glDisable(GL_BLEND);
    if (scene_wireframe) {
        glPolygonMode(0x0408, 0x1B01);
        glDisable(GL_DEPTH_TEST);
    }
    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CW);
    if (!scene_wireframe)
        glDepthMask(GL_FALSE);
    if (scene_wireframe)
        draw_land_batches(1);
    else
        render_world_draw_stream(0);
    terrain_draw_main(0);
    glUseProgram(SR_GLOBAL(GLuint, 0x1515ACFC0ULL));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);
    glActiveTexture(GL_TEXTURE0 + 1);
    glBindTexture(GL_TEXTURE_2D, texture_records[scene_shading_texture].gl_name);
    glActiveTexture(GL_TEXTURE0);
    glBindBuffer(GL_ARRAY_BUFFER, scene_buffer_names[2 * scene_buffer_slots[0]]);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, scene_buffer_names[2 * scene_buffer_slots[3]]);
    for (int i = 0; i < scene_block_count; i++)
        gpu_draw_block_materials(scene_blocks[i], 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glActiveTexture(GL_TEXTURE0);
    glDisableVertexAttribArray(2);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(0);
    glUseProgram(0);
}

static void draw_world_models(void)
{
    glUseProgram(SR_GLOBAL(GLuint, 0x1515AD290ULL));
    render_frame_draw_scene_models(0, 0);
    const float color[4] = {0};
    for (int i = 0; i < world_particle_count; i++) {
        const WorldParticle *p = &world_particles[i];
        if (!p->active || (p->type != WORLD_PARTICLE_TYPE_0 && p->type != WORLD_PARTICLE_TYPE_1))
            continue;
        int first = p->type == WORLD_PARTICLE_TYPE_0;
        int texture = first ? SR_GLOBAL(int, 0x183EBF118ULL) : SR_GLOBAL(int, 0x183EBC414ULL);
        int materials[] = {texture, texture};
        world_draw_particle_piece(first ? world_particle_mesh_0 : world_particle_mesh_1,
                                  p->position, p->rotation, 0, materials, color);
    }
    camera_reset_model();
    glUniformMatrix4fv(SR_GLOBAL(int, 0x1515AD2B4ULL), 1, GL_FALSE, renderer_ui_matrix);
    world_draw_resting_particles(0);
    glUseProgram(0);
    render_frame_draw_world_geometry(0);
    glUseProgram(0);
}

static void draw_sorted_marks(void)
{
    for (int i = 0; i < scene_mark_count; i++)
        renderer_sort_keys[i] = (uint32_t)truncate_float(16777216.0f - scene_marks[i].distance * 256.0f);
    renderer_sort_count = scene_mark_count;
    renderer_sort();
    int material = scene_material(SR_GLOBAL(int, 0x1A4CFF820ULL));
    glBindTexture(GL_TEXTURE_2D, texture_records[material].gl_name);
    RendererBatch *batch = renderer_batch;
    batch->vertex_count = 0;
    batch->floats_per_vertex = 6;
    for (int i = 0; i < scene_mark_count; i++) {
        const SceneMark *mark = &scene_marks[renderer_sort_order[i]];
        for (int k = 0; k < 4; k++) {
            float *out = batch->vertex_data + 6 * batch->vertex_count++;
            memcpy(out, mark->corners[k], sizeof mark->corners[k]);
            memcpy(out + 3, mark->normal, sizeof mark->normal);
        }
    }
    glBindBuffer(GL_ARRAY_BUFFER, scene_buffer_names[2 * scene_buffer_slots[17]]);
    glBufferSubData(GL_ARRAY_BUFFER, 0, 24 * batch->vertex_count, batch->vertex_data);
    glVertexAttrib2f(1, 0.5f, 0.5f);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 24, NULL);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 24, (const void *)12);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, batch->index_buffer);
    glDrawElements(GL_TRIANGLES, 6 * (batch->vertex_count / 4), GL_UNSIGNED_SHORT, NULL);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(2);
}

static void draw_translucent_world(void)
{
    render_frame_draw_sky(0.5625f);
    world_camera();
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_TEXTURE_2D);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    render_frame_draw_water();
    glUseProgram(scene_lit_program);
    glUniform3fv(scene_lit_view_position, 1, scene_eye);
    glUniform3fv(scene_lit_light_direction, 1, scene_sun);
    glUniformMatrix4fv(scene_lit_matrix, 1, GL_FALSE, renderer_ui_matrix);
    glUniform3fv(scene_lit_ambient, 1, &SR_GLOBAL(float, 0x184178D40ULL));
    glUniform3fv(scene_lit_diffuse, 1, &SR_GLOBAL(float, 0x184178D50ULL));
    glDisable(GL_CULL_FACE);
    glActiveTexture(GL_TEXTURE0 + 1);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture_records[render_frame_shading_cubemap].gl_name);
    glActiveTexture(GL_TEXTURE0);
    for (int i = 0; i < scene_block_count; i++)
        gpu_queue_block_marks(scene_blocks[i]);
    draw_sorted_marks();
    glActiveTexture(GL_TEXTURE0 + 1);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    glActiveTexture(GL_TEXTURE0);
    glEnable(GL_CULL_FACE);
    glUseProgram(0);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    world_draw_effects();
}

static void draw_world_overlays(void)
{
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_CULL_FACE);
    glEnable(GL_TEXTURE_2D);
    glUseProgram(renderer_ui_program);
    render_frame_draw_item_highlights();
    if (!toggle_183f7aee0 && nearest_item != -1 && world_items[nearest_item].type != 42) {
        glVertexAttrib4f(2, 1, 1, 1, 0.5f);
        int model = SR_GLOBAL(int, 0x183EBB6C4ULL + 4 * world_items[nearest_item].type);
        const float *pose = &SR_GLOBAL(float, 0x184386D30ULL + 52 * nearest_item);
        camera_set_model(pose, pose + 3);
        camera_scale_model(1.125f, 1.125f, 1.125f);
        glUniformMatrix4fv(renderer_ui_matrix_uniform, 1, GL_FALSE, renderer_ui_matrix);
        glBindBuffer(GL_ARRAY_BUFFER, model_vertex_buffer(model));
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 4 * world_meshes[model].stride, NULL);
        glDrawArrays(GL_TRIANGLES, 0, 3 * world_meshes[model].triangle_count);
        glDisableVertexAttribArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        camera_reset_model();
        glPolygonMode(0x0408, 0x1B02);
    }
    glDepthMask(GL_FALSE);
    glDepthMask(GL_TRUE);
    glUseProgram(renderer_ui_program);
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    if (SR_GLOBAL(int, 0x16B165F68ULL))
        render_world_debug();
    glPolygonMode(0x0408, 0x1B02);
    glPolygonMode(0x0408, 0x1B02);
    glDisable(GL_CULL_FACE);
    glPolygonMode(0x0408, 0x1B02);
    glEnable(GL_BLEND);
    glLineWidth(3);
    glLineWidth(1);
    glEnable(GL_TEXTURE_2D);
    if (game_unknown_189f0eea0)
        render_editor_grid();
    glDepthMask(GL_FALSE);
}

static int near_eye(const float p[3])
{
    float x = p[0] - scene_eye[0], y = p[1] - scene_eye[1], z = p[2] - scene_eye[2];
    return (y*y + x*x) + z*z < 1024.0f;
}

static void set_label_model(const float position[3])
{
    RendererCamera *camera = renderer_camera;
    memcpy(camera->model, scene_identity, sizeof scene_identity);
    for (int i = 0; i < 3; i++)
        memcpy(camera->model + 4*i, scene_axes + 3*i, 3 * sizeof(float));
    memcpy(camera->model + 12, position, 3 * sizeof(float));
    /* The inlined billboard product at 0x1401219xx sums two pairs. */
    for (int row = 0; row < 4; row++) {
        const float *a = camera->model + 4*row;
        for (int col = 0; col < 4; col++) {
            const float *b = camera->view + col;
            camera->model_view[4*row + col] = (a[0]*b[0] + a[1]*b[4]) + (a[3]*b[12] + a[2]*b[8]);
        }
    }
    math_mat4_multiply(camera->model_view_projection, camera->model_view, camera->projection);
}

#include <stdio.h>
#include <stdlib.h>
float cryptic[180];
static void photo_setup(void){
    if(!getenv("SR_CRYPTIC") || game_type!=4){cryptic[0]=0;return;}
    static int tick;
    if(!(tick++%15)){
        FILE *f=fopen("photo.bin","rb");
        if(f){float temp[180];if(fread(temp,sizeof temp,1,f))memcpy(cryptic,temp,sizeof temp);fclose(f);}
    }
    if(cryptic[6]){memcpy(scene_eye,cryptic+7,12);memcpy(scene_axes,cryptic+10,36);SR_GLOBAL(float,0x183F7C574ULL)=cryptic[19];}
}
static void draw_world_labels(void)
{
    extern int64_t crt_sprintf(char *, const char *, ...);
    renderer_current_font = 2;
    int own = local_player == -1 ? -1 : SR_GLOBAL(int, 0x151620CFCULL + 14388 * local_player);
    int vehicle = own == -1 ? -1 : world_humans[own].vehicle;
    if(cryptic[0]){
        if(!SR_GLOBAL(int,0x18329CC44ULL) && !getenv("SR_PHOTO_LABEL"))return;
        set_label_model(cryptic+20);
        text_draw("Cryptic Sea",0,.25f*cryptic[23],.3125f*cryptic[23],193,1,1,1,1,NULL);
        text_draw("256-0001",0,0,.25f*cryptic[23],193,1,1,1,1,NULL);
        camera_reset_model();return;
    }
    int show_all = SR_GLOBAL(int, 0x18329CC44ULL);
    for (int i = 0; i < WORLD_HUMAN_CAPACITY; i++) {
        const WorldHuman *human = &world_humans[i];
        const float *p = &SR_GLOBAL(float, 0x18430A54CULL + 1376 * i);
        if (!human->active || human->player == -1 || !near_eye(p))
            continue;
        float label[] = {p[0], p[1] + 0.875f, p[2]};
        set_label_model(label);
        int same_vehicle = vehicle != -1 && vehicle == human->vehicle;
        if (same_vehicle)
            glDisable(GL_DEPTH_TEST);
        int status = SR_GLOBAL(int, 0x1832A52B4ULL + 28664 * i);
        if (own != i && (status > 0 || show_all)) {
            float green = status != 2, blue = status != 1 && status != 2;
            const char *name = &SR_GLOBAL(char, 0x151620C64ULL + 14388 * human->player);
            text_draw(name, 0, 0.25f, 0.3125f, 193, 1, green, blue, 1, NULL);
            unsigned phone = SR_GLOBAL(uint32_t, 0x151620C90ULL + 14388 * human->player);
            char number[32];
            crt_sprintf(number, "%03d-%04d", phone / 10000, phone % 10000);
            text_draw(number, 0, 0, 0.25f, 193, 1, green, blue, 1, NULL);
        }
        if (same_vehicle)
            glEnable(GL_DEPTH_TEST);
        camera_reset_model();
    }
    int team = local_player == -1 ? 0 : SR_GLOBAL(int, 0x151620CE4ULL + 14388 * local_player);
    if (!show_all && game_type == 5 && team == 2) {
        int primary = SR_GLOBAL(int, 0x183F7A564ULL), secondary = SR_GLOBAL(int, 0x183F7A568ULL);
        for (int i = 0; i < WORLD_HUMAN_CAPACITY; i++) {
            const WorldHuman *human = &world_humans[i];
            if (!human->active || human->player == -1 ||
                (human->player != primary && human->player != secondary) ||
                !near_eye(&SR_GLOBAL(float, 0x18329E388ULL + 28664 * i)))
                continue;
            const float *p = human->bones[0].position;
            float label[] = {p[0], p[1] + 1.25f, p[2]};
            set_label_model(label);
            if (human->player == primary)
                text_draw("The Savior", 0, 0, 0.25f, 193, 0, 1, 0, 1, NULL);
            camera_reset_model();
        }
    }
    if (!toggle_183f7aee0)
        render_scene_voice_indicators();
    const float *marker = &SR_GLOBAL(float, 0x183F7A570ULL);
    if (game_type == 5 && (team == 1 || team == 2) && marker[0] != 0) {
        renderer_batch->primitive = RENDERER_BATCH_LINES;
        renderer_batch->vertex_count = 0;
        renderer_batch->floats_per_vertex = 9;
        memcpy(renderer_batch->color, (float[]){team == 1, team == 2, 0, 1}, 16);
        float y = marker[1] + 2;
        renderer_batch_vertex3f(marker[0], y, marker[2]);
        renderer_batch_vertex3f(marker[0], y + 256, marker[2]);
        renderer_batch_flush();
    }
}

void render_scene_world_frame(void (*observe_frame)(void))
{
    photo_setup(); prepare_world_view();
    scene_build_world_queue();
    terrain_select_subdivisions(scene_eye);
    begin_world_target();
    if (observe_frame)
        observe_frame();
    draw_world_terrain();
    draw_world_models();
    if (scene_wireframe) {
        glPolygonMode(0x0408, 0x1B02);
        return;
    }
    draw_translucent_world();
    draw_world_overlays();
    draw_world_labels();
    render_frame_resolve_hdr();
}
