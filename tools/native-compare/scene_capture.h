#include <string.h>
#include <windows.h>
#include "camera.h"
#include "gl.h"
#include "gpu_buffers.h"
#include "nc.h"
#include "particle.h"
#include "render_frame.h"
#include "render_scene_passes.h"
#include "render_world_stream.h"
#include "renderer.h"
#include "terrain_render.h"
#include "texture_solid.h"

#define SLOT(address, function) (SR_GLOBAL(void *, address##ULL) = (void *)(function))
#define I32(address) SR_GLOBAL(int32_t, address##ULL)
#define FLOATS(address) (&SR_GLOBAL(float, address##ULL))

static void clear_color(float r, float g, float b, float a)
{
    float color[] = {r,g,b,a};
    nc_floats("clear color", color, 4);
}
static void clear_depth(double z) { nc_line("clear depth %a", z); }
static void framebuffer_texture(unsigned target, unsigned attachment, unsigned type, unsigned name, int level)
{
    nc_line("attachment %x %x %x %u %d", target, attachment, type, name, level);
}
static void sub_data(unsigned target, intptr_t offset, intptr_t size, const void *data)
{
    nc_line("upload %x %lld %lld", target, (long long)offset, (long long)size);
    nc_floats("vertices", data, size / sizeof(float));
}
static void uniform_matrix(int index, int count, unsigned char transpose, const float *matrix)
{
    nc_line("uniform matrix %d %d %u", index, count, transpose);
    nc_floats("matrix", matrix, count * 16);
}
static void uniform3(int index, int count, const float *values)
{
    nc_line("uniform3 %d %d", index, count);
    nc_floats("values", values, count * 3);
}
static void uniform4(int index, int count, const float *values)
{
    nc_line("uniform4 %d %d", index, count);
    nc_floats("values", values, count * 4);
}
static void attr_pointer(unsigned index, int size, unsigned type, unsigned char normalized,
                         int stride, const void *offset)
{
    nc_line("attribute pointer %u %d %x %u %d %p", index, size, type, normalized, stride, offset);
}
static void attr2(unsigned index, float x, float y)
{
    nc_line("attr2 %u %.9g %.9g", index, (double)x, (double)y);
}
static void attr4(unsigned index, const float *value)
{
    nc_line("attr4 %u", index);
    nc_floats("attr4 value", value, 4);
}
static void draw_elements(unsigned mode, int count, unsigned type, const void *offset)
{
    nc_line("elements %x %d %x %p", mode, count, type, offset);
}
static void multi_draw(unsigned mode, const int *counts, unsigned type, const void *const *offsets,
                       int count, const int *base_vertex)
{
    nc_line("multidraw %x %x %d %p %p %p", mode, type, count, counts, offsets, base_vertex);
    for (int i = 0; i < count; i++)
        nc_line("  range %d %p %d", counts[i], offsets[i], base_vertex[i]);
}
static void color_mask(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
    nc_line("color mask %u %u %u %u", r, g, b, a);
}
static void depth_mask(unsigned char value) { nc_line("depth mask %u", value); }

static void record_flush(void)
{
    nc_line("flush %d %d %d", renderer_batch->primitive, renderer_batch->vertex_count,
            renderer_batch->floats_per_vertex);
    nc_floats("batch color", renderer_batch->color, 4);
    nc_floats("batch vertices", renderer_batch->vertex_data,
              renderer_batch->vertex_count * renderer_batch->floats_per_vertex);
    renderer_batch->vertex_count = 0;
}
static void draw_stream(int mode)
{
    nc_line("stream %d", mode);
    nc_floats("stream camera", (float *)renderer_camera, sizeof(RendererCamera) / sizeof(float));
}
static void draw_world(int mode) { nc_line("world %d", mode); }
static void draw_blocks(int block, int mode) { nc_line("block %d %d", block, mode); }
static void draw_terrain(int mode) { nc_line("terrain %d", mode); }
static void draw_models(int mode, int flagged) { nc_line("models %d %d", mode, flagged); }
static void draw_resting(int depth_only)
{
    nc_line("resting %d", depth_only);
    nc_floats("resting matrices", renderer_camera->model_view, 16);
}
static void draw_shadows(void) { nc_line("shadows"); }

