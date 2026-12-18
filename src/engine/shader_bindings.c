#include "camera.h"
#include "gl.h"
#include "shader_bindings.h"
#include "shader_program.h"

#define SHADER_SLOT_SIZE 0xF0
#define shader_log (&SR_GLOBAL(char, 0x1515B0BC0ULL))

extern char slot_glUniform2fv[] __asm__("glUniform2fv");
extern char slot_glUniform4fv[] __asm__("glUniform4fv");
extern char slot_glTransformFeedbackVaryings[] __asm__("glTransformFeedbackVaryings");
#define glUniform2fv SR_GL_SLOT(slot_glUniform2fv, void (*)(GLint, GLsizei, const GLfloat *))
#define glUniform4fv SR_GL_SLOT(slot_glUniform4fv, void (*)(GLint, GLsizei, const GLfloat *))
#define glTransformFeedbackVaryings SR_GL_SLOT(slot_glTransformFeedbackVaryings, void (*)(GLuint, GLsizei, const char *const *, GLenum))

extern const char sr_mem_1402ff550[];
extern const char *off_140301DB0[3];
extern const GLfloat unk_1402F61B8[], unk_1402F61C8[];
extern int64_t crt_fopen(const char *path, const char *mode);
extern int64_t crt_fclose(int64_t stream);
extern int64_t sub_1400920F0(int64_t stream, const char *format, ...);

typedef struct UniformBinding {
    const char *name;
    uint8_t offset;
    int8_t texture_unit;
} UniformBinding;

typedef struct ShaderBindings {
    const char *vertex, *fragment;
    const UniformBinding *uniforms;
    uint8_t uniform_count;
    uint8_t resolution_offset;
} ShaderBindings;

/* Uniform locations are words in the corresponding 0xF0-byte shader record.
   Their order also determines the order of driver queries and sampler writes. */
#define UNIFORM(name, offset) {name, offset, -1}
#define SAMPLER(name, offset, unit) {name, offset, unit}

extern const char world_vertex_source[], world_fragment_source[];
static const UniformBinding world_uniforms[] = {
    UNIFORM("clipplane", 0x9C),
    UNIFORM("ooresolution", 0x14),
    UNIFORM("viewposition", 0x18),
    UNIFORM("flags", 0x20),
    UNIFORM("lightdirection", 0x28),
    UNIFORM("isreflection", 0x2C),
    UNIFORM("planeposition", 0x30),
    UNIFORM("planenormal", 0x34),
    UNIFORM("modelviewprojectionmatrix", 0x38),
    UNIFORM("lightambient", 0x3C),
    UNIFORM("lightdiffuse", 0x40),
    SAMPLER("tex_color", 0x44, 0),
    SAMPLER("tex_shadowmap", 0x48, 1),
    SAMPLER("tex_material", 0x4C, 2),
    SAMPLER("tex_cubemap", 0x50, 3),
    SAMPLER("tex_atlas_color", 0x54, 4),
    SAMPLER("tex_atlas_material", 0x58, 5),
};

extern const char object_vertex_source[], object_fragment_source[];
static const UniformBinding object_uniforms[] = {
    UNIFORM("clipplane", 0x9C),
    UNIFORM("ooresolution", 0x14),
    UNIFORM("viewposition", 0x18),
    UNIFORM("lightdirection", 0x28),
    UNIFORM("isreflection", 0x2C),
    UNIFORM("planeposition", 0x30),
    UNIFORM("planenormal", 0x34),
    UNIFORM("modelviewprojectionmatrix", 0x38),
    UNIFORM("lightambient", 0x3C),
    UNIFORM("lightdiffuse", 0x40),
    SAMPLER("tex_color", 0x44, 0),
    SAMPLER("tex_shadowmap", 0x48, 1),
    SAMPLER("tex_material", 0x4C, 2),
    SAMPLER("tex_cubemap", 0x50, 3),
    UNIFORM("flags", 0x54),
};

extern const char lit_vertex_source[], lit_fragment_source[];
static const UniformBinding lit_uniforms[] = {
    UNIFORM("ooresolution", 0x14),
    UNIFORM("viewposition", 0x18),
    UNIFORM("lightdirection", 0x28),
    UNIFORM("modelviewprojectionmatrix", 0x38),
    UNIFORM("lightambient", 0x3C),
    UNIFORM("lightdiffuse", 0x40),
    SAMPLER("tex_color", 0x44, 0),
    SAMPLER("tex_cubemap", 0x48, 1),
};

