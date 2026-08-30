/**************************************************************************/
/*  rd_queries_caps.cpp                                                    */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "rendering_device_driver_gl46.h"
#include "gl46_loader.h"
#include "core/string/print_string.h"

#include "core/templates/local_vector.h"
#include "servers/rendering/rendering_shader_container.h"

// File-scoped static capability/format singletons returned by reference.
static RenderingDeviceDriver::MultiviewCapabilities s_mv;
static RenderingDeviceDriver::FragmentShadingRateCapabilities s_fsr;
static RenderingDeviceDriver::FragmentDensityMapCapabilities s_fdm;
static RenderingDeviceDriver::Capabilities s_caps;
static bool s_caps_initialized = false;

RenderingDeviceDriver::QueryPoolID RenderingDeviceDriverGL46::timestamp_query_pool_create(uint32_t p_query_count) {
	LocalVector<GLuint> ids;
	ids.resize(p_query_count);
	GLCREATEQUERIES(GL_TIMESTAMP, p_query_count, ids.ptr());

	GLuint first = ids[0];
	query_pools[(uint64_t)first] = first;
	return QueryPoolID((uint64_t)first);
}

void RenderingDeviceDriverGL46::timestamp_query_pool_free(QueryPoolID p_pool_id) {
	HashMap<uint64_t, GLuint>::Iterator it = query_pools.find(p_pool_id.id);
	if (it) {
		GLDELETEQUERIES(1, &it->value);
		query_pools.erase(p_pool_id.id);
	}
}

void RenderingDeviceDriverGL46::timestamp_query_pool_get_results(QueryPoolID p_pool_id, uint32_t p_query_count, uint64_t *r_results) {
	HashMap<uint64_t, GLuint>::Iterator it = query_pools.find(p_pool_id.id);
	if (!it) {
		return;
	}
	GLuint base = it->value;
	for (uint32_t i = 0; i < p_query_count; i++) {
		GLGETQUERYOBJECTUI64V(base + i, GL_QUERY_RESULT, &r_results[i]);
	}
}

uint64_t RenderingDeviceDriverGL46::timestamp_query_result_to_time(uint64_t p_result) {
	// Timestamp queries in OpenGL are reported in nanoseconds. Best-effort:
	// return the raw nanosecond value (callers expecting cycles can convert).
	return p_result;
}

void RenderingDeviceDriverGL46::command_timestamp_query_pool_reset(CommandBufferID p_cmd_buffer, QueryPoolID p_pool_id, uint32_t p_query_count) {
	(void)p_cmd_buffer;
	(void)p_pool_id;
	(void)p_query_count;
	// No-op for OpenGL: timestamp queries do not require an explicit reset.
}

void RenderingDeviceDriverGL46::command_timestamp_write(CommandBufferID p_cmd_buffer, QueryPoolID p_pool_id, uint32_t p_index) {
	(void)p_cmd_buffer;
	HashMap<uint64_t, GLuint>::Iterator it = query_pools.find(p_pool_id.id);
	if (!it) {
		return;
	}
	GLQUERYCOUNTER(it->value + p_index, GL_TIMESTAMP);
}

void RenderingDeviceDriverGL46::command_begin_label(CommandBufferID p_cmd_buffer, const char *p_label_name, const Color &p_color) {
	(void)p_cmd_buffer;
	(void)p_label_name;
	(void)p_color;
	// Best-effort: debug labels would require KHR_debug / glPushDebugGroup,
	// which is not part of the resolved loader set. No-op for now.
}

void RenderingDeviceDriverGL46::command_end_label(CommandBufferID p_cmd_buffer) {
	(void)p_cmd_buffer;
	// No-op (see command_begin_label).
}

void RenderingDeviceDriverGL46::command_insert_breadcrumb(CommandBufferID p_cmd_buffer, uint32_t p_data) {
	(void)p_cmd_buffer;
	(void)p_data;
	// No-op: breadcrumbs are debug-only and not supported by this scaffold.
}

void RenderingDeviceDriverGL46::begin_segment(uint32_t p_frame_index, uint32_t p_frames_drawn) {
	(void)p_frame_index;
	(void)p_frames_drawn;
	// No-op.
}

void RenderingDeviceDriverGL46::end_segment() {
	// No-op.
}

void RenderingDeviceDriverGL46::set_object_name(ObjectType p_type, ID p_driver_id, const String &p_name) {
	GLenum identifier = GL_BUFFER;
	GLuint name = 0;
	bool found = false;
	switch (p_type) {
		case OBJECT_TYPE_BUFFER: {
			identifier = GL_BUFFER;
			HashMap<uint64_t, GLuint>::Iterator it = buffers.find(p_driver_id.id);
			found = it != nullptr;
			if (it) {
				name = it->value;
			}
		} break;
		case OBJECT_TYPE_TEXTURE: {
			identifier = GL_TEXTURE;
			HashMap<uint64_t, GLuint>::Iterator it = textures.find(p_driver_id.id);
			found = it != nullptr;
			if (it) {
				name = it->value;
			}
		} break;
		case OBJECT_TYPE_SAMPLER: {
			identifier = GL_SAMPLER;
			HashMap<uint64_t, GLuint>::Iterator it = samplers.find(p_driver_id.id);
			found = it != nullptr;
			if (it) {
				name = it->value;
			}
		} break;
		case OBJECT_TYPE_SHADER: {
			identifier = GL_PROGRAM;
			HashMap<uint64_t, GLuint>::Iterator it = programs.find(p_driver_id.id);
			found = it != nullptr;
			if (it) {
				name = it->value;
			}
		} break;
		default:
			break;
	}
	if (found) {
		GLOBJECTLABEL(identifier, name, -1, p_name.utf8().get_data());
	}
}

