#include "gl46_loader.h"

void gl46_load_functions() {
	// No-op: with GL_GLEXT_PROTOTYPES every entry point links directly
	// against libGL. Kept for API compatibility with RenderingDeviceDriverGL46::initialize().
}
