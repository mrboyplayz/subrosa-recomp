#ifndef SR_ENGINE_TEXTURE_LOAD_H
#define SR_ENGINE_TEXTURE_LOAD_H
#include <stdint.h>

int texture_read_client_pixels(const char *path); /* 0x140079840 */
int texture_load_client(int slot, const char *path, int mipmaps, uint32_t wrap_s,
                        uint32_t wrap_t, uint32_t mag, uint32_t min, int free_pixels); /* 0x140079AA0 */
void texture_upload_world_material(int material); /* 0x1400E7410 */
void texture_load_world_materials(void); /* 0x1400E65F0 */

#endif