static void bind_framebuffer(unsigned a, unsigned b)
{
    nc_line("bind_framebuffer %x %x", a, b);
}
static void bind_texture(unsigned a, unsigned b)
{
    nc_line("bind_texture %x %x", a, b);
}
static void bind_buffer(unsigned a, unsigned b)
{
    nc_line("bind_buffer %x %x", a, b);
}
static void active_texture(unsigned a)
{
    nc_line("active_texture %x", a);
}
static void viewport(int a, int b, int c, int d)
{
    nc_line("viewport %d %d %d %d", a, b, c, d);
}
static void scissor(int a, int b, int c, int d)
{
    nc_line("scissor %d %d %d %d", a, b, c, d);
}
static void enable(unsigned a)
{
    nc_line("enable %x", a);
}
static void disable(unsigned a)
{
    nc_line("disable %x", a);
}
static void enable_attr(unsigned a)
{
    nc_line("enable_attr %x", a);
}
static void disable_attr(unsigned a)
{
    nc_line("disable_attr %x", a);
}
static void clear_bits(unsigned a)
{
    nc_line("clear_bits %x", a);
}
static void clear_stencil(int a)
{
    nc_line("clear_stencil %d", a);
}
static void stencil_mask(unsigned a)
{
    nc_line("stencil_mask %x", a);
}
static void use_program(unsigned a)
{
    nc_line("use_program %x", a);
}
static void uniform1i(int a, int b)
{
    nc_line("uniform1i %d %d", a, b);
}
static void draw_arrays(unsigned a, int b, int c)
{
    nc_line("draw_arrays %x %d %d", a, b, c);
}
static void depth_func(unsigned a)
{
    nc_line("depth_func %x", a);
}
static void front_face(unsigned a)
{
    nc_line("front_face %x", a);
}
static void stencil_func(unsigned a, int b, unsigned c)
{
    nc_line("stencil_func %x %d %x", a, b, c);
}
static void stencil_op(unsigned a, unsigned b, unsigned c)
{
    nc_line("stencil_op %x %x %x", a, b, c);
}
static void stencil_func_separate(unsigned a, unsigned b, int c, unsigned d)
{
    nc_line("stencil_func_separate %x %x %d %x", a, b, c, d);
}
static void stencil_op_separate(unsigned a, unsigned b, unsigned c, unsigned d)
{
    nc_line("stencil_op_separate %x %x %x %x", a, b, c, d);
}
static void stencil_mask_separate(unsigned a, unsigned b)
{
    nc_line("stencil_mask_separate %x %x", a, b);
}

static void install_gl(void)
{
    SLOT(0x1404046F0, bind_framebuffer);
    SLOT(0x140404050, bind_texture);
    SLOT(0x140404170, bind_buffer);
    SLOT(0x140404098, active_texture);
    SLOT(0x140302FE8, viewport);
    SLOT(0x144980CE8, scissor);
    SLOT(0x144980D68, enable);
    SLOT(0x144980D60, disable);
    SLOT(0x140404238, enable_attr);
    SLOT(0x140404230, disable_attr);
    SLOT(0x144980D28, clear_bits);
    SLOT(0x144980D38, clear_stencil);
    SLOT(0x144980D48, stencil_mask);
    SLOT(0x1404042E0, use_program);
    SLOT(0x140404308, uniform1i);
    SLOT(0x140302FF8, draw_arrays);
    SLOT(0x140302F58, depth_func);
    SLOT(0x144980CC0, front_face);
    SLOT(0x140302F48, stencil_func);
    SLOT(0x140302F50, stencil_op);
    SLOT(0x1404041E0, stencil_func_separate);
    SLOT(0x1404041D8, stencil_op_separate);
    SLOT(0x1404041E8, stencil_mask_separate);
    SLOT(0x144980D30, clear_color);
    SLOT(0x144980D40, clear_depth);
    SLOT(0x140404718, framebuffer_texture);
    SLOT(0x140404198, sub_data);
    SLOT(0x140404378, uniform_matrix);
    SLOT(0x140404338, uniform3);
    SLOT(0x140404340, uniform4);
    SLOT(0x1404044A8, attr_pointer);
    SLOT(0x1404043C8, attr2);
    SLOT(0x140404470, attr4);
    SLOT(0x140404010, draw_elements);
    SLOT(0x140404808, multi_draw);
    SLOT(0x144980D50, color_mask);
    SLOT(0x144980D58, depth_mask);
}

static void replace_draw(uintptr_t address, void *function)
{
    DWORD protection;
    VirtualProtect((void *)address, 16, PAGE_EXECUTE_READWRITE, &protection);
    nc_redirect(address, function);
    VirtualProtect((void *)address, 16, protection, &protection);
}

static void install_draws(void)
{
    replace_draw(0x14011E210, draw_stream);
    replace_draw(0x140189E80, draw_world);
    replace_draw(0x14011DDB0, draw_blocks);
    replace_draw(0x1400D22E0, draw_terrain);
    replace_draw(0x140124AF0, draw_models);
    replace_draw(0x1401259B0, draw_resting);
    replace_draw(0x1400946D0, draw_shadows);
    replace_draw(0x14006E0D0, record_flush);
#ifndef NC_NATIVE
    replace_draw((uintptr_t)render_world_draw_stream, draw_stream);
    replace_draw((uintptr_t)render_frame_draw_world_geometry, draw_world);
    replace_draw((uintptr_t)gpu_draw_block_materials, draw_blocks);
    replace_draw((uintptr_t)terrain_draw_main, draw_terrain);
    replace_draw((uintptr_t)render_frame_draw_scene_models, draw_models);
    replace_draw((uintptr_t)world_draw_resting_particles, draw_resting);
    replace_draw((uintptr_t)gpu_draw_world_shadows, draw_shadows);
    replace_draw((uintptr_t)renderer_batch_flush, record_flush);
#endif
}