extern const char model_vertex_source[], model_fragment_source[];
static const UniformBinding model_uniforms[] = {
    UNIFORM("ooresolution", 0x14),
    UNIFORM("viewposition", 0x18),
    UNIFORM("objposition", 0x1C),
    UNIFORM("objorientation", 0x20),
    UNIFORM("modelviewprojectionmatrix", 0x24),
    UNIFORM("lightdirection", 0x28),
    UNIFORM("lightambient", 0x2C),
    UNIFORM("lightdiffuse", 0x30),
    UNIFORM("viewdirection", 0x34),
    SAMPLER("tex_color", 0x44, 0),
    SAMPLER("tex_shadowmap", 0x48, 1),
    SAMPLER("tex_cubemap", 0x4C, 2),
    UNIFORM("flags", 0x50),
};

extern const char skin_vertex_source[], skin_fragment_source[];
static const UniformBinding skin_uniforms[] = {
    UNIFORM("boneorgposition", 0x34),
    UNIFORM("boneposition", 0x38),
    UNIFORM("boneorientation", 0x3C),
};

extern const char land_mask_vertex_source[], land_mask_fragment_source[];
static const UniformBinding land_mask_uniforms[] = {
    UNIFORM("modelviewprojectionmatrix", 0x14),
    UNIFORM("modelviewmatrix", 0x18),
    UNIFORM("land_usemask", 0xA0),
    SAMPLER("tex_mask", 0xA8, 0),
};

extern const char sky_vertex_source[], sky_fragment_source[];
static const UniformBinding sky_uniforms[] = {
    UNIFORM("atmoconstant", 0x14),
    UNIFORM("atmowavelength", 0x18),
    UNIFORM("worldposition", 0x1C),
    UNIFORM("ooresolution", 0x20),
    UNIFORM("lightdirection", 0x24),
    UNIFORM("modelviewprojectionmatrix", 0x28),
    UNIFORM("numofsamples", 0x2C),
};

extern const char blur_vertex_source[], blur_fragment_source[];
static const UniformBinding blur_uniforms[] = {
    UNIFORM("ooresolution", 0x14),
    UNIFORM("sampledir", 0x18),
    UNIFORM("blurfilter", 0x1C),
    UNIFORM("blurfilter2", 0x20),
    UNIFORM("modelviewprojectionmatrix", 0x24),
    SAMPLER("tex_color", 0x34, 0),
};

extern const char terrain_vertex_source[], terrain_fragment_source[];
static const UniformBinding terrain_uniforms[] = {
    UNIFORM("lightdirection", 0x14),
    UNIFORM("lightambient", 0x18),
    UNIFORM("lightdiffuse", 0x1C),
    UNIFORM("viewposition", 0x20),
    UNIFORM("modelviewprojectionmatrix", 0x24),
    UNIFORM("land_usemask", 0xA0),
    SAMPLER("tex_normal", 0x34, 0),
    SAMPLER("tex_detail", 0x38, 1),
    SAMPLER("tex_color", 0x3C, 2),
    SAMPLER("tex_mask", 0xB4, 3),
    SAMPLER("tex_shadow", 0xB8, 4),
};

extern const char shadow_vertex_source[], shadow_fragment_source[];
static const UniformBinding shadow_uniforms[] = {
    UNIFORM("modelmatrix", 0x14),
    UNIFORM("modelviewprojectionmatrix", 0x18),
    UNIFORM("lightdirection", 0x1C),
    UNIFORM("shadowlength", 0x20),
    UNIFORM("projectionmatrix", 0x24),
    UNIFORM("viewmatrix", 0x28),
};

extern const char texture_lod_vertex_source[], texture_lod_fragment_source[];
static const UniformBinding texture_lod_uniforms[] = {
    UNIFORM("modelviewprojectionmatrix", 0x24),
    UNIFORM("texlod", 0x34),
    SAMPLER("tex_color", 0x44, 0),
};

