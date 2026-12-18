/* Drawing a loaded mesh at a position and orientation. The model table is one
 * word per model at 0x183E977C4: the index of the model's entry in the vertex
 * buffer table at 0x183E9B0C0 (8 bytes per entry, the GL buffer number in the
 * first word). The mesh records are 0xE30 bytes each at 0x16AD0BE04, indexed
 * by the model number itself: the vertex stride in floats at +0 and the
 * triangle count at +0xC. */
#ifndef SR_ENGINE_MODEL_DRAW_H
#define SR_ENGINE_MODEL_DRAW_H
#include "memory.h"

#define MODEL_MESH_STRIDE 0xE30ULL
#define model_table (&SR_GLOBAL(int32_t, 0x183E977C4ULL))
#define model_mesh(model) (model_table[(int64_t)(int32_t)(model)])
#define model_meshes (&SR_GLOBAL(ModelMesh, 0x16AD0BE04ULL))
/* The vertex buffer table: 8 bytes per entry, the GL buffer number in the
 * entry's first word. */
#define model_buffers (&SR_GLOBAL(int32_t, 0x183E9B0C0ULL))
#define model_vertex_buffer(model) (model_buffers[2 * (int64_t)(int32_t)(model_mesh(model))])
#define model_index_buffer(model) (model_buffers[2 * (int64_t)(int32_t)(model_mesh(model)) + 1])

typedef struct ModelMesh {
    int32_t stride;                 /* +0, floats per vertex */
    uint8_t unknown_4[8];
    int32_t triangle_count;         /* +0xC */
    uint8_t unknown_10[0x34 - 0x10];
    int32_t adjacency_triangle_count; /* +0x34, six indices per triangle */
    uint8_t unknown_38[MODEL_MESH_STRIDE - 0x38];
} __attribute__((packed)) ModelMesh;
_Static_assert(sizeof(ModelMesh) == 0xE30, "mesh stride");

typedef struct ShadowProgram {
    uint32_t program;
    uint8_t unknown_04[0x10];
    int32_t model, model_view_projection, light_direction, length, projection, view;
} ShadowProgram;
#define shadow_volume_program (&SR_GLOBAL(ShadowProgram, 0x1515AD830ULL))
#define model_light_direction (&SR_GLOBAL(float, 0x18417DE78ULL))

/* Draws an indexed shadow volume using the supplied models' positions and
   adjacency indices. The rotation maps the light into model space. 0x140124FE0 */
void model_draw_shadow_volume(int vertex_model, int index_model, const float position[3], const float rotation[9]);

/* Places the model at position with orientation (either may be NULL), scales
 * it by size on all axes, uploads the camera's model * view * projection,
 * binds the vertex buffer the table names, draws the triangles, and finishes
 * by putting the model back to the identity and retaking the products.
 * 0x140125270 */
void model_draw_at(int model, const float position[3], const float rotation[9], float size);

/* The indexed debug meshes (a sphere and its kin): 40 bytes per slot at
 * 0x1665C4A00, the vertex and index buffer names at +0 and +4 and the
 * triangle count at +0x18. Vertices are three packed floats. */
typedef struct IndexedMesh {
    uint32_t vertex_buffer;
    uint32_t index_buffer;
    int32_t vertex_count;           /* +0x8 */
    uint32_t unknown_c;
    float (*vertices)[3];           /* +0x10 */
    int32_t triangle_count;         /* +0x18 */
    uint32_t unknown_1c;
    uint32_t (*indices)[3];         /* +0x20 */
} IndexedMesh;
_Static_assert(sizeof(IndexedMesh) == 40, "indexed mesh stride");
#define indexed_meshes (&SR_GLOBAL(IndexedMesh, 0x1665C4A00ULL))

/* Generate and upload seven resolutions of the indexed sphere. 0x14014CBE0 */
void model_build_debug_spheres(void);

/* Draws indexed mesh slot at position (NULL: the origin) scaled by size,
 * with no turn. 0x140125670 */
void model_draw_indexed_at(const float position[3], float size, int slot);

/* The same with an orientation: the camera's model is placed by
 * camera_set_model. 0x140125860 */
void model_draw_indexed_oriented(const float position[3], const float rotation[9], float size, int slot);
void model_skin_vertices(int pose, int model); /* 0x14011E730 */
void model_skin_character(int human, int output_model); /* 0x140022DF0 */

void model_upload_built_mesh(int index); /* 0x14004CE30 */
void model_finalize_mesh(int index, int flat_shading); /* 0x1401449C0 */

#endif
