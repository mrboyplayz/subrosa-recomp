#ifndef SR_ENGINE_GPU_BUFFERS_H
#define SR_ENGINE_GPU_BUFFERS_H

#include <stdint.h>
#include "memory.h"

/* Draw meshes referenced by four consecutive words of a block record.
 * 0x14011E090. */
void gpu_draw_block_meshes(int record);

/* Append a range to a mesh's stream, or release it and compact the stream.
 * 0x140193FE0 and 0x1401941F0. */
int64_t gpu_mesh_append(int channel, int mesh, const void *data, int32_t size);
void gpu_mesh_release(int channel, int mesh);

/* Reset the six streamed mesh buffers. 0x1400C2DB0 */
void gpu_buffer_pools_init(void);

void gpu_draw_block_shadows(void); /* 0x14011C950 */

void gpu_draw_world_shadows(void); /* 0x1400946D0 */

void gpu_draw_page_usage(void); /* 0x1400817C0 */

void gpu_queue_block_marks(int record); /* 0x14011DA50 */
void gpu_draw_block_materials(int record, int position_only); /* 0x14011DDB0 */

#endif
