#include "rendering_context_driver_gl46.h"

#ifdef X11_ENABLED

#include <X11/Xlib.h>
#include <GL/glx.h>

#include "rendering_device_driver_gl46.h"
#include "core/string/print_string.h"

// Create an OpenGL 4.6 core-profile context bound to the given X11 window.
static GLXContext gl46_create_context(Display *p_display, ::Window p_window) {
	if (p_display == nullptr) {
		return nullptr;
	}

	int glx_major = 0, glx_minor = 0;
	if (!glXQueryVersion(p_display, &glx_major, &glx_minor) ||
			(glx_major < 1 || (glx_major == 1 && glx_minor < 4))) {
		return nullptr;
	}

	int attribs[] = {
		GLX_X_RENDERABLE, True,
		GLX_DRAWABLE_TYPE, GLX_WINDOW_BIT,
		GLX_RENDER_TYPE, GLX_RGBA_BIT,
		GLX_X_VISUAL_TYPE, GLX_TRUE_COLOR,
		GLX_DOUBLEBUFFER, True,
		GLX_RED_SIZE, 8,
		GLX_GREEN_SIZE, 8,
		GLX_BLUE_SIZE, 8,
		GLX_ALPHA_SIZE, 8,
		GLX_DEPTH_SIZE, 24,
		None
	};

	int fbcount = 0;
	GLXFBConfig *fbc = glXChooseFBConfig(p_display, DefaultScreen(p_display), attribs, &fbcount);
	if (fbcount == 0 || fbc == nullptr) {
		return nullptr;
	}

	GLXFBConfig fbconfig = fbc[0];
	XVisualInfo *vi = glXGetVisualFromFBConfig(p_display, fbconfig);
	if (vi == nullptr) {
		XFree(fbc);
		return nullptr;
	}

	typedef GLXContext (*GLXCreateContextAttribsARBProc)(Display *, GLXFBConfig, GLXContext, Bool, const int *);
	static const int ctx_attribs[] = {
		GLX_CONTEXT_MAJOR_VERSION_ARB, 4,
		GLX_CONTEXT_MINOR_VERSION_ARB, 6,
		GLX_CONTEXT_PROFILE_MASK_ARB, GLX_CONTEXT_CORE_PROFILE_BIT_ARB,
		None
	};

	GLXCreateContextAttribsARBProc glXCreateContextAttribsARB =
			(GLXCreateContextAttribsARBProc)glXGetProcAddressARB((const GLubyte *)"glXCreateContextAttribsARB");

	GLXContext ctx = nullptr;
	if (glXCreateContextAttribsARB != nullptr) {
		ctx = glXCreateContextAttribsARB(p_display, fbconfig, nullptr, True, ctx_attribs);
	}

	XFree(vi);
	XFree(fbc);
	return ctx;
}

RenderingContextDriverGL46X11::RenderingContextDriverGL46X11() {
	device.name = "OpenGL 4.6";
	device.vendor = Device::VENDOR_UNKNOWN;
	device.type = DEVICE_TYPE_DISCRETE_GPU;
}

RenderingContextDriverGL46X11::~RenderingContextDriverGL46X11() {
	if (glx_context != nullptr && x11_display != nullptr) {
		glXMakeCurrent(x11_display, None, nullptr);
		glXDestroyContext(x11_display, glx_context);
	}
}

Error RenderingContextDriverGL46X11::initialize() {
	// The actual GLX context is created per-surface in surface_create(), where
	// the X11 Display* and Window become available. This mirrors how the GL
	// manager receives the display from the display server.
	print_verbose("OpenGL 4.6 context driver initialized (scaffold).");
	return OK;
}

const RenderingContextDriver::Device &RenderingContextDriverGL46X11::device_get(uint32_t p_device_index) const {
	return device;
}

uint32_t RenderingContextDriverGL46X11::device_get_count() const {
	return 1;
}

bool RenderingContextDriverGL46X11::device_supports_present(uint32_t p_device_index, SurfaceID p_surface) const {
	return true;
}

RenderingDeviceDriver *RenderingContextDriverGL46X11::driver_create() {
	if (glx_context == nullptr) {
		// A context is only available once a surface has been created.
		ERR_PRINT("OpenGL 4.6: driver_create() called before a surface was created.");
		return nullptr;
	}
	return memnew(RenderingDeviceDriverGL46);
}

void RenderingContextDriverGL46X11::driver_free(RenderingDeviceDriver *p_driver) {
	if (p_driver != nullptr) {
		memdelete(p_driver);
	}
}

RenderingContextDriver::SurfaceID RenderingContextDriverGL46X11::surface_create(const void *p_platform_data) {
	ERR_FAIL_COND_V(p_platform_data == nullptr, 0);
	const WindowPlatformData *wpd = static_cast<const WindowPlatformData *>(p_platform_data);

	x11_display = static_cast<struct _XDisplay *>(wpd->display);
	::Window window = static_cast<::Window>(wpd->window);

	if (glx_context == nullptr) {
		glx_context = gl46_create_context(x11_display, window);
	}
	ERR_FAIL_COND_V(glx_context == nullptr, 0);

	glXMakeCurrent(x11_display, window, glx_context);

	Surface surface;
	surface.x11_window = window;
	surface.width = 1;
	surface.height = 1;
	SurfaceID id = static_cast<SurfaceID>(surface_counter++);
	surfaces[id] = surface;
	return id;
}

