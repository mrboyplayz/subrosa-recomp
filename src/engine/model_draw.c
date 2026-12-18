#include <string.h>
#include "crt.h"
#include "camera.h"
#include "gl.h"
#include "model_draw.h"
#include "renderer.h"
#include "arith.h"
#include "math3d.h"

void model_draw_shadow_volume(int vertex_model, int index_model, const float position[3], const float rotation[9])
{
    const float *light = model_light_direction;
    float model_light[3];
    for (int axis = 0; axis < 3; axis++) {
        const float *row = &rotation[3 * axis];
        model_light[axis] = (light[1] * row[1] + light[0] * row[0]) + light[2] * row[2];
    }

    RendererCamera *camera = renderer_camera;
    const ShadowProgram *shader = shadow_volume_program;
    camera_set_model(position, rotation);
    glUseProgram(shader->program);
    glUniformMatrix4fv(shader->model, 1, GL_FALSE, camera->model);
    glUniformMatrix4fv(shader->model_view_projection, 1, GL_FALSE, camera->model_view_projection);
    glUniformMatrix4fv(shader->projection, 1, GL_FALSE, camera->projection);
    glUniformMatrix4fv(shader->view, 1, GL_FALSE, camera->view);
    glUniform3fv(shader->light_direction, 1, model_light);
    glUniform1f(shader->length, 64.0f);

    glBindBuffer(GL_ARRAY_BUFFER, model_vertex_buffer(vertex_model));
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, model_index_buffer(index_model));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, multiply_int(4, model_meshes[vertex_model].stride), NULL);
    glDrawElements(GL_TRIANGLES_ADJACENCY, multiply_int(6, model_meshes[index_model].adjacency_triangle_count),
                   GL_UNSIGNED_INT, NULL);
    glDisableVertexAttribArray(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    camera_reset_model();
}

void model_draw_at(int model, const float position[3], const float rotation[9], float size)
{
    const ModelMesh *mesh = &model_meshes[model];

    camera_set_model(position, rotation);
    camera_scale_model(size, size, size);
    glUniformMatrix4fv(renderer_ui_matrix_uniform, 1, 0, renderer_camera->model_view_projection);
    glBindBuffer(0x8892, (GLuint)model_vertex_buffer(model));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, 0x1406, 0, 4 * mesh->stride, (const void *)(intptr_t)0);
    glDrawArrays(4, 0, 3 * mesh->triangle_count);
    glDisableVertexAttribArray(0);
    glBindBuffer(0x8892, 0);
    /* The original's tail rebuilds the camera's model as the identity and
       takes model * view and model * view * projection again (0x1A724E640,
       0x1A724E6C0) from the matrices the camera holds. */
    camera_reset_model();
}

/* Uploads the matrix, draws the slot's triangles through its index buffer
   and puts the model back to the identity, as both indexed draws end. */
static void draw_indexed(int slot)
{
    const IndexedMesh *mesh = &indexed_meshes[slot];

    glUniformMatrix4fv(renderer_ui_matrix_uniform, 1, 0, renderer_camera->model_view_projection);
    glBindBuffer(0x8892, mesh->vertex_buffer);
    glBindBuffer(0x8893, mesh->index_buffer);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, 0x1406, 0, 12, (const void *)(intptr_t)0);
    glDrawElements(4, multiply_int(3, mesh->triangle_count), 0x1405, NULL);
    glDisableVertexAttribArray(0);
    glBindBuffer(0x8893, 0);
    glBindBuffer(0x8892, 0);
    camera_reset_model();
}

void model_draw_indexed_at(const float position[3], float size, int slot)
{
    /* The original rebuilds the identity and writes the position words
       itself rather than calling camera_set_model; with no turn the two
       produce the same model and products. */
    camera_set_model(position, NULL);
    camera_scale_model(size, size, size);
    draw_indexed(slot);
}

void model_draw_indexed_oriented(const float position[3], const float rotation[9], float size, int slot)
{
    camera_set_model(position, rotation);
    camera_scale_model(size, size, size);
    draw_indexed(slot);
}