extern const char hdr_vertex_source[], hdr_fragment_source[];
static const UniformBinding hdr_uniforms[] = {
    SAMPLER("tex_hdrcolor", 0x34, 0),
    SAMPLER("tex_hdrbloom", 0x38, 1),
};

extern const char water_vertex_source[], water_fragment_source[];
static const UniformBinding water_uniforms[] = {
    UNIFORM("modelviewprojectionmatrix", 0x94),
    UNIFORM("texturematrix", 0xE8),
    UNIFORM("waterangle", 0xEC),
    UNIFORM("flags", 0xA4),
    SAMPLER("tex_color", 0xA8, 0),
};

#undef UNIFORM
#undef SAMPLER

#define SHADER(name, resolution) \
    {name##_vertex_source, name##_fragment_source, name##_uniforms, \
     sizeof name##_uniforms / sizeof *name##_uniforms, resolution}

enum { SKIN_SLOT = 4, SKY_SLOT = 6, SHADOW_SLOT = 9 };
static const ShaderBindings bindings[] = {
    SHADER(world, 0x14),
    SHADER(object, 0x14),
    SHADER(lit, 0x14),
    SHADER(model, 0x14),
    SHADER(skin, 0x00),
    SHADER(land_mask, 0x00),
    SHADER(sky, 0x20),
    SHADER(blur, 0x14),
    SHADER(terrain, 0x00),
    SHADER(shadow, 0x00),
    SHADER(texture_lod, 0x00),
    SHADER(hdr, 0x00),
    SHADER(water, 0x00),
};
#undef SHADER
static GLint *uniform_location(GLuint *record, uint8_t offset)
{
    return (GLint *)((unsigned char *)record + offset);
}

static void set_atmosphere(GLuint *record)
{
    glUniform4fv(*uniform_location(record, 0x14), 1, unk_1402F61B8);
    glUniform3fv(*uniform_location(record, 0x18), 1, unk_1402F61C8);
    glUniform1i(*uniform_location(record, 0x2C), 4);
}

/* 0x14014B2A0 */
int64_t renderer_cache_shader_bindings(void)
{
    shader_log[0] = 0;
    for (unsigned slot = 0; slot < sizeof bindings / sizeof *bindings; slot++) {
        const ShaderBindings *shader = &bindings[slot];
        const char *geometry = slot == SHADOW_SLOT ? sr_mem_1402ff550 : NULL;
        if (!shader_build_program(slot, shader->vertex, shader->fragment, geometry))
            continue;

        GLuint *record = &SR_GLOBAL(GLuint, 0x1515ACFC0ULL + SHADER_SLOT_SIZE * slot);
        if (slot == SKIN_SLOT) {
            enum { GL_INTERLEAVED_ATTRIBS = 0x8C8C };
            glTransformFeedbackVaryings(*record, 3, off_140301DB0, GL_INTERLEAVED_ATTRIBS);
            glLinkProgram(*record);
        }
        glUseProgram(*record);
        for (unsigned i = 0; i < shader->uniform_count; i++) {
            const UniformBinding *uniform = &shader->uniforms[i];
            *uniform_location(record, uniform->offset) = glGetUniformLocation(*record, uniform->name);
        }

        if (slot == SKY_SLOT)
            set_atmosphere(record);
        if (shader->resolution_offset) {
            float inverse_extent[2] = {1.0f / (float)renderer_target_width, 1.0f / (float)renderer_target_height};
            glUniform2fv(*uniform_location(record, shader->resolution_offset), 1, inverse_extent);
        }
        for (unsigned i = 0; i < shader->uniform_count; i++) {
            const UniformBinding *uniform = &shader->uniforms[i];
            if (uniform->texture_unit >= 0)
                glUniform1i(*uniform_location(record, uniform->offset), uniform->texture_unit);
        }
        if (slot == SKY_SLOT) {
            GLint *depth = uniform_location(record, 0x34);
            *depth = glGetUniformLocation(*record, "tex_depth");
            glUniform1i(*depth, 0);
            *uniform_location(record, 0xA4) = glGetUniformLocation(*record, "flags");
        }
        glUseProgram(0);
    }

    if (!shader_log[0])
        return 0;
    int64_t stream = crt_fopen("shaderoutput.txt", "wb");
    if (!stream)
        return 0;
    sub_1400920F0(stream, shader_log);
    return crt_fclose(stream);
}
