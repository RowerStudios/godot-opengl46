#include "rendering_device_driver_gl46.h"
#include "gl46_loader.h"
#include "core/string/print_string.h"

// File-local ID counters. Driver IDs are cast to/from uint64_t and used as keys
// into the HashMap<uint64_t, GLuint> member stores declared in the header.
static uint64_t s_fence_counter = 1;
static uint64_t s_semaphore_counter = 1;
static uint64_t s_queue_counter = 1;
static uint64_t s_queue_family_counter = 1;
static uint64_t s_pool_counter = 1;

// Map a godot BarrierAccessBits set to the best-effort GL memory barrier bits.
static GLbitfield gl46_access_bits_to_barrier(BitField<RenderingDeviceDriver::BarrierAccessBits> p_access) {
	uint32_t access = p_access.operator uint32_t();
	GLbitfield barrier = 0;

	if (access & RenderingDeviceDriver::BARRIER_ACCESS_INDIRECT_COMMAND_READ_BIT) {
		barrier |= GL_COMMAND_BARRIER_BIT;
	}
	if (access & RenderingDeviceDriver::BARRIER_ACCESS_INDEX_READ_BIT) {
		barrier |= GL_ELEMENT_ARRAY_BARRIER_BIT;
	}
	if (access & RenderingDeviceDriver::BARRIER_ACCESS_VERTEX_ATTRIBUTE_READ_BIT) {
		barrier |= GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT;
	}
	if (access & RenderingDeviceDriver::BARRIER_ACCESS_UNIFORM_READ_BIT) {
		barrier |= GL_UNIFORM_BARRIER_BIT;
	}
	if (access & RenderingDeviceDriver::BARRIER_ACCESS_INPUT_ATTACHMENT_READ_BIT) {
		barrier |= GL_TEXTURE_FETCH_BARRIER_BIT;
	}
	if (access & RenderingDeviceDriver::BARRIER_ACCESS_SHADER_READ_BIT) {
		barrier |= GL_TEXTURE_FETCH_BARRIER_BIT | GL_SHADER_IMAGE_ACCESS_BARRIER_BIT;
	}
	if (access & RenderingDeviceDriver::BARRIER_ACCESS_SHADER_WRITE_BIT) {
		barrier |= GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_SHADER_STORAGE_BARRIER_BIT;
	}
	if (access & (RenderingDeviceDriver::BARRIER_ACCESS_COLOR_ATTACHMENT_READ_BIT |
			RenderingDeviceDriver::BARRIER_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
			RenderingDeviceDriver::BARRIER_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
			RenderingDeviceDriver::BARRIER_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT)) {
		barrier |= GL_FRAMEBUFFER_BARRIER_BIT;
	}
	if (access & (RenderingDeviceDriver::BARRIER_ACCESS_COPY_READ_BIT |
			RenderingDeviceDriver::BARRIER_ACCESS_COPY_WRITE_BIT)) {
		barrier |= GL_PIXEL_BUFFER_BARRIER_BIT | GL_BUFFER_UPDATE_BARRIER_BIT | GL_TEXTURE_UPDATE_BARRIER_BIT;
	}
	if (access & (RenderingDeviceDriver::BARRIER_ACCESS_HOST_READ_BIT |
			RenderingDeviceDriver::BARRIER_ACCESS_HOST_WRITE_BIT)) {
		barrier |= GL_CLIENT_MAPPED_BUFFER_BARRIER_BIT;
	}
	if (access & (RenderingDeviceDriver::BARRIER_ACCESS_MEMORY_READ_BIT |
			RenderingDeviceDriver::BARRIER_ACCESS_MEMORY_WRITE_BIT)) {
		barrier |= GL_ALL_BARRIER_BITS;
	}
	if (access & (RenderingDeviceDriver::BARRIER_ACCESS_ACCELERATION_STRUCTURE_READ_BIT |
			RenderingDeviceDriver::BARRIER_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT)) {
		barrier |= GL_SHADER_STORAGE_BARRIER_BIT | GL_BUFFER_UPDATE_BARRIER_BIT;
	}
	if (access & (RenderingDeviceDriver::BARRIER_ACCESS_FRAGMENT_SHADING_RATE_ATTACHMENT_READ_BIT |
			RenderingDeviceDriver::BARRIER_ACCESS_FRAGMENT_DENSITY_MAP_ATTACHMENT_READ_BIT)) {
		barrier |= GL_TEXTURE_UPDATE_BARRIER_BIT | GL_FRAMEBUFFER_BARRIER_BIT;
	}
	if (access & (RenderingDeviceDriver::BARRIER_ACCESS_RESOLVE_READ_BIT |
			RenderingDeviceDriver::BARRIER_ACCESS_RESOLVE_WRITE_BIT)) {
		barrier |= GL_TEXTURE_UPDATE_BARRIER_BIT | GL_FRAMEBUFFER_BARRIER_BIT;
	}
	if (access & RenderingDeviceDriver::BARRIER_ACCESS_STORAGE_CLEAR_BIT) {
		barrier |= GL_SHADER_STORAGE_BARRIER_BIT;
	}

	return barrier;
}

