// NC_WRAPPERS: 14007D230 14007E010 140081DA0 140081F20 140082110 140088000
/* Compare the real batch flush, including every GL call and uploaded vertex. */
#include <string.h>
#include "nc.h"
#include "gl.h"
#include "renderer.h"
#include "renderer_boxes.h"
#include "renderer_shapes.h"

#ifdef NC_NATIVE
typedef void (*Circle)(float, float, float, float, float, float, float);
#define vertex2f ((uint32_t (*)(float, float))NC_ADDR(0x14007D230))
#define wire_box ((void (*)(const float *, const float *, float, float, float, float, float, float))NC_ADDR(0x14007E010))
#define circle_outline ((Circle)NC_ADDR(0x140081DA0))
#define circle_filled ((Circle)NC_ADDR(0x140081F20))
#define direction_circle ((void (*)(float, float, float, float))NC_ADDR(0x140082110))
#define direction_line ((void (*)(float, float, float, float, float, float, float, float))NC_ADDR(0x140088000))
#elif defined(NC_CLIENT_WRAPPERS)
long long sub_14007D230(float, float);
long long sub_14007E010(unsigned *, unsigned *, float, float, float, unsigned, unsigned, unsigned);
void sub_140081DA0(float, float, double, float, unsigned, unsigned, unsigned);
void sub_140081F20(float, float, double, float, unsigned, unsigned, unsigned);
long long sub_140082110(float, float, float, float);
void sub_140088000(float, float, float, float, unsigned, unsigned, unsigned, unsigned);

static uint32_t word(float value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof bits);
    return bits;
}

static double float_lane(float value)
{
    uint64_t bits = 0x1234567800000000ULL | word(value);
    double lane;
    memcpy(&lane, &bits, sizeof lane);
    return lane;
}

#define vertex2f(x, y) ((uint32_t)sub_14007D230(x, y))
#define wire_box(p, m, x, y, z, r, g, b) sub_14007E010((unsigned *)(p), (unsigned *)(m), x, y, z, word(r), word(g), word(b))
#define circle_outline(x, y, s, r, g, b, a) sub_140081DA0(x, y, float_lane(s), r, word(g), word(b), word(a))
#define circle_filled(x, y, s, r, g, b, a) sub_140081F20(x, y, float_lane(s), r, word(g), word(b), word(a))
#define direction_circle sub_140082110
#define direction_line(x, y, s, t, r, g, b, a) sub_140088000(x, y, s, t, word(r), word(g), word(b), word(a))
#else
#define vertex2f renderer_batch_vertex2f
#define wire_box renderer_draw_wire_box_transformed
#define circle_outline renderer_draw_circle_outline
#define circle_filled renderer_draw_circle_filled
#define direction_circle renderer_draw_direction_circle
#define direction_line renderer_draw_direction_line
#endif

static void bind_texture(GLenum target, GLuint texture) { nc_line("bind texture %x %u", target, texture); }
static void bind_buffer(GLenum target, GLuint buffer) { nc_line("bind buffer %x %u", target, buffer); }
static void use_program(GLuint program) { nc_line("program %u", program); }
static void enable_attrib(GLuint index) { nc_line("enable attribute %u", index); }
static void disable_attrib(GLuint index) { nc_line("disable attribute %u", index); }
static void draw_arrays(GLenum mode, GLint first, GLsizei count) { nc_line("draw %x %d %d", mode, first, count); }
static void line_width(GLfloat width) { nc_floats("line width", &width, 1); }

static void attrib_pointer(GLuint index, GLint size, GLenum type, GLboolean normalized,
                           GLsizei stride, const void *offset)
{
    nc_line("attribute %u %d %x %u %d %p", index, size, type, normalized, stride, offset);
}

static void uniform_matrix(GLint location, GLsizei count, GLboolean transpose, const GLfloat *matrix)
{
    nc_line("uniform %d %d %u", location, count, transpose);
    nc_floats("matrix", matrix, 16);
}

static void upload(GLenum target, GLintptr offset, GLsizeiptr size, const void *data)
{
    static uint32_t words[RENDERER_BATCH_CAPACITY * RENDERER_BATCH_FLOATS_PER_VERTEX];
    nc_line("upload %x %lld %lld from batch %d", target, (long long)offset, (long long)size,
            data == renderer_batch->vertex_data);
    if (size <= 0 || (size_t)size > sizeof words)
        return;
    memcpy(words, data, (size_t)size);
    for (size_t i = 0; i < (size_t)size / sizeof *words; i++) {
        if ((words[i] & 0x7FFFFFFF) > 0x7F800000)
            words[i] = 0x7FC00000;
    }
    nc_line("vertices %016llx", (unsigned long long)nc_hash(words, (size_t)size));
}

