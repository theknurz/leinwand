#include "utilities.h"

ivec2   intro_resolution = { 
#ifdef WINDOWWIDTH
	.x = WINDOWWIDTH, 
#else
	.x = 1024,
#endif
#ifdef WINDOWHEIGHT
	.y = WINDOWHEIGHT,
#else
	.y = 720
#endif
};

bool    intro_fullscreen = false;
float   intro_screen_ratio = 0.f;
double	intro_seconds = 0.;

char    shaderErrorString[SHADER_ERROR_STRING_MAX];
char    *last_error = NULL;

const vec3 fullscreen_quad[6] = {
    { .x = -1.,.y = -1.,.z = 0. },
    { .x = 1.,.y = -1.,.z = 0. },
    { .x = -1.,.y = 1.,.z = 0. },
    { .x = -1.,.y = 1.,.z = 0. },
    { .x = 1.,.y = -1.,.z = 0. },
    { .x = 1.,.y = 1.,.z = 0. }
};

char *vs_fullscreen_blit = "#version 330 core\x0a"\
"layout(location = 0) in vec3 vertexPosition_modelspace;"\
"out vec2 UV;" \
"void main()"\
"{ gl_Position =  vec4(vertexPosition_modelspace,1);UV = (vertexPosition_modelspace.xy+vec2(1,1))/2.0;}\0";

char *fs_fullscreen_blit = "#version 330 core\x0a" \
"uniform sampler2D texIn; uniform float alpha; in vec2 UV; out vec4 color; void main(void) { vec2 rUV = vec2(UV.x, UV.y); color = vec4 (texture2D(texIn, rUV).rgb, alpha * texture2D(texIn, rUV).a ); }";

struct renderObject *fullscreen_obj = NULL;

#ifdef _WIN32
void *getWGLAddress(char* argstr) {
	void *tmpPtr = NULL;

	tmpPtr = (void*)wglGetProcAddress(argstr);

	if (!tmpPtr) {
		MessageBoxA(NULL, "Couldn't wglGetProcAddress()", argstr, MB_OK | MB_ICONINFORMATION);
		ExitProcess(1);
	}
	return (tmpPtr);
}

