#ifndef WORLD_BLOCK_MAINTENANCE_H
#define WORLD_BLOCK_MAINTENANCE_H
#include "world.h"

/* Mesh record back-link; the rest of each 0x8C24-byte mesh is untouched. */
#define world_mesh_record_link(mesh) SR_GLOBAL(int32_t, 0x151E46224ULL + (uint64_t)(mesh) * 0x8C24ULL)
/* The original increments this counter only when invalidating record 1008.
 * Its broader purpose is unknown. */
#define world_record_1008_counter SR_GLOBAL(uint32_t, 0x18402CC00ULL)

uint32_t world_block_unknown_808_at(uint32_t layer, uint32_t x, uint32_t y, uint32_t z);
uint64_t world_set_block_unknown_808(uint32_t layer, uint32_t x, uint32_t y, uint32_t z, uint32_t value);
void world_release_block_mesh(uint32_t record, int32_t quarter);
void world_invalidate_block_meshes(uint32_t record);
void world_reset_block_meshes(void); /* 0x14012AF00 */
/* Write material ranges and stably reorder the current triangle scratch buffer. */
void world_group_voxel_triangles(uint32_t *range_count);
void world_pack_voxel_vertices(int32_t vertex_count);
void world_pack_voxel_adjacency(void);
void world_store_voxel_mesh_parts(uint32_t *part_count);
void world_find_voxel_neighbors(void);
void world_find_voxel_quarter_neighbors(void);
void world_triangulate_voxel_quads(void);
void world_emit_voxel_template_triangles(uint32_t count, uint32_t vertex_base,
                                         const uint32_t (*indices)[3],
                                         const int32_t *material_slots,
                                         const uint8_t material_lookup[8]);
int32_t world_compact_voxel_vertices(int quarter);
void world_record_voxel_vertex_count(int32_t vertex_count);
void world_prepare_voxel_quarter_triangles(void);
void world_commit_voxel_mesh_slot(int64_t slot_offset, int64_t record_link_index,
                                  uint32_t record, uint32_t quarter, uint32_t slot,
                                  int32_t vertex_count);
typedef struct WorldVoxelTemplateVertices {
    const float (*positions)[3];
    const float (*normals)[3];
    const float (*tangents)[3];
    const float (*uv)[2];
} WorldVoxelTemplateVertices;

void world_emit_voxel_template_vertices(const WorldVoxelTemplateVertices *source, uint32_t count,
                                         const int32_t cell[3], const float block_origin[3],
                                         const float layer_origin[3], float scale, int quarter);
uint32_t world_collect_voxel_quarter_objects(int64_t record_offset, int64_t slot_offset,
                                             int32_t first_y, const float block_origin[3],
                                             const float layer_origin[3], float scale);
void world_project_voxel_quad(const float block_origin[3], const float layer_origin[3],
                              const float u[3], const float v[3], float scale, int quarter);
void world_update_voxel_quad_normal(void);
void world_emit_voxel_cube_faces(uint32_t flags, const uint16_t face_words[8],
                                 const int32_t cell[3], const float block_origin[3],
                                 const float layer_origin[3], float scale);
#endif
