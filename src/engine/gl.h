/* OpenGL entry points used by the engine.
 *
 * The original loads its OpenGL functions into a table of pointers at
 * startup (the loaders at 0x1400E3B90-0x1400E5110, in gl_loader.c).
 * Each macro below is one slot of that table with the function's real
 * prototype, so a call made here always passes its arguments in the
 * registers the driver expects.
 *
 * Only functions that ported code calls are listed. Add a line when a module
 * needs another one; the slot for every name is recorded in
 * tools/native-compare/gl_slots.txt.
 */
#ifndef SR_ENGINE_GL_H
#define SR_ENGINE_GL_H

#include <stddef.h>
#include <stdint.h>
#include "memory.h"

typedef unsigned int GLenum;
typedef unsigned int GLuint;
typedef int GLint;
typedef int GLsizei;
typedef unsigned char GLboolean;
typedef float GLfloat;
typedef ptrdiff_t GLsizeiptr;
typedef ptrdiff_t GLintptr;

#define GL_FALSE 0
#define GL_TRUE 1
#define GL_ONE 1
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_SRC_ALPHA 0x0302
#define GL_POINTS 0x0000
#define GL_LINES 0x0001
#define GL_TRIANGLES 0x0004
#define GL_TRIANGLE_STRIP 0x0005
#define GL_TRIANGLE_FAN 0x0006
#define GL_TRIANGLES_ADJACENCY 0x000C
#define GL_LINE_SMOOTH 0x0B20
#define GL_CULL_FACE 0x0B44
#define GL_DEPTH_TEST 0x0B71
#define GL_BLEND 0x0BE2
#define GL_TEXTURE_2D 0x0DE1
#define GL_TEXTURE_2D_ARRAY 0x8C1A
#define GL_RGB 0x1907
#define GL_RGBA 0x1908
#define GL_TEXTURE0 0x84C0
#define GL_TEXTURE_CUBE_MAP 0x8513
#define GL_TEXTURE_CUBE_MAP_POSITIVE_X 0x8515
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_FRAMEBUFFER 0x8D40
#define GL_UNSIGNED_SHORT 0x1403
#define GL_INT 0x1404
#define GL_UNSIGNED_BYTE 0x1401
#define GL_UNSIGNED_INT 0x1405
#define GL_RASTERIZER_DISCARD 0x8C89
#define GL_FLOAT 0x1406
#define GL_ARRAY_BUFFER 0x8892
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#define GL_STREAM_DRAW 0x88E0
#define GL_POLYGON_OFFSET_FILL 0x8037
#define GL_STATIC_DRAW 0x88E4
#define GL_DYNAMIC_DRAW 0x88E8
#define GL_BUFFER_SIZE 0x8764
/* Fixed-function state the render passes set. */
#define GL_EQUAL 0x0202
#define GL_LEQUAL 0x0203
#define GL_NOTEQUAL 0x0205
#define GL_GEQUAL 0x0206
#define GL_ALWAYS 0x0207
#define GL_KEEP 0x1E00
#define GL_INCR_WRAP 0x8507
#define GL_DECR_WRAP 0x8508
#define GL_CW 0x0900
#define GL_CCW 0x0901
#define GL_STENCIL_TEST 0x0B90
#define GL_FRONT 0x0404
#define GL_BACK 0x0405
#define GL_COLOR_BUFFER_BIT 0x4000
#define GL_DEPTH_BUFFER_BIT 0x0100
#define GL_STENCIL_BUFFER_BIT 0x0400
#define GL_LOWER_LEFT 0x8CA1
#define GL_NEGATIVE_ONE_TO_ONE 0x935E
#define GL_ZERO_TO_ONE 0x935F

/* Storage of the pointer table: the client's pointer variables, named after
   the function each holds (src/client/client_gl.h). Declared under other C
   names here because the macros below take the functions' names. */
