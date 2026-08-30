#include "rendering_device_driver_gl46.h"
#include "gl46_loader.h"
#include "core/string/print_string.h"
#include "core/os/memory.h"

// Mapping of a render pipeline's GL primitive mode. Populated by
// render_pipeline_create() (implemented elsewhere); until then we default to
// GL_TRIANGLES. Keyed by the pipeline's GLuint (cb->pipeline).
static HashMap<uint64_t, GLenum> s_pipeline_primitive;

static _ALWAYS_INLINE_ GLenum _gl_primitive_for(GLuint p_pipeline) {
	HashMap<uint64_t, GLenum>::Iterator it = s_pipeline_primitive.find((uint64_t)p_pipeline);
	if (it != nullptr) {
		return it->value;
	}
	return GL_TRIANGLES;
}





RenderingDeviceDriver::RenderPassID RenderingDeviceDriverGL46::render_pass_create(VectorView<Attachment> p_attachments, VectorView<Subpass> p_subpasses, VectorView<SubpassDependency> p_subpass_dependencies, uint32_t p_view_count, AttachmentReference p_fragment_density_map_attachment) {
	// Allocate a fresh id from a process-wide counter.
	static uint64_t s_next_render_pass_id = 1;
	uint64_t id = s_next_render_pass_id++;

	RenderPassData *rp = memnew(RenderPassData);

	uint32_t color_index = 0;
	for (uint32_t i = 0; i < p_attachments.size(); i++) {
		const Attachment &att = p_attachments[i];
		if (format_has_depth(att.format)) {
			rp->has_depth = true;
		} else {
			rp->draw_buffers.push_back(GL_COLOR_ATTACHMENT0 + color_index);
			color_index++;
		}
	}

	render_passes[id] = rp;
	return RenderPassID(id);
}

void RenderingDeviceDriverGL46::render_pass_free(RenderPassID p_render_pass) {
	uint64_t key = (uint64_t)p_render_pass.id;
	HashMap<uint64_t, RenderPassData *>::Iterator it = render_passes.find(key);
	if (it == nullptr) {
		return;
	}
	memdelete(it->value);
	render_passes.erase(key);
}

void RenderingDeviceDriverGL46::command_begin_render_pass(CommandBufferID p_cmd_buffer, RenderPassID p_render_pass, FramebufferID p_framebuffer, CommandBufferType p_cmd_buffer_type, const Rect2i &p_rect, VectorView<RenderPassClearValue> p_clear_values) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	uint64_t rp_key = (uint64_t)p_render_pass.id;
	HashMap<uint64_t, RenderPassData *>::Iterator rp_it = render_passes.find(rp_key);
	RenderPassData *rp = (rp_it != nullptr) ? rp_it->value : nullptr;

	HashMap<uint64_t, GLuint>::Iterator __it_fb = framebuffers.find((uint64_t)p_framebuffer.id); GLuint fb = __it_fb ? __it_fb->value : 0;
	GLBINDFRAMEBUFFER(GL_FRAMEBUFFER, fb);

	if (rp != nullptr && fb != 0) {
		if (rp->draw_buffers.size() > 0) {
			GLNAMEDFRAMEBUFFERDRAWBUFFERS(fb, rp->draw_buffers.size(), rp->draw_buffers.ptr());
		}
	}

	// Apply clear values.
	GLbitfield clear_bits = 0;
	for (uint32_t i = 0; i < p_clear_values.size(); i++) {
		const RenderPassClearValue &cv = p_clear_values[i];
		glClearColor(cv.color.r, cv.color.g, cv.color.b, cv.color.a);
		clear_bits |= GL_COLOR_BUFFER_BIT;
	}
	if (rp != nullptr && rp->has_depth) {
		if (p_clear_values.size() > 0) {
			glClearDepth((double)p_clear_values[0].depth);
		} else {
			glClearDepth(1.0);
		}
		clear_bits |= (GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
	}

	if (clear_bits != 0) {
		glClear(clear_bits);
	}

	// Set the viewport to the render area.
	cb->viewport = p_rect;
	glViewport(p_rect.position.x, p_rect.position.y, p_rect.size.x, p_rect.size.y);
	cb->scissor = p_rect;
}

