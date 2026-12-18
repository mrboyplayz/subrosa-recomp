#ifndef SR_ENGINE_RENDER_TEXTURE_ARRAYS_H
#define SR_ENGINE_RENDER_TEXTURE_ARRAYS_H

#include <stdint.h>

/* 0x1400990A0 */
void render_painted_material_layer(int material, int layer, uint32_t wrap_s, uint32_t wrap_t,
                                   uint32_t mag, uint32_t min);

/* 0x140099DD0 */
void render_layered_material_textures(int material, int mipmaps, uint32_t wrap_s, uint32_t wrap_t,
                                      uint32_t mag, uint32_t min);

#endif