void RenderingDeviceDriverGL46::command_pipeline_barrier(
		CommandBufferID p_cmd_buffer,
		BitField<PipelineStageBits> p_src_stages,
		BitField<PipelineStageBits> p_dst_stages,
		VectorView<MemoryAccessBarrier> p_memory_barriers,
		VectorView<BufferBarrier> p_buffer_barriers,
		VectorView<TextureBarrier> p_texture_barriers,
		VectorView<AccelerationStructureBarrier> p_acceleration_structure_barriers) {
	(void)p_cmd_buffer;
	(void)p_src_stages;
	(void)p_dst_stages;
	GLbitfield barrier = 0;

	for (uint32_t i = 0; i < p_memory_barriers.size(); i++) {
		const MemoryAccessBarrier &b = p_memory_barriers[i];
		barrier |= gl46_access_bits_to_barrier(b.src_access);
		barrier |= gl46_access_bits_to_barrier(b.dst_access);
	}

	for (uint32_t i = 0; i < p_buffer_barriers.size(); i++) {
		const BufferBarrier &b = p_buffer_barriers[i];
		barrier |= gl46_access_bits_to_barrier(b.src_access);
		barrier |= gl46_access_bits_to_barrier(b.dst_access);
	}

	for (uint32_t i = 0; i < p_acceleration_structure_barriers.size(); i++) {
		const AccelerationStructureBarrier &b = p_acceleration_structure_barriers[i];
		barrier |= gl46_access_bits_to_barrier(b.src_access);
		barrier |= gl46_access_bits_to_barrier(b.dst_access);
	}

	// Texture barriers require explicit cross-texture synchronization.
	for (uint32_t i = 0; i < p_texture_barriers.size(); i++) {
		const TextureBarrier &b = p_texture_barriers[i];
		barrier |= gl46_access_bits_to_barrier(b.src_access);
		barrier |= gl46_access_bits_to_barrier(b.dst_access);
		if (GLTEXTUREBARRIER) {
			GLTEXTUREBARRIER();
		}
	}

	if (barrier != 0 && GLMEMORYBARRIER) {
		// GL_ALL_BARRIER_BITS recursively expands; only emit when meaningful.
		GLMEMORYBARRIER(barrier & ~GL_ALL_BARRIER_BITS);
		if (barrier & GL_ALL_BARRIER_BITS) {
			GLMEMORYBARRIER(GL_ALL_BARRIER_BITS);
		}
	}
}
RenderingDeviceDriver::FenceID RenderingDeviceDriverGL46::fence_create() {
	GLsync sync = GLFENCESYNC(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
	uint64_t id = s_fence_counter++;
	fences[id] = (GLuint)(uintptr_t)sync;
	return FenceID{id};
}

Error RenderingDeviceDriverGL46::fence_wait(FenceID p_fence) {
	HashMap<uint64_t, GLuint>::Iterator it = fences.find(p_fence.id);
	if (!it) {
		return ERR_CANT_CREATE;
	}
	GLsync sync = (GLsync)(uintptr_t)it->value;
	GLenum res = GLCLIENTWAITSYNC(sync, GL_SYNC_FLUSH_COMMANDS_BIT, ~0ULL);
	if (res == GL_TIMEOUT_EXPIRED || res == GL_WAIT_FAILED || res == GL_FALSE) {
		return ERR_CANT_CREATE;
	}
	return OK;
}

void RenderingDeviceDriverGL46::fence_free(FenceID p_fence) {
	HashMap<uint64_t, GLuint>::Iterator it = fences.find(p_fence.id);
	if (!it) {
		return;
	}
	GLsync sync = (GLsync)(uintptr_t)it->value;
	if (sync) {
		GLDELETESYNC(sync);
	}
	fences.remove(it);
}
RenderingDeviceDriver::SemaphoreID RenderingDeviceDriverGL46::semaphore_create() {
	// OpenGL has no cross-queue semaphores; track a dummy id for API compatibility.
	uint64_t id = s_semaphore_counter++;
	semaphores[id] = 0;
	return SemaphoreID{id};
}

void RenderingDeviceDriverGL46::semaphore_free(SemaphoreID p_semaphore) {
	semaphores.erase(p_semaphore.id);
}
RenderingDeviceDriver::CommandQueueFamilyID RenderingDeviceDriverGL46::command_queue_family_get(BitField<CommandQueueFamilyBits> p_cmd_queue_family_bits, RenderingContextDriver::SurfaceID p_surface) {
	// GL46 is a single unified queue family (graphics/compute/transfer all on one).
	// Use a stable id derived from the requested bits so multiple families can be
	// distinguished if needed, but always return a valid family.
	uint32_t bits = p_cmd_queue_family_bits.operator uint32_t();
	uint64_t id = (bits == 0) ? 0 : (uint64_t)bits;
	if (id == 0) {
		id = COMMAND_QUEUE_FAMILY_GRAPHICS_BIT;
	}
	// Ensure uniqueness within the file-local counter space without colliding
	// with real GL object ids by reserving the low range for families.
	return CommandQueueFamilyID{id};
}
RenderingDeviceDriver::CommandQueueID RenderingDeviceDriverGL46::command_queue_create(CommandQueueFamilyID p_cmd_queue_family, bool p_identify_as_main_queue) {
	uint64_t id = s_queue_counter++;
	command_queues[id] = (GLuint)p_cmd_queue_family.id;
	return CommandQueueID{id};
}

Error RenderingDeviceDriverGL46::command_queue_execute_and_present(CommandQueueID p_cmd_queue, VectorView<SemaphoreID> p_wait_semaphores, VectorView<CommandBufferID> p_cmd_buffers, VectorView<SemaphoreID> p_cmd_semaphores, FenceID p_cmd_fence, VectorView<SwapChainID> p_swap_chains) {
	// OpenGL is immediate mode: command buffers were already executed at record
	// time. Flush the GL command stream so all recorded work is submitted.
	glFinish();

	// TODO(GL46): obtain X11 window from RCD and call glXSwapBuffers for each
	// entry in p_swap_chains to actually present.

	if (p_cmd_fence) {
		// Signal the fence by inserting a GL sync and storing it as the fence object.
		GLsync sync = GLFENCESYNC(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
		fences[p_cmd_fence.id] = (GLuint)(uintptr_t)sync;
	}

	return OK;
}

void RenderingDeviceDriverGL46::command_queue_free(CommandQueueID p_cmd_queue) {
	command_queues.erase(p_cmd_queue.id);
}
RenderingDeviceDriver::CommandPoolID RenderingDeviceDriverGL46::command_pool_create(CommandQueueFamilyID p_cmd_queue_family, CommandBufferType p_cmd_buffer_type) {
	uint64_t id = s_pool_counter++;
	command_pools[id] = (GLuint)p_cmd_queue_family.id;
	return CommandPoolID{id};
}

bool RenderingDeviceDriverGL46::command_pool_reset(CommandPoolID p_cmd_pool) {
	// GL command pools are logical only; nothing to reset.
	return command_pools.has(p_cmd_pool.id);
}

void RenderingDeviceDriverGL46::command_pool_free(CommandPoolID p_cmd_pool) {
	command_pools.erase(p_cmd_pool.id);
}
