/* Batched 2D tiles and bitmap text built directly in RendererBatch. */
#ifndef SR_ENGINE_RENDERER_ATLAS_H
#define SR_ENGINE_RENDERER_ATLAS_H

/* A 2 by 2 block of tiles from a 16 by 16 tile atlas. 0x140187860 */
void renderer_draw_tile_block(int first_tile, float x, float y, float size);

/* Fixed-cell text in the same atlas. The original has an unused integer
   argument in edx, not pointer data. 0x140187A40 */
void renderer_draw_atlas_text(const char *text, int unused, float x, float y, float size);

/* Text with a flat-color quad followed by a textured quad for each glyph.
   color_keys runs alongside text and supplies the two atlas cell indices.
   0x140187C70 */
void renderer_draw_layered_text(const char *text, const char *color_keys,
                                float x, float y, float size);

#endif