void RenderingDeviceDriverGL46::command_end_render_pass(CommandBufferID p_cmd_buffer) {
	// Immediate-mode GL needs no end-of-pass bookkeeping. For the swapchain we may
	// want to unbind the framebuffer; left as TODO to avoid disturbing the default.
}

void RenderingDeviceDriverGL46::command_next_render_subpass(CommandBufferID p_cmd_buffer, CommandBufferType p_cmd_buffer_type) {
	// Single pass implementation: nothing to do. (Multiview / MRT subpasses TODO.)
}

void RenderingDeviceDriverGL46::command_render_set_viewport(CommandBufferID p_cmd_buffer, VectorView<Rect2i> p_viewports) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr || p_viewports.size() == 0) {
		return;
	}
	const Rect2i &vp = p_viewports[0];
	cb->viewport = vp;
	glViewport(vp.position.x, vp.position.y, vp.size.x, vp.size.y);
}

void RenderingDeviceDriverGL46::command_render_set_scissor(CommandBufferID p_cmd_buffer, VectorView<Rect2i> p_scissors) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr || p_scissors.size() == 0) {
		return;
	}
	const Rect2i &sc = p_scissors[0];
	cb->scissor = sc;
	glScissor(sc.position.x, sc.position.y, sc.size.x, sc.size.y);
}

void RenderingDeviceDriverGL46::command_render_clear_attachments(CommandBufferID p_cmd_buffer, VectorView<AttachmentClear> p_attachment_clears, VectorView<Rect2i> p_rects) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	for (uint32_t i = 0; i < p_attachment_clears.size(); i++) {
		const AttachmentClear &ac = p_attachment_clears[i];

		if (ac.aspect.has_flag(TEXTURE_ASPECT_DEPTH_BIT) || ac.aspect.has_flag(TEXTURE_ASPECT_STENCIL_BIT)) {
			if (ac.aspect.has_flag(TEXTURE_ASPECT_STENCIL_BIT) && ac.aspect.has_flag(TEXTURE_ASPECT_DEPTH_BIT)) {
				GLfloat depth = ac.value.depth;
				GLuint stencil = ac.value.stencil;
				GLCLEARBUFFERFI(GL_DEPTH_STENCIL, 0, depth, stencil);
			} else if (ac.aspect.has_flag(TEXTURE_ASPECT_DEPTH_BIT)) {
				GLfloat depth = ac.value.depth;
				GLCLEARBUFFERFV(GL_DEPTH, 0, &depth);
			} else {
				GLuint stencil = ac.value.stencil;
				GLCLEARBUFFERIV(GL_STENCIL, 0, (const GLint *)&stencil);
			}
		} else {
			const GLfloat c[4] = { ac.value.color.r, ac.value.color.g, ac.value.color.b, ac.value.color.a };
			GLCLEARBUFFERFV(GL_COLOR, ac.color_attachment, c);
		}
	}
}

void RenderingDeviceDriverGL46::command_render_draw(CommandBufferID p_cmd_buffer, uint32_t p_vertex_count, uint32_t p_instance_count, uint32_t p_base_vertex, uint32_t p_first_instance) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	if (cb->pipeline != 0) {
		GLUSEPROGRAM(cb->pipeline);
	}
	if (cb->vao != 0) {
		GLBINDVERTEXARRAY(cb->vao);
	}

	GLenum mode = _gl_primitive_for(cb->pipeline);

	if (p_first_instance != 0) {
		GLDRAWARRAYSINSTANCEDBASEINSTANCE(mode, p_base_vertex, p_vertex_count, p_instance_count, p_first_instance);
	} else {
		GLDRAWARRAYSINSTANCED(mode, p_base_vertex, p_vertex_count, p_instance_count);
	}
}

void RenderingDeviceDriverGL46::command_render_draw_indexed(CommandBufferID p_cmd_buffer, uint32_t p_index_count, uint32_t p_instance_count, uint32_t p_first_index, int32_t p_vertex_offset, uint32_t p_first_instance) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	if (cb->pipeline != 0) {
		GLUSEPROGRAM(cb->pipeline);
	}
	if (cb->vao != 0) {
		GLBINDVERTEXARRAY(cb->vao);
	}

	if (cb->index_buffer != 0) {
		GLBINDBUFFER(GL_ELEMENT_ARRAY_BUFFER, cb->index_buffer);
	}

	GLenum mode = _gl_primitive_for(cb->pipeline);
	GLuint index_size = (cb->index_type == GL_UNSIGNED_SHORT) ? 2 : 4;
	GLintptr index_offset = (GLintptr)(cb->index_offset + (uint64_t)p_first_index * index_size);

	if (p_vertex_offset != 0 || p_first_instance != 0) {
		GLDRAWELEMENTSINSTANCEDBASEVERTEXBASEINSTANCE(mode, p_index_count, cb->index_type, (const void *)index_offset, p_instance_count, p_vertex_offset, p_first_instance);
	} else {
		GLDRAWELEMENTSINSTANCED(mode, p_index_count, cb->index_type, (const void *)index_offset, p_instance_count);
	}
}

