#include "shader_bindings.h"
#include "camera.h"
#include "crt.h"
#include "gl.h"
#include "math3d.h"
#include "render_targets.h"
#include "renderer.h"
#include "texture_solid.h"

enum {
    GL_TEXTURE_MAG_FILTER = 0x2800, GL_TEXTURE_MIN_FILTER = 0x2801,
    GL_TEXTURE_WRAP_S = 0x2802, GL_TEXTURE_WRAP_T = 0x2803, GL_TEXTURE_WRAP_R = 0x8072,
    GL_NEAREST = 0x2600, GL_LINEAR = 0x2601, GL_LINEAR_MIPMAP_NEAREST = 0x2701,
    GL_CLAMP_TO_EDGE = 0x812F, GL_RGBA8 = 0x8058, GL_RGBA16F = 0x881A,
    GL_TEXTURE_CUBE_MAP_SEAMLESS = 0x884F, GL_RENDERBUFFER = 0x8D41,
    GL_DEPTH_STENCIL_ATTACHMENT = 0x821A, GL_DEPTH_STENCIL = 0x84F9,
    GL_DEPTH24_STENCIL8 = 0x88F0, GL_DEPTH32F_STENCIL8 = 0x8CAD,
    GL_FLOAT_32_UNSIGNED_INT_24_8_REV = 0x8DAD, GL_FRAMEBUFFER_COMPLETE = 0x8CD5,
    CUBEMAP_SIZE = 512,
    PRACTICE_MAP_SIZE = 512,
};

#define glTexParameteri SR_GL_STATE_SLOT(0x144980D00ULL, void (*)(GLenum, GLenum, GLint))
#define glTexImage2D SR_GL_STATE_SLOT(0x144980D18ULL, void (*)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *))
extern char slot_glBindRenderbuffer[] __asm__("glBindRenderbuffer");
extern char slot_glRenderbufferStorage[] __asm__("glRenderbufferStorage");
extern char slot_glCheckFramebufferStatus[] __asm__("glCheckFramebufferStatus");
extern char slot_glFramebufferRenderbuffer[] __asm__("glFramebufferRenderbuffer");
#define glBindRenderbuffer SR_GL_SLOT(slot_glBindRenderbuffer, void (*)(GLenum, GLuint))
#define glRenderbufferStorage SR_GL_SLOT(slot_glRenderbufferStorage, void (*)(GLenum, GLenum, GLsizei, GLsizei))
#define glCheckFramebufferStatus SR_GL_SLOT(slot_glCheckFramebufferStatus, GLenum (*)(GLenum))
#define glFramebufferRenderbuffer SR_GL_SLOT(slot_glFramebufferRenderbuffer, void (*)(GLenum, GLenum, GLenum, GLuint))

typedef struct FramebufferNames {
    GLuint framebuffer;
    GLuint renderbuffer;
} FramebufferNames;

#define framebuffer_names (&SR_GLOBAL(FramebufferNames, 0x183E990C0ULL))
#define primary_framebuffer SR_GLOBAL(int32_t, 0x183E97744ULL)
#define cubemap_framebuffer SR_GLOBAL(int32_t, 0x183E9774CULL)
#define reflection_framebuffer SR_GLOBAL(int32_t, 0x183E97798ULL)
#define floating_depth_supported SR_GLOBAL(int32_t, 0x151E46190ULL)
#define blur_weights (&SR_GLOBAL(float, 0x1841FA1E0ULL))
#define scene_color SR_GLOBAL(int32_t, 0x183EBE404ULL)
#define scene_shading SR_GLOBAL(int32_t, 0x183EBE408ULL)
#define scene_mask SR_GLOBAL(int32_t, 0x183EBE414ULL)
#define scene_depth SR_GLOBAL(int32_t, 0x183EBE418ULL)
#define scene_intermediate_0 SR_GLOBAL(int32_t, 0x183EBE41CULL)
#define scene_intermediate_1 SR_GLOBAL(int32_t, 0x183EBE420ULL)
#define scene_intermediate_2 SR_GLOBAL(int32_t, 0x183EBE424ULL)
#define scene_reflection SR_GLOBAL(int32_t, 0x183EBE428ULL)
#define scene_cubemap SR_GLOBAL(int32_t, 0x183EBE42CULL)
#define scene_output SR_GLOBAL(int32_t, 0x183EBE430ULL)

extern int64_t sub_140198F95(int64_t flags, int64_t title, int64_t message);
extern int64_t sub_14011CC30(int mode);

static void report_framebuffer_failure(const char *message)
{
    sub_140198F95(16, (intptr_t)"OpenGL Error", (intptr_t)message);
}

static void allocate_client_target(int texture, GLint internal_format, GLenum type)
{
    glBindTexture(GL_TEXTURE_2D, client_texture_records[texture].gl_name);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, internal_format, renderer_target_width,
                 renderer_target_height, 0, GL_RGBA, type, NULL);
}

