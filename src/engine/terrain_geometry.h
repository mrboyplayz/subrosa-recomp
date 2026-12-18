#ifndef SR_ENGINE_TERRAIN_GEOMETRY_H
#define SR_ENGINE_TERRAIN_GEOMETRY_H

#include <stdint.h>

/* 0x1400D26A0. Age the cached terrain meshes and select a subdivision LOD
   for visible terrain using the camera's position. */
uint32_t *terrain_select_subdivisions(const float view_position[3]);

/* 0x1400D00F0. Build and upload a terrain tile's coarse reflection mesh. */
void terrain_upload_tile_mesh(int tile);

/* 0x1400D0C10. Generate or refresh one cached terrain subdivision. */
void terrain_upload_subdivision(int tile, int subdivision, int lod);

#endif