void loadExtensions(void) {
    wglSwapIntervalEXT = (PFNWGLSWAPINTERVALEXTPROC)getWGLAddress("wglSwapIntervalEXT");
	glGenFramebuffers = (PFNGLGENFRAMEBUFFERSEXTPROC)getWGLAddress("glGenFramebuffersEXT");
	glBindFramebuffer = (PFNGLBINDFRAMEBUFFEREXTPROC)getWGLAddress("glBindFramebufferEXT");
    glCheckFramebufferStatus = (PFNGLCHECKFRAMEBUFFERSTATUSEXTPROC)getWGLAddress("glCheckFramebufferStatusEXT");
    glDeleteFramebuffers = (PFNGLDELETEFRAMEBUFFERSEXTPROC)getWGLAddress("glDeleteFramebuffersEXT");
    glUniformMatrix4fv = (PFNGLUNIFORMMATRIX4FVPROC)getWGLAddress("glUniformMatrix4fv");
	glUniform1fv = (PFNGLUNIFORM1FVPROC)getWGLAddress("glUniform1fv");
	glUniform2fv = (PFNGLUNIFORM2FVPROC)getWGLAddress("glUniform2fv");
	glUniform3fv = (PFNGLUNIFORM3FVPROC)getWGLAddress("glUniform3fv");
	glUniform1iv = (PFNGLUNIFORM1IVPROC)getWGLAddress("glUniform1iv");
	glUniform2iv = (PFNGLUNIFORM2IVPROC)getWGLAddress("glUniform2iv");	
	glGenVertexArrays = (PFNGLGENVERTEXARRAYSPROC)getWGLAddress("glGenVertexArrays");
	glBindVertexArray = (PFNGLBINDVERTEXARRAYPROC)getWGLAddress("glBindVertexArray");
	glDeleteBuffers = (PFNGLDELETEBUFFERSPROC)getWGLAddress("glDeleteBuffers");
	glGenBuffers = (PFNGLGENBUFFERSPROC)getWGLAddress("glGenBuffers");
	glBindBuffer = (PFNGLBINDBUFFERPROC)getWGLAddress("glBindBuffer");
	glBufferData = (PFNGLBUFFERDATAPROC)getWGLAddress("glBufferData");	
	glVertexAttribPointer = (PFNGLVERTEXATTRIBPOINTERPROC)getWGLAddress("glVertexAttribPointer");	
	glEnableVertexAttribArray = (PFNGLENABLEVERTEXATTRIBARRAYPROC)getWGLAddress("glEnableVertexAttribArray");
	glUseProgramObjectARB = (PFNGLUSEPROGRAMOBJECTARBPROC)getWGLAddress("glUseProgramObjectARB");
	glGetUniformLocation = (PFNGLGETUNIFORMLOCATIONPROC)getWGLAddress("glGetUniformLocation");
	glBufferSubData = (PFNGLBUFFERSUBDATAPROC)getWGLAddress("glBufferSubData");
	glTexImage2DMultisample = (PFNGLTEXIMAGE2DMULTISAMPLEPROC)getWGLAddress("glTexImage2DMultisample");
	glGenRenderbuffers = (PFNGLGENRENDERBUFFERSPROC)getWGLAddress("glGenRenderbuffers");
	glBindRenderbuffer = (PFNGLBINDRENDERBUFFERPROC)getWGLAddress("glBindRenderbuffer");
	glRenderbufferStorage = (PFNGLRENDERBUFFERSTORAGEPROC)getWGLAddress("glRenderbufferStorage");
	glFramebufferRenderbuffer = (PFNGLFRAMEBUFFERRENDERBUFFERPROC)getWGLAddress("glFramebufferRenderbuffer");
	glFramebufferTexture2D = (PFNGLFRAMEBUFFERTEXTURE2DPROC)getWGLAddress("glFramebufferTexture2D");
    glCreateProgram = (PFNGLCREATEPROGRAMPROC)getWGLAddress("glCreateProgram");
	glCreateShader = (PFNGLCREATESHADERPROC)getWGLAddress("glCreateShader");
	glShaderSource = (PFNGLSHADERSOURCEPROC)getWGLAddress("glShaderSource");
	glCompileShader = (PFNGLCOMPILESHADERPROC)getWGLAddress("glCompileShader");
	glAttachShader = (PFNGLATTACHSHADERPROC)getWGLAddress("glAttachShader");
	glLinkProgram = (PFNGLLINKPROGRAMPROC)getWGLAddress("glLinkProgram");
    glGetShaderInfoLog = (PFNGLGETSHADERINFOLOGPROC)getWGLAddress("glGetShaderInfoLog");
    glGetShaderiv = (PFNGLGETSHADERIVPROC)getWGLAddress("glGetShaderiv");
	glGetProgramiv = (PFNGLGETPROGRAMIVPROC)getWGLAddress("glGetProgramiv");
	glActiveTextureARB = (PFNGLACTIVETEXTUREARBPROC)getWGLAddress("glActiveTextureARB");
}


#endif

bool initUtilities(void) {
	struct bufferDesc bd = (struct bufferDesc) { .vecLen = 3, .type = GL_STATIC_DRAW, .optData = (void*)&fullscreen_quad[0], .buffSize = sizeof(vec3) * 6, .dataType = GL_FLOAT };
	float a = 1.;

#ifdef _WIN32
	loadExtensions();
#endif

    fullscreen_obj = ro_new();
    ro_setRenderBuffers(fullscreen_obj, &bd, NULL);
	fullscreen_obj->shaderPrg = loadShaders(vs_fullscreen_blit, fs_fullscreen_blit);
	ro_setShaderUniformValue(fullscreen_obj, ro_appendShaderLocation(fullscreen_obj, "alpha", GL1FV), &a);
	ro_appendTexture(fullscreen_obj, 0, "texIn");
	fullscreen_obj->bufferSize = 6;

    memset(&shaderErrorString[0], 0, SHADER_ERROR_STRING_MAX);

	return true;
}

