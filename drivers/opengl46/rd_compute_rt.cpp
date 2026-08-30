#include "rendering_device_driver_gl46.h"
#include "gl46_loader.h"
#include "core/string/print_string.h"

#include <string.h>

// File-local id counters for resources that OpenGL 4.6 cannot actually create
// (ray tracing / acceleration structures). They only need to be unique.
static uint64_t s_pipeline_counter = 1;
static uint64_t s_accel_counter = 1;
static uint64_t s_raytracing_pipeline_counter = 1;

void RenderingDeviceDriverGL46::command_bind_compute_pipeline(CommandBufferID p_cmd_buffer, PipelineID p_pipeline) {
	CommandBufferData *cb = command_buffers.find((uint64_t)p_cmd_buffer.id);
	if (cb == nullptr || *cb == nullptr) {
		return;
	}

	GLuint *program = pipelines.get((uint64_t)p_pipeline.id);
	cb->pipeline = (program != nullptr) ? *program : 0;
}

void RenderingDeviceDriverGL46::command_bind_compute_uniform_sets(CommandBufferID p_cmd_buffer, VectorView<UniformSetID> p_uniform_sets, ShaderID p_shader, uint32_t p_first_set_index, uint32_t p_set_count, uint32_t p_dynamic_offsets) {
	// Best-effort: bind each requested uniform set's buffers to UBO/SSBO binding
	// points based on the set index. Real binding-point assignment would require
	// the shader's reflection data.
	for (uint32_t i = 0; i < p_set_count; i++) {
		if (i >= (uint32_t)p_uniform_sets.size()) {
			break;
		}

		UniformSetID set = p_uniform_sets[i];
		HashMap<uint64_t, UniformSetData*>::Iterator __uit = uniform_sets.find((uint64_t)set.id); UniformSetData *usd = __uit ? __uit->value : nullptr;
		if (usd == nullptr || *usd == nullptr) {
			continue;
		}

		UniformSetData *data = *usd;
		uint32_t binding = p_first_set_index + i;

		for (uint32_t b = 0; b < (uint32_t)data->buffers.size(); b++) {
			GLBINDBUFFERBASE(GL_UNIFORM_BUFFER, binding, data->buffers[b]);
			GLBINDBUFFERBASE(GL_SHADER_STORAGE_BUFFER, binding, data->buffers[b]);
		}
	}
}

void RenderingDeviceDriverGL46::command_compute_dispatch(CommandBufferID p_cmd_buffer, uint32_t p_x_groups, uint32_t p_y_groups, uint32_t p_z_groups) {
	CommandBufferData *cb = command_buffers.find((uint64_t)p_cmd_buffer.id);
	if (cb != nullptr && *cb != nullptr && cb->pipeline != 0) {
		GLUSEPROGRAM(cb->pipeline);
	}

	GLDISPATCHCOMPUTE(p_x_groups, p_y_groups, p_z_groups);
	GLMEMORYBARRIER(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_SHADER_STORAGE_BARRIER_BIT | GL_UNIFORM_BARRIER_BIT);
}

void RenderingDeviceDriverGL46::command_compute_dispatch_indirect(CommandBufferID p_cmd_buffer, BufferID p_indirect_buffer, uint64_t p_offset) {
	CommandBufferData *cb = command_buffers.find((uint64_t)p_cmd_buffer.id);
	if (cb != nullptr && *cb != nullptr && cb->pipeline != 0) {
		GLUSEPROGRAM(cb->pipeline);
	}

	GLuint indirect = 0;
	HashMap<uint64_t, GLuint>::Iterator __it2 = buffers.find((uint64_t)p_indirect_buffer.id); GLuint buf = __it2 ? __it2->value : 0;
	if (buf != nullptr) {
		indirect = *buf;
	}

	GLBINDBUFFER(GL_DISPATCH_INDIRECT_BUFFER, indirect);
	GLDISPATCHCOMPUTEINDIRECT((GLintptr)p_offset);
}
RenderingDeviceDriver::PipelineID RenderingDeviceDriverGL46::compute_pipeline_create(ShaderID p_shader, VectorView<PipelineSpecializationConstant> p_specialization_constants) {
	// Build a compute pipeline that reuses the GL program stored for the shader.
	// Specialization constants are ignored for now (best-effort).
	HashMap<uint64_t, GLuint>::Iterator __it = programs.find((uint64_t)p_shader.id); GLuint program = __it ? __it->value : 0;
	GLuint prog = (program != nullptr) ? *program : 0;

	uint64_t new_id = s_pipeline_counter++;
	pipelines[new_id] = prog;
	return PipelineID(new_id);
}
RenderingDeviceDriver::AccelerationStructureID RenderingDeviceDriverGL46::blas_create(VectorView<AccelerationStructureGeometry> p_geometries, BitField<AccelerationStructureFlagBits> p_flags) {
	// TODO(GL46): ray tracing is not supported by OpenGL 4.6
	uint64_t new_id = s_accel_counter++;
	acceleration_structures[new_id] = 0; // dummy GL object
	return AccelerationStructureID(new_id);
}
RenderingDeviceDriver::AccelerationStructureID RenderingDeviceDriverGL46::tlas_create(uint32_t p_max_instance_count, BitField<AccelerationStructureFlagBits> p_flags) {
	// TODO(GL46): ray tracing is not supported by OpenGL 4.6
	uint64_t new_id = s_accel_counter++;
	acceleration_structures[new_id] = 0; // dummy GL object
	return AccelerationStructureID(new_id);
}

