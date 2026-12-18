#ifndef SR_ENGINE_SHADER_BINDINGS_H
#define SR_ENGINE_SHADER_BINDINGS_H

#include <stdint.h>

/* Build the frame's programs and record the driver uniform locations.
   0x14014B2A0. Returns the shader-log file's close result, or zero. */
int64_t renderer_cache_shader_bindings(void);

#endif
