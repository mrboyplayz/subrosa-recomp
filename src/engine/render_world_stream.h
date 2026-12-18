#ifndef SR_ENGINE_RENDER_WORLD_STREAM_H
#define SR_ENGINE_RENDER_WORLD_STREAM_H

/* 0x14011E210. Submit the prepared block mesh batches for a render pass. */
void render_world_draw_stream(int mode);

/* 0x14011CC30. Refresh visible block meshes, collect material batches and
   sort the blocks whose complete meshes will draw nearby. */
void render_world_prepare_stream(int cull_far_blocks);

#endif