#define skin_shader SR_GLOBAL(uint32_t, 0x1515AD380ULL)
#define skin_bind_position_uniform SR_GLOBAL(int32_t, 0x1515AD3B4ULL)
#define skin_position_uniform SR_GLOBAL(int32_t, 0x1515AD3B8ULL)
#define skin_orientation_uniform SR_GLOBAL(int32_t, 0x1515AD3BCULL)
#define skin_vertices(model) (&SR_GLOBAL(int32_t, 0x1669A49C0ULL + 0xC018CULL * (int64_t)(model)))
#define skin_buffer_slots (&SR_GLOBAL(int32_t, 0x183E987C4ULL))
#define skin_bones(pose) (&SR_GLOBAL(float, 0x145F18C00ULL + 960ULL * (int64_t)(pose)))

extern char slot_glBindBufferBase[] __asm__("glBindBufferBase");
extern char slot_glBindBufferRange[] __asm__("glBindBufferRange");
#define glBindBufferBase SR_GL_SLOT(slot_glBindBufferBase, void (*)(GLenum, GLuint, GLuint))
#define glBindBufferRange SR_GL_SLOT(slot_glBindBufferRange, void (*)(GLenum, GLuint, GLuint, GLintptr, GLsizeiptr))
#define character_models (&SR_GLOBAL(int32_t, 0x183EBC144ULL))

typedef struct CharacterJoint {
    int32_t parent;
    float anchor[3], pivot[3];
    uint8_t reserved[72];
} CharacterJoint;
_Static_assert(sizeof(CharacterJoint) == 100, "character joint stride");

static void prepare_character_bones(int human, int body)
{
    float *bind = skin_bones(human);
    float *positions = bind + 48;
    float *rotations = positions + 48;
    const float *pose = &SR_GLOBAL(float, 0x18430A54CULL + 1376ULL * human);
    const float *origins = &SR_GLOBAL(float, 0x166A649CCULL + 0xC018CULL * body);
    const CharacterJoint *joints = &SR_GLOBAL(CharacterJoint, 0x18399DEE0ULL);
    for (int k = 0; k < 3; k++)
        positions[k] = pose[k] - pose[6 + k] * 0.125f;
    for (int bone = 0; bone < 16; bone++) {
        memcpy(rotations + 9 * bone, pose + 21 * bone + 3, 9 * sizeof(float));
        if (!bone)
            continue;
        int parent = joints[bone].parent;
        const float *basis = rotations + 9 * parent;
        float offset[3];
        for (int k = 0; k < 3; k++) {
            float delta = joints[parent].pivot[k] - joints[parent].anchor[k];
            if (bone == 12 || bone == 15) {
                if (k == 1) delta -= 0.09375f;
                if (k == 2) delta -= 0.0625f;
            }
            offset[k] = joints[bone].pivot[k] - delta;
        }
        float *world = &SR_GLOBAL(float, 0x18329E64CULL + 0x6FF8ULL * human + 312ULL * bone);
        for (int k = 0; k < 3; k++) {
            float xz = offset[2] * basis[6 + k] + offset[0] * basis[k];
            float value = xz + (offset[1] * basis[3 + k] + positions[3 * parent + k]);
            positions[3 * bone + k] = value;
            world[k] = value;
        }
    }
    for (int bone = 0; bone < 16; bone++)
        memcpy(bind + 3 * bone, origins + 6 * bone, 3 * sizeof(float));
}

static int append_character_skin(int human, int model, int slot, int triangles)
{
    enum { GL_TRANSFORM_FEEDBACK_BUFFER = 0x8C8E };
    int bytes = multiply_int(12, model_meshes[model].stride);
    int count = model_meshes[character_models[slot]].triangle_count;
    glBindBufferRange(GL_TRANSFORM_FEEDBACK_BUFFER, 0, model_vertex_buffer(model),
                      multiply_int(bytes, triangles), multiply_int(bytes, count));
    model_skin_vertices(human, slot);
    return add_int(triangles, model_meshes[character_models[slot]].triangle_count);
}