void RenderingDeviceDriverGL46::command_render_draw_indexed_indirect(CommandBufferID p_cmd_buffer, BufferID p_indirect_buffer, uint64_t p_offset, uint32_t p_draw_count, uint32_t p_stride) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	if (cb->pipeline != 0) {
		GLUSEPROGRAM(cb->pipeline);
	}
	if (cb->vao != 0) {
		GLBINDVERTEXARRAY(cb->vao);
	}

	HashMap<uint64_t, GLuint>::Iterator __it_buf = buffers.find((uint64_t)p_indirect_buffer.id); GLuint buf = __it_buf ? __it_buf->value : 0;
	GLBINDBUFFER(GL_DRAW_INDIRECT_BUFFER, buf);

	GLenum mode = _gl_primitive_for(cb->pipeline);
	GLDRAWELEMENTSINDIRECT(mode, cb->index_type, (const void *)(size_t)p_offset);
}

void RenderingDeviceDriverGL46::command_render_draw_indexed_indirect_count(CommandBufferID p_cmd_buffer, BufferID p_indirect_buffer, uint64_t p_offset, BufferID p_count_buffer, uint64_t p_count_buffer_offset, uint32_t p_max_draw_count, uint32_t p_stride) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	if (cb->pipeline != 0) {
		GLUSEPROGRAM(cb->pipeline);
	}
	if (cb->vao != 0) {
		GLBINDVERTEXARRAY(cb->vao);
	}

	HashMap<uint64_t, GLuint>::Iterator __it_ibuf = buffers.find((uint64_t)p_indirect_buffer.id); GLuint ibuf = __it_ibuf ? __it_ibuf->value : 0;
	HashMap<uint64_t, GLuint>::Iterator __it_cbuf = buffers.find((uint64_t)p_count_buffer.id); GLuint cbuf = __it_cbuf ? __it_cbuf->value : 0;

	GLenum mode = _gl_primitive_for(cb->pipeline);

	GLBINDBUFFER(GL_PARAMETER_BUFFER, cbuf);
	GLBINDBUFFER(GL_DRAW_INDIRECT_BUFFER, ibuf);
	GLDRAWELEMENTSINDIRECTCOUNT(mode, cb->index_type, (const void *)(size_t)p_offset, (const void *)(size_t)p_count_buffer_offset, p_max_draw_count, p_stride);
}

void RenderingDeviceDriverGL46::command_render_draw_indirect(CommandBufferID p_cmd_buffer, BufferID p_indirect_buffer, uint64_t p_offset, uint32_t p_draw_count, uint32_t p_stride) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	if (cb->pipeline != 0) {
		GLUSEPROGRAM(cb->pipeline);
	}
	if (cb->vao != 0) {
		GLBINDVERTEXARRAY(cb->vao);
	}

	HashMap<uint64_t, GLuint>::Iterator __it_buf = buffers.find((uint64_t)p_indirect_buffer.id); GLuint buf = __it_buf ? __it_buf->value : 0;
	GLBINDBUFFER(GL_DRAW_INDIRECT_BUFFER, buf);

	GLenum mode = _gl_primitive_for(cb->pipeline);

	if (p_draw_count > 1) {
		GLMULTIDRAWARRAYSINDIRECT(mode, (const void *)(size_t)p_offset, p_draw_count, p_stride);
	} else {
		GLDRAWARRAYSINDIRECT(mode, (const void *)(size_t)p_offset);
	}
}

