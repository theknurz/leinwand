#ifndef UTILITIES_H_
#define UTILITIES_H_

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#include <stdlib.h>
#include <string.h>

#include <stdarg.h>

#include <math.h>

#define GL_GLEXT_PROTOTYPES
#ifdef _WIN32
#pragma warning (disable : 4201)
#include <windows.h>
#include <GL/gl.h>
#ifdef GL_GLEXT_PROTOTYPES
#undef GL_GLEXT_PROTOTYPES
#endif
#include "glext.h"
#include "wglext.h"
#else
#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/glx.h>
#endif

#include "upng.h"

#ifndef breakpoint
    #ifdef NDEBUG
        #define breakpoint() ((void)0)
    #else
        #if defined(__GNUC__) && (defined(__i386__) || defined(__x86_64__))
            #define breakpoint() __asm__ __volatile__("int3")
        #else
            #ifndef __GNUC__
                #define breakpoint() __asm { int 3 } 
            #else
                #include <signal.h>
                #define breakpoint() raise(SIGTRAP)
            #endif
        #endif
    #endif
#endif

#ifndef MAXUINT
#define MAXUINT 4294967295
#endif
#define SHADER_ERROR_STRING_MAX 256

typedef struct vec2 {
    union {
        float x;
        float r;
        float width;
        float u;
    };
    union {
        float y;
        float g;
        float height;
        float v;
    };
} vec2;

typedef struct vec3 {
    union {
        float x;
        float r;
        float width;
    };
    union {
        float y;
        float g;
        float height;
    };
    union {
        float z;
        float b;
        float depth;
    };
} vec3;

typedef struct vec4 {
    union {
        float x;
        float r;
        float width;
    };
    union {
        float y;
        float g;
        float height;
    };
    union {
        float z;
        float b;
        float depth;
    };
    union {
        float w;
        float a;
    };
} vec4;

typedef struct ivec2 {
    union {
        int x;
        int r;
        int width;
    };
    union {
        int y;
        int g;
        int height;
    };
} ivec2;

typedef struct ivec3 {
    union {
        int x;
        int r;
        int width;
    };
    union {
        int y;
        int g;
        int height;
    };
    union {
        int z;
        int b;
        int depth;
    };
} ivec3;

typedef struct ivec4 {
    union {
        int x;
        int r;
        int width;
    };
    union {
        int y;
        int g;
        int height;
    };
    union {
        int z;
        int b;
        int depth;
    };
    union {
        int w;
        int a;
    };
} ivec4;

typedef float mat4x4[16];

struct FBOELEM {
	GLuint fbo, depthbuffer, texture;
};

struct bmpFont {
	vec2 tl, br;
};

struct ElemBuffer {
	float	*buffer;
	size_t	size;
	GLuint	glbufid;
};

struct FontRender {
	GLuint texFont, vtxArray;
	struct ElemBuffer posBuf, uvBuf;
};

enum shaderParamType {
	GL1FV = 1,
	GL2FV = 2,
	GL3FV = 3,
	GL4MAT = 4,
	GL1IV = 5,
	GL2IV = 6
};

struct renderObject {
	GLuint	vtaID;		/* vertexarray ID */
	GLuint	*buffID;	/* the ID of the buffers */
	float **buffers;	/* stops with NULL ( and is bound to shader via increasing layout counter, buffers[0] == location 0 )*/
	GLint *bufferElementSize; /* description of how many "dimensions" one element has in the buffer ( 1 to 4 ) */
	size_t	bufferSize;	/* how many elements are stored in the buffer ( bufferSize = vertices to render) */
	GLuint	*textures;	/* textures, ends with a 0 */
	GLint	shaderPrg;	/* shader Program */
	GLint *shaderLocations;	/* shader Locations */
	GLuint	*shaderParamType;	/* Parameter Type Description */
	void	*shaderParams;		/* Parameters */
	size_t	shaderParamSize;	/* internal use for alloc() */
	GLenum	drawMode;			/* which geometry to use like GL_TRIANGLES or GL_TRIANGLE_STRIP */

};

struct bufferDesc {
	unsigned int vecLen;	/* nElements */
	GLenum type, dataType;	/* STATIC, DYNAMIC, STREAM... */
	void *optData;			/* NULL or ptr to data */
	size_t	buffSize;		/* reserve Memory OR size of optData */
};


// definition in utilities.c
extern ivec2 intro_resolution;
extern bool intro_fullscreen;
extern float intro_screen_ratio;
extern double intro_seconds;
extern char* last_error;
extern char shaderErrorString[];
extern struct renderObject *fullscreen_obj;
extern char* vs_fullscreen_blit;
extern char* fs_fullscreen_blit;