void RenderingDeviceDriverGL46::acceleration_structure_instance_write(uint8_t *r_driver_instance, const AccelerationStructureInstance &p_instance) {
	// TODO(GL46): ray tracing is not supported by OpenGL 4.6
	if (r_driver_instance == nullptr) {
		return;
	}

	// Best-effort: write the instance 3x4 transform matrix so the buffer is at
	// least populated with the transform data the driver supplied.
	const Transform3D &t = p_instance.transform;
	float values[12] = {
		t.basis.rows[0][0], t.basis.rows[0][1], t.basis.rows[0][2], t.origin.x,
		t.basis.rows[1][0], t.basis.rows[1][1], t.basis.rows[1][2], t.origin.y,
		t.basis.rows[2][0], t.basis.rows[2][1], t.basis.rows[2][2], t.origin.z,
	};
	memcpy(r_driver_instance, values, sizeof(values));
}

void RenderingDeviceDriverGL46::acceleration_structure_free(AccelerationStructureID p_acceleration_structure) {
	// TODO(GL46): ray tracing is not supported by OpenGL 4.6
	acceleration_structures.erase((uint64_t)p_acceleration_structure.id);
}

uint32_t RenderingDeviceDriverGL46::acceleration_structure_get_scratch_size_bytes(AccelerationStructureID p_acceleration_structure) {
	// TODO(GL46): ray tracing is not supported by OpenGL 4.6
	return 0;
}
RenderingDeviceDriver::RaytracingPipelineID RenderingDeviceDriverGL46::raytracing_pipeline_create(VectorView<PipelineShader> p_shaders, VectorView<uint32_t> p_raygen_shader_indices, VectorView<uint32_t> p_miss_shader_indices, VectorView<HitGroup> p_hit_groups, uint32_t p_max_trace_recursion_depth, ShaderID p_layout_defining_shader) {
	// TODO(GL46): ray tracing is not supported by OpenGL 4.6
	uint64_t new_id = s_raytracing_pipeline_counter++;
	raytracing_pipelines[new_id] = 0; // dummy GL object
	return RaytracingPipelineID(new_id);
}

void RenderingDeviceDriverGL46::raytracing_pipeline_free(RaytracingPipelineID p_pipeline) {
	// TODO(GL46): ray tracing is not supported by OpenGL 4.6
	raytracing_pipelines.erase((uint64_t)p_pipeline.id);
}

bool RenderingDeviceDriverGL46::raytracing_pipeline_get_shader_group_handles(RaytracingPipelineID p_pipeline, uint32_t p_group_index_offset, VectorView<uint32_t> p_group_indices, uint8_t *r_data, uint32_t p_data_stride_bytes) {
	// TODO(GL46): ray tracing is not supported by OpenGL 4.6
	return false;
}

void RenderingDeviceDriverGL46::command_build_blas(CommandBufferID p_cmd_buffer, AccelerationStructureID p_acceleration_structure, BufferID p_scratch_buffer) {
	// TODO(GL46): ray tracing is not supported by OpenGL 4.6
}

void RenderingDeviceDriverGL46::command_build_tlas(CommandBufferID p_cmd_buffer, AccelerationStructureID p_acceleration_structure, BufferID p_scratch_buffer, BufferID p_instance_buffer, uint32_t p_instance_offset, uint32_t p_instance_count) {
	// TODO(GL46): ray tracing is not supported by OpenGL 4.6
}

void RenderingDeviceDriverGL46::command_bind_raytracing_pipeline(CommandBufferID p_cmd_buffer, RaytracingPipelineID p_pipeline) {
	// TODO(GL46): ray tracing is not supported by OpenGL 4.6
}

void RenderingDeviceDriverGL46::command_bind_raytracing_uniform_set(CommandBufferID p_cmd_buffer, UniformSetID p_uniform_set, ShaderID p_shader, uint32_t p_set_index) {
	// TODO(GL46): ray tracing is not supported by OpenGL 4.6
}

void RenderingDeviceDriverGL46::command_trace_rays(CommandBufferID p_cmd_buffer, const ShaderBindingTable &p_raygen_sbt, const ShaderBindingTable &p_miss_sbt, const ShaderBindingTable &p_hit_sbt, uint32_t p_width, uint32_t p_height, uint32_t p_depth) {
	// TODO(GL46): ray tracing is not supported by OpenGL 4.6
}