void RenderingDeviceDriverGL46::command_render_draw_indirect_count(CommandBufferID p_cmd_buffer, BufferID p_indirect_buffer, uint64_t p_offset, BufferID p_count_buffer, uint64_t p_count_buffer_offset, uint32_t p_max_draw_count, uint32_t p_stride) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	if (cb->pipeline != 0) {
		GLUSEPROGRAM(cb->pipeline);
	}
	if (cb->vao != 0) {
		GLBINDVERTEXARRAY(cb->vao);
	}

	HashMap<uint64_t, GLuint>::Iterator __it_ibuf = buffers.find((uint64_t)p_indirect_buffer.id); GLuint ibuf = __it_ibuf ? __it_ibuf->value : 0;
	HashMap<uint64_t, GLuint>::Iterator __it_cbuf = buffers.find((uint64_t)p_count_buffer.id); GLuint cbuf = __it_cbuf ? __it_cbuf->value : 0;

	GLenum mode = _gl_primitive_for(cb->pipeline);

	GLBINDBUFFER(GL_PARAMETER_BUFFER, cbuf);
	GLBINDBUFFER(GL_DRAW_INDIRECT_BUFFER, ibuf);
	GLDRAWARRAYSINDIRECTCOUNT(mode, (const void *)(size_t)p_offset, (const void *)(size_t)p_count_buffer_offset, p_max_draw_count, p_stride);
}

void RenderingDeviceDriverGL46::command_render_bind_vertex_buffers(CommandBufferID p_cmd_buffer, uint32_t p_binding_count, const BufferID *p_buffers, const uint64_t *p_offsets, uint64_t p_dynamic_offsets) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	// Ensure a VAO exists for this command buffer (created lazily; normally done
	// in command_buffer_begin).
	if (cb->vao == 0) {
		GLCREATEVERTEXARRAYS(1, &cb->vao);
	}
	GLBINDVERTEXARRAY(cb->vao);

	for (uint32_t i = 0; i < p_binding_count; i++) {
		HashMap<uint64_t, GLuint>::Iterator __it_buf = buffers.find((uint64_t)p_buffers[i].id); GLuint buf = __it_buf ? __it_buf->value : 0;
		cb->vertex_bindings[i] = buf;
		// Stride is provided by the vertex format (bound separately); default 0.
		GLBINDVERTEXBUFFER(i, buf, p_offsets[i], 0);
	}
}

void RenderingDeviceDriverGL46::command_render_bind_index_buffer(CommandBufferID p_cmd_buffer, BufferID p_buffer, IndexBufferFormat p_format, uint64_t p_offset) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	{ HashMap<uint64_t, GLuint>::Iterator __it_b = buffers.find((uint64_t)p_buffer.id); cb->index_buffer = __it_b ? __it_b->value : 0; }
	cb->index_offset = p_offset;
	cb->index_type = (p_format == INDEX_BUFFER_FORMAT_UINT16) ? GL_UNSIGNED_SHORT : GL_UNSIGNED_INT;
}

void RenderingDeviceDriverGL46::command_render_set_blend_constants(CommandBufferID p_cmd_buffer, const Color &p_constants) {
	glBlendColor(p_constants.r, p_constants.g, p_constants.b, p_constants.a);
}

void RenderingDeviceDriverGL46::command_render_set_line_width(CommandBufferID p_cmd_buffer, float p_width) {
	glLineWidth(p_width);
}

void RenderingDeviceDriverGL46::command_clear_buffer(CommandBufferID p_cmd_buffer, BufferID p_buffer, uint64_t p_offset, uint64_t p_size) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	HashMap<uint64_t, GLuint>::Iterator __it_buf = buffers.find((uint64_t)p_buffer.id); GLuint buf = __it_buf ? __it_buf->value : 0;
	if (buf == 0) {
		return;
	}

	GLubyte zero = 0;
	// Best-effort clear to zero. Internal format chosen for a byte-clear.
	GLCLEARNAMEDBUFFERSUBDATA(buf, GL_R8, (GLintptr)p_offset, (GLsizeiptr)p_size, GL_RED, GL_UNSIGNED_BYTE, &zero);
}