struct renderObject *ro_new(void) {
	struct renderObject *rV = (struct renderObject*)malloc(sizeof(struct renderObject));

	memset(rV, 0, sizeof(struct renderObject));
	rV->drawMode = GL_TRIANGLES;
	return (rV);
}

void ro_delete(struct renderObject **rO) {
	struct renderObject *rP = *rO;
	unsigned int c;

	if (rP->vtaID) {
		glBindVertexArray(rP->vtaID);
		c = 0;
		while (rP->buffID[c]) {
			glDeleteBuffers(1, &rP->buffID[c]);
			c++;
		}
		glBindVertexArray(0);
	}

	c = 0;

	while (rP->buffers[c]) {
		free(rP->buffers[c]);
		c++;
	}

	free(rP->bufferElementSize);

	c = 0;
	while (rP->textures[c]) {
		glDeleteTextures(1, &rP->textures[c]);
		c++;
	}

	free(rP->shaderLocations);
	free(rP->shaderParamType);
	free(rP->shaderParams);

	free(rP);

	*rO = NULL;
}

void ro_appendBuffer(struct renderObject *rO, unsigned int bufIdx, float *val, bool updateSize) {
	/* updateSize should be TRUE if update is the LAST update for a vertex (all attributes are stored) */
	size_t np = (rO->bufferSize * rO->bufferElementSize[bufIdx]) + rO->bufferElementSize[bufIdx];
	float *dst;

	rO->buffers[bufIdx] = (float*)realloc(rO->buffers[bufIdx], np * sizeof(float));
	dst = &rO->buffers[bufIdx][rO->bufferSize * rO->bufferElementSize[bufIdx]];
	memcpy(dst, val, rO->bufferElementSize[bufIdx] * sizeof(float));
	if (updateSize)
		rO->bufferSize++;
}

void ro_setValueinBuffer(struct renderObject *rO, unsigned int bufIdx, size_t where, float *val) {
	size_t entryP = rO->bufferElementSize[bufIdx] * where;
	// float *dst = &rO->buffers[bufIdx][entryP];

	/* do nothing if entryP > the array */
	if ((rO->bufferElementSize[bufIdx] * (rO->bufferSize - 1)) < entryP)
		return;

	memcpy(&rO->buffers[bufIdx][entryP], val, rO->bufferElementSize[bufIdx] * sizeof(float));
}

float *ro_getValuefromBuffer(struct renderObject *rO, unsigned int bufIdx, size_t where) {
	size_t entryP = rO->bufferElementSize[bufIdx] * where;

	/* return NULL if entryP > the array */
	if ((rO->bufferElementSize[bufIdx] * (rO->bufferSize - 1)) < entryP)
		return (NULL);

	return (&rO->buffers[bufIdx][entryP]);
}

void ro_setRenderBuffers(struct renderObject *rO, ...) {
	/* end list with NULL, 
		0 = first va, 1 = second... */
	va_list vList;
	struct bufferDesc* rb;
	unsigned int cnt = 0;
	
	va_start(vList, rO);

	glGenVertexArrays(1, &rO->vtaID);
	glBindVertexArray(rO->vtaID);

	while ((rb = va_arg(vList, struct bufferDesc*))) {
		rO->buffers = (float**)realloc(rO->buffers, sizeof(float*)*(cnt + 2));
		rO->buffers[cnt] = rb->optData;
		rO->buffers[cnt + 1] = NULL;

		rO->bufferElementSize = (GLint*)realloc(rO->bufferElementSize, sizeof(GLuint)*(cnt + 2));
		rO->bufferElementSize[cnt] = rb->vecLen;
		rO->bufferElementSize[cnt + 1] = 0;

		rO->buffID = (GLuint*)realloc(rO->buffID, sizeof(GLuint)*(cnt + 2));

		glGenBuffers(1, &rO->buffID[cnt]);
		glBindBuffer(GL_ARRAY_BUFFER, rO->buffID[cnt]);
		glBufferData(GL_ARRAY_BUFFER, rb->buffSize, rb->optData, rb->type);
		glVertexAttribPointer(cnt, rb->vecLen, rb->dataType, GL_FALSE, 0, NULL);
		glEnableVertexAttribArray(cnt);
		cnt++;
	}

	glBindVertexArray(0);
}