static void configure_texture_target(TextureRecord *record, int width, int height,
                                     GLenum internal_format, GLint filter)
{
    record->width = width;
    record->height = height;
    record->levels = 1;
    record->pixel_format = GL_RGBA;
    record->internal_format = internal_format;
    record->wrap_s = record->wrap_t = GL_CLAMP_TO_EDGE;
    record->filter_mag = record->filter_min = filter;
}

static void upload_empty_target(int texture, TextureRecord *record)
{
    crt_free((void *)(uintptr_t)record->pixels[0]);
    record->pixels[0] = 0;
    texture_upload(texture, 0);
}

static void allocate_texture_target(int texture, int width, int height, GLenum internal_format, GLint filter)
{
    TextureRecord *record = &texture_records[texture];
    configure_texture_target(record, width, height, internal_format, filter);
    upload_empty_target(texture, record);
}

static void allocate_framebuffer_depth(int32_t *index, GLenum format, GLsizei width, GLsizei height)
{
    glBindRenderbuffer(GL_RENDERBUFFER, framebuffer_names[*index].renderbuffer);
    glRenderbufferStorage(GL_RENDERBUFFER, format, width, height);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER,
                              framebuffer_names[*index].renderbuffer);
}

/* 0x14013D1B0 */
void renderer_allocate_targets(void)
{
    const double angle_step = 0x1.7a78322220e09p-3;
    float normalizer = 0.0f;
    for (int i = 0; i < 8; i++)
        normalizer = (float)(crt_cos(i * angle_step) + normalizer);
    for (int i = 1; i < 8; i++)
        normalizer = (float)(crt_cos(i * angle_step) + normalizer);
    normalizer *= 0.875f;
    for (int i = 0; i < 8; i++)
        blur_weights[i] = (float)(crt_cos(i * angle_step) / normalizer);

    allocate_client_target(scene_color, GL_RGBA16F, GL_FLOAT);
    allocate_client_target(scene_reflection, GL_RGBA8, GL_UNSIGNED_BYTE);
    allocate_client_target(scene_output, GL_RGBA8, GL_UNSIGNED_BYTE);
    allocate_texture_target(scene_shading, renderer_target_width, renderer_target_height, GL_RGBA8, GL_LINEAR);
    allocate_texture_target(scene_mask, renderer_target_width, renderer_target_height, GL_RGBA8, GL_NEAREST);
    allocate_texture_target(scene_intermediate_0, renderer_target_width, renderer_target_height, GL_RGBA8, GL_LINEAR);
    allocate_texture_target(scene_intermediate_1, renderer_target_width, renderer_target_height, GL_RGBA8, GL_LINEAR);
    allocate_texture_target(scene_intermediate_2, renderer_target_width, renderer_target_height, GL_RGBA8, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, texture_records[scene_depth].gl_name);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH32F_STENCIL8, renderer_target_width, renderer_target_height,
                 0, GL_DEPTH_STENCIL, GL_FLOAT_32_UNSIGNED_INT_24_8_REV, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texture_records[scene_cubemap].gl_name);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    for (int face = 0; face < 6; face++)
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_RGBA16F, CUBEMAP_SIZE, CUBEMAP_SIZE,
                     0, GL_RGBA, GL_FLOAT, NULL);
    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_names[primary_framebuffer].framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           texture_records[scene_color].gl_name, 0);
    allocate_framebuffer_depth(&primary_framebuffer, floating_depth_supported ? GL_DEPTH32F_STENCIL8 : GL_DEPTH24_STENCIL8,
                               renderer_target_width, renderer_target_height);
    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE && floating_depth_supported) {
        allocate_framebuffer_depth(&primary_framebuffer, GL_DEPTH24_STENCIL8,
                                   renderer_target_width, renderer_target_height);
        status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    }
    if (status != GL_FRAMEBUFFER_COMPLETE)
        report_framebuffer_failure("Unable to create framebuffer");

    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_names[cubemap_framebuffer].framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X,
                           texture_records[scene_cubemap].gl_name, 0);
    allocate_framebuffer_depth(&cubemap_framebuffer, GL_DEPTH24_STENCIL8, CUBEMAP_SIZE, CUBEMAP_SIZE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        report_framebuffer_failure("Unable to create cubemap framebuffer");

    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_names[reflection_framebuffer].framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           texture_records[scene_reflection].gl_name, 0);
    allocate_framebuffer_depth(&reflection_framebuffer, floating_depth_supported ? GL_DEPTH32F_STENCIL8 : GL_DEPTH24_STENCIL8,
                               renderer_target_width, renderer_target_height);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

