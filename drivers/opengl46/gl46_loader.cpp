#include "gl46_loader.h"

#ifdef X11_ENABLED
#include <GL/glx.h>
#endif

void gl46_load_functions() {
	// Resolve every declared OpenGL 4.6 / DSA entry point via GLX. Safe to call
	// repeatedly; a missing function stays nullptr and must be checked by callers
	// that require it.
#define GL46_F(ret, name, args) \
	name = (PFNGL##name##PROC)glXGetProcAddressARB((const GLubyte *)#name);
	GL46_FUNCS
#undef GL46_F
}