void ro_draw(struct renderObject *rO, bool updateBuffersFromCPU) {
	unsigned int c = 0;
	void *shaderParams = rO->shaderParams;

	/* prepare shader */
	glUseProgramObjectARB(rO->shaderPrg);
	while (rO->shaderParamType[c] > 0) {
		switch (rO->shaderParamType[c]) {
		case GL1FV:
			glUniform1fv(rO->shaderLocations[c], 1, (float*)shaderParams);
			shaderParams = (float*)shaderParams + 1;	/* just because f*cking MSVC doesn't understand: rO.shaderParams += sizeof(float)... no prob with gcc >.< */
			break;
		case GL2FV:
			glUniform2fv(rO->shaderLocations[c], 1, (float*)shaderParams);
			shaderParams = (float*)shaderParams + 2;
			break;
		case GL3FV:
			glUniform3fv(rO->shaderLocations[c], 1, (float*)shaderParams);
			shaderParams = (float*)shaderParams + 3;
			break;
		case GL4MAT:
			glUniformMatrix4fv(rO->shaderLocations[c], 1, GL_FALSE, (float*)shaderParams);
			shaderParams = (float*)shaderParams + 16;
			break;
		case GL1IV:
			glUniform1iv(rO->shaderLocations[c], 1, (GLint*)shaderParams);
			shaderParams = (int*)shaderParams + 1;
			break;
		case GL2IV:
			glUniform2iv(rO->shaderLocations[c], 1, (GLint*)shaderParams);
			shaderParams = (int*)shaderParams + 2;
			break;
		}
		c++;
	}

	c = 0;

	/* check if object has textures */
	if (rO->textures && *rO->textures) {
		c = 0;
		while (rO->textures[c]) {
			glActiveTextureARB(GL_TEXTURE0 + c);
			glBindTexture(GL_TEXTURE_2D, rO->textures[c]);
			c++;
		}
	}

	glBindVertexArray(rO->vtaID);
	if (updateBuffersFromCPU)
		ro_syncBuffers(rO);

	glDrawArrays(rO->drawMode, 0, rO->bufferSize);
	glUseProgramObjectARB(0);
	glBindVertexArray(0);
}

GLint ro_appendShaderLocation(struct renderObject *rO, char* name, GLuint type) {
	GLint t, c, *tp;
	if (!rO->shaderPrg)
		return (-1);

	t = glGetUniformLocation(rO->shaderPrg, name);

	if (t == -1) return (-1);

	c = 0;
	tp = rO->shaderLocations;
	while (tp && (*tp != -1)) {
		c++;
		tp++;
	}

	rO->shaderLocations = (GLint*)realloc(rO->shaderLocations, sizeof(GLuint)*(c+2));
	rO->shaderLocations[c] = t;
	rO->shaderLocations[c + 1] = -1;
	rO->shaderParamType = (GLuint*)realloc(rO->shaderParamType, sizeof(GLuint)*(c+2));
	rO->shaderParamType[c] = type;
	rO->shaderParamType[c + 1] = 0;

	switch (type) {
	case GL1FV:
		rO->shaderParamSize += sizeof(float);
		break;
	case GL2FV:
		rO->shaderParamSize += sizeof(float) * 2;
		break;
	case GL3FV:
		rO->shaderParamSize += sizeof(float) * 3;
		break;
	case GL4MAT:
		rO->shaderParamSize += sizeof(float) * 16;
		break;
	case GL1IV:
		rO->shaderParamSize += sizeof(int);
		break;
	case GL2IV:
		rO->shaderParamSize += sizeof(int) * 2;
		break;
	}

	rO->shaderParams = realloc(rO->shaderParams, rO->shaderParamSize);

	return (c);
}

