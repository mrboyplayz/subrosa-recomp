#ifndef SR_ENGINE_TERRAIN_RENDER_H
#define SR_ENGINE_TERRAIN_RENDER_H

#include "memory.h"

typedef struct TerrainProgram {
    uint32_t program;
    uint8_t unknown_04[0x10];
    int32_t light_direction, ambient, diffuse, view_position, model_view_projection;
} TerrainProgram;

#define terrain_shader (&SR_GLOBAL(TerrainProgram, 0x1515AD740ULL))
#define terrain_light_direction (&SR_GLOBAL(float, 0x18417DE78ULL))
#define terrain_light_ambient (&SR_GLOBAL(float, 0x184178D40ULL))
#define terrain_light_diffuse (&SR_GLOBAL(float, 0x184178D50ULL))
#define terrain_normal_texture SR_GLOBAL(int32_t, 0x183EBF154ULL)
#define terrain_detail_texture SR_GLOBAL(int32_t, 0x183EBF158ULL)
#define terrain_color_texture SR_GLOBAL(int32_t, 0x183EBF15CULL)
#define terrain_reflection_texture SR_GLOBAL(int32_t, 0x183EBF160ULL)
#define terrain_mask_texture SR_GLOBAL(int32_t, 0x183EBF164ULL)
#define terrain_tile_vertex_slots (&SR_GLOBAL(int32_t, 0x183E98C8CULL))
#define terrain_tile_index_slot SR_GLOBAL(int32_t, 0x183E98C58ULL)
#define terrain_tile_triangle_count SR_GLOBAL(int32_t, 0x1811477CCULL)

/* Draws a tile with the shared index buffer and that tile's vertex buffer.
   The caller controls which vertex attributes are enabled. 0x1400D2B90 */
void terrain_draw_tile(int tile);

/* Draws all 64 reflection tiles. If the caller already configured the
   shader, only the mask texture and vertex array are set up. 0x140123F80 */
void terrain_draw_reflection(int shader_already_bound);

/* The legacy terrain shader and texture state sequence, bracketed by
   polygon offset. This entry point only sets GL state. 0x1401241B0 */
void terrain_polygon_offset_state(int shader_already_bound);

void terrain_upload_lod_indices(void); /* 0x1400D3190 */
int64_t terrain_draw_lod_section(int entry, int lod); /* 0x1400D2C90 */
void terrain_draw_main(int shader_already_bound); /* 0x1400D22E0 */

#endif