uint64_t RenderingDeviceDriverGL46::get_resource_native_handle(DriverResource p_type, ID p_driver_id) {
	// TODO: map driver resource types to their native GL handles.
	return 0;
}

uint64_t RenderingDeviceDriverGL46::get_total_memory_used() {
	return 0;
}

uint64_t RenderingDeviceDriverGL46::get_lazily_memory_used() {
	return 0;
}

uint64_t RenderingDeviceDriverGL46::limit_get(Limit p_limit) {
	switch (p_limit) {
		case LIMIT_MAX_TEXTURE_SIZE_1D:
		case LIMIT_MAX_TEXTURE_SIZE_2D:
		case LIMIT_MAX_TEXTURE_SIZE_3D:
		case LIMIT_MAX_TEXTURE_SIZE_CUBE:
		case LIMIT_MAX_FRAMEBUFFER_WIDTH:
		case LIMIT_MAX_FRAMEBUFFER_HEIGHT:
		case LIMIT_MAX_VIEWPORT_DIMENSIONS_X:
		case LIMIT_MAX_VIEWPORT_DIMENSIONS_Y:
			return 16384;
		case LIMIT_MAX_TEXTURE_ARRAY_LAYERS:
			return 2048;
		case LIMIT_MAX_VERTEX_INPUT_ATTRIBUTES:
			return 16;
		case LIMIT_MAX_VERTEX_INPUT_BINDINGS:
			return 16;
		case LIMIT_MAX_COMPUTE_WORKGROUP_INVOCATIONS:
			return 1024;
		case LIMIT_MAX_COMPUTE_WORKGROUP_SIZE_X:
		case LIMIT_MAX_COMPUTE_WORKGROUP_SIZE_Y:
		case LIMIT_MAX_COMPUTE_WORKGROUP_SIZE_Z:
			return 1024;
		case LIMIT_MAX_COMPUTE_WORKGROUP_COUNT_X:
		case LIMIT_MAX_COMPUTE_WORKGROUP_COUNT_Y:
		case LIMIT_MAX_COMPUTE_WORKGROUP_COUNT_Z:
			return 65535;
		case LIMIT_MAX_BOUND_UNIFORM_SETS:
			return 16;
		case LIMIT_MAX_FRAMEBUFFER_COLOR_ATTACHMENTS:
			return 8;
		case LIMIT_MAX_PUSH_CONSTANT_SIZE:
			return 128;
		case LIMIT_MAX_UNIFORM_BUFFER_SIZE:
			return 65536;
		default:
			return 0;
	}
}

bool RenderingDeviceDriverGL46::has_feature(Features p_feature) {
	switch (p_feature) {
		case SUPPORTS_HALF_FLOAT:
		case SUPPORTS_POINT_SIZE:
		case SUPPORTS_GPU_MAPPABLE_BUFFER:
		case SUPPORTS_FRAGMENT_SHADER_WITH_ONLY_SIDE_EFFECTS:
			return true;
		case SUPPORTS_MULTIVIEW:
		case SUPPORTS_ATTACHMENT_VRS:
		case SUPPORTS_RAY_QUERY:
		case SUPPORTS_RAYTRACING_PIPELINE:
		case SUPPORTS_HDR_OUTPUT:
		case SUPPORTS_BUFFER_DEVICE_ADDRESS:
		default:
			return false;
	}
}

const RenderingDeviceDriver::MultiviewCapabilities &RenderingDeviceDriverGL46::get_multiview_capabilities() {
	return s_mv;
}

const RenderingDeviceDriver::FragmentShadingRateCapabilities &RenderingDeviceDriverGL46::get_fragment_shading_rate_capabilities() {
	return s_fsr;
}

const RenderingDeviceDriver::FragmentDensityMapCapabilities &RenderingDeviceDriverGL46::get_fragment_density_map_capabilities() {
	return s_fdm;
}

String RenderingDeviceDriverGL46::get_api_name() const {
	return String("OpenGL 4.6");
}

String RenderingDeviceDriverGL46::get_api_version() const {
	return String("4.6");
}

String RenderingDeviceDriverGL46::get_pipeline_cache_uuid() const {
	return String();
}

const RenderingDeviceDriver::Capabilities &RenderingDeviceDriverGL46::get_capabilities() const {
	if (!s_caps_initialized) {
		s_caps.device_family = DEVICE_VULKAN; // GL46 masquerades as Vulkan for RD
		s_caps.version_major = 4;
		s_caps.version_minor = 6;
		s_caps_initialized = true;
	}
	return s_caps;
}
