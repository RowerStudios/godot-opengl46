#include "rendering_device_driver_gl46.h"
#include "gl46_loader.h"
#include "core/string/print_string.h"
#include "core/os/memory.h"

// File-local ID counters for driver objects owned by this translation unit.
static uint64_t s_cmd_buffer_counter = 1;
static uint64_t s_swap_chain_counter = 1;
static uint64_t s_framebuffer_counter = 1;
RenderingDeviceDriver::CommandBufferID RenderingDeviceDriverGL46::command_buffer_create(CommandPoolID p_cmd_pool) {
	(void)p_cmd_pool; // GL command buffers are not bound to a real pool.

	CommandBufferData *cb = memnew(CommandBufferData);
	uint64_t id = s_cmd_buffer_counter++;
	command_buffers[id] = cb;
	return CommandBufferID{id};
}

bool RenderingDeviceDriverGL46::command_buffer_begin(CommandBufferID p_cmd_buffer) {
	HashMap<uint64_t, CommandBufferData *>::Iterator it = command_buffers.find(p_cmd_buffer.id);
	if (!it) {
		return false;
	}
	it->value->recording = true;
	return true;
}

bool RenderingDeviceDriverGL46::command_buffer_begin_secondary(CommandBufferID p_cmd_buffer, RenderPassID p_render_pass, uint32_t p_subpass, FramebufferID p_framebuffer) {
	(void)p_render_pass;
	(void)p_subpass;
	(void)p_framebuffer;

	// Best-effort: secondary command buffers are tracked as recording the same
	// way as primary ones. GL records immediately, so there is nothing to defer.
	HashMap<uint64_t, CommandBufferData *>::Iterator it = command_buffers.find(p_cmd_buffer.id);
	if (!it) {
		return false;
	}
	it->value->recording = true;
	return true;
}

void RenderingDeviceDriverGL46::command_buffer_end(CommandBufferID p_cmd_buffer) {
	HashMap<uint64_t, CommandBufferData *>::Iterator it = command_buffers.find(p_cmd_buffer.id);
	if (!it) {
		return;
	}
	it->value->recording = false;
}

void RenderingDeviceDriverGL46::command_buffer_execute_secondary(CommandBufferID p_cmd_buffer, VectorView<CommandBufferID> p_secondary_cmd_buffers) {
	// GL executes commands immediately at record time, so secondary buffers
	// have already been applied when they were recorded. Best-effort: mark the
	// primary as recording if it isn't already.
	HashMap<uint64_t, CommandBufferData *>::Iterator it = command_buffers.find(p_cmd_buffer.id);
	if (it && !it->value->recording) {
		it->value->recording = true;
	}
	(void)p_secondary_cmd_buffers;
}
RenderingDeviceDriver::SwapChainID RenderingDeviceDriverGL46::swap_chain_create(RenderingContextDriver::SurfaceID p_surface) {
	SwapChainData *sc = memnew(SwapChainData);
	uint64_t id = s_swap_chain_counter++;
	sc->width = 1;
	sc->height = 1;
	sc->needs_resize = true;
	swap_chains[id] = sc;
	(void)p_surface; // TODO(GL46): associate the surface to obtain window size.
	return SwapChainID{id};
}