void RenderingContextDriverGL46X11::surface_set_size(SurfaceID p_surface, uint32_t p_width, uint32_t p_height) {
	HashMap<uint64_t, Surface>::Iterator it = surfaces.find(p_surface);
	ERR_FAIL_COND(it == surfaces.end());
	it->value.width = p_width;
	it->value.height = p_height;
}

void RenderingContextDriverGL46X11::surface_set_vsync_mode(SurfaceID p_surface, DisplayServerEnums::VSyncMode p_vsync_mode) {
	HashMap<uint64_t, Surface>::Iterator it = surfaces.find(p_surface);
	ERR_FAIL_COND(it == surfaces.end());
	it->value.vsync_mode = p_vsync_mode;
}

DisplayServerEnums::VSyncMode RenderingContextDriverGL46X11::surface_get_vsync_mode(SurfaceID p_surface) const {
	const HashMap<uint64_t, Surface>::ConstIterator it = surfaces.find(p_surface);
	ERR_FAIL_COND_V(it == surfaces.end(), DisplayServerEnums::VSYNC_ENABLED);
	return it->value.vsync_mode;
}

void RenderingContextDriverGL46X11::surface_set_hdr_output_enabled(SurfaceID p_surface, bool p_enabled) {
	HashMap<uint64_t, Surface>::Iterator it = surfaces.find(p_surface);
	ERR_FAIL_COND(it == surfaces.end());
	it->value.hdr_output_enabled = p_enabled;
}

bool RenderingContextDriverGL46X11::surface_get_hdr_output_enabled(SurfaceID p_surface) const {
	const HashMap<uint64_t, Surface>::ConstIterator it = surfaces.find(p_surface);
	ERR_FAIL_COND_V(it == surfaces.end(), false);
	return it->value.hdr_output_enabled;
}

void RenderingContextDriverGL46X11::surface_set_hdr_output_reference_luminance(SurfaceID p_surface, float p_reference_luminance) {
	HashMap<uint64_t, Surface>::Iterator it = surfaces.find(p_surface);
	ERR_FAIL_COND(it == surfaces.end());
	it->value.hdr_reference_luminance = p_reference_luminance;
}

float RenderingContextDriverGL46X11::surface_get_hdr_output_reference_luminance(SurfaceID p_surface) const {
	const HashMap<uint64_t, Surface>::ConstIterator it = surfaces.find(p_surface);
	ERR_FAIL_COND_V(it == surfaces.end(), 0.0f);
	return it->value.hdr_reference_luminance;
}

void RenderingContextDriverGL46X11::surface_set_hdr_output_max_luminance(SurfaceID p_surface, float p_max_luminance) {
	HashMap<uint64_t, Surface>::Iterator it = surfaces.find(p_surface);
	ERR_FAIL_COND(it == surfaces.end());
	it->value.hdr_max_luminance = p_max_luminance;
}

float RenderingContextDriverGL46X11::surface_get_hdr_output_max_luminance(SurfaceID p_surface) const {
	const HashMap<uint64_t, Surface>::ConstIterator it = surfaces.find(p_surface);
	ERR_FAIL_COND_V(it == surfaces.end(), 0.0f);
	return it->value.hdr_max_luminance;
}

void RenderingContextDriverGL46X11::surface_set_hdr_output_linear_luminance_scale(SurfaceID p_surface, float p_linear_luminance_scale) {
	HashMap<uint64_t, Surface>::Iterator it = surfaces.find(p_surface);
	ERR_FAIL_COND(it == surfaces.end());
	it->value.hdr_linear_luminance_scale = p_linear_luminance_scale;
}

float RenderingContextDriverGL46X11::surface_get_hdr_output_linear_luminance_scale(SurfaceID p_surface) const {
	const HashMap<uint64_t, Surface>::ConstIterator it = surfaces.find(p_surface);
	ERR_FAIL_COND_V(it == surfaces.end(), 0.0f);
	return it->value.hdr_linear_luminance_scale;
}

float RenderingContextDriverGL46X11::surface_get_hdr_output_max_value(SurfaceID p_surface) const {
	return surface_get_hdr_output_max_luminance(p_surface);
}

uint32_t RenderingContextDriverGL46X11::surface_get_width(SurfaceID p_surface) const {
	const HashMap<uint64_t, Surface>::ConstIterator it = surfaces.find(p_surface);
	ERR_FAIL_COND_V(it == surfaces.end(), 0);
	return it->value.width;
}

uint32_t RenderingContextDriverGL46X11::surface_get_height(SurfaceID p_surface) const {
	const HashMap<uint64_t, Surface>::ConstIterator it = surfaces.find(p_surface);
	ERR_FAIL_COND_V(it == surfaces.end(), 0);
	return it->value.height;
}

void RenderingContextDriverGL46X11::surface_set_needs_resize(SurfaceID p_surface, bool p_needs_resize) {
	HashMap<uint64_t, Surface>::Iterator it = surfaces.find(p_surface);
	ERR_FAIL_COND(it == surfaces.end());
	it->value.needs_resize = p_needs_resize;
}

bool RenderingContextDriverGL46X11::surface_get_needs_resize(SurfaceID p_surface) const {
	const HashMap<uint64_t, Surface>::ConstIterator it = surfaces.find(p_surface);
	ERR_FAIL_COND_V(it == surfaces.end(), false);
	return it->value.needs_resize;
}

void RenderingContextDriverGL46X11::surface_destroy(SurfaceID p_surface) {
	surfaces.erase(p_surface);
}

bool RenderingContextDriverGL46X11::is_debug_utils_enabled() const {
	return false;
}

#endif // X11_ENABLED
