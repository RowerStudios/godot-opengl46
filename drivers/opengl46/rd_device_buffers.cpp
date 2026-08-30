#include "rendering_device_driver_gl46.h"
#include "gl46_loader.h"
#include "core/string/print_string.h"

static uint64_t s_next_buffer_id = 1;

// Texel format recorded per buffer (only meaningful for BUFFER_USAGE_TEXEL_BIT).
static HashMap<uint64_t, RenderingDeviceCommons::DataFormat> s_buffer_texel_format;
// Persistent mapping base pointer per buffer (for buffer_persistent_map_advance).
static HashMap<uint64_t, uint8_t *> s_buffer_persistent_map;

Error RenderingDeviceDriverGL46::initialize(uint32_t p_device_index, uint32_t p_frame_count) {
	gl46_load_functions();
	return OK;
}
RenderingDeviceDriver::BufferID RenderingDeviceDriverGL46::buffer_create(uint64_t p_size, BitField<BufferUsageBits> p_usage, MemoryAllocationType p_allocation_type, uint64_t p_frames_drawn) {
	uint64_t id = s_next_buffer_id++;
	GLuint gluint = 0;
	GLCREATEBUFFERS(1, &gluint);

	GLbitfield flags = 0;
	// Allow the buffer to be re-uploaded later and mapped for read/write.
	flags |= GL_DYNAMIC_STORAGE_BIT | GL_MAP_READ_BIT | GL_MAP_WRITE_BIT;
	if (p_usage.has_flag(BUFFER_USAGE_DYNAMIC_PERSISTENT_BIT)) {
		// Persistent ring-buffer mapping needs these extra bits.
		flags |= GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT;
	}

	GLNAMEDBUFFERSTORAGE(gluint, p_size, nullptr, flags);

	buffers[id] = gluint;
	return BufferID(id);
}

bool RenderingDeviceDriverGL46::buffer_set_texel_format(BufferID p_buffer, DataFormat p_format) {
	uint64_t key = (uint64_t)p_buffer.id;
	s_buffer_texel_format[key] = p_format;
	return true;
}

void RenderingDeviceDriverGL46::buffer_free(BufferID p_buffer) {
	uint64_t key = (uint64_t)p_buffer.id;
	HashMap<uint64_t, GLuint>::Iterator it = buffers.find(key);
	if (!it) {
		return;
	}

	GLuint gluint = it->value;

	// Drop any persistent mapping we may have established.
	HashMap<uint64_t, uint8_t *>::Iterator pm = s_buffer_persistent_map.find(key);
	if (pm) {
		GLUNMAPNAMEDBUFFER(gluint);
		s_buffer_persistent_map.erase(key);
	}

	s_buffer_texel_format.erase(key);
	GLDELETEBUFFERS(1, &gluint);
	buffers.erase(key);
}

uint64_t RenderingDeviceDriverGL46::buffer_get_allocation_size(BufferID p_buffer) {
	uint64_t key = (uint64_t)p_buffer.id;
	HashMap<uint64_t, GLuint>::Iterator it = buffers.find(key);
	if (!it) {
		return 0;
	}

	GLint64 sz = 0;
	GLGETNAMEDBUFFERPARAMETERI64V(it->value, GL_BUFFER_SIZE, &sz);
	return (uint64_t)sz;
}

uint8_t *RenderingDeviceDriverGL46::buffer_map(BufferID p_buffer) {
	uint64_t key = (uint64_t)p_buffer.id;
	HashMap<uint64_t, GLuint>::Iterator it = buffers.find(key);
	if (!it) {
		return nullptr;
	}

	return (uint8_t *)GLMAPNAMEDBUFFER(it->value, GL_READ_WRITE);
}

void RenderingDeviceDriverGL46::buffer_unmap(BufferID p_buffer) {
	uint64_t key = (uint64_t)p_buffer.id;
	HashMap<uint64_t, GLuint>::Iterator it = buffers.find(key);
	if (!it) {
		return;
	}

	GLUNMAPNAMEDBUFFER(it->value);
}

uint8_t *RenderingDeviceDriverGL46::buffer_persistent_map_advance(BufferID p_buffer, uint64_t p_frames_drawn) {
	uint64_t key = (uint64_t)p_buffer.id;
	HashMap<uint64_t, GLuint>::Iterator it = buffers.find(key);
	if (!it) {
		return nullptr;
	}

	HashMap<uint64_t, uint8_t *>::Iterator pm = s_buffer_persistent_map.find(key);
	if (!pm) {
		uint8_t *ptr = (uint8_t *)GLMAPNAMEDBUFFER(it->value, GL_READ_WRITE);
		s_buffer_persistent_map[key] = ptr;
		pm = s_buffer_persistent_map.find(key);
	}

	// Advance through the persistently mapped region by the number of frames
	// requested. The actual ring stride is managed by the caller; we simply
	// expose the base pointer here.
	return pm->value;
}

uint64_t RenderingDeviceDriverGL46::buffer_get_dynamic_offsets(Span<BufferID> p_buffers) {
	// OpenGL has no per-buffer dynamic uniform offsets exposed through the
	// driver the way Vulkan does; the binding offsets are applied directly at
	// bind time. Report 0.
	(void)p_buffers;
	return 0;
}

uint64_t RenderingDeviceDriverGL46::buffer_get_device_address(BufferID p_buffer) {
	// TODO: OpenGL has no buffer device addresses (no GL_EXT_buffer_device_address
	// equivalent in core 4.6). Return 0 for now.
	return 0;
}