void RenderingDeviceDriverGL46::command_copy_buffer(CommandBufferID p_cmd_buffer, BufferID p_src_buffer, BufferID p_dst_buffer, VectorView<BufferCopyRegion> p_regions) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	HashMap<uint64_t, GLuint>::Iterator __it_src2 = buffers.find((uint64_t)p_src_buffer.id); GLuint src = __it_src2 ? __it_src2->value : 0;
	HashMap<uint64_t, GLuint>::Iterator __it_dst2 = buffers.find((uint64_t)p_dst_buffer.id); GLuint dst = __it_dst2 ? __it_dst2->value : 0;

	for (uint32_t i = 0; i < p_regions.size(); i++) {
		const BufferCopyRegion &r = p_regions[i];
		GLCOPYNAMEDBUFFERSUBDATA(src, dst, (GLintptr)r.src_offset, (GLintptr)r.dst_offset, (GLsizeiptr)r.size);
	}
}

void RenderingDeviceDriverGL46::command_copy_texture(CommandBufferID p_cmd_buffer, TextureID p_src_texture, TextureLayout p_src_texture_layout, TextureID p_dst_texture, TextureLayout p_dst_texture_layout, VectorView<TextureCopyRegion> p_regions) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	HashMap<uint64_t, GLuint>::Iterator __it_src = textures.find((uint64_t)p_src_texture.id); GLuint src = __it_src ? __it_src->value : 0;
	HashMap<uint64_t, GLuint>::Iterator __it_dst = textures.find((uint64_t)p_dst_texture.id); GLuint dst = __it_dst ? __it_dst->value : 0;

	// Best-effort: assume 2D textures (GL_TEXTURE_2D). Layered/cube targets TODO.
	for (uint32_t i = 0; i < p_regions.size(); i++) {
		const TextureCopyRegion &r = p_regions[i];
		GLCOPYIMAGESUBDATA(
				src, GL_TEXTURE_2D, r.src_subresources.mipmap, r.src_offset.x, r.src_offset.y, r.src_subresources.base_layer,
				dst, GL_TEXTURE_2D, r.dst_subresources.mipmap, r.dst_offset.x, r.dst_offset.y, r.dst_subresources.base_layer,
				r.size.x, r.size.y, r.size.z > 0 ? r.size.z : 1);
	}
}

void RenderingDeviceDriverGL46::command_resolve_texture(CommandBufferID p_cmd_buffer, TextureID p_src_texture, TextureLayout p_src_texture_layout, uint32_t p_src_layer, uint32_t p_src_mipmap, TextureID p_dst_texture, TextureLayout p_dst_texture_layout, uint32_t p_dst_layer, uint32_t p_dst_mipmap) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	HashMap<uint64_t, GLuint>::Iterator __it_src = textures.find((uint64_t)p_src_texture.id); GLuint src = __it_src ? __it_src->value : 0;
	HashMap<uint64_t, GLuint>::Iterator __it_dst = textures.find((uint64_t)p_dst_texture.id); GLuint dst = __it_dst ? __it_dst->value : 0;

	// Best-effort resolve via blit through temporary FBOs (dimensions unknown here;
	// caller is expected to have sized things consistently). Layer selection TODO.
	GLuint src_fbo = 0, dst_fbo = 0;
	GLCREATEFRAMEBUFFERS(1, &src_fbo);
	GLNAMEDFRAMEBUFFERTEXTURE(src_fbo, GL_COLOR_ATTACHMENT0, src, p_src_mipmap);
	GLCREATEFRAMEBUFFERS(1, &dst_fbo);
	GLNAMEDFRAMEBUFFERTEXTURE(dst_fbo, GL_COLOR_ATTACHMENT0, dst, p_dst_mipmap);

	GLBLITNAMEDFRAMEBUFFER(src_fbo, dst_fbo, 0, 0, 0, 0, 0, 0, 0, 0, GL_COLOR_BUFFER_BIT, GL_NEAREST);

	GLDELETEFRAMEBUFFERS(1, &src_fbo);
	GLDELETEFRAMEBUFFERS(1, &dst_fbo);
}

void RenderingDeviceDriverGL46::command_clear_color_texture(CommandBufferID p_cmd_buffer, TextureID p_texture, TextureLayout p_texture_layout, const Color &p_color, const TextureSubresourceRange &p_subresources) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	HashMap<uint64_t, GLuint>::Iterator __it_tex = textures.find((uint64_t)p_texture.id); GLuint tex = __it_tex ? __it_tex->value : 0;
	if (tex == 0) {
		return;
	}

	const GLfloat c[4] = { p_color.r, p_color.g, p_color.b, p_color.a };
	GLCLEARTEXIMAGE(tex, p_subresources.base_mipmap, GL_RGBA, GL_FLOAT, c);
}

