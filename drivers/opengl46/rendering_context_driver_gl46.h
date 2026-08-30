#ifndef RENDERING_CONTEXT_DRIVER_GL46_H
#define RENDERING_CONTEXT_DRIVER_GL46_H

#include "servers/rendering/rendering_context_driver.h"

// OpenGL 4.6 rendering context driver (X11/GLX).
//
// This is a SCAFFOLD for the "Forward+ (OpenGL 4.6)" rendering option. It
// creates a real OpenGL 4.6 core-profile context via GLX and provides the
// RenderingContextDriver surface management, but the heavy lifting (actual
// command submission, resource creation) lives in the paired
// RenderingDeviceDriverGL46, which is currently stubbed.
//
// TODO(GL46): The main window must be created with a GLX-compatible visual
// (colormap / XVisualInfo). Godot's X11 window is currently created using the
// Vulkan-compatible visual, so window/context visual matching must be wired
// into DisplayServerX11 window creation before this can run.

#ifdef X11_ENABLED

// Forward-declare X11/GLX types without pulling <X11/Xlib.h> / <GL/glx.h> into
// the header (they collide with glad's gl.h when this header is included from
// DisplayServerX11). The driver .cpp includes the real headers.
struct _XDisplay;
struct __GLXcontextRec;

class RenderingContextDriverGL46X11 : public RenderingContextDriver {
public:
	struct WindowPlatformData {
		void *display;
		unsigned long window;
	};

	virtual Error initialize() override;
	virtual const Device &device_get(uint32_t p_device_index) const override;
	virtual uint32_t device_get_count() const override;
	virtual bool device_supports_present(uint32_t p_device_index, SurfaceID p_surface) const override;
	virtual RenderingDeviceDriver *driver_create() override;
	virtual void driver_free(RenderingDeviceDriver *p_driver) override;
	virtual SurfaceID surface_create(const void *p_platform_data) override;
	virtual void surface_set_size(SurfaceID p_surface, uint32_t p_width, uint32_t p_height) override;
	virtual void surface_set_vsync_mode(SurfaceID p_surface, DisplayServerEnums::VSyncMode p_vsync_mode) override;
	virtual DisplayServerEnums::VSyncMode surface_get_vsync_mode(SurfaceID p_surface) const override;
	virtual void surface_set_hdr_output_enabled(SurfaceID p_surface, bool p_enabled) override;
	virtual bool surface_get_hdr_output_enabled(SurfaceID p_surface) const override;
	virtual void surface_set_hdr_output_reference_luminance(SurfaceID p_surface, float p_reference_luminance) override;
	virtual float surface_get_hdr_output_reference_luminance(SurfaceID p_surface) const override;
	virtual void surface_set_hdr_output_max_luminance(SurfaceID p_surface, float p_max_luminance) override;
	virtual float surface_get_hdr_output_max_luminance(SurfaceID p_surface) const override;
	virtual void surface_set_hdr_output_linear_luminance_scale(SurfaceID p_surface, float p_linear_luminance_scale) override;
	virtual float surface_get_hdr_output_linear_luminance_scale(SurfaceID p_surface) const override;
	virtual float surface_get_hdr_output_max_value(SurfaceID p_surface) const override;
	virtual uint32_t surface_get_width(SurfaceID p_surface) const override;
	virtual uint32_t surface_get_height(SurfaceID p_surface) const override;
	virtual void surface_set_needs_resize(SurfaceID p_surface, bool p_needs_resize) override;
	virtual bool surface_get_needs_resize(SurfaceID p_surface) const override;
	virtual void surface_destroy(SurfaceID p_surface) override;
	virtual bool is_debug_utils_enabled() const override;

	RenderingContextDriverGL46X11();
	virtual ~RenderingContextDriverGL46X11();

private:
	struct Surface {
		unsigned long x11_window = 0;
		uint32_t width = 0;
		uint32_t height = 0;
		DisplayServerEnums::VSyncMode vsync_mode = DisplayServerEnums::VSYNC_ENABLED;
		bool hdr_output_enabled = false;
		float hdr_reference_luminance = 0.0f;
		float hdr_max_luminance = 0.0f;
		float hdr_linear_luminance_scale = 0.0f;
		bool needs_resize = false;
	};

	struct _XDisplay *x11_display = nullptr;
	struct __GLXcontextRec *glx_context = nullptr;
	HashMap<uint64_t, Surface> surfaces;
	uint64_t surface_counter = 1;
	Device device;
};

#endif // X11_ENABLED

#endif // RENDERING_CONTEXT_DRIVER_GL46_H
