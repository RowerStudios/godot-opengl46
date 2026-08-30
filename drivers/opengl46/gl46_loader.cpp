#include "gl46_loader.h"

#ifdef X11_ENABLED
#include <GL/glx.h>
#endif

void gl46_load_functions() {
#ifdef X11_ENABLED
#define GL46_F(ret, var, glname, args) var = (PFN##var##PROC)glXGetProcAddressARB((const GLubyte*)#glname);
GL46_FUNCS
#undef GL46_F
#endif
}
