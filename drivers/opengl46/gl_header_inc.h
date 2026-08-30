#ifndef GL_HEADER_INC_H
#define GL_HEADER_INC_H

// Centralized OpenGL desktop headers for the GL46 backend.
#ifdef X11_ENABLED
#include <X11/Xlib.h>
#include <GL/glx.h>
#endif
// Expose all GL extension entry points (glCreateBuffers, glNamedBufferStorage,
// glSpecializeShader, etc.) as directly linkable libGL symbols. The GL46 loader
// still resolves the uppercase (PFNGL*) aliases via glXGetProcAddressARB, but the
// lowercase core/extension calls used throughout the backend rely on this.
#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES
#endif
#include <GL/gl.h>
#include <GL/glext.h>

#endif // GL_HEADER_INC_H
