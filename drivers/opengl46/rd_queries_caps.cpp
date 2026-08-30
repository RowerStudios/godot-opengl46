#include "rendering_device_driver_gl46.h"
#include "gl46_loader.h"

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
		query_pools.remove(it);
	}
}

void RenderingDeviceDriverGL46::timestamp_query_pool_get_results(QueryPoolID p_pool_id, uint32_t p_query_count, uint64_t *r_results) {
	HashMap<uint64_t, GLuint>::Iterator it = query_pools.find(p_pool_id.id);
	if (!it) { return; }
	GLuint base = it->value;
	for (uint32_t i = 0; i < p_query_count; i++) {
		GLGETQUERYOBJECTUI64V(base + i, GL_QUERY_RESULT, &r_results[i]);
	}
}

uint64_t RenderingDeviceDriverGL46::timestamp_query_result_to_time(uint64_t p_result) { return p_result; }

void RenderingDeviceDriverGL46::command_timestamp_query_pool_reset(CommandBufferID p_cmd_buffer, QueryPoolID p_pool_id, uint32_t p_query_count) {
	(void)p_cmd_buffer; (void)p_pool_id; (void)p_query_count;
}
void RenderingDeviceDriverGL46::command_timestamp_write(CommandBufferID p_cmd_buffer, QueryPoolID p_pool_id, uint32_t p_index) {
	(void)p_cmd_buffer; (void)p_pool_id; (void)p_index;
}
void RenderingDeviceDriverGL46::command_begin_label(CommandBufferID p_cmd_buffer, const char *p_label_name, const Color &p_color) {
	(void)p_cmd_buffer; (void)p_label_name; (void)p_color;
}
void RenderingDeviceDriverGL46::command_end_label(CommandBufferID p_cmd_buffer) { (void)p_cmd_buffer; }
void RenderingDeviceDriverGL46::command_insert_breadcrumb(CommandBufferID p_cmd_buffer, uint32_t p_data) { (void)p_cmd_buffer; (void)p_data; }
void RenderingDeviceDriverGL46::begin_segment(uint32_t p_frame_index, uint32_t p_frames_drawn) { (void)p_frame_index; (void)p_frames_drawn; }
void RenderingDeviceDriverGL46::end_segment() {}
void RenderingDeviceDriverGL46::set_object_name(ObjectType p_type, ID p_driver_id, const String &p_name) { (void)p_type; (void)p_driver_id; (void)p_name; }
uint64_t RenderingDeviceDriverGL46::get_resource_native_handle(DriverResource p_type, ID p_driver_id) { (void)p_type; (void)p_driver_id; return 0; }
uint64_t RenderingDeviceDriverGL46::get_total_memory_used() { return 0; }
uint64_t RenderingDeviceDriverGL46::get_lazily_memory_used() { return 0; }
uint64_t RenderingDeviceDriverGL46::limit_get(Limit p_limit) { (void)p_limit; return 0; }
bool RenderingDeviceDriverGL46::has_feature(Features p_feature) { (void)p_feature; return false; }
const RenderingDeviceDriver::MultiviewCapabilities &RenderingDeviceDriverGL46::get_multiview_capabilities() { return s_mv; }
const RenderingDeviceDriver::FragmentShadingRateCapabilities &RenderingDeviceDriverGL46::get_fragment_shading_rate_capabilities() { return s_fsr; }
const RenderingDeviceDriver::FragmentDensityMapCapabilities &RenderingDeviceDriverGL46::get_fragment_density_map_capabilities() { return s_fdm; }
String RenderingDeviceDriverGL46::get_api_name() const { return "OpenGL"; }
String RenderingDeviceDriverGL46::get_api_version() const { return "4.6"; }
String RenderingDeviceDriverGL46::get_pipeline_cache_uuid() const { return "gl46"; }
const RenderingDeviceDriver::Capabilities &RenderingDeviceDriverGL46::get_capabilities() const {
	if (!s_caps_initialized) {
		s_caps.device_family = DEVICE_VULKAN;
		s_caps.version_major = 4;
		s_caps.version_minor = 6;
		s_caps_initialized = true;
	}
	return s_caps;
}