static void install_gl(void)
{
    *(void **)slot_glBindTexture = (void *)bind_texture;
    *(void **)slot_glBindBuffer = (void *)bind_buffer;
    *(void **)slot_glBufferSubData = (void *)upload;
    *(void **)slot_glUseProgram = (void *)use_program;
    *(void **)slot_glUniformMatrix4fv = (void *)uniform_matrix;
    *(void **)slot_glEnableVertexAttribArray = (void *)enable_attrib;
    *(void **)slot_glDisableVertexAttribArray = (void *)disable_attrib;
    *(void **)slot_glVertexAttribPointer = (void *)attrib_pointer;
    *(void **)slot_glDrawArrays = (void *)draw_arrays;
    SR_GLOBAL(void *, 0x144980CD0ULL) = (void *)line_width;
}

static void compare_vertex2f(int iteration, float x, float y)
{
    RendererBatch *batch = renderer_batch;
    /* At 65,532 the pointer form would flush a triangle batch but the scalar
       entry point keeps writing until 65,536. Also vary the stored stride. */
    static const int counts[] = {0, 2, 65532, 65535, 65536};
    batch->primitive = RENDERER_BATCH_TRIANGLES;
    batch->vertex_count = counts[iteration % (sizeof counts / sizeof *counts)];
    batch->floats_per_vertex = batch->vertex_count < 65532 ? 12 : 9;
    uint32_t offset = vertex2f(x, y);
    nc_line("offset %u", offset);
    if (offset <= sizeof batch->vertex_data / sizeof(float) - 9)
        nc_floats("appended vertex", &batch->vertex_data[offset], 9);
}

int main(void)
{
    nc_map_image();
    install_gl();
    RendererBatch *batch = renderer_batch;
    for (int n = 0; n < nc_cases(3000); n++) {
        nc_set_mxcsr(0x1F80);
        nc_seed((uint64_t)n);
        RendererCamera *camera = renderer_camera;
        float matrices[sizeof *camera / sizeof(float)];
        for (size_t i = 0; i < sizeof matrices / sizeof *matrices; i++)
            matrices[i] = nc_float_plain(-3, 3);
        memcpy(camera, matrices, sizeof matrices);

        renderer_white_texture = nc_rand_below(1024);
        renderer_ui_program = nc_rand_below(1024);
        renderer_ui_matrix_uniform = (int)nc_rand_below(32);
        batch->vertex_buffer = nc_rand_below(1024);
        batch->primitive = (int)nc_rand_below(4);
        batch->vertex_count = (int)nc_rand_below(200);
        batch->floats_per_vertex = 12;
        batch->texcoord[0] = nc_float(-2, 2);
        batch->texcoord[1] = nc_float(-2, 2);
        for (int i = 0; i < 4; i++)
            batch->color[i] = nc_float(-1, 2);

        float pos[3], rotation[9];
        for (int i = 0; i < 3; i++)
            pos[i] = nc_float_plain(-30, 30);
        for (int i = 0; i < 9; i++)
            rotation[i] = nc_float_plain(-1, 1);
        float x = nc_float(-1000, 1000), y = nc_float(-1000, 1000), radius = nc_float(-100, 100);
        float angle = n % 7 == 0 ? -0.0f : nc_float_plain(-16, 16);
        float r = nc_float(-1, 2), g = nc_float(-1, 2), b = nc_float(-1, 2), a = nc_float(-1, 2);
        int kind = n % 6;
        unsigned rounding = (unsigned)(n / 6) % 4;
        nc_set_mxcsr(0x1F80 | (rounding << 13));
        nc_line("case %d kind %d rounding %u", n, kind, rounding);
        switch (kind) {
        case 0: compare_vertex2f(n / 6, x, y); break;
        case 1: wire_box(n % 5 ? pos : NULL, n % 7 ? rotation : NULL, x, y, radius, r, g, b); break;
        case 2: circle_outline(x, y, radius, r, g, b, a); break;
        case 3: circle_filled(x, y, radius, r, g, b, a); break;
        case 4: direction_circle(x, y, radius, angle); break;
        case 5: direction_line(x, y, radius, angle, r, g, b, a); break;
        }
        nc_line("batch %d %d %d", batch->primitive, batch->vertex_count, batch->floats_per_vertex);
        nc_floats("color", batch->color, 4);
        nc_floats("uv", batch->texcoord, 2);
        nc_line("camera %016llx", (unsigned long long)nc_hash(camera, sizeof *camera));
    }
    return 0;
}