static void fill_floats(float *array, size_t count)
{
    for (size_t i = 0; i < count; i++)
        array[i] = nc_float_plain(-64, 64);
}

static void fill_case(int n)
{
    int32_t *buffers = &I32(0x183E9B0C0);
    int32_t *slots = &I32(0x183E98C04);
    for (int i = 0; i < 18; i++) {
        slots[i] = i + 2;
        buffers[2 * (i + 2)] = (int)nc_rand_below(4096) + 1;
    }
    for (int i = 0; i < 8; i++)
        texture_records[i].gl_name = nc_rand_below(1024) + 1;
    I32(0x183EBE428) = 1;
    I32(0x183EBE414) = 2;
    I32(0x183EBE408) = 3;
    I32(0x183EBE42C) = 4;
    I32(0x183EBF164) = 5;
    I32(0x183E97798) = 1;
    I32(0x183E990C8) = nc_rand_below(256) + 1;
    for (int i = 0; i < 0x600 / 4; i++)
        (&I32(0x1515ACFC0))[i] = i + 1;
    renderer_target_width = 1080 + n % 500;
    renderer_target_height = 720 + n % 500;
    renderer_canvas_width = 1024.0f;
    renderer_canvas_height = 576.0f;
    renderer_reverse_depth = n & 1;
    I32(0x183F7CB60) = n % 7 == 0;
    I32(0x18B7D2FBC) = n % 7 == 1;
    I32(0x18C434FDC) = n % 7 == 2;
    fill_floats(FLOATS(0x183F7C544), 12);
    fill_floats(FLOATS(0x18417DE78), 3);
    fill_floats(FLOATS(0x184178D40), 8);
    fill_floats(FLOATS(0x184182220), 4);
    FLOATS(0x184178D08)[0] = nc_float_plain(64, 2048);
    FLOATS(0x184178D08)[1] = nc_float_plain(64, 2048);
    FLOATS(0x184178D6C)[0] = 0.25f;
    FLOATS(0x184178D6C)[1] = 1024.0f;
    FLOATS(0x184178D6C)[2] = 0.75f;
    *FLOATS(0x16D482820) = nc_float_plain(-64, 0);
    *FLOATS(0x16D482828) = nc_float_plain(-64, 0);
    *FLOATS(0x1873DE440) = nc_float_plain(-4, 4);
    renderer_batch->index_buffer = nc_rand_below(512) + 1;
    renderer_batch->texcoord[0] = 0.75f;
    renderer_batch->texcoord[1] = 0.125f;
    renderer_white_texture = 473;

    I32(0x18AB70FAC) = 0x30000;
    I32(0x18B7D2FCC) = 0x10000;
    I32(0x18AB70FBC) = (n % 8 - 4) * 32;
    I32(0x18AB70FC8) = n % 9 + 128;
    I32(0x18B7D2FDC) = n % 41 - 20;
    for (int i = 0; i < 2; i++) {
        int block = i == 0 ? 0 : 4095;
        int32_t *record = &I32(0x154167270) + block * (0x6c48 / 4);
        record[-0x6030 / 4] = (n + i) % 5 != 0;
        record[0] = (n + i) % 5 == 1 ? -1 : 3;
        (&I32(0x18C3D4FD8))[6 * block] = 0;
        (&I32(0x18C3D4FD8))[6 * block + 1] = 0;
        (&I32(0x18B772FB8))[6 * block] = 0;
        (&I32(0x18B772FB8))[6 * block + 1] = i;
        for (int j = 0; j < 3; j++) {
            record[3 * j + 1] = (n & 4) ? 255 : j;
            record[3 * j + 2] = 1 + (int)nc_rand_below(30);
            record[3 * j + 3] = (int)nc_rand_below(8) - 4;
        }
    }

    int32_t *blocks = &I32(0x150F55020);
    blocks[0] = n % 4 - 1;
    blocks[1] = (int)nc_rand_below(4096);
    blocks[2] = (int)nc_rand_below(4096);
    world_particle_count = n % 6 - 1;
    world_particle_mesh_0 = 2;
    world_particle_mesh_1 = 3;
    world_meshes[2].stride = 8;
    world_meshes[3].stride = 9;
    world_meshes[2].triangle_count = 19;
    world_meshes[3].triangle_count = 30;
    (&I32(0x183E977C4))[2] = 2;
    (&I32(0x183E977C4))[3] = 3;
    for (int i = 0; i < world_particle_count; i++) {
        world_particles[i].active = (n + i) % 4 != 0;
        world_particles[i].type = (n + i) % 3;
        fill_floats(world_particles[i].position, 3);
        fill_floats(world_particles[i].rotation, 9);
    }
}

