#ifndef SR_ENGINE_SHADER_PROGRAM_H
#define SR_ENGINE_SHADER_PROGRAM_H
#include <stdint.h>

uint32_t shader_build_program(int slot, const char *vertex, const char *fragment,
                              const char *geometry); /* 0x14004C4E0 */
void renderer_initialize_ui(void); /* 0x140077710 */
int renderer_initialize_client_textures(unsigned char mode); /* 0x140077660 */

#endif