extern char slot_glActiveTexture[] __asm__("glActiveTexture");
extern char slot_glBindFramebuffer[] __asm__("glBindFramebuffer");
extern char slot_glFramebufferTexture2D[] __asm__("glFramebufferTexture2D");
extern char slot_glBindBuffer[] __asm__("glBindBuffer");
extern char slot_glBindTexture[] __asm__("glBindTexture");
extern char slot_glGetBufferParameteriv[] __asm__("glGetBufferParameteriv");
extern char slot_glBufferData[] __asm__("glBufferData");
extern char slot_glBufferSubData[] __asm__("glBufferSubData");
extern char slot_glDisableVertexAttribArray[] __asm__("glDisableVertexAttribArray");
extern char slot_glDrawArrays[] __asm__("glDrawArrays");
extern char slot_glEnableVertexAttribArray[] __asm__("glEnableVertexAttribArray");
extern char slot_glGenerateMipmap[] __asm__("glGenerateMipmap");
extern char slot_glUniform1f[] __asm__("glUniform1f");
extern char slot_glUniform3fv[] __asm__("glUniform3fv");
extern char slot_glUniformMatrix4fv[] __asm__("glUniformMatrix4fv");
extern char slot_glUseProgram[] __asm__("glUseProgram");
extern char slot_glVertexAttrib2f[] __asm__("glVertexAttrib2f");
extern char slot_glVertexAttrib4fv[] __asm__("glVertexAttrib4fv");
extern char slot_glVertexAttribPointer[] __asm__("glVertexAttribPointer");
extern char slot_glViewport[] __asm__("glViewport");
extern char slot_glDrawElementsBaseVertex[] __asm__("glDrawElementsBaseVertex");
extern char slot_glVertexAttribIPointer[] __asm__("glVertexAttribIPointer");
extern char slot_glUniformMatrix3fv[] __asm__("glUniformMatrix3fv");
extern char slot_glUniform1i[] __asm__("glUniform1i");
extern char slot_glBeginTransformFeedback[] __asm__("glBeginTransformFeedback");
extern char slot_glEndTransformFeedback[] __asm__("glEndTransformFeedback");
extern char slot_glAttachShader[] __asm__("glAttachShader");
extern char slot_glCompileShader[] __asm__("glCompileShader");
extern char slot_glCreateProgram[] __asm__("glCreateProgram");
extern char slot_glCreateShader[] __asm__("glCreateShader");
extern char slot_glGetProgramInfoLog[] __asm__("glGetProgramInfoLog");
extern char slot_glGetUniformLocation[] __asm__("glGetUniformLocation");
extern char slot_glLinkProgram[] __asm__("glLinkProgram");
extern char slot_glShaderSource[] __asm__("glShaderSource");
extern char slot_glValidateProgram[] __asm__("glValidateProgram");
extern char slot_glGenVertexArrays[] __asm__("glGenVertexArrays");
extern char slot_glGenBuffers[] __asm__("glGenBuffers");
extern char slot_glGenTextures[] __asm__("glGenTextures");
extern char slot_glBindVertexArray[] __asm__("glBindVertexArray");
extern float flt_140384000[];

#define SR_GL_SLOT(storage, prototype) ((prototype)(*(void **)(void *)(storage)))

/* The OpenGL 1.0 functions live inside the shared state region instead. */
#define SR_GL_STATE_SLOT(address, prototype) ((prototype)SR_GLOBAL(void *, address))

#define glDrawArrays              SR_GL_SLOT(slot_glDrawArrays, void (*)(GLenum, GLint, GLsizei))
#define glDrawElements            SR_GL_SLOT(&flt_140384000[131076], void (*)(GLenum, GLsizei, GLenum, const void *))
#define glPolygonOffset           SR_GL_SLOT(&flt_140384000[131078], void (*)(GLfloat, GLfloat))
#define glActiveTexture           SR_GL_SLOT(slot_glActiveTexture, void (*)(GLenum))
#define glBindTexture             SR_GL_SLOT(slot_glBindTexture, void (*)(GLenum, GLuint))
#define glBindFramebuffer         SR_GL_SLOT(slot_glBindFramebuffer, void (*)(GLenum, GLuint))
#define glFramebufferTexture2D    SR_GL_SLOT(slot_glFramebufferTexture2D, void (*)(GLenum, GLenum, GLenum, GLuint, GLint))
#define glBindBuffer              SR_GL_SLOT(slot_glBindBuffer, void (*)(GLenum, GLuint))
#define glGetBufferParameteriv    SR_GL_SLOT(slot_glGetBufferParameteriv, void (*)(GLenum, GLenum, GLint *))
#define glBufferData              SR_GL_SLOT(slot_glBufferData, void (*)(GLenum, GLsizeiptr, const void *, GLenum))
#define glBufferSubData           SR_GL_SLOT(slot_glBufferSubData, void (*)(GLenum, GLintptr, GLsizeiptr, const void *))
#define glDisableVertexAttribArray SR_GL_SLOT(slot_glDisableVertexAttribArray, void (*)(GLuint))
#define glEnableVertexAttribArray SR_GL_SLOT(slot_glEnableVertexAttribArray, void (*)(GLuint))
#define glGenerateMipmap          SR_GL_SLOT(slot_glGenerateMipmap, void (*)(GLenum))
#define glUseProgram              SR_GL_SLOT(slot_glUseProgram, void (*)(GLuint))
#define glUniform3fv              SR_GL_SLOT(slot_glUniform3fv, void (*)(GLint, GLsizei, const GLfloat *))
#define glUniform1f               SR_GL_SLOT(slot_glUniform1f, void (*)(GLint, GLfloat))
#define glUniformMatrix4fv        SR_GL_SLOT(slot_glUniformMatrix4fv, void (*)(GLint, GLsizei, GLboolean, const GLfloat *))
#define glVertexAttrib2f          SR_GL_SLOT(slot_glVertexAttrib2f, void (*)(GLuint, GLfloat, GLfloat))
#define glVertexAttrib4fv         SR_GL_SLOT(slot_glVertexAttrib4fv, void (*)(GLuint, const GLfloat *))
#define glVertexAttribPointer     SR_GL_SLOT(slot_glVertexAttribPointer, void (*)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *))
#define glViewport                SR_GL_SLOT(slot_glViewport, void (*)(GLint, GLint, GLsizei, GLsizei))