void RenderingDeviceDriverGL46::command_clear_depth_stencil_texture(CommandBufferID p_cmd_buffer, TextureID p_texture, TextureLayout p_texture_layout, float p_depth, uint8_t p_stencil, const TextureSubresourceRange &p_subresources) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	HashMap<uint64_t, GLuint>::Iterator __it_tex = textures.find((uint64_t)p_texture.id); GLuint tex = __it_tex ? __it_tex->value : 0;
	if (tex == 0) {
		return;
	}

	struct {
		GLfloat depth;
		GLuint stencil;
	} ds;
	ds.depth = p_depth;
	ds.stencil = p_stencil;
	GLCLEARTEXIMAGE(tex, p_subresources.base_mipmap, GL_DEPTH_STENCIL, GL_FLOAT_32_UNSIGNED_INT_24_8_REV, &ds);
}

void RenderingDeviceDriverGL46::command_copy_buffer_to_texture(CommandBufferID p_cmd_buffer, BufferID p_src_buffer, TextureID p_dst_texture, TextureLayout p_dst_texture_layout, VectorView<BufferTextureCopyRegion> p_regions) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	HashMap<uint64_t, GLuint>::Iterator __it_src2 = buffers.find((uint64_t)p_src_buffer.id); GLuint src = __it_src2 ? __it_src2->value : 0;
	HashMap<uint64_t, GLuint>::Iterator __it_dst = textures.find((uint64_t)p_dst_texture.id); GLuint dst = __it_dst ? __it_dst->value : 0;
	if (src == 0 || dst == 0) {
		return;
	}

	for (uint32_t i = 0; i < p_regions.size(); i++) {
		const BufferTextureCopyRegion &r = p_regions[i];
		// Best-effort format/type; real driver derives these from the texture format.
		if (r.row_pitch > 0) {
			glPixelStorei(GL_UNPACK_ROW_LENGTH, r.row_pitch);
		}
		GLBINDBUFFER(GL_PIXEL_UNPACK_BUFFER, src);
		GLTEXTURESUBIMAGE3D(
				dst,
				r.texture_subresource.mipmap,
				r.texture_offset.x, r.texture_offset.y, r.texture_offset.z,
				r.texture_region_size.x, r.texture_region_size.y, r.texture_region_size.z > 0 ? r.texture_region_size.z : 1,
				GL_RGBA, GL_UNSIGNED_BYTE,
				(const void *)(size_t)r.buffer_offset);
		GLBINDBUFFER(GL_PIXEL_UNPACK_BUFFER, 0);
		if (r.row_pitch > 0) {
			glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
		}
	}
}

void RenderingDeviceDriverGL46::command_copy_texture_to_buffer(CommandBufferID p_cmd_buffer, TextureID p_src_texture, TextureLayout p_src_texture_layout, BufferID p_dst_buffer, VectorView<BufferTextureCopyRegion> p_regions) {
	HashMap<uint64_t, CommandBufferData*>::Iterator __it_cb = command_buffers.find((uint64_t)p_cmd_buffer.id); CommandBufferData *cb = __it_cb ? __it_cb->value : nullptr;
	if (cb == nullptr) {
		return;
	}

	HashMap<uint64_t, GLuint>::Iterator __it_src = textures.find((uint64_t)p_src_texture.id); GLuint src = __it_src ? __it_src->value : 0;
	HashMap<uint64_t, GLuint>::Iterator __it_dst2 = buffers.find((uint64_t)p_dst_buffer.id); GLuint dst = __it_dst2 ? __it_dst2->value : 0;
	if (src == 0 || dst == 0) {
		return;
	}

	for (uint32_t i = 0; i < p_regions.size(); i++) {
		const BufferTextureCopyRegion &r = p_regions[i];
		GLBINDBUFFER(GL_PIXEL_PACK_BUFFER, dst);
		GLGETTEXTUREIMAGE(
				src,
				r.texture_subresource.mipmap,
				GL_RGBA, GL_UNSIGNED_BYTE,
				r.texture_region_size.x * r.texture_region_size.y * (r.texture_region_size.z > 0 ? r.texture_region_size.z : 1) * 4,
				(void *)(size_t)r.buffer_offset);
		GLBINDBUFFER(GL_PIXEL_PACK_BUFFER, 0);
	}
}
