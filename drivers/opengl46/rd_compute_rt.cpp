#include "rendering_device_driver_gl46.h"
#include "gl46_loader.h"

RenderingDeviceDriver::PipelineID RenderingDeviceDriverGL46::compute_pipeline_create(ShaderID p_shader, VectorView<PipelineSpecializationConstant> p_specialization_constants) {
	(void)p_shader;
	(void)p_specialization_constants;
	return PipelineID((uint64_t)0);
}

void RenderingDeviceDriverGL46::command_bind_compute_pipeline(CommandBufferID p_cmd_buffer, PipelineID p_pipeline) {
	(void)p_cmd_buffer;
	(void)p_pipeline;
}

void RenderingDeviceDriverGL46::command_bind_compute_uniform_sets(CommandBufferID p_cmd_buffer, VectorView<UniformSetID> p_uniform_sets, ShaderID p_shader, uint32_t p_first_set_index, uint32_t p_set_count, uint32_t p_dynamic_offsets) {
	(void)p_cmd_buffer;
	(void)p_uniform_sets;
	(void)p_shader;
	(void)p_first_set_index;
	(void)p_set_count;
	(void)p_dynamic_offsets;
}

void RenderingDeviceDriverGL46::command_compute_dispatch(CommandBufferID p_cmd_buffer, uint32_t p_x_groups, uint32_t p_y_groups, uint32_t p_z_groups) {
	(void)p_cmd_buffer;
	(void)p_x_groups;
	(void)p_y_groups;
	(void)p_z_groups;
}

void RenderingDeviceDriverGL46::command_compute_dispatch_indirect(CommandBufferID p_cmd_buffer, BufferID p_indirect_buffer, uint64_t p_offset) {
	(void)p_cmd_buffer;
	(void)p_indirect_buffer;
	(void)p_offset;
}

// Raytracing stubs (not supported in GL)
RenderingDeviceDriver::AccelerationStructureID RenderingDeviceDriverGL46::blas_create(VectorView<AccelerationStructureGeometry> p_geometries, BitField<AccelerationStructureFlagBits> p_flags) {
	(void)p_geometries;
	(void)p_flags;
	return AccelerationStructureID((uint64_t)0);
}

RenderingDeviceDriver::AccelerationStructureID RenderingDeviceDriverGL46::tlas_create(uint32_t p_max_instance_count, BitField<AccelerationStructureFlagBits> p_flags) {
	(void)p_max_instance_count;
	(void)p_flags;
	return AccelerationStructureID((uint64_t)0);
}

void RenderingDeviceDriverGL46::acceleration_structure_instance_write(uint8_t *r_driver_instance, const AccelerationStructureInstance &p_instance) {
	(void)r_driver_instance;
	(void)p_instance;
}

void RenderingDeviceDriverGL46::acceleration_structure_free(AccelerationStructureID p_acceleration_structure) {
	(void)p_acceleration_structure;
}

uint32_t RenderingDeviceDriverGL46::acceleration_structure_get_scratch_size_bytes(AccelerationStructureID p_acceleration_structure) {
	(void)p_acceleration_structure;
	return 0;
}

RenderingDeviceDriver::RaytracingPipelineID RenderingDeviceDriverGL46::raytracing_pipeline_create(VectorView<PipelineShader> p_shaders, VectorView<uint32_t> p_raygen_shader_indices, VectorView<uint32_t> p_miss_shader_indices, VectorView<HitGroup> p_hit_groups, uint32_t p_max_trace_recursion_depth, ShaderID p_layout_defining_shader) {
	(void)p_shaders;
	(void)p_raygen_shader_indices;
	(void)p_miss_shader_indices;
	(void)p_hit_groups;
	(void)p_max_trace_recursion_depth;
	(void)p_layout_defining_shader;
	return RaytracingPipelineID((uint64_t)0);
}

void RenderingDeviceDriverGL46::raytracing_pipeline_free(RaytracingPipelineID p_pipeline) {
	(void)p_pipeline;
}

bool RenderingDeviceDriverGL46::raytracing_pipeline_get_shader_group_handles(RaytracingPipelineID p_pipeline, uint32_t p_group_index_offset, VectorView<uint32_t> p_group_indices, uint8_t *r_data, uint32_t p_data_stride_bytes) {
	(void)p_pipeline;
	(void)p_group_index_offset;
	(void)p_group_indices;
	(void)r_data;
	(void)p_data_stride_bytes;
	return false;
}

void RenderingDeviceDriverGL46::command_build_blas(CommandBufferID p_cmd_buffer, AccelerationStructureID p_acceleration_structure, BufferID p_scratch_buffer) {
	(void)p_cmd_buffer;
	(void)p_acceleration_structure;
	(void)p_scratch_buffer;
}

void RenderingDeviceDriverGL46::command_build_tlas(CommandBufferID p_cmd_buffer, AccelerationStructureID p_acceleration_structure, BufferID p_scratch_buffer, BufferID p_instance_buffer, uint32_t p_instance_offset, uint32_t p_instance_count) {
	(void)p_cmd_buffer;
	(void)p_acceleration_structure;
	(void)p_scratch_buffer;
	(void)p_instance_buffer;
	(void)p_instance_offset;
	(void)p_instance_count;
}

void RenderingDeviceDriverGL46::command_bind_raytracing_pipeline(CommandBufferID p_cmd_buffer, RaytracingPipelineID p_pipeline) {
	(void)p_cmd_buffer;
	(void)p_pipeline;
}

void RenderingDeviceDriverGL46::command_bind_raytracing_uniform_set(CommandBufferID p_cmd_buffer, UniformSetID p_uniform_set, ShaderID p_shader, uint32_t p_set_index) {
	(void)p_cmd_buffer;
	(void)p_uniform_set;
	(void)p_shader;
	(void)p_set_index;
}

void RenderingDeviceDriverGL46::command_trace_rays(CommandBufferID p_cmd_buffer, const ShaderBindingTable &p_raygen_sbt, const ShaderBindingTable &p_miss_sbt, const ShaderBindingTable &p_hit_sbt, uint32_t p_width, uint32_t p_height, uint32_t p_depth) {
	(void)p_cmd_buffer;
	(void)p_raygen_sbt;
	(void)p_miss_sbt;
	(void)p_hit_sbt;
	(void)p_width;
	(void)p_height;
	(void)p_depth;
}