/* 0x140022DF0. Concatenate the body and optional pieces into one feedback buffer. */
void model_skin_character(int human, int output_model)
{
    enum { GL_TRANSFORM_FEEDBACK_BUFFER = 0x8C8E };
    uint64_t offset = 0x6FF8ULL * human;
    int type = SR_GLOBAL(int32_t, 0x1832A5288ULL + offset);
    int style = SR_GLOBAL(int32_t, 0x1832A52A0ULL + offset);
    int extra = SR_GLOBAL(int32_t, 0x1832A52A8ULL + offset);
    int variant = SR_GLOBAL(int32_t, 0x1832A52B0ULL + offset);
    int body = (style >= 1 && style <= 3 ? style : 0) + (type == 1 ? 8 : 0);
    int first = 16 + 2 * type;
    int second = 19 + 2 * type + variant;
    int base_model = character_models[body];
    int triangles = model_meshes[base_model].triangle_count;
    if (extra > 0)
        triangles = add_int(triangles, model_meshes[character_models[first]].triangle_count);
    if (variant > 0)
        triangles = add_int(triangles, model_meshes[character_models[second]].triangle_count);
    ModelMesh *output = &model_meshes[output_model];
    if (output->triangle_count != triangles) {
        output->triangle_count = triangles;
        output->stride = 8;
        output->adjacency_triangle_count = model_meshes[base_model].triangle_count;
        SR_GLOBAL(int32_t, 0x16AD0BE5CULL + MODEL_MESH_STRIDE * output_model) = base_model;
    }
    prepare_character_bones(human, body);
    glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, model_vertex_buffer(output_model));
    model_skin_vertices(human, body);
    int written = model_meshes[character_models[body]].triangle_count;
    if (extra > 0)
        written = append_character_skin(human, output_model, first, written);
    if (variant > 0)
        append_character_skin(human, output_model, second, written);
}

/* 0x14011E730. Capture transformed vertices into the caller's feedback buffer. */
void model_skin_vertices(int pose, int model)
{
    static const unsigned attributes[] = {0, 1, 2, 4, 5};
    glUseProgram(skin_shader);
    for (size_t i = 0; i < sizeof attributes / sizeof attributes[0]; i++)
        glEnableVertexAttribArray(attributes[i]);
    glBindBuffer(GL_ARRAY_BUFFER, model_buffers[2 * (int64_t)skin_buffer_slots[model]]);

    int32_t *mesh = skin_vertices(model);
    GLsizei stride = multiply_int(4, mesh[1]);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, NULL);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (const void *)(uintptr_t)12);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, (const void *)(uintptr_t)20);
    glVertexAttribIPointer(4, 4, GL_INT, stride, (const void *)(uintptr_t)32);
    glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, stride, (const void *)(uintptr_t)48);

    const float *bones = skin_bones(pose);
    glUniform3fv(skin_bind_position_uniform, 16, bones);
    glUniform3fv(skin_position_uniform, 16, bones + 48);
    glUniformMatrix3fv(skin_orientation_uniform, 16, GL_FALSE, bones + 96);
    glEnable(GL_RASTERIZER_DISCARD);
    glBeginTransformFeedback(GL_POINTS);
    glDrawArrays(GL_POINTS, 0, mesh[0]);
    glEndTransformFeedback();
    glDisable(GL_RASTERIZER_DISCARD);
    for (size_t i = 0; i < sizeof attributes / sizeof attributes[0]; i++)
        glDisableVertexAttribArray(attributes[i]);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glUseProgram(0);
}

typedef struct UploadedMesh {
    int32_t vertex_count, vertex_stride;
    void *vertices;
    int32_t triangle_count, reserved_14;
    void *triangle_data[4];
    int32_t adjacency_triangle_count, reserved_3c;
    void *adjacency_indices;
    int32_t extra_pair_count, reserved_4c;
    void *extra_pairs;
    uint8_t reserved_58[MODEL_MESH_STRIDE - 0x58];
} UploadedMesh;
_Static_assert(sizeof(UploadedMesh) == MODEL_MESH_STRIDE, "uploaded mesh stride");