void ro_setShaderUniformValue(struct renderObject *rO, GLint idx, void *data) {
	GLint c;
	void *pt = rO->shaderParams;

	if (idx == -1)
		return;

	for (c = 0; c < idx; c++) {
		switch (rO->shaderParamType[c]) {
		case GL1FV:
			pt = (float*)pt + 1;
			break;
		case GL2FV:
			pt = (float*)pt + 2;
			break;
		case GL3FV:
			pt = (float*)pt + 3;
			break;
		case GL4MAT:
			pt = (float*)pt + 16;
			break;
		case GL1IV:
			pt = (int*)pt + 1;
			break;
		case GL2IV:
			pt = (int*)pt + 2;
			break;
		}
	}

	switch (rO->shaderParamType[c]) {
		case GL1FV:
			memcpy(pt, data, sizeof(float));
			break;
		case GL2FV:
			memcpy(pt, data, sizeof(float)*2);
			pt = (float*)pt + 2;
			break;
		case GL3FV:
			memcpy(pt, data, sizeof(float)*3);
			pt = (float*)pt + 3;
			break;
		case GL4MAT:
			memcpy(pt, data, sizeof(float)*16);
			pt = (float*)pt + 16;
			break;
		case GL1IV:
			memcpy(pt, data, sizeof(int));
			pt = (int*)pt + 1;
			break;
		case GL2IV:
			memcpy(pt, data, sizeof(int)*2);
			pt = (int*)pt + 2;
			break;
	}
}

void ro_appendTexture(struct renderObject *rO, GLuint texture, char* uniformName) {
	/* textures can not change after an object is created */
	int c = 0, loc;

	if ( (loc = ro_appendShaderLocation(rO, uniformName, GL1IV)) == -1)
		return;

	while ( rO->textures && rO->textures[c])
		c++;

	ro_setShaderUniformValue(rO, loc, &c);

	rO->textures = (GLuint*)realloc(rO->textures, sizeof(GLuint)*(c + 2));
	rO->textures[c] = texture;
	rO->textures[c + 1] = 0;
}

void ro_syncBuffers(struct renderObject *rO) {
	unsigned int c = 0;

	glBindVertexArray(rO->vtaID);

	while (rO->buffers && rO->buffers[c]) {
		glBindBuffer(GL_ARRAY_BUFFER, rO->buffID[c]);
		glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(float)*rO->bufferElementSize[c] * rO->bufferSize, rO->buffers[c]);
		c++;
	}

	glBindVertexArray(0);
}

void ro_appendText(struct renderObject *rO, vec2 start, struct bmpFont *inFont, vec2 font_char_size, unsigned int posIdx, unsigned int uvIdx, char *text, size_t maxLenText) {
	/* pass MAXUINT as Idx Parameter to SKIP updating the buffer */
	vec3 tPos;
	vec3 sPos;
	vec2 UV;
	unsigned char c;
	unsigned int cnt = 0;

	/* ASCII below ' ' is not printable */
	while ( (*text) && (*text >= ' ')  ) {
		tPos.x = start.x + (cnt * font_char_size.x);
		tPos.y = start.y;
		tPos.z = 1.;
		sPos = tPos;

		c = *text;
		// first triangle
		if (posIdx != MAXUINT) ro_appendBuffer(rO, posIdx, (float*)&tPos, false);
		if (uvIdx != MAXUINT) ro_appendBuffer(rO, uvIdx, (float*)&inFont[c].tl, true);
		 

		tPos.y += font_char_size.y;
		UV.u = inFont[c].tl.u;
		UV.v = inFont[c].br.v;
		if (posIdx != MAXUINT) ro_appendBuffer(rO, posIdx, (float*)&tPos, false);
		if (uvIdx != MAXUINT) ro_appendBuffer(rO, uvIdx, (float*)&UV, true);


		sPos.x += font_char_size.x;
		UV.u = inFont[c].br.u;
		UV.v = inFont[c].tl.v;
		if (posIdx != MAXUINT) ro_appendBuffer(rO, posIdx, (float*)&sPos, false);
		if (uvIdx != MAXUINT) ro_appendBuffer(rO, uvIdx, (float*)&UV, true);

		// second triangle
		UV.u = inFont[c].tl.u;
		UV.v = inFont[c].br.v;
		if (posIdx != MAXUINT) ro_appendBuffer(rO, posIdx, (float*)&tPos, false);
		if (uvIdx != MAXUINT) ro_appendBuffer(rO, uvIdx, (float*)&UV, true);


		UV.u = inFont[c].br.u;
		UV.v = inFont[c].tl.v;
		if (posIdx != MAXUINT) ro_appendBuffer(rO, posIdx, (float*)&sPos, false);
		if (uvIdx != MAXUINT) ro_appendBuffer(rO, uvIdx, (float*)&UV, true);


		tPos.x += font_char_size.x;
		if (posIdx != MAXUINT) ro_appendBuffer(rO, posIdx, (float*)&tPos, false);
		if (uvIdx != MAXUINT) ro_appendBuffer(rO, uvIdx, (float*)&inFont[c].br, true);
		text++;
		cnt++;
		if (cnt == maxLenText)
			return;
	}
	
}

