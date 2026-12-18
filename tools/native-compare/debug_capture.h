#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "nc.h"
#include "gl.h"
#include "model_draw.h"
#include "render_debug.h"
#include "renderer.h"

extern char slot_glVertexAttrib4f[] __asm__("glVertexAttrib4f");

static void flush(void)
{
    RendererBatch *batch = renderer_batch;
    nc_line("batch %d %d %d %016llx", batch->primitive, batch->vertex_count, batch->floats_per_vertex,
            (unsigned long long)nc_hash(batch->vertex_data, batch->vertex_count * 36));
    nc_floats("color", batch->color, 4);
    nc_floats("transform", renderer_camera->model, 16);
    batch->vertex_count = 0;
}
static void model(const float *p, float size, int slot)
{
    nc_line("model %d", slot);
    nc_floats("position", p, 3);
    nc_floats("size", &size, 1);
    nc_floats("color", renderer_batch->color, 4);
}
static void attrib(GLuint index, float x, float y, float z, float w)
{
    nc_line("attrib %u", index);
    nc_floats("rgba", (float[]){x,y,z,w}, 4);
}
static void state(GLenum value) { nc_line("state %u", value); }
static void depth(GLboolean value) { nc_line("depth %u", value); }
static void bind(GLenum type, GLuint value) { nc_line("bind %u %u", type, value); }

static void hook(uintptr_t address, void *callback)
{
    DWORD old;
    VirtualProtect((void *)address, 16, PAGE_EXECUTE_READWRITE, &old);
    nc_redirect(address, callback);
}

static void setup(void)
{
    nc_map_image();
    hook(0x14006E0D0, flush);
    hook(0x140125670, model);
#ifndef NC_NATIVE
    hook((uintptr_t)renderer_batch_flush, flush);
    hook((uintptr_t)model_draw_indexed_at, model);
#endif
    *(void **)slot_glVertexAttrib4f = attrib;
    *(void **)slot_glBindTexture = bind;
    SR_GLOBAL(void *, 0x144980D58ULL) = depth;
    SR_GLOBAL(void *, 0x144980D60ULL) = state;
    SR_GLOBAL(void *, 0x144980D68ULL) = state;
}

#define WORD(addr) SR_GLOBAL(int, addr)