#define uploaded_meshes (&SR_GLOBAL(UploadedMesh, 0x16AD0BE00ULL))
#define mesh_build_vertex_count SR_GLOBAL(int32_t, 0x16A7DBDA0ULL)
#define mesh_build_vertex_stride SR_GLOBAL(int32_t, 0x16A7DBDA4ULL)
#define mesh_build_triangle_count SR_GLOBAL(int32_t, 0x16A91BDA8ULL)
#define mesh_build_extra_pair_count SR_GLOBAL(int32_t, 0x16AD03DB4ULL)

typedef struct MeshVertex {
    float position[3], uv[2], normal[3];
} MeshVertex;

#define build_positions (&SR_GLOBAL(float, 0x16A7DBDA8ULL))
#define build_vertex_normals (&SR_GLOBAL(float, 0x16A82BDA8ULL))
#define build_vertices (&SR_GLOBAL(MeshVertex, 0x16A88BDA8ULL))
#define build_indices (&SR_GLOBAL(int32_t, 0x16A91BDACULL))
#define build_normals (&SR_GLOBAL(float, 0x16AA53DB0ULL))
#define build_uvs (&SR_GLOBAL(float, 0x16AB13DB0ULL))
#define build_source_indices (&SR_GLOBAL(int32_t, 0x16AB73DB0ULL))
#define build_neighbors (&SR_GLOBAL(int32_t, 0x16ABA3DB0ULL))
#define build_normal_mode (&SR_GLOBAL(int32_t, 0x16ABD3DB0ULL))
#define build_adjacency (&SR_GLOBAL(int32_t, 0x16ABE3DB0ULL))

static const float *corner_position(int index)
{
    return build_positions + 3 * build_indices[index];
}

static int corners_match(int left, int right)
{
    const float *a = corner_position(left);
    const float *b = corner_position(right);
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
}

/* Match oppositely oriented edges by position so UV seams remain connected.
   The first matching triangle owns the edge, even on non-manifold meshes. */
static void match_mesh_edges(int count)
{
    for (int i = 0; i < count; i++) {
        math_triangle_normal(build_normals + 3 * i, corner_position(3 * i),
                             corner_position(3 * i + 1), corner_position(3 * i + 2));
        for (int k = 0; k < 3; k++)
            build_neighbors[3 * i + k] = -1;
    }
    for (int i = 0; i < count; i++) {
        for (int j = i + 1; j < count; j++) {
            for (int k = 0; k < 3; k++) {
                int edge = 3 * i + k;
                if (build_neighbors[edge] != -1)
                    continue;
                for (int l = 0; l < 3; l++) {
                    int other = 3 * j + l;
                    if (build_neighbors[other] != -1 ||
                        !corners_match(edge, 3 * j + (l + 1) % 3) ||
                        !corners_match(3 * i + (k + 1) % 3, other))
                        continue;
                    build_neighbors[edge] = j;
                    build_neighbors[other] = i;
                    build_adjacency[2 * edge + 1] = (l + 2) % 3;
                    build_adjacency[2 * other + 1] = (k + 2) % 3;
                    break;
                }
            }
        }
    }
}

static void remap_palette_uv(int model, float uv[2])
{
    float v = uv[1];
    if ((model >= SR_GLOBAL(int32_t, 0x183EBC244ULL) && model <= SR_GLOBAL(int32_t, 0x183EBC2C0ULL)) ||
        (model >= SR_GLOBAL(int32_t, 0x183EBC2C4ULL) && model <= SR_GLOBAL(int32_t, 0x183EBC340ULL))) {
        if ((v >= 0.9375f && v < 1.0f) || (v >= 0.8125f && v < 0.875f && uv[0] < 0.5f))
            uv[0] = 16.5f;
        if (v >= 0.75f && v < 0.8125f)
            uv[0] = 17.5f;
        if (v >= 0.875f && v < 0.9375f && uv[0] < 0.5f)
            uv[0] = 18.5f;
    }
    if (model == SR_GLOBAL(int32_t, 0x183EBB728ULL) && v >= 0.875f && v < 0.9375f && uv[0] < 0.0625f)
        uv[0] = 16.5f;
}

