#ifndef SR_ENGINE_TEXTURE_ATLAS_PACK_H
#define SR_ENGINE_TEXTURE_ATLAS_PACK_H

#include <stdint.h>

/* 0x140068FC0. Returns the image index, or UINT32_MAX if it cannot be added. */
uint32_t texture_atlas_add_image(int atlas, const char *path);

#endif