// function declarations for utilities.c:
bool initUtilities(void);
struct renderObject *ro_new(void);
void ro_delete(struct renderObject **rO);
void ro_appendBuffer(struct renderObject *rO, unsigned int bufIdx, float *val, bool updateSize);
void ro_setValueinBuffer(struct renderObject *rO, unsigned int bufIdx, size_t where, float *val);
float *ro_getValuefromBuffer(struct renderObject *rO, unsigned int bufIdx, size_t where);
void ro_setRenderBuffers(struct renderObject *rO, ...);
void ro_draw(struct renderObject *rO, bool updateBuffersFromCPU);
GLint ro_appendShaderLocation(struct renderObject *rO, char* name, GLuint type);
void ro_setShaderUniformValue(struct renderObject *rO, GLint idx, void *data);
void ro_appendTexture(struct renderObject *rO, GLuint texture, char* uniformName);
void ro_syncBuffers(struct renderObject *rO);
void ro_appendText(struct renderObject *rO, vec2 start, struct bmpFont *inFont, vec2 font_char_size, unsigned int posIdx, unsigned int uvIdx, char *text, size_t maxLenText);
GLuint createTexturefromPNG(unsigned char *png, size_t pngsize, GLint filter, uint8_t **plainBytes);
bool checkShaderError(GLuint shaderID, GLenum checkType, const char *name);
int loadShaders(char *vert_shader_src, char *frag_shader_src);
void fbo_new(struct FBOELEM *fm);
void fbo_set(struct FBOELEM *fm);
void fullscreenBlit(unsigned int texture);
void generateFontMap(GLuint start, GLuint end, GLuint CharsPerLine, GLuint lines, struct bmpFont **inFont, unsigned int reverse);
void createFBO(struct FBOELEM *fm);
void activateFBO(struct FBOELEM *fm);

// definition in intro.c
bool initIntro(void);
void renderIntro(void);

#ifdef _WIN32
void loadExtensions(void);

PFNWGLSWAPINTERVALEXTPROC           wglSwapIntervalEXT;
PFNGLGENFRAMEBUFFERSEXTPROC         glGenFramebuffers;
PFNGLBINDFRAMEBUFFEREXTPROC		    glBindFramebuffer;
PFNGLCHECKFRAMEBUFFERSTATUSEXTPROC	glCheckFramebufferStatus;
PFNGLDELETEFRAMEBUFFERSEXTPROC		glDeleteFramebuffers;
PFNGLGENVERTEXARRAYSPROC		    glGenVertexArrays;
PFNGLBINDVERTEXARRAYPROC			glBindVertexArray;
PFNGLUNIFORMMATRIX4FVPROC           glUniformMatrix4fv;
PFNGLUNIFORM1FVPROC                 glUniform1fv;
PFNGLUNIFORM2FVPROC                 glUniform2fv;
PFNGLUNIFORM3FVPROC                 glUniform3fv;
PFNGLUNIFORM1IVPROC                 glUniform1iv;
PFNGLUNIFORM2IVPROC                 glUniform2iv;
PFNGLDELETEBUFFERSPROC				glDeleteBuffers;
PFNGLGENBUFFERSPROC					glGenBuffers;
PFNGLBINDBUFFERPROC				    glBindBuffer;
PFNGLBUFFERDATAPROC					glBufferData;
PFNGLVERTEXATTRIBPOINTERPROC		glVertexAttribPointer;
PFNGLENABLEVERTEXATTRIBARRAYPROC	glEnableVertexAttribArray;
PFNGLUSEPROGRAMOBJECTARBPROC        glUseProgramObjectARB;
PFNGLACTIVETEXTUREARBPROC           glActiveTextureARB;
PFNGLGETUNIFORMLOCATIONPROC         glGetUniformLocation;
PFNGLBUFFERSUBDATAPROC				glBufferSubData;
PFNGLTEXIMAGE2DMULTISAMPLEPROC		glTexImage2DMultisample;
PFNGLGENRENDERBUFFERSPROC           glGenRenderbuffers;
PFNGLBINDRENDERBUFFERPROC           glBindRenderbuffer;
PFNGLRENDERBUFFERSTORAGEPROC        glRenderbufferStorage;
PFNGLFRAMEBUFFERRENDERBUFFERPROC    glFramebufferRenderbuffer;
PFNGLFRAMEBUFFERTEXTURE2DPROC       glFramebufferTexture2D;
PFNGLCREATEPROGRAMPROC              glCreateProgram;
PFNGLCREATESHADERPROC               glCreateShader;
PFNGLSHADERSOURCEPROC               glShaderSource;
PFNGLCOMPILESHADERPROC              glCompileShader;
PFNGLATTACHSHADERPROC               glAttachShader;
PFNGLLINKPROGRAMPROC                glLinkProgram;
PFNGLGETSHADERIVPROC                glGetShaderiv;
PFNGLGETSHADERINFOLOGPROC           glGetShaderInfoLog;
PFNGLGETSHADERIVPROC                glGetShaderiv;
PFNGLGETPROGRAMIVPROC               glGetProgramiv;
#endif
#endif