/* 0x1401449C0 */
void model_finalize_mesh(int index, int flat_shading)
{
    int count = mesh_build_triangle_count;
    match_mesh_edges(count);
    mesh_build_vertex_stride = 8;
    for (int face = 0; face < count; face++) {
        int mode = build_normal_mode[face];
        for (int k = 0; k < 3; k++) {
            int corner = 3 * face + k;
            MeshVertex *vertex = &build_vertices[corner];
            memcpy(vertex->position, corner_position(corner), sizeof vertex->position);
            memcpy(vertex->uv, build_uvs + 2 * corner, sizeof vertex->uv);
            const float *normal = build_normals + 3 * face;
            if (!flat_shading && mode != -2) {
                int source = mode == -1 ? corner : 3 * face + mode;
                normal = build_vertex_normals + 3 * build_indices[source];
            }
            memcpy(vertex->normal, normal, sizeof vertex->normal);
            remap_palette_uv(index, vertex->uv);
        }
    }
    for (int i = 0; i < 3 * count; i++) {
        build_source_indices[i] = build_indices[i];
        build_indices[i] = i;
    }
    for (int i = 0; i < 3 * count; i++) {
        int other = build_neighbors[i];
        build_adjacency[2 * i] = i;
        build_adjacency[2 * i + 1] = other == -1 ? i : 3 * other + build_adjacency[2 * i + 1];
    }
    model_upload_built_mesh(index);
}

static void copy_mesh_storage(void **storage, const void *source, int32_t bytes)
{
    crt_free(*storage);
    *storage = crt_malloc((unsigned long long)(int64_t)bytes);
    memcpy(*storage, source, (size_t)(int64_t)bytes);
}

/* 0x14004CE30. Store the built mesh and upload its vertices and adjacency. */
void model_upload_built_mesh(int index)
{
    static const uint64_t triangle_sources[] = {0x16A91BDACULL, 0x16AB73DB0ULL,
                                                 0x16AA53DB0ULL, 0x16ABA3DB0ULL};
    UploadedMesh *mesh = &uploaded_meshes[index];
    mesh->vertex_count = mesh_build_vertex_count;
    mesh->vertex_stride = mesh_build_vertex_stride;
    copy_mesh_storage(&mesh->vertices, &SR_GLOBAL(uint8_t, 0x16A88BDA8ULL),
                      multiply_int(12, multiply_int(mesh_build_vertex_stride, mesh_build_triangle_count)));
    mesh->triangle_count = mesh_build_triangle_count;
    mesh->adjacency_triangle_count = mesh_build_triangle_count;
    for (int i = 0; i < 4; i++)
        copy_mesh_storage(&mesh->triangle_data[i], &SR_GLOBAL(uint8_t, triangle_sources[i]),
                          multiply_int(12, mesh_build_triangle_count));
    copy_mesh_storage(&mesh->adjacency_indices, &SR_GLOBAL(uint8_t, 0x16ABE3DB0ULL),
                      multiply_int(24, mesh_build_triangle_count));
    mesh->extra_pair_count = mesh_build_extra_pair_count;
    copy_mesh_storage(&mesh->extra_pairs, &SR_GLOBAL(uint8_t, 0x16AD03DB8ULL),
                      multiply_int(8, mesh_build_extra_pair_count));
    glBindBuffer(GL_ARRAY_BUFFER, model_vertex_buffer(index));
    glBufferData(GL_ARRAY_BUFFER, multiply_int(12, multiply_int(mesh->vertex_stride, mesh->triangle_count)),
                 mesh->vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, model_index_buffer(index));
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, multiply_int(24, mesh->triangle_count),
                 mesh->adjacency_indices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}