#define glDrawElementsBaseVertex    SR_GL_SLOT(slot_glDrawElementsBaseVertex, void (*)(GLenum, GLsizei, GLenum, const void *, GLint))
#define glVertexAttribIPointer      SR_GL_SLOT(slot_glVertexAttribIPointer, void (*)(GLuint, GLint, GLenum, GLsizei, const void *))
#define glUniformMatrix3fv          SR_GL_SLOT(slot_glUniformMatrix3fv, void (*)(GLint, GLsizei, GLboolean, const GLfloat *))
#define glUniform1i                 SR_GL_SLOT(slot_glUniform1i, void (*)(GLint, GLint))
#define glBeginTransformFeedback    SR_GL_SLOT(slot_glBeginTransformFeedback, void (*)(GLenum))
#define glEndTransformFeedback      SR_GL_SLOT(slot_glEndTransformFeedback, void (*)(void))

#define glAttachShader              SR_GL_SLOT(slot_glAttachShader, void (*)(GLuint, GLuint))
#define glCompileShader             SR_GL_SLOT(slot_glCompileShader, void (*)(GLuint))
#define glCreateProgram             SR_GL_SLOT(slot_glCreateProgram, GLuint (*)(void))
#define glCreateShader              SR_GL_SLOT(slot_glCreateShader, GLuint (*)(GLenum))
#define glGetProgramInfoLog         SR_GL_SLOT(slot_glGetProgramInfoLog, void (*)(GLuint, GLsizei, GLsizei *, char *))
#define glGetUniformLocation        SR_GL_SLOT(slot_glGetUniformLocation, GLint (*)(GLuint, const char *))
#define glLinkProgram               SR_GL_SLOT(slot_glLinkProgram, void (*)(GLuint))
#define glShaderSource              SR_GL_SLOT(slot_glShaderSource, void (*)(GLuint, GLsizei, const char *const *, const GLint *))
#define glValidateProgram           SR_GL_SLOT(slot_glValidateProgram, void (*)(GLuint))
#define glGenVertexArrays           SR_GL_SLOT(slot_glGenVertexArrays, void (*)(GLsizei, GLuint *))
#define glGenBuffers                SR_GL_SLOT(slot_glGenBuffers, void (*)(GLsizei, GLuint *))
#define glGenTextures               SR_GL_SLOT(slot_glGenTextures, void (*)(GLsizei, GLuint *))
#define glBindVertexArray           SR_GL_SLOT(slot_glBindVertexArray, void (*)(GLuint))

#define glScissor                 SR_GL_STATE_SLOT(0x144980CE8ULL, void (*)(GLint, GLint, GLsizei, GLsizei))
#define glLineWidth               SR_GL_STATE_SLOT(0x144980CD0ULL, void (*)(GLfloat))
#define glDepthMask               SR_GL_STATE_SLOT(0x144980D58ULL, void (*)(GLboolean))
#define glDisable                 SR_GL_STATE_SLOT(0x144980D60ULL, void (*)(GLenum))
#define glEnable                  SR_GL_STATE_SLOT(0x144980D68ULL, void (*)(GLenum))
#define glBlendFunc               SR_GL_STATE_SLOT(0x144980D80ULL, void (*)(GLenum, GLenum))
#define glFrontFace               SR_GL_STATE_SLOT(0x144980CC0ULL, void (*)(GLenum))
#define glClear                   SR_GL_STATE_SLOT(0x144980D28ULL, void (*)(GLenum))
#define glClearColor              SR_GL_STATE_SLOT(0x144980D30ULL, void (*)(GLfloat, GLfloat, GLfloat, GLfloat))
#define glClearStencil            SR_GL_STATE_SLOT(0x144980D38ULL, void (*)(GLint))
#define glStencilMask             SR_GL_STATE_SLOT(0x144980D48ULL, void (*)(GLuint))
#define glColorMask               SR_GL_STATE_SLOT(0x144980D50ULL, void (*)(GLboolean, GLboolean, GLboolean, GLboolean))

/* The depth/stencil functions live in the client's static import block
   outside the shared region: plain extern pointers, matching the client's
   own declarations in src/client/client_gl.h (original addresses 0x140302F48,
   0x140302F50, 0x140302F58, 0x1404041D8, 0x1404041E0, 0x1404041E8). */
extern void (*glClipControl)(GLenum, GLenum);
extern void (*glReadBuffer)(GLenum);
extern void (*glReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *);
extern void (*glDepthFunc)(GLenum);
extern void (*glStencilFunc)(GLenum, GLint, GLuint);
extern void (*glStencilOp)(GLenum, GLenum, GLenum);
extern void (*glStencilOpSeparate)(GLenum, GLenum, GLenum, GLenum);
extern void (*glStencilFuncSeparate)(GLenum, GLenum, GLint, GLuint);
extern void (*glStencilMaskSeparate)(GLenum, GLuint);

#endif