void fullscreenBlit(unsigned int texture) {
	fullscreen_obj->textures[0] = texture;
	ro_draw(fullscreen_obj, false);
}

GLuint createTexturefromPNG(unsigned char *png, size_t pngsize, GLint filter, uint8_t **plainBytes) {
	GLuint texture = 0;
	upng_t	*pngt;
	unsigned int format = 0;
	unsigned int err = 0;

	glGenTextures(1, &texture);

	if (!texture) return (texture);

	pngt = upng_new_from_bytes(png, pngsize);

	upng_decode(pngt);

	err = upng_get_error(pngt);

	if (err != UPNG_EOK) {
		if (pngt) upng_free(pngt);
		return (0);
	}

	format = upng_get_format(pngt);

	if (plainBytes) {
		*plainBytes = (uint8_t*)calloc(upng_get_width(pngt) * upng_get_height(pngt) * format == UPNG_RGB8 ? 3 : 4, 1);
		memcpy(*plainBytes, upng_get_buffer(pngt), upng_get_width(pngt) * upng_get_height(pngt) * format == UPNG_RGB8 ? 3 : 4);
	}

	glBindTexture(GL_TEXTURE_2D, texture);
	glTexImage2D(GL_TEXTURE_2D, 0, format == UPNG_RGB8 ? GL_RGB : GL_RGBA, upng_get_width(pngt), upng_get_height(pngt), 
		0, format == UPNG_RGB8 ? GL_RGB : GL_RGBA, GL_UNSIGNED_BYTE, upng_get_buffer(pngt));
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	glBindTexture(GL_TEXTURE_2D, 0);

	upng_free(pngt);

	return (texture);
}

void fbo_new(struct FBOELEM *fm) {
	GLint maxmultisample;

	glGenFramebuffers(1, &fm->fbo);
	glGenTextures(1, &fm->texture);
	glBindTexture(GL_TEXTURE_2D, fm->texture);
	glGetIntegerv(GL_MAX_COLOR_TEXTURE_SAMPLES, &maxmultisample);
	if (maxmultisample)
		glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, maxmultisample, GL_RGBA, intro_resolution.width, intro_resolution.height, GL_TRUE);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	glBindFramebuffer(GL_FRAMEBUFFER, fm->fbo);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, intro_resolution.width, intro_resolution.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
	glBindTexture(GL_TEXTURE_2D, 0);

	glGenRenderbuffers(1, &fm->depthbuffer);
	glBindRenderbuffer(GL_RENDERBUFFER, fm->depthbuffer);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, intro_resolution.width, intro_resolution.height);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, fm->depthbuffer);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fm->texture, 0);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

}

