/* Procedural map and terrain textures. */
#ifndef SR_ENGINE_RENDER_MAPS_H
#define SR_ENGINE_RENDER_MAPS_H

#include <stdint.h>
#include "memory.h"
#include "texture_solid.h"

/* Scratch RGBA image, and its dimensions, shared by the texture generators. */
#define render_map_scratch_width  SR_GLOBAL(int32_t, 0x1B0037420ULL)
#define render_map_scratch_height SR_GLOBAL(int32_t, 0x1B0037424ULL)
#define render_map_scratch_pixels (&SR_GLOBAL(uint32_t, 0x1B0037428ULL))

/* Selects the byte order used by procedural texture pixels. */
#define render_map_channel_order SR_GLOBAL(int32_t, 0x1862AE010ULL)

#define render_map_terrain_detail  SR_GLOBAL(int32_t, 0x183EBF158ULL)
#define render_map_terrain         SR_GLOBAL(int32_t, 0x183EBF15CULL)
#define render_map_reflection      SR_GLOBAL(int32_t, 0x183EBF160ULL)

/* Generates a 1024 x 1024 terrain texture into record `texture`, allocates its
   pixels, optionally generates mipmaps, and uploads it. 0x1400D4360 */
void render_map_terrain_texture(int texture, int mipmaps, uint32_t wrap_s, uint32_t wrap_t,
                                uint32_t filter_mag, uint32_t filter_min);
void render_material_textures(int material, int mipmaps, uint32_t wrap_s, uint32_t wrap_t,
                              uint32_t mag, uint32_t min); /* 0x140099730 */
void render_procedural_texture(int texture, int mipmaps, uint32_t wrap_s, uint32_t wrap_t,
                               uint32_t mag, uint32_t min); /* 0x14009A5F0 */

#endif
