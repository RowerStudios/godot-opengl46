#ifndef GL46_LOADER_H
#define GL46_LOADER_H

#include "gl_header_inc.h"

#define GL46_FUNCS \
	GL46_F(void, GLCREATEBUFFERS, glCreateBuffers, (GLsizei n, GLuint *buffers)) \
	GL46_F(void, GLNAMEDBUFFERSTORAGE, glNamedBufferStorage, (GLuint buffer, GLsizeiptr size, const void *data, GLbitfield flags)) \
	GL46_F(void, GLNAMEDBUFFERDATA, glNamedBufferData, (GLuint buffer, GLsizeiptr size, const void *data, GLenum usage)) \
	GL46_F(void *, GLMAPNAMEDBUFFER, glMapNamedBuffer, (GLuint buffer, GLenum access)) \
	GL46_F(GLboolean, GLUNMAPNAMEDBUFFER, glUnmapNamedBuffer, (GLuint buffer)) \
	GL46_F(void, GLFLUSHMAPPEDNAMEDBUFFERRANGE, glFlushMappedNamedBufferRange, (GLuint buffer, GLintptr offset, GLsizeiptr length)) \
	GL46_F(void, GLBINDVERTEXBUFFER, glBindVertexBuffer, (GLuint bindingindex, GLuint buffer, GLintptr offset, GLsizei stride)) \
	GL46_F(void, GLVERTEXARRAYVERTEXBUFFER, glVertexArrayVertexBuffer, (GLuint vaobj, GLuint bindingindex, GLuint buffer, GLintptr offset, GLsizei stride)) \
	GL46_F(void, GLVERTEXARRAYELEMENTBUFFER, glVertexArrayElementBuffer, (GLuint vaobj, GLuint buffer)) \
	GL46_F(void, GLENABLEVERTEXARRAYATTRIB, glEnableVertexArrayAttrib, (GLuint vaobj, GLuint index)) \
	GL46_F(void, GLVERTEXARRAYATTRIBFORMAT, glVertexArrayAttribFormat, (GLuint vaobj, GLuint attribindex, GLint size, GLenum type, GLboolean normalized, GLuint relativeoffset)) \
	GL46_F(void, GLVERTEXARRAYATTRIBBINDING, glVertexArrayAttribBinding, (GLuint vaobj, GLuint attribindex, GLuint bindingindex)) \
	GL46_F(void, GLVERTEXARRAYBINDINGDIVISOR, glVertexArrayBindingDivisor, (GLuint vaobj, GLuint bindingindex, GLuint divisor)) \
	GL46_F(void, GLCREATETEXTURES, glCreateTextures, (GLenum target, GLsizei n, GLuint *textures)) \
	GL46_F(void, GLTEXTURESTORAGE2D, glTextureStorage2D, (GLuint texture, GLsizei levels, GLenum internalformat, GLsizei width, GLsizei height)) \
	GL46_F(void, GLTEXTURESTORAGE3D, glTextureStorage3D, (GLuint texture, GLsizei levels, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth)) \
	GL46_F(void, GLTEXTURESUBIMAGE2D, glTextureSubImage2D, (GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void *pixels)) \
	GL46_F(void, GLTEXTURESUBIMAGE3D, glTextureSubImage3D, (GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLenum type, const void *pixels)) \
	GL46_F(void, GLTEXTUREPARAMETERI, glTextureParameteri, (GLuint texture, GLenum pname, GLint param)) \
	GL46_F(void, GLTEXTUREPARAMETERF, glTextureParameterf, (GLuint texture, GLenum pname, GLfloat param)) \
	GL46_F(void, GLGENERATETEXTUREMIPMAP, glGenerateTextureMipmap, (GLuint texture)) \
	GL46_F(void, GLGETTEXTUREIMAGE, glGetTextureImage, (GLuint texture, GLint level, GLenum format, GLenum type, GLsizei bufSize, void *pixels)) \
	GL46_F(void, GLTEXTUREVIEW, glTextureView, (GLuint texture, GLenum target, GLuint origtexture, GLenum internalformat, GLuint minlevel, GLuint numlevels, GLuint minlayer, GLuint numlayers)) \
	GL46_F(void, GLTEXTUREBUFFER, glTextureBuffer, (GLuint texture, GLenum internalformat, GLuint buffer)) \
	GL46_F(void, GLBINDTEXTUREUNIT, glBindTextureUnit, (GLuint unit, GLuint texture)) \
	GL46_F(void, GLBINDSAMPLER, glBindSampler, (GLuint unit, GLuint sampler)) \
	GL46_F(void, GLACTIVETEXTURE, glActiveTexture, (GLenum texture)) \
	GL46_F(void, GLCREATESAMPLERS, glCreateSamplers, (GLsizei n, GLuint *samplers)) \
	GL46_F(void, GLSAMPLERPARAMETERI, glSamplerParameteri, (GLuint sampler, GLenum pname, GLint param)) \
	GL46_F(void, GLSAMPLERPARAMETERF, glSamplerParameterf, (GLuint sampler, GLenum pname, GLfloat param)) \
	GL46_F(void, GLCREATEFRAMEBUFFERS, glCreateFramebuffers, (GLsizei n, GLuint *framebuffers)) \
	GL46_F(void, GLNAMEDFRAMEBUFFERTEXTURE, glNamedFramebufferTexture, (GLuint framebuffer, GLenum attachment, GLuint texture, GLint level)) \
	GL46_F(void, GLNAMEDFRAMEBUFFERDRAWBUFFERS, glNamedFramebufferDrawBuffers, (GLuint framebuffer, GLsizei n, const GLenum *bufs)) \
	GL46_F(void, GLNAMEDFRAMEBUFFERPARAMETERI, glNamedFramebufferParameteri, (GLuint framebuffer, GLenum pname, GLint param)) \
	GL46_F(GLenum, GLCHECKNAMEDFRAMEBUFFERSTATUS, glCheckNamedFramebufferStatus, (GLuint framebuffer, GLenum target)) \
	GL46_F(void, GLBLITNAMEDFRAMEBUFFER, glBlitNamedFramebuffer, (GLuint readFramebuffer, GLuint drawFramebuffer, GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1, GLbitfield mask, GLenum filter)) \
	GL46_F(void, GLCREATERENDERBUFFERS, glCreateRenderbuffers, (GLsizei n, GLuint *renderbuffers)) \
	GL46_F(void, GLNAMEDRENDERBUFFERSTORAGE, glNamedRenderbufferStorage, (GLuint renderbuffer, GLenum internalformat, GLsizei width, GLsizei height)) \
	GL46_F(void, GLNAMEDFRAMEBUFFERRENDERBUFFER, glNamedFramebufferRenderbuffer, (GLuint framebuffer, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer)) \
	GL46_F(void, GLCREATEVERTEXARRAYS, glCreateVertexArrays, (GLsizei n, GLuint *arrays)) \
	GL46_F(void, GLCREATEPROGRAMPIPELINES, glCreateProgramPipelines, (GLsizei n, GLuint *pipelines)) \
	GL46_F(void, GLUSEPROGRAMSTAGES, glUseProgramStages, (GLuint pipeline, GLbitfield stages, GLuint program)) \
	GL46_F(void, GLBINDPROGRAMPIPELINE, glBindProgramPipeline, (GLuint pipeline)) \
	GL46_F(void, GLDELETEPROGRAMPIPELINES, glDeleteProgramPipelines, (GLsizei n, const GLuint *pipelines)) \
	GL46_F(GLuint, GLCREATEPROGRAM, glCreateProgram, (void)) \
	GL46_F(void, GLDELETEPROGRAM, glDeleteProgram, (GLuint program)) \
	GL46_F(void, GLATTACHSHADER, glAttachShader, (GLuint program, GLuint shader)) \
	GL46_F(void, GLLINKPROGRAM, glLinkProgram, (GLuint program)) \
	GL46_F(void, GLGETPROGRAMIV, glGetProgramiv, (GLuint program, GLenum pname, GLint *params)) \
	GL46_F(void, GLGETPROGRAMINFOLOG, glGetProgramInfoLog, (GLuint program, GLsizei bufSize, GLsizei *length, GLchar *infoLog)) \
	GL46_F(void, GLGENPROGRAMPIPELINES, glGenProgramPipelines, (GLsizei n, GLuint *pipelines)) \
	GL46_F(GLuint, GLCREATESHADERPROGRAMV, glCreateShaderProgramv, (GLenum type, GLsizei count, const GLchar *const *strings)) \
	GL46_F(GLuint, GLCREATESHADER, glCreateShader, (GLenum type)) \
	GL46_F(void, GLSHADERSOURCE, glShaderSource, (GLuint shader, GLsizei count, const GLchar *const *string, const GLint *length)) \
	GL46_F(void, GLCOMPILESHADER, glCompileShader, (GLuint shader)) \
	GL46_F(void, GLGETSHADERIV, glGetShaderiv, (GLuint shader, GLenum pname, GLint *params)) \
	GL46_F(void, GLGETSHADERINFOLOG, glGetShaderInfoLog, (GLuint shader, GLsizei bufSize, GLsizei *length, GLchar *infoLog)) \
	GL46_F(void, GLDELETESHADER, glDeleteShader, (GLuint shader)) \
	GL46_F(void, GLSPECIALIZESHADER, glSpecializeShader, (GLuint shader, const GLchar *pEntryPoint, GLuint numSpecializationConstants, const GLuint *pConstantIndex, const GLuint *pConstantValue)) \
	GL46_F(void, GLPROGRAMUNIFORM1I, glProgramUniform1i, (GLuint program, GLint location, GLint v0)) \
	GL46_F(void, GLPROGRAMUNIFORM1F, glProgramUniform1f, (GLuint program, GLint location, GLfloat v0)) \
	GL46_F(void, GLPROGRAMUNIFORM2FV, glProgramUniform2fv, (GLuint program, GLint location, GLsizei count, const GLfloat *value)) \
	GL46_F(void, GLPROGRAMUNIFORM3FV, glProgramUniform3fv, (GLuint program, GLint location, GLsizei count, const GLfloat *value)) \
	GL46_F(void, GLPROGRAMUNIFORM4FV, glProgramUniform4fv, (GLuint program, GLint location, GLsizei count, const GLfloat *value)) \
	GL46_F(void, GLPROGRAMUNIFORM1IV, glProgramUniform1iv, (GLuint program, GLint location, GLsizei count, const GLint *value)) \
	GL46_F(void, GLPROGRAMUNIFORMMATRIX4FV, glProgramUniformMatrix4fv, (GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat *value)) \
	GL46_F(void, GLPROGRAMUNIFORMMATRIX3FV, glProgramUniformMatrix3fv, (GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat *value)) \
	GL46_F(void, GLUNIFORMBLOCKBINDING, glUniformBlockBinding, (GLuint program, GLuint uniformBlockIndex, GLuint uniformBlockBinding)) \
	GL46_F(void, GLSHADERSTORAGEBLOCKBINDING, glShaderStorageBlockBinding, (GLuint program, GLuint storageBlockIndex, GLuint storageBlockBinding)) \
	GL46_F(GLint, GLGETPROGRAMRESOURCEINDEX, glGetProgramResourceIndex, (GLuint program, GLenum programInterface, const GLchar *name)) \
	GL46_F(GLint, GLGETPROGRAMRESOURCELOCATION, glGetProgramResourceLocation, (GLuint program, GLenum programInterface, const GLchar *name)) \
	GL46_F(void, GLGETPROGRAMINTERFACEIV, glGetProgramInterfaceiv, (GLuint program, GLenum programInterface, GLenum pname, GLint *params)) \
	GL46_F(void, GLBINDTEXTURE, glBindTexture, (GLenum target, GLuint texture)) \
	GL46_F(void, GLBINDBUFFERBASE, glBindBufferBase, (GLenum target, GLuint index, GLuint buffer)) \
	GL46_F(void, GLBINDBUFFERRANGE, glBindBufferRange, (GLenum target, GLuint index, GLuint buffer, GLintptr offset, GLsizeiptr size)) \
	GL46_F(void, GLDISPATCHCOMPUTE, glDispatchCompute, (GLuint num_groups_x, GLuint num_groups_y, GLuint num_groups_z)) \
	GL46_F(void, GLDISPATCHCOMPUTEINDIRECT, glDispatchComputeIndirect, (GLintptr indirect)) \
	GL46_F(void, GLMEMORYBARRIER, glMemoryBarrier, (GLbitfield barriers)) \
	GL46_F(void, GLTEXTUREBARRIER, glTextureBarrier, (void)) \
	GL46_F(void, GLBINDIMAGETEXTURE, glBindImageTexture, (GLuint unit, GLuint texture, GLint level, GLboolean layered, GLint layer, GLenum access, GLenum format)) \
	GL46_F(void, GLCREATEQUERIES, glCreateQueries, (GLenum target, GLsizei n, GLuint *ids)) \
	GL46_F(void, GLQUERYCOUNTER, glQueryCounter, (GLuint id, GLenum target)) \
	GL46_F(void, GLGETQUERYOBJECTUI64V, glGetQueryObjectui64v, (GLuint id, GLenum pname, GLuint64 *params)) \
	GL46_F(void, GLDELETEQUERIES, glDeleteQueries, (GLsizei n, const GLuint *ids)) \
	GL46_F(GLsync, GLFENCESYNC, glFenceSync, (GLenum condition, GLbitfield flags)) \
	GL46_F(GLenum, GLCLIENTWAITSYNC, glClientWaitSync, (GLsync sync, GLbitfield flags, GLuint64 timeout)) \
	GL46_F(void, GLDELETESYNC, glDeleteSync, (GLsync sync)) \
	GL46_F(void, GLDRAWARRAYSINDIRECT, glDrawArraysIndirect, (GLenum mode, const void *indirect)) \
	GL46_F(void, GLDRAWELEMENTSINDIRECT, glDrawElementsIndirect, (GLenum mode, GLenum type, const void *indirect)) \
	GL46_F(void, GLMULTIDRAWARRAYSINDIRECT, glMultiDrawArraysIndirect, (GLenum mode, const void *indirect, GLsizei drawcount, GLsizei stride)) \
	GL46_F(void, GLMULTIDRAWELEMENTSINDIRECT, glMultiDrawElementsIndirect, (GLenum mode, GLenum type, const void *indirect, GLsizei drawcount, GLsizei stride)) \
	GL46_F(void, GLENABLEI, glEnablei, (GLenum target, GLuint index)) \
	GL46_F(void, GLDISABLEI, glDisablei, (GLenum target, GLuint index)) \
	GL46_F(void, GLBLENDFUNCI, glBlendFunci, (GLuint buf, GLenum sfactor, GLenum dfactor)) \
	GL46_F(void, GLBLENDEQUATIONI, glBlendEquationi, (GLuint buf, GLenum mode)) \
	GL46_F(void, GLBLENDFUNCSEPARATEI, glBlendFuncSeparatei, (GLuint buf, GLenum srcRGB, GLenum dstRGB, GLenum srcAlpha, GLenum dstAlpha)) \
	GL46_F(void, GLBLENDEQUATIONSEPARATEI, glBlendEquationSeparatei, (GLuint buf, GLenum modeRGB, GLenum modeAlpha)) \
	GL46_F(void, GLCOLORMASKI, glColorMaski, (GLuint buf, GLboolean r, GLboolean g, GLboolean b, GLboolean a)) \
	GL46_F(void, GLDRAWBUFFERS, glDrawBuffers, (GLsizei n, const GLenum *bufs)) \
	GL46_F(void, GLOBJECTLABEL, glObjectLabel, (GLenum identifier, GLuint name, GLsizei length, const GLchar *label)) \
	GL46_F(void, GLGETNAMEDBUFFERPARAMETERI64V, glGetNamedBufferParameteri64v, (GLuint buffer, GLenum pname, GLint64 *params)) \
	GL46_F(void, GLGETNAMEDBUFFERPARAMETERIV, glGetNamedBufferParameteriv, (GLuint buffer, GLenum pname, GLint *params)) \
	GL46_F(void, GLGETTEXTURELEVELPARAMETERIV, glGetTextureLevelParameteriv, (GLuint texture, GLint level, GLenum pname, GLint *params)) \
	GL46_F(void, GLGETINTERNALFORMATIV, glGetInternalformativ, (GLenum target, GLenum internalformat, GLenum pname, GLsizei bufSize, GLint *params)) \
	GL46_F(void, GLGETINTERNALFORMATI64V, glGetInternalformati64v, (GLenum target, GLenum internalformat, GLenum pname, GLsizei bufSize, GLint64 *params)) \
	GL46_F(const GLubyte *, GLGETSTRING, glGetString, (GLenum name)) \
	GL46_F(void, GLGETINTEGERV, glGetIntegerv, (GLenum pname, GLint *data)) \
	GL46_F(void, GLGETINTEGER64V, glGetInteger64v, (GLenum pname, GLint64 *data)) \
	GL46_F(void, GLGETFLOATV, glGetFloatv, (GLenum pname, GLfloat *data)) \
	GL46_F(GLenum, GLGETERROR, glGetError, (void)) \
	GL46_F(void, GLGETPROGRAMBINARY, glGetProgramBinary, (GLuint program, GLsizei bufSize, GLsizei *length, GLenum *binaryFormat, void *binary)) \
	GL46_F(void, GLPROGRAMBINARY, glProgramBinary, (GLuint program, GLenum binaryFormat, const void *binary, GLsizei length)) \
	GL46_F(void, GLGETPROGRAMPIPELINEIV, glGetProgramPipelineiv, (GLuint pipeline, GLenum pname, GLint *params)) \
	GL46_F(void, GLDELETEBUFFERS, glDeleteBuffers, (GLsizei n, const GLuint *buffers)) \
	GL46_F(void, GLDELETEFRAMEBUFFERS, glDeleteFramebuffers, (GLsizei n, const GLuint *framebuffers)) \
	GL46_F(void, GLDELETESAMPLERS, glDeleteSamplers, (GLsizei n, const GLuint *samplers)) \
	GL46_F(void, GLDELETETEXTURES, glDeleteTextures, (GLsizei n, const GLuint *textures)) \
	GL46_F(void, GLDELETEVERTEXARRAYS, glDeleteVertexArrays, (GLsizei n, const GLuint *arrays)) \
	GL46_F(void, GLSAMPLERPARAMETERFV, glSamplerParameterfv, (GLuint sampler, GLenum pname, const GLfloat *param)) \
	GL46_F(void, GLGENFRAMEBUFFERS, glGenFramebuffers, (GLsizei n, GLuint *framebuffers)) \
	GL46_F(void, GLBINDFRAMEBUFFER, glBindFramebuffer, (GLenum target, GLuint framebuffer)) \
	GL46_F(void, GLFRAMEBUFFERTEXTURE, glFramebufferTexture, (GLenum target, GLenum attachment, GLuint texture, GLint level)) \
	GL46_F(void, GLFRAMEBUFFERTEXTURE2D, glFramebufferTexture2D, (GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level)) \
	GL46_F(GLenum, GLCHECKFRAMEBUFFERSTATUS, glCheckFramebufferStatus, (GLenum target)) \

	GL46_F(void, GLBINDBUFFER, glBindBuffer, (GLenum target, GLuint buffer)) \
	GL46_F(void, GLBINDVERTEXARRAY, glBindVertexArray, (GLuint array)) \
	GL46_F(void, GLCLEARBUFFERFI, glClearBufferfi, (GLenum buffer, GLint drawbuffer, GLfloat depth, GLint stencil)) \
	GL46_F(void, GLCLEARBUFFERFV, glClearBufferfv, (GLenum buffer, GLint drawbuffer, const GLfloat *value)) \
	GL46_F(void, GLCLEARBUFFERIV, glClearBufferiv, (GLenum buffer, GLint drawbuffer, const GLint *value)) \
	GL46_F(void, GLCLEARNAMEDBUFFERSUBDATA, glClearNamedBufferSubData, (GLuint buffer, GLenum internalformat, GLintptr offset, GLsizeiptr size, GLenum format, GLenum type, const void *data)) \
	GL46_F(void, GLCLEARTEXIMAGE, glClearTexImage, (GLuint texture, GLint level, GLenum format, GLenum type, const void *data)) \
	GL46_F(void, GLCOPYIMAGESUBDATA, glCopyImageSubData, (GLuint srcName, GLenum srcTarget, GLint srcLevel, GLint srcX, GLint srcY, GLint srcZ, GLuint dstName, GLenum dstTarget, GLint dstLevel, GLint dstX, GLint dstY, GLint dstZ, GLsizei srcWidth, GLsizei srcHeight, GLsizei srcDepth)) \
	GL46_F(void, GLCOPYNAMEDBUFFERSUBDATA, glCopyNamedBufferSubData, (GLuint readBuffer, GLuint writeBuffer, GLintptr readOffset, GLintptr writeOffset, GLsizeiptr size)) \
	GL46_F(void, GLDRAWARRAYSINDIRECTCOUNT, glDrawArraysIndirectCount, (GLenum mode, const void *indirect, GLintptr drawcount, GLsizei maxdrawcount, GLsizei stride)) \
	GL46_F(void, GLDRAWARRAYSINSTANCED, glDrawArraysInstanced, (GLenum mode, GLint first, GLsizei count, GLsizei instancecount)) \
	GL46_F(void, GLDRAWARRAYSINSTANCEDBASEINSTANCE, glDrawArraysInstancedBaseInstance, (GLenum mode, GLint first, GLsizei count, GLsizei instancecount, GLuint baseinstance)) \
	GL46_F(void, GLDRAWELEMENTSINDIRECTCOUNT, glDrawElementsIndirectCount, (GLenum mode, GLenum type, const void *indirect, GLintptr drawcount, GLsizei maxdrawcount, GLsizei stride)) \
	GL46_F(void, GLDRAWELEMENTSINSTANCED, glDrawElementsInstanced, (GLenum mode, GLsizei count, GLenum type, const void *indices, GLsizei instancecount)) \
	GL46_F(void, GLDRAWELEMENTSINSTANCEDBASEVERTEXBASEINSTANCE, glDrawElementsInstancedBaseVertexBaseInstance, (GLenum mode, GLsizei count, GLenum type, const void *indices, GLsizei instancecount, GLint basevertex, GLuint baseinstance)) \
	GL46_F(void, GLUSEPROGRAM, glUseProgram, (GLuint program)) \
#define GL46_F(ret, var, glname, args) extern ret (*var)args;
GL46_FUNCS
#undef GL46_F

void gl46_load_functions();

#endif