void fbo_set(struct FBOELEM *fm) {
    if (fm) {
        glBindFramebuffer(GL_FRAMEBUFFER, fm->fbo);
        glClearColor(0., 0., 0., 0.);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    } else 
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void generateFontMap(GLuint start, GLuint end, GLuint CharsPerLine, GLuint lines, struct bmpFont **inFont, unsigned int reverse) {
	GLuint RealEnd = end > start ? end : start;
	GLuint RealStart = start < end ? start : end, count, blCnt, x, y;
	struct bmpFont *rV;
	GLfloat unorm = 1.f / (GLfloat)CharsPerLine, vnorm = 1.f / (GLfloat)lines;

	rV = (struct bmpFont*)calloc(RealEnd, sizeof(struct bmpFont));

	for (count = RealStart; count < RealEnd; count++) {
		blCnt = count - RealStart;
		x = blCnt % CharsPerLine;
		y = blCnt / CharsPerLine;

		if (reverse) {
			rV[count].tl.u = unorm * x;
			rV[count].tl.v = (vnorm * y) + vnorm;

			rV[count].br.u = unorm * x + unorm;
			rV[count].br.v = (vnorm * y);
		}
		else {
			rV[count].tl.u = unorm * x;
			rV[count].tl.v = 1.f - (vnorm * y) - vnorm;

			rV[count].br.u = unorm * x + unorm;
			rV[count].br.v = 1.f - (vnorm * y);
		}
	}
	*inFont = rV;
}

int loadShaders(char *vert_shader_src, char *frag_shader_src) {
	GLuint tmpProg, frag_obj, vert_obj;

	tmpProg = glCreateProgram();

	vert_obj = glCreateShader(GL_VERTEX_SHADER_ARB);
	frag_obj = glCreateShader(GL_FRAGMENT_SHADER_ARB);

	glShaderSource(vert_obj, 1, (const GLcharARB**)&vert_shader_src, NULL);
	glShaderSource(frag_obj, 1, (const GLcharARB**)&frag_shader_src, NULL);

	glCompileShader(vert_obj);
	if (checkShaderError(vert_obj, GL_COMPILE_STATUS, "Compile Vertex Shader") == false)
		return -1;
	glCompileShader(frag_obj);
	if (checkShaderError(frag_obj, GL_COMPILE_STATUS, "Compile Fragment Shader") == false)
		return -1;

	glAttachShader(tmpProg, vert_obj);
	glAttachShader(tmpProg, frag_obj);

	glLinkProgram(tmpProg);
	if (checkShaderError(tmpProg, GL_LINK_STATUS, "Link Program"))
		return tmpProg;
	else
		return -1;
}

bool checkShaderError(GLuint shaderID, GLenum checkType, const char *name) {
	int error, gl_err_len;
	(void)name;
	
	if (checkType == GL_LINK_STATUS)
		glGetProgramiv(shaderID, checkType, &error);
	else
		glGetShaderiv(shaderID, checkType, &error);
	if (error == GL_FALSE) {
        glGetShaderInfoLog(shaderID, SHADER_ERROR_STRING_MAX-1, &gl_err_len, &shaderErrorString[0]); // get error/warning/...
		return (false);
	}
    memset(&shaderErrorString[0], 0, SHADER_ERROR_STRING_MAX);
	return (true);
}

void createFBO(struct FBOELEM *fm) {
	GLenum status;

	glGenFramebuffers(1, &fm->fbo);
	glGenTextures(1, &fm->texture);
	glBindTexture(GL_TEXTURE_2D, fm->texture);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	glBindFramebuffer(GL_FRAMEBUFFER, fm->fbo);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, intro_resolution.width, intro_resolution.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
	glBindTexture(GL_TEXTURE_2D, 0);

	glGenRenderbuffers(1, &fm->depthbuffer);
	glBindRenderbuffer(GL_RENDERBUFFER, fm->depthbuffer);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, intro_resolution.width, intro_resolution.height);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, fm->depthbuffer);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fm->texture, 0);
	status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	if (status != GL_FRAMEBUFFER_COMPLETE)
		breakpoint();

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void activateFBO(struct FBOELEM *fm) {
	if (fm)
		glBindFramebuffer(GL_FRAMEBUFFER, fm->fbo);
	else
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glClearColor(0., 0., 0., 0.);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}