Error RenderingDeviceDriverGL46::swap_chain_resize(CommandQueueID p_cmd_queue, SwapChainID p_swap_chain, uint32_t p_desired_framebuffer_count) {
	(void)p_cmd_queue;
	(void)p_desired_framebuffer_count;

	HashMap<uint64_t, SwapChainData *>::Iterator it = swap_chains.find(p_swap_chain.id);
	if (!it) {
		return ERR_CANT_CREATE;
	}

	// TODO(GL46): query the real drawable size from the rendering context driver
	// and resize the underlying buffers accordingly. For now we accept the resize
	// request and clear the needs_resize flag so the surface can be acquired.
	it->value->needs_resize = false;
	return OK;
}
RenderingDeviceDriver::FramebufferID RenderingDeviceDriverGL46::swap_chain_acquire_framebuffer(CommandQueueID p_cmd_queue, SwapChainID p_swap_chain, bool &r_resize_required) {
	(void)p_cmd_queue;

	HashMap<uint64_t, SwapChainData *>::Iterator it = swap_chains.find(p_swap_chain.id);
	if (!it) {
		r_resize_required = false;
		return FramebufferID{};
	}

	SwapChainData *sc = it->value;
	r_resize_required = sc->needs_resize;

	// Lazily create an FBO for the swap chain. A real implementation would bind
	// the windowing-system-provided default framebuffer (0) here.
	if (sc->fbo == 0) {
		GLGENFRAMEBUFFERS(1, &sc->fbo);
	}

	// The swap-chain FBO is owned by SwapChainData and freed in swap_chain_free,
	// so do not register it in the global framebuffers map (avoids double-free).
	uint64_t id = s_framebuffer_counter++;
	return FramebufferID{id};
}
RenderingDeviceDriver::RenderPassID RenderingDeviceDriverGL46::swap_chain_get_render_pass(SwapChainID p_swap_chain) {
	(void)p_swap_chain;
	// No explicit render pass object is required for the default swap chain.
	return RenderPassID{};
}
RenderingDeviceCommons::DataFormat RenderingDeviceDriverGL46::swap_chain_get_format(SwapChainID p_swap_chain) {
	(void)p_swap_chain;
	return RenderingDeviceDriver::DATA_FORMAT_R8G8B8A8_UNORM;
}
RenderingDeviceCommons::ColorSpace RenderingDeviceDriverGL46::swap_chain_get_color_space(SwapChainID p_swap_chain) {
	(void)p_swap_chain;
	return RenderingDeviceDriver::COLOR_SPACE_REC709_NONLINEAR_SRGB;
}

bool RenderingDeviceDriverGL46::swap_chain_get_hdr_output_supported(SwapChainID p_swap_chain) {
	(void)p_swap_chain;
	return false;
}

void RenderingDeviceDriverGL46::swap_chain_free(SwapChainID p_swap_chain) {
	HashMap<uint64_t, SwapChainData *>::Iterator it = swap_chains.find(p_swap_chain.id);
	if (!it) {
		return;
	}
	if (it->value->fbo != 0) {
		GLDELETEFRAMEBUFFERS(1, &it->value->fbo);
	}
	memdelete(it->value);
	swap_chains.remove(it);
}
RenderingDeviceDriver::FramebufferID RenderingDeviceDriverGL46::framebuffer_create(RenderPassID p_render_pass, VectorView<TextureID> p_attachments, uint32_t p_width, uint32_t p_height) {
	(void)p_width;
	(void)p_height;

	GLuint fbo = 0;
	GLGENFRAMEBUFFERS(1, &fbo);
	if (fbo == 0) {
		return FramebufferID{};
	}

	// Legacy FBO entry points (GL 3.x core) are resolved via glad and are safe
	// to call directly; the GL46 DSA framebuffer helpers are not in the loader.
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);

	RenderPassData *rp = nullptr;
	HashMap<uint64_t, RenderPassData *>::Iterator rp_it = render_passes.find(p_render_pass.id);
	if (rp_it) {
		rp = rp_it->value;
	}

	Vector<GLenum> draw_buffers;
	uint32_t color_index = 0;
	for (uint32_t i = 0; i < p_attachments.size(); i++) {
		HashMap<uint64_t, GLuint>::Iterator tex_it = textures.find(p_attachments[i].id);
		if (!tex_it) {
			continue; // Skip attachments we cannot resolve to a GL texture.
		}
		GLuint tex = tex_it->value;
		GLenum attachment = GL_COLOR_ATTACHMENT0 + color_index;

		if (rp && rp->has_depth && i == p_attachments.size() - 1) {
			// Best-effort: treat the final attachment of a depth render pass as depth.
			glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, tex, 0);
		} else {
			glFramebufferTexture2D(GL_FRAMEBUFFER, attachment, GL_TEXTURE_2D, tex, 0);
			draw_buffers.push_back(attachment);
			color_index++;
		}
	}

	if (draw_buffers.size() > 0) {
		GLDRAWBUFFERS(draw_buffers.size(), draw_buffers.ptr());
	}

	GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	if (status != GL_FRAMEBUFFER_COMPLETE) {
		GLDELETEFRAMEBUFFERS(1, &fbo);
		return FramebufferID{};
	}

	uint64_t id = s_framebuffer_counter++;
	framebuffers[id] = fbo;
	return FramebufferID{id};
}

void RenderingDeviceDriverGL46::framebuffer_free(FramebufferID p_framebuffer) {
	HashMap<uint64_t, GLuint>::Iterator it = framebuffers.find(p_framebuffer.id);
	if (!it) {
		return;
	}
	if (it->value != 0) {
		GLDELETEFRAMEBUFFERS(1, &it->value);
	}
	framebuffers.remove(it);
}