#define practice_map_origin (&SR_GLOBAL(float, 0x18399EB64ULL))
#define practice_map_skip_capture SR_GLOBAL(int32_t, 0x183F7CB60ULL)
#define practice_map_texture SR_GLOBAL(int32_t, 0x183EBF11CULL)
#define practice_map_vertex_buffer SR_GLOBAL(int32_t, 0x183E98C08ULL)
#define practice_map_index_buffer SR_GLOBAL(int32_t, 0x183E98C0CULL)
#define practice_map_special_geometry SR_GLOBAL(int32_t, 0x18B7D2FBCULL)
#define practice_map_custom_geometry SR_GLOBAL(int32_t, 0x18C434FDCULL)
#define practice_map_draw_counts (&SR_GLOBAL(GLsizei, 0x149F54C20ULL))
#define practice_map_draw_textures (&SR_GLOBAL(int32_t, 0x183EBC404ULL))
#define practice_map_buffer_names (&SR_GLOBAL(GLuint, 0x183E9B0C0ULL))

#define glClearDepth SR_GL_STATE_SLOT(0x144980D40ULL, void (*)(double))
extern char slot_glVertexAttrib4f[] __asm__("glVertexAttrib4f");
extern char slot_glMultiDrawElementsBaseVertex[] __asm__("unk_140404808");
#define glVertexAttrib4f SR_GL_SLOT(slot_glVertexAttrib4f, void (*)(GLuint, GLfloat, GLfloat, GLfloat, GLfloat))
#define glMultiDrawElementsBaseVertex SR_GL_SLOT(slot_glMultiDrawElementsBaseVertex, void (*)(GLenum, const GLsizei *, GLenum, const void *const *, GLsizei, const GLint *))
#define glCopyTexSubImage2D SR_GL_SLOT(&flt_140384000[131086], void (*)(GLenum, GLint, GLint, GLint, GLint, GLint, GLsizei, GLsizei))

static void render_practice_map_tiles(void)
{
    glBindBuffer(GL_ARRAY_BUFFER, practice_map_buffer_names[2 * practice_map_vertex_buffer]);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, practice_map_buffer_names[2 * practice_map_index_buffer]);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 64, NULL);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 64, (const void *)36);
    glVertexAttrib4f(2, 1.0f, 1.0f, 1.0f, 1.0f);
    for (int material = 0; material < 256; material++) {
        if (practice_map_draw_counts[material] <= 0)
            continue;
        const GLsizei *counts = &SR_GLOBAL(GLsizei, 0x149F55020ULL + 0x10000ULL * material);
        const void *const *indices = &SR_GLOBAL(const void *, 0x14DF55020ULL + 0x20000ULL * material);
        const GLint *base_vertices = &SR_GLOBAL(GLint, 0x14FF55020ULL + 0x10000ULL * material);
        glUseProgram(renderer_ui_program);
        glUniformMatrix4fv(renderer_ui_matrix_uniform, 1, GL_FALSE, renderer_ui_matrix);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture_records[practice_map_draw_textures[4 * material]].gl_name);
        glMultiDrawElementsBaseVertex(GL_TRIANGLES, counts, GL_UNSIGNED_INT, indices,
                                      practice_map_draw_counts[material], base_vertices);
    }
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(0);
}

/* 0x140124320 */
void renderer_render_practice_map(void)
{
    if (practice_map_skip_capture) {
        practice_map_origin[0] = 960.0f;
        practice_map_origin[2] = 896.0f;
        practice_map_origin[1] = 0.0f;
        return;
    }
    int texture = practice_map_texture;
    TextureRecord *record = &texture_records[texture];
    configure_texture_target(record, PRACTICE_MAP_SIZE, PRACTICE_MAP_SIZE, GL_RGBA, GL_LINEAR);
    practice_map_origin[0] = 896.0f;
    practice_map_origin[1] = 0.0f;
    practice_map_origin[2] = 896.0f;
    upload_empty_target(texture, record);

    if (glClipControl)
        glClipControl(GL_LOWER_LEFT, GL_NEGATIVE_ONE_TO_ONE);
    glClearDepth(1.0);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CW);
    glDisable(GL_BLEND);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);

    float eye[3] = {practice_map_origin[0] + 1024.0f, 0.0f, practice_map_origin[2] + 1024.0f};
    float rotation[9] = {1,0,0, 0,1,0, 0,0,1};
    math_mat3_rotate_rows(rotation, rotation, 0x1.921fb6p+0f);
    camera_begin_orthographic(0, 0, 1024, 640, 1024.0f, 1024.0f, 1024.0f);
    camera_set_view(eye, rotation);
    glViewport(0, 0, PRACTICE_MAP_SIZE, PRACTICE_MAP_SIZE);
    sub_14011CC30(0);
    if (!practice_map_special_geometry && !practice_map_custom_geometry)
        render_practice_map_tiles();
    glBindTexture(GL_TEXTURE_2D, texture_records[practice_map_texture].gl_name);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, PRACTICE_MAP_SIZE, PRACTICE_MAP_SIZE);
}

/* 0x14011C730 */
int64_t renderer_restore_targets(void)
{
    extern int SDL_SetRelativeMouseMode(int);
    if (SR_GLOBAL(int32_t, 0x183EBFD5CULL))
        SDL_SetRelativeMouseMode(1);
    renderer_allocate_targets();
    return renderer_cache_shader_bindings();
}
