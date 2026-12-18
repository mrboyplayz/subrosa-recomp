#include <string.h>
#include "gl.h"
#include "renderer.h"
#include "shader_program.h"
#include "texture_solid.h"

enum {
    GL_FRAGMENT_SHADER = 0x8B30,
    GL_VERTEX_SHADER = 0x8B31,
    SHADER_LOG_CAPACITY = 0x10000,
};

typedef struct ShaderBuildRecord {
    GLuint program, stages[3];
    uint32_t initialized;
    uint8_t uniforms[0xF0 - 0x14];
} ShaderBuildRecord;
_Static_assert(sizeof(ShaderBuildRecord) == 0xF0, "shader slot stride");

#define shader_slots (&SR_GLOBAL(ShaderBuildRecord, 0x1515ACFC0ULL))
#define shader_log (&SR_GLOBAL(char, 0x1515B0BC0ULL))
#define shader_driver_log (&SR_GLOBAL(char, 0x1515F0C00ULL))
#define shader_ui_vertex SR_GLOBAL(GLuint, 0x1ABD4AC04ULL)
#define shader_ui_fragment SR_GLOBAL(GLuint, 0x1ABD4AC08ULL)
#define shader_ui_sampler SR_GLOBAL(GLint, 0x1ABD4AC34ULL)
#define renderer_ui_array SR_GLOBAL(GLuint, 0x1ABD4AC98ULL)
#define batch_indices (&SR_GLOBAL(uint16_t, 0x1AD299470ULL))
#define renderer_last_batch_mode SR_GLOBAL(int32_t, 0x1AD059444ULL)
#define glTexParameteri SR_GL_STATE_SLOT(0x144980D00ULL, void (*)(GLenum, GLenum, GLint))
#define glTexImage2D SR_GL_STATE_SLOT(0x144980D18ULL, void (*)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *))

extern const char sr_mem_1402b21b0[], sr_mem_1402b2320[];

static void append_driver_log(GLuint object, GLsizei *length)
{
    glGetProgramInfoLog(object, SHADER_LOG_CAPACITY, length, shader_driver_log);
    if (*length > 0)
        strcat(shader_log, shader_driver_log);
}

/* 0x14004C4E0. Compile the supplied stages and append the driver messages. */
uint32_t shader_build_program(int slot, const char *vertex, const char *fragment,
                              const char *geometry)
{
    ShaderBuildRecord *record = &shader_slots[slot];
    shader_driver_log[0] = '\0';
    if (!vertex && !fragment && !geometry)
        return record->initialized;

    GLsizei length = 0;
    const char *sources[] = {vertex, fragment, geometry};
    for (int i = 0; i < 3; i++) {
        if (!sources[i])
            continue;
        glShaderSource(record->stages[i], 1, &sources[i], NULL);
        append_driver_log(record->stages[i], &length);
        glCompileShader(record->stages[i]);
        append_driver_log(record->stages[i], &length);
        glAttachShader(record->program, record->stages[i]);
        append_driver_log(record->stages[i], &length);
    }
    glLinkProgram(record->program);
    append_driver_log(record->program, &length);
    record->initialized = 1;
    glValidateProgram(record->program);
    strcat(shader_log, "\r\n\r\n");
    return record->initialized;
}

static void attach_ui_shader(GLuint shader, const char *source)
{
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    glAttachShader(renderer_ui_program, shader);
}

/* 0x140077710. Build the UI program, the white texture and the quad buffers. */
void renderer_initialize_ui(void)
{
    renderer_ui_program = glCreateProgram();
    shader_ui_vertex = glCreateShader(GL_VERTEX_SHADER);
    shader_ui_fragment = glCreateShader(GL_FRAGMENT_SHADER);
    attach_ui_shader(shader_ui_vertex, sr_mem_1402b21b0);
    attach_ui_shader(shader_ui_fragment, sr_mem_1402b2320);
    glLinkProgram(renderer_ui_program);
    glUseProgram(renderer_ui_program);
    renderer_ui_matrix_uniform = glGetUniformLocation(renderer_ui_program, "modelviewprojectionmatrix");
    shader_ui_sampler = glGetUniformLocation(renderer_ui_program, "tex_color");
    glUniform1i(shader_ui_sampler, 0);

    glGenVertexArrays(1, &renderer_ui_array);
    glGenBuffers(1, &renderer_quad_buffer);
    glGenTextures(1, &renderer_white_texture);
    glBindTexture(GL_TEXTURE_2D, renderer_white_texture);
    glTexParameteri(GL_TEXTURE_2D, 0x2802, 0x812F); /* wrap S = clamp to edge */
    glTexParameteri(GL_TEXTURE_2D, 0x2803, 0x812F); /* wrap T = clamp to edge */
    glTexParameteri(GL_TEXTURE_2D, 0x2800, 0x2600); /* magnification = nearest */
    glTexParameteri(GL_TEXTURE_2D, 0x2801, 0x2600); /* minification = nearest */
    const uint32_t white = UINT32_MAX;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &white);

    RendererBatch *batch = renderer_batch;
    glGenBuffers(1, &batch->vertex_buffer);
    glGenBuffers(1, &batch->index_buffer);
    glBindVertexArray(renderer_ui_array);
    glBindBuffer(GL_ARRAY_BUFFER, batch->vertex_buffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof batch->vertex_data, NULL, GL_STREAM_DRAW);

    uint16_t *index = batch_indices;
    for (int vertex = 0; vertex < RENDERER_BATCH_CAPACITY; vertex += 4) {
        *index++ = (uint16_t)vertex;
        *index++ = (uint16_t)(vertex + 1);
        *index++ = (uint16_t)(vertex + 2);
        *index++ = (uint16_t)vertex;
        *index++ = (uint16_t)(vertex + 2);
        *index++ = (uint16_t)(vertex + 3);
    }
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, batch->index_buffer);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, 6 * (RENDERER_BATCH_CAPACITY / 4) * sizeof(uint16_t),
                 batch_indices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    renderer_last_batch_mode = -1;
}

extern int QueryPerformanceFrequency(int64_t *frequency);
extern int QueryPerformanceCounter(int64_t *counter);
extern long long sub_140199043(long long version, long long data); /* WSAStartup */

#define renderer_start_mode SR_GLOBAL(uint32_t, 0x160FC4810ULL)
#define renderer_sockets_started SR_GLOBAL(uint32_t, 0x160FC4824ULL)
#define renderer_timer_started SR_GLOBAL(uint32_t, 0x160FC4828ULL)
#define renderer_timer_frequency SR_GLOBAL(int64_t, 0x160FC4830ULL)
#define renderer_timer_counter SR_GLOBAL(int64_t, 0x160FC4838ULL)
#define renderer_socket_data (&SR_GLOBAL(uint8_t, 0x15F1D9040ULL))

/* 0x140077660. Set up client drawing and reserve the client texture names. */
int renderer_initialize_client_textures(unsigned char mode)
{
    if (QueryPerformanceFrequency(&renderer_timer_frequency)) {
        QueryPerformanceCounter(&renderer_timer_counter);
        renderer_timer_started = 1;
    }
    renderer_start_mode = mode & 1 ? 1 : renderer_start_mode;
    if (mode & 2) {
        sub_140199043(0x101, (long long)(uintptr_t)renderer_socket_data);
        renderer_sockets_started = 1;
    }
    renderer_initialize_ui();
    for (int i = 0; i < 2048; i++)
        glGenTextures(1, &client_texture_records[i].gl_name);
    return 1;
}
