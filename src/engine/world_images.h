#ifndef SR_WORLD_IMAGES_H
#define SR_WORLD_IMAGES_H

#include <stdint.h>

int world_image_decode_encoded(int length, const void *data); /* 0x1400E7720 */
int world_image_decode_file(const char *path); /* 0x1400E7590 */
int world_image_load(int slot, const char *path, int mipmaps,
                     uint32_t wrap_s, uint32_t wrap_t, uint32_t mag, uint32_t min); /* 0x1400ED9D0 */
int world_image_load_copy(int slot, const char *path, int mipmaps,
                          uint32_t wrap_s, uint32_t wrap_t, uint32_t mag, uint32_t min); /* 0x1400EDB70 */
void world_image_load_crop(int slot, const char *path, int x, int y,
                           uint32_t width, uint32_t height); /* 0x1400EDD10 */
int world_image_load_with_alpha(int slot, const char *path, int mipmaps,
                               uint32_t wrap_s, uint32_t wrap_t, uint32_t mag, uint32_t min,
                               uint32_t alpha); /* 0x1400EDED0 */
int world_image_load_encoded(int slot, int length, const void *data, int mipmaps,
                             uint32_t wrap_s, uint32_t wrap_t, uint32_t mag, uint32_t min,
                             uint32_t alpha); /* 0x1400EE0A0 */

void world_image_build_terminal_atlas(int slot); /* 0x14009B1A0 */
void world_image_build_pavement(int material); /* 0x14009B9F0 */
void world_image_build_water(int slot, int mipmaps, uint32_t wrap_s, uint32_t wrap_t,
                             uint32_t mag, uint32_t min); /* 0x14009BE40 */
void world_image_build_direction_texture(int slot); /* 0x14009D7A0 */
void world_image_build_terrain_normals(void); /* 0x1400D40C0 */

#endif
