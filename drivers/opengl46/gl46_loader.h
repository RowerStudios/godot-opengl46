#ifndef GL46_LOADER_H
#define GL46_LOADER_H

// OpenGL 4.6 function loader for the GL46 rendering backend.
//
// Desktop OpenGL 4.6 + DSA entry points are not statically linked on Linux; they
// must be resolved through glXGetProcAddressARB once a context is current. This
// header declares those pointers (with their standard GL names) and
// gl46_load_functions() populates them. Core 1.x-2.x functions (glClear,
// glDrawArrays, glViewport, glEnable, glBindBuffer, glUseProgram, glDelete*,
// glGen*, glTex*, glDepthFunc, etc.) are NOT declared here because they link
// directly against libGL and should be called normally.

#include "gl_header_inc.h"

// List of (return, NAME, params). NAME must match the PFNGL<NAME>PROC typedef in glext.h.
#define GL46_FUNCS \
	GL46_F(void, GLCREATEBUFFERS, (GLsizei n, GLuint *buffers)) \
	GL46_F(void, GLNAMEDBUFFERSTORAGE, (GLuint buffer, GLsizeiptr size, const void *data, GLbitfield flags)) \
	GL46_F(void, GLNAMEDBUFFERDATA, (GLuint buffer, GLsizeiptr size, const void *data, GLenum usage)) \
	GL46_F(void *, GLMAPNAMEDBUFFER, (GLuint buffer, GLenum access)) \
	GL46_F(GLboolean, GLUNMAPNAMEDBUFFER, (GLuint buffer)) \
	GL46_F(void, GLFLUSHMAPPEDNAMEDBUFFERRANGE, (GLuint buffer, GLintptr offset, GLsizeiptr length)) \
	GL46_F(void, GLBINDVERTEXBUFFER, (GLuint bindingindex, GLuint buffer, GLintptr offset, GLsizei stride)) \
	GL46_F(void, GLVERTEXARRAYVERTEXBUFFER, (GLuint vaobj, GLuint bindingindex, GLuint buffer, GLintptr offset, GLsizei stride)) \
	GL46_F(void, GLVERTEXARRAYELEMENTBUFFER, (GLuint vaobj, GLuint buffer)) \
	GL46_F(void, GLENABLEVERTEXARRAYATTRIB, (GLuint vaobj, GLuint index)) \
	GL46_F(void, GLVERTEXARRAYATTRIBFORMAT, (GLuint vaobj, GLuint attribindex, GLint size, GLenum type, GLboolean normalized, GLuint relativeoffset)) \
	GL46_F(void, GLVERTEXARRAYATTRIBBINDING, (GLuint vaobj, GLuint attribindex, GLuint bindingindex)) \
	GL46_F(void, GLVERTEXARRAYBINDINGDIVISOR, (GLuint vaobj, GLuint bindingindex, GLuint divisor)) \
	GL46_F(void, GLCREATETEXTURES, (GLenum target, GLsizei n, GLuint *textures)) \
	GL46_F(void, GLTEXTURESTORAGE2D, (GLuint texture, GLsizei levels, GLenum internalformat, GLsizei width, GLsizei height)) \
	GL46_F(void, GLTEXTURESTORAGE3D, (GLuint texture, GLsizei levels, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth)) \
	GL46_F(void, GLTEXTURESUBIMAGE2D, (GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void *pixels)) \
	GL46_F(void, GLTEXTURESUBIMAGE3D, (GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLenum type, const void *pixels)) \
	GL46_F(void, GLTEXTUREPARAMETERI, (GLuint texture, GLenum pname, GLint param)) \
	GL46_F(void, GLTEXTUREPARAMETERF, (GLuint texture, GLenum pname, GLfloat param)) \
	GL46_F(void, GLGENERATETEXTUREMIPMAP, (GLuint texture)) \
	GL46_F(void, GLGETTEXTUREIMAGE, (GLuint texture, GLint level, GLenum format, GLenum type, GLsizei bufSize, void *pixels)) \
	GL46_F(void, GLCREATETEXTUREVIEW, (GLuint texture, GLenum target, GLuint origtexture, GLenum internalformat, GLuint minlevel, GLuint numlevels, GLuint minlayer, GLuint numlayers)) \
	GL46_F(void, GLTEXTUREBUFFER, (GLuint texture, GLenum internalformat, GLuint buffer)) \
	GL46_F(void, GLBINDTEXTUREUNIT, (GLuint unit, GLuint texture)) \
	GL46_F(void, GLBINDSAMPLER, (GLuint unit, GLuint sampler)) \
	GL46_F(void, GLACTIVETEXTURE, (GLenum texture)) \
	GL46_F(void, GLCREATESAMPLERS, (GLsizei n, GLuint *samplers)) \
	GL46_F(void, GLSAMPLERPARAMETERI, (GLuint sampler, GLenum pname, GLint param)) \
	GL46_F(void, GLSAMPLERPARAMETERF, (GLuint sampler, GLenum pname, GLfloat param)) \
	GL46_F(void, GLCREATEFRAMEBUFFERS, (GLsizei n, GLuint *framebuffers)) \
	GL46_F(void, GLNAMEDFRAMEBUFFERTEXTURE, (GLuint framebuffer, GLenum attachment, GLuint texture, GLint level)) \
	GL46_F(void, GLNAMEDFRAMEBUFFERDRAWBUFFERS, (GLuint framebuffer, GLsizei n, const GLenum *bufs)) \
	GL46_F(void, GLNAMEDFRAMEBUFFERPARAMETERI, (GLuint framebuffer, GLenum pname, GLint param)) \
	GL46_F(GLenum, GLCHECKNAMEDFRAMEBUFFERSTATUS, (GLuint framebuffer, GLenum target)) \
	GL46_F(void, GLBLITNAMEDFRAMEBUFFER, (GLuint readFramebuffer, GLuint drawFramebuffer, GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1, GLbitfield mask, GLenum filter)) \
	GL46_F(void, GLCREATERENDERBUFFERS, (GLsizei n, GLuint *renderbuffers)) \
	GL46_F(void, GLNAMEDRENDERBUFFERSTORAGE, (GLuint renderbuffer, GLenum internalformat, GLsizei width, GLsizei height)) \
	GL46_F(void, GLNAMEDFRAMEBUFFERRENDERBUFFER, (GLuint framebuffer, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer)) \
	GL46_F(void, GLCREATEVERTEXARRAYS, (GLsizei n, GLuint *arrays)) \
	GL46_F(void, GLCREATEPROGRAMPIPELINES, (GLsizei n, GLuint *pipelines)) \
	GL46_F(void, GLUSEPROGRAMSTAGES, (GLuint pipeline, GLbitfield stages, GLuint program)) \
	GL46_F(void, GLBINDPROGRAMPIPELINE, (GLuint pipeline)) \
	GL46_F(void, GLDELETEPROGRAMPIPELINES, (GLsizei n, const GLuint *pipelines)) \
	GL46_F(GLuint, GLCREATEPROGRAM, (void)) \
	GL46_F(void, GLDELETEPROGRAM, (GLuint program)) \
	GL46_F(void, GLATTACHSHADER, (GLuint program, GLuint shader)) \
	GL46_F(void, GLLINKPROGRAM, (GLuint program)) \
	GL46_F(void, GLGETPROGRAMIV, (GLuint program, GLenum pname, GLint *params)) \
	GL46_F(void, GLGETPROGRAMINFOLOG, (GLuint program, GLsizei bufSize, GLsizei *length, GLchar *infoLog)) \
	GL46_F(GLuint, GLCREATEPROGRAMPIPELINE, (void)) \
	GL46_F(void, GLGENPROGRAMPIPELINES, (GLsizei n, GLuint *pipelines)) \
	GL46_F(GLuint, GLCREATESHADERPROGRAMV, (GLenum type, GLsizei count, const GLchar *const *strings)) \
	GL46_F(GLuint, GLCREATESHADER, (GLenum type)) \
	GL46_F(void, GLSHADERSOURCE, (GLuint shader, GLsizei count, const GLchar *const *string, const GLint *length)) \
	GL46_F(void, GLCOMPILESHADER, (GLuint shader)) \
	GL46_F(void, GLGETSHADERIV, (GLuint shader, GLenum pname, GLint *params)) \
	GL46_F(void, GLGETSHADERINFOLOG, (GLuint shader, GLsizei bufSize, GLsizei *length, GLchar *infoLog)) \
	GL46_F(void, GLDELETESHADER, (GLuint shader)) \
	GL46_F(void, GLSPECIALIZESHADER, (GLuint shader, const GLchar *pEntryPoint, GLuint numSpecializationConstants, const GLuint *pConstantIndex, const GLuint *pConstantValue)) \
	GL46_F(void, GLPROGRAMUNIFORM1I, (GLuint program, GLint location, GLint v0)) \
	GL46_F(void, GLPROGRAMUNIFORM1F, (GLuint program, GLint location, GLfloat v0)) \
	GL46_F(void, GLPROGRAMUNIFORM2FV, (GLuint program, GLint location, GLsizei count, const GLfloat *value)) \
	GL46_F(void, GLPROGRAMUNIFORM3FV, (GLuint program, GLint location, GLsizei count, const GLfloat *value)) \
	GL46_F(void, GLPROGRAMUNIFORM4FV, (GLuint program, GLint location, GLsizei count, const GLfloat *value)) \
	GL46_F(void, GLPROGRAMUNIFORM1IV, (GLuint program, GLint location, GLsizei count, const GLint *value)) \
	GL46_F(void, GLPROGRAMUNIFORMMATRIX4FV, (GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat *value)) \
	GL46_F(void, GLPROGRAMUNIFORMMATRIX3FV, (GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat *value)) \
	GL46_F(void, GLUNIFORMBLOCKBINDING, (GLuint program, GLuint uniformBlockIndex, GLuint uniformBlockBinding)) \
	GL46_F(void, GLSHADERSTORAGEBLOCKBINDING, (GLuint program, GLuint storageBlockIndex, GLuint storageBlockBinding)) \
	GL46_F(GLint, GLGETPROGRAMRESOURCEINDEX, (GLuint program, GLenum programInterface, const GLchar *name)) \
	GL46_F(GLint, GLGETPROGRAMRESOURCELOCATION, (GLuint program, GLenum programInterface, const GLchar *name)) \
	GL46_F(void, GLGETPROGRAMINTERFACEIV, (GLuint program, GLenum programInterface, GLenum pname, GLint *params)) \
	GL46_F(void, GLBINDTEXTURE, (GLenum target, GLuint texture)) \
	GL46_F(void, GLBINDBUFFERBASE, (GLenum target, GLuint index, GLuint buffer)) \
	GL46_F(void, GLBINDBUFFERRANGE, (GLenum target, GLuint index, GLuint buffer, GLintptr offset, GLsizeiptr size)) \
	GL46_F(void, GLDISPATCHCOMPUTE, (GLuint num_groups_x, GLuint num_groups_y, GLuint num_groups_z)) \
	GL46_F(void, GLDISPATCHCOMPUTEINDIRECT, (GLintptr indirect)) \
	GL46_F(void, GLMEMORYBARRIER, (GLbitfield barriers)) \
	GL46_F(void, GLTEXTUREBARRIER, (void)) \
	GL46_F(void, GLBINDIMAGETEXTURE, (GLuint unit, GLuint texture, GLint level, GLboolean layered, GLint layer, GLenum access, GLenum format)) \
	GL46_F(void, GLCREATEQUERIES, (GLenum target, GLsizei n, GLuint *ids)) \
	GL46_F(void, GLQUERYCOUNTER, (GLuint id, GLenum target)) \
	GL46_F(void, GLGETQUERYOBJECTUI64V, (GLuint id, GLenum pname, GLuint64 *params)) \
	GL46_F(void, GLDELETEQUERIES, (GLsizei n, const GLuint *ids)) \
	GL46_F(GLsync, GLFENCESYNC, (GLenum condition, GLbitfield flags)) \
	GL46_F(GLenum, GLCLIENTWAITSYNC, (GLsync sync, GLbitfield flags, GLuint64 timeout)) \
	GL46_F(void, GLDELETESYNC, (GLsync sync)) \
	GL46_F(void, GLDRAWARRAYSINDIRECT, (GLenum mode, const void *indirect)) \
	GL46_F(void, GLDRAWELEMENTSINDIRECT, (GLenum mode, GLenum type, const void *indirect)) \
	GL46_F(void, GLMULTIDRAWARRAYSINDIRECT, (GLenum mode, const void *indirect, GLsizei drawcount, GLsizei stride)) \
	GL46_F(void, GLMULTIDRAWELEMENTSINDIRECT, (GLenum mode, GLenum type, const void *indirect, GLsizei drawcount, GLsizei stride)) \
	GL46_F(void, GLENABLEI, (GLenum target, GLuint index)) \
	GL46_F(void, GLDISABLEI, (GLenum target, GLuint index)) \
	GL46_F(void, GLBLENDFUNCI, (GLuint buf, GLenum sfactor, GLenum dfactor)) \
	GL46_F(void, GLBLENDEQUATIONI, (GLuint buf, GLenum mode)) \
	GL46_F(void, GLBLENDFUNCSEPARATEI, (GLuint buf, GLenum srcRGB, GLenum dstRGB, GLenum srcAlpha, GLenum dstAlpha)) \
	GL46_F(void, GLBLENDEQUATIONSEPARATEI, (GLuint buf, GLenum modeRGB, GLenum modeAlpha)) \
	GL46_F(void, GLCOLORMASKI, (GLuint buf, GLboolean r, GLboolean g, GLboolean b, GLboolean a)) \
	GL46_F(void, GLDRAWBUFFERS, (GLsizei n, const GLenum *bufs)) \
	GL46_F(void, GLOBJECTLABEL, (GLenum identifier, GLuint name, GLsizei length, const GLchar *label)) \
	GL46_F(void, GLGETNAMEDBUFFERPARAMETERI64V, (GLuint buffer, GLenum pname, GLint64 *params)) \
	GL46_F(void, GLGETNAMEDBUFFERPARAMETERIV, (GLuint buffer, GLenum pname, GLint *params)) \
	GL46_F(void, GLGETTEXTURELEVELPARAMETERIV, (GLuint texture, GLint level, GLenum pname, GLint *params)) \
	GL46_F(void, GLGETINTERNALFORMATIV, (GLenum target, GLenum internalformat, GLenum pname, GLsizei bufSize, GLint *params)) \
	GL46_F(void, GLGETINTERNALFORMATI64V, (GLenum target, GLenum internalformat, GLenum pname, GLsizei bufSize, GLint64 *params)) \
	GL46_F(const GLubyte *, GLGETSTRING, (GLenum name)) \
	GL46_F(void, GLGETINTEGERV, (GLenum pname, GLint *data)) \
	GL46_F(void, GLGETINTEGER64V, (GLenum pname, GLint64 *data)) \
	GL46_F(void, GLGETFLOATV, (GLenum pname, GLfloat *data)) \
	GL46_F(GLenum, GLGETERROR, (void)) \
	GL46_F(void, GLGETPROGRAMBINARY, (GLuint program, GLsizei bufSize, GLsizei *length, GLenum *binaryFormat, void *binary)) \
	GL46_F(void, GLPROGRAMBINARY, (GLuint program, GLenum binaryFormat, const void *binary, GLsizei length)) \
	GL46_F(void, GLGETPROGRAMPIPELINEIV, (GLuint pipeline, GLenum pname, GLint *params)) \

#define GL46_F(ret, name, args) extern PFNGL##name##PROC name;
GL46_FUNCS
#undef GL46_F

void gl46_load_functions();

#endif // GL46_LOADER_H
