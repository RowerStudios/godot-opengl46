#include "rendering_device_driver_gl46.h"
#include "gl46_loader.h"
#include "servers/rendering/rendering_shader_container.h"
#include "core/string/print_string.h"
#include "core/os/memory.h"

// SPIRV-Cross translates Godot's Vulkan-flavored SPIR-V into desktop GLSL 4.5.
// OpenGL SPIR-V (ARB_gl_spirv) is NOT compatible with Vulkan SPIR-V (push
// constants, descriptor sets > 0, VertexIndex/InstanceIndex all differ), so a
// source-level translation is required.
#include <spirv.hpp>
#include <spirv_parser.hpp>
#include <spirv_glsl.hpp>
#include <exception>

// -----------------------------------------------------------------------------
// OpenGL 4.6 Shader Container format
//
// Godot hands us shaders as SPIR-V inside a RenderingShaderContainer. Desktop
// OpenGL 4.6 supports consuming SPIR-V directly via ARB_gl_spirv (core in 4.6),
// so we store the SPIR-V and compile it with glShaderBinary + glSpecializeShader.
// -----------------------------------------------------------------------------

class GL46ShaderContainer : public RenderingShaderContainer {
protected:
	virtual uint32_t _format() const override { return 0x474C3436; } // "GL46"
	virtual uint32_t _format_version() const override { return 1; }
	virtual bool _set_code_from_spirv(const ReflectShader &p_shader) override {
		// The base class already populated the public `shaders` vector with the
		// (de)compressed SPIR-V; nothing driver-specific to do here.
		(void)p_shader;
		return true;
	}
};

class GL46ShaderContainerFormat : public RenderingShaderContainerFormat {
public:
	virtual Ref<RenderingShaderContainer> create_container() const override {
		return Ref<RenderingShaderContainer>(memnew(GL46ShaderContainer));
	}
	virtual ShaderLanguageVersion get_shader_language_version() const override {
		return SHADER_LANGUAGE_OPENGL_VERSION_4_5_0;
	}
	virtual ShaderSpirvVersion get_shader_spirv_version() const override {
		return SHADER_SPIRV_VERSION_1_0;
	}
};

static GL46ShaderContainerFormat s_gl46_scf;

const RenderingShaderContainerFormat &RenderingDeviceDriverGL46::get_shader_container_format() const {
	return s_gl46_scf;
}

// -----------------------------------------------------------------------------
// Shader / pipeline state helpers
// -----------------------------------------------------------------------------

static GLenum gl46_stage_enum(RenderingDeviceCommons::ShaderStage p_stage) {
	switch (p_stage) {
		case RenderingDeviceCommons::SHADER_STAGE_VERTEX:
			return GL_VERTEX_SHADER;
		case RenderingDeviceCommons::SHADER_STAGE_FRAGMENT:
			return GL_FRAGMENT_SHADER;
		case RenderingDeviceCommons::SHADER_STAGE_TESSELATION_CONTROL:
			return GL_TESS_CONTROL_SHADER;
		case RenderingDeviceCommons::SHADER_STAGE_TESSELATION_EVALUATION:
			return GL_TESS_EVALUATION_SHADER;
		case RenderingDeviceCommons::SHADER_STAGE_COMPUTE:
			return GL_COMPUTE_SHADER;
		default:
			return GL_VERTEX_SHADER;
	}
}

// Translate one stage of Vulkan SPIR-V into a compiled GL shader object.
// Returns 0 on failure (errors are printed). The caller attaches the object to
// the program and flags it for deletion.
static GLuint gl46_compile_spirv_stage(const Vector<uint8_t> &p_spirv, RenderingDeviceCommons::ShaderStage p_stage) {
	if (p_spirv.size() == 0 || (p_spirv.size() % 4) != 0) {
		return 0;
	}
	const uint32_t *words = reinterpret_cast<const uint32_t *>(p_spirv.ptr());
	uint32_t word_count = p_spirv.size() / 4;

	spirv_cross::Parser parser(words, word_count);
	try {
		parser.parse();
	} catch (const std::exception &p_err) {
		print_error(vformat("GL46: SPIRV-Cross failed to parse shader stage %d: %s", (int)p_stage, p_err.what()));
		return 0;
	}
	spirv_cross::CompilerGLSL compiler(std::move(parser.get_parsed_ir()))
	} catch (const std::exception &p_err) {
		print_error(vformat("GL46: SPIRV-Cross failed to parse shader stage %d: %s", (int)p_stage, p_err.what()));
		return 0;
	}

	// Desktop GLSL 4.5, GL semantics (push constants -> UBO, descriptor sets
	// flattened into bindings, VertexIndex/InstanceIndex handled).
	// Defaults are version=450, es=false, vulkan_semantics=false, so no need
	// to set protected options directly.

	// GL has no separate texture+sampler resources; fold them into combined.
	compiler.build_combined_image_samplers();

	String source;
	try {
		std::string src_str = compiler.compile();
		source = String(src_str.c_str());
	} catch (const std::exception &p_err) {
		print_error(vformat("GL46: SPIRV-Cross failed to translate shader stage %d: %s", (int)p_stage, p_err.what()));
		return 0;
	}
	if (source.is_empty()) {
		return 0;
	}

	GLuint sh = GLCREATESHADER(gl46_stage_enum(p_stage));
	if (sh == 0) {
		return 0;
	}
	CharString cs = source.utf8();
	const char *src = cs.get_data();
	GLSHADERSOURCE(sh, 1, &src, nullptr);
	GLCOMPILESHADER(sh);

	GLint compiled = GL_FALSE;
	GLGETSHADERIV(sh, GL_COMPILE_STATUS, &compiled);
	if (compiled != GL_TRUE) {
		GLint len = 0;
		GLGETSHADERIV(sh, GL_INFO_LOG_LENGTH, &len);
		if (len > 0) {
			Vector<char> log;
			log.resize(len + 1);
			GLGETSHADERINFOLOG(sh, len, nullptr, log.ptrw());
			print_error(vformat("GL46: shader stage %d failed to compile:\n%s", (int)p_stage, String(log.ptr())));
		}
		GLDELETESHADER(sh);
		return 0;
	}
	return sh;
}

struct PipelineStateGL46 {
	GLenum polygon_mode = GL_FILL;
	GLenum cull_face = GL_BACK;
	bool cull_enabled = true;
	GLenum front_face = GL_CCW;
	bool depth_test = true;
	bool depth_write = true;
	GLenum depth_func = GL_LESS;
	bool blend_enabled = false;
};

static HashMap<uint64_t, PipelineStateGL46> s_pipeline_states;

// In-memory pipeline cache (GL has no standardized binary cache API).
static Vector<uint8_t> s_pipeline_cache;

// -----------------------------------------------------------------------------
// Shaders
// -----------------------------------------------------------------------------

RenderingDeviceDriver::ShaderID RenderingDeviceDriverGL46::shader_create_from_container(const Ref<RenderingShaderContainer> &p_shader_container, const Vector<ImmutableSampler> &p_immutable_samplers) {
	(void)p_immutable_samplers;

	if (p_shader_container.is_null()) {
		return ShaderID((uint64_t)0);
	}

	GLuint program = GLCREATEPROGRAM();
	if (program == 0) {
		return ShaderID((uint64_t)0);
	}

	bool ok = true;
	for (const RenderingShaderContainer::Shader &shader : p_shader_container->shaders) {
		uint32_t dec_size = shader.code_decompressed_size;
		if (dec_size == 0) {
			continue;
		}
		Vector<uint8_t> dec;
		dec.resize(dec_size);
		if (!p_shader_container->decompress_code(shader.code_compressed_bytes.ptr(), shader.code_compressed_bytes.size(), shader.code_compression_flags, dec.ptrw(), dec_size)) {
			ok = false;
			break;
		}

		GLuint sh = gl46_compile_spirv_stage(dec, shader.shader_stage);
		if (sh == 0) {
			ok = false;
			break;
		}

		GLATTACHSHADER(program, sh);
		GLDELETESHADER(sh); // Flag for deletion once linked.
	}

	if (ok) {
		GLLINKPROGRAM(program);
		GLint linked = GL_FALSE;
		GLGETPROGRAMIV(program, GL_LINK_STATUS, &linked);
		if (linked != GL_TRUE) {
			GLint len = 0;
			GLGETPROGRAMIV(program, GL_INFO_LOG_LENGTH, &len);
			if (len > 0) {
				Vector<char> log;
				log.resize(len + 1);
				GLGETPROGRAMINFOLOG(program, len, nullptr, log.ptrw());
				print_error(vformat("GL46: program link failed: %s", String(log.ptr())));
			}
			ok = false;
		}
	}

	if (!ok) {
		GLDELETEPROGRAM(program);
		return ShaderID((uint64_t)0);
	}

	uint64_t id = (uint64_t)program;
	programs[id] = program;
	return ShaderID(id);
}

void RenderingDeviceDriverGL46::shader_free(ShaderID p_shader) {
	uint64_t key = (uint64_t)p_shader.id;
	HashMap<uint64_t, GLuint>::Iterator it = programs.find(key);
	if (!it) {
		return;
	}
	GLDELETEPROGRAM(it->value);
	programs.erase(key);
}

void RenderingDeviceDriverGL46::shader_destroy_modules(ShaderID p_shader) {
	// Modules are part of the linked program; nothing to release independently.
	(void)p_shader;
}

// -----------------------------------------------------------------------------
// Uniform sets
// -----------------------------------------------------------------------------

RenderingDeviceDriver::UniformSetID RenderingDeviceDriverGL46::uniform_set_create(VectorView<BoundUniform> p_uniforms, ShaderID p_shader, uint32_t p_set_index, int p_linear_pool_index) {
	(void)p_shader;
	(void)p_set_index;
	(void)p_linear_pool_index;

	UniformSetData *usd = memnew(UniformSetData);

	for (uint32_t i = 0; i < p_uniforms.size(); i++) {
		const BoundUniform &bu = p_uniforms[i];
		if (bu.immutable_sampler) {
			continue;
		}
		for (uint32_t j = 0; j < bu.ids.size(); j++) {
			uint64_t res = (uint64_t)bu.ids[j].id;
			switch (bu.type) {
				case UNIFORM_TYPE_UNIFORM_BUFFER:
				case UNIFORM_TYPE_UNIFORM_BUFFER_DYNAMIC: {
					HashMap<uint64_t, GLuint>::Iterator it = buffers.find(res);
					if (it) {
						usd->buffers.push_back(it->value);
					}
				} break;
				case UNIFORM_TYPE_STORAGE_BUFFER:
				case UNIFORM_TYPE_STORAGE_BUFFER_DYNAMIC: {
					HashMap<uint64_t, GLuint>::Iterator it = buffers.find(res);
					if (it) {
						usd->buffers.push_back(it->value);
					}
				} break;
				case UNIFORM_TYPE_TEXTURE:
				case UNIFORM_TYPE_TEXTURE_BUFFER:
				case UNIFORM_TYPE_IMAGE:
				case UNIFORM_TYPE_IMAGE_BUFFER:
				case UNIFORM_TYPE_INPUT_ATTACHMENT: {
					HashMap<uint64_t, GLuint>::Iterator it = textures.find(res);
					if (it) {
						usd->textures.push_back(it->value);
					}
				} break;
				case UNIFORM_TYPE_SAMPLER:
				case UNIFORM_TYPE_SAMPLER_WITH_TEXTURE:
				case UNIFORM_TYPE_SAMPLER_WITH_TEXTURE_BUFFER: {
					HashMap<uint64_t, GLuint>::Iterator it = samplers.find(res);
					if (it) {
						usd->samplers.push_back(it->value);
					}
				} break;
				case UNIFORM_TYPE_ACCELERATION_STRUCTURE:
				default:
					break;
			}
		}
	}

	static uint64_t s_next_us_id = 1;
	uint64_t id = s_next_us_id++;
	uniform_sets[id] = usd;
	return UniformSetID(id);
}

void RenderingDeviceDriverGL46::uniform_set_free(UniformSetID p_uniform_set) {
	uint64_t key = (uint64_t)p_uniform_set.id;
	HashMap<uint64_t, UniformSetData *>::Iterator it = uniform_sets.find(key);
	if (!it) {
		return;
	}
	memdelete(it->value);
	uniform_sets.erase(key);
}

void RenderingDeviceDriverGL46::command_uniform_set_prepare_for_use(CommandBufferID p_cmd_buffer, UniformSetID p_uniform_set, ShaderID p_shader, uint32_t p_set_index) {
	(void)p_cmd_buffer;
	(void)p_uniform_set;
	(void)p_shader;
	(void)p_set_index;
	// Bindings are applied in command_bind_render_uniform_sets.
}

// -----------------------------------------------------------------------------
// Pipelines
// -----------------------------------------------------------------------------

RenderingDeviceDriver::PipelineID RenderingDeviceDriverGL46::render_pipeline_create(
		ShaderID p_shader,
		VertexFormatID p_vertex_format,
		RenderPrimitive p_render_primitive,
		PipelineRasterizationState p_rasterization_state,
		PipelineMultisampleState p_multisample_state,
		PipelineDepthStencilState p_depth_stencil_state,
		PipelineColorBlendState p_blend_state,
		VectorView<int32_t> p_color_attachments,
		BitField<PipelineDynamicStateFlags> p_dynamic_state,
		RenderPassID p_render_pass,
		uint32_t p_render_subpass,
		VectorView<PipelineSpecializationConstant> p_specialization_constants) {
	(void)p_vertex_format;
	(void)p_multisample_state;
	(void)p_color_attachments;
	(void)p_dynamic_state;
	(void)p_render_pass;
	(void)p_render_subpass;
	(void)p_specialization_constants;

	HashMap<uint64_t, GLuint>::Iterator pit = programs.find((uint64_t)p_shader.id);
	if (!pit) {
		return PipelineID((uint64_t)0);
	}
	GLuint program = pit->value;

	GLuint pipeline = 0;
	GLCREATEPROGRAMPIPELINES(1, &pipeline);
	if (pipeline == 0) {
		return PipelineID((uint64_t)0);
	}
	GLUSEPROGRAMSTAGES(pipeline, GL_ALL_SHADER_BITS, program);

	PipelineStateGL46 state;
	switch (p_render_primitive) {
		case RENDER_PRIMITIVE_POINTS:
		case RENDER_PRIMITIVE_LINES:
		case RENDER_PRIMITIVE_LINESTRIPS:
			state.polygon_mode = GL_LINE;
			break;
		default:
			state.polygon_mode = GL_FILL;
			break;
	}
	state.cull_enabled = p_rasterization_state.cull_mode != POLYGON_CULL_DISABLED;
	if (p_rasterization_state.cull_mode == POLYGON_CULL_FRONT) {
		state.cull_face = GL_FRONT;
	} else {
		state.cull_face = GL_BACK;
	}
	state.front_face = (p_rasterization_state.front_face == POLYGON_FRONT_FACE_CLOCKWISE) ? GL_CW : GL_CCW;
	state.depth_test = p_depth_stencil_state.enable_depth_test;
	state.depth_write = p_depth_stencil_state.enable_depth_write;
	switch (p_depth_stencil_state.depth_compare_operator) {
		case COMPARE_OP_NEVER:
			state.depth_func = GL_NEVER;
			break;
		case COMPARE_OP_LESS:
			state.depth_func = GL_LESS;
			break;
		case COMPARE_OP_EQUAL:
			state.depth_func = GL_EQUAL;
			break;
		case COMPARE_OP_LESS_OR_EQUAL:
			state.depth_func = GL_LEQUAL;
			break;
		case COMPARE_OP_GREATER:
			state.depth_func = GL_GREATER;
			break;
		case COMPARE_OP_NOT_EQUAL:
			state.depth_func = GL_NOTEQUAL;
			break;
		case COMPARE_OP_GREATER_OR_EQUAL:
			state.depth_func = GL_GEQUAL;
			break;
		case COMPARE_OP_ALWAYS:
		default:
			state.depth_func = GL_ALWAYS;
			break;
	}
	state.blend_enabled = p_blend_state.attachments.size() > 0 && p_blend_state.attachments[0].enable_blend;

	uint64_t id = (uint64_t)pipeline;
	pipelines[id] = pipeline;
	s_pipeline_states[id] = state;
	return PipelineID(id);
}

void RenderingDeviceDriverGL46::pipeline_free(PipelineID p_pipeline) {
	uint64_t key = (uint64_t)p_pipeline.id;
	HashMap<uint64_t, GLuint>::Iterator it = pipelines.find(key);
	if (!it) {
		return;
	}
	GLDELETEPROGRAMPIPELINES(1, &it->value);
	pipelines.erase(key);
	s_pipeline_states.erase(key);
}

bool RenderingDeviceDriverGL46::pipeline_cache_create(const Vector<uint8_t> &p_data) {
	s_pipeline_cache = p_data;
	return true;
}

void RenderingDeviceDriverGL46::pipeline_cache_free() {
	s_pipeline_cache.clear();
}

size_t RenderingDeviceDriverGL46::pipeline_cache_query_size() {
	return s_pipeline_cache.size();
}

Vector<uint8_t> RenderingDeviceDriverGL46::pipeline_cache_serialize() {
	return s_pipeline_cache;
}

// -----------------------------------------------------------------------------
// Command buffer: pipeline / uniform sets / push constants
// -----------------------------------------------------------------------------

void RenderingDeviceDriverGL46::command_bind_render_pipeline(CommandBufferID p_cmd_buffer, PipelineID p_pipeline) {
	HashMap<uint64_t, CommandBufferData *>::Iterator cit = command_buffers.find((uint64_t)p_cmd_buffer.id);
	if (!cit) {
		return;
	}
	HashMap<uint64_t, GLuint>::Iterator pit = pipelines.find((uint64_t)p_pipeline.id);
	if (!pit) {
		return;
	}
	CommandBufferData *cb = cit->value;
	cb->pipeline = pit->value;
	GLBINDPROGRAMPIPELINE(pit->value);

	HashMap<uint64_t, PipelineStateGL46>::Iterator sit = s_pipeline_states.find((uint64_t)p_pipeline.id);
	if (sit) {
		const PipelineStateGL46 &s = sit->value;
		glPolygonMode(GL_FRONT_AND_BACK, s.polygon_mode);
		if (s.cull_enabled) {
			glEnable(GL_CULL_FACE);
			glCullFace(s.cull_face);
		} else {
			glDisable(GL_CULL_FACE);
		}
		glFrontFace(s.front_face);
		if (s.depth_test) {
			glEnable(GL_DEPTH_TEST);
		} else {
			glDisable(GL_DEPTH_TEST);
		}
		glDepthFunc(s.depth_func);
		glDepthMask(s.depth_write ? GL_TRUE : GL_FALSE);
		if (s.blend_enabled) {
			glEnable(GL_BLEND);
		} else {
			glDisable(GL_BLEND);
		}
	}
}

void RenderingDeviceDriverGL46::command_bind_render_uniform_sets(CommandBufferID p_cmd_buffer, VectorView<UniformSetID> p_uniform_sets, ShaderID p_shader, uint32_t p_first_set_index, uint32_t p_set_count, uint32_t p_dynamic_offsets) {
	(void)p_cmd_buffer;
	(void)p_shader;
	(void)p_first_set_index;
	(void)p_set_count;
	(void)p_dynamic_offsets;

	GLuint unit = 0;
	for (uint32_t i = 0; i < p_uniform_sets.size(); i++) {
		HashMap<uint64_t, UniformSetData *>::Iterator it = uniform_sets.find((uint64_t)p_uniform_sets[i].id);
		if (!it) {
			continue;
		}
		UniformSetData *usd = it->value;
		for (GLuint buf : usd->buffers) {
			GLBINDBUFFERBASE(GL_UNIFORM_BUFFER, unit, buf);
			unit++;
		}
		for (uint32_t t = 0; t < (uint32_t)usd->textures.size(); t++) {
			GLACTIVETEXTURE(GL_TEXTURE0 + unit);
			GLBINDTEXTURE(GL_TEXTURE_2D, usd->textures[t]);
			if (t < (uint32_t)usd->samplers.size()) {
				GLBINDSAMPLER(unit, usd->samplers[t]);
			}
			unit++;
		}
	}
}

void RenderingDeviceDriverGL46::command_bind_push_constants(CommandBufferID p_cmd_buffer, ShaderID p_shader, uint32_t p_first_index, VectorView<uint32_t> p_data) {
	(void)p_shader;
	HashMap<uint64_t, CommandBufferData *>::Iterator cit = command_buffers.find((uint64_t)p_cmd_buffer.id);
	if (!cit) {
		return;
	}
	CommandBufferData *cb = cit->value;
	// OpenGL has no native push-constant concept; store the data so a later
	// draw can upload it through a dedicated UBO (TODO in the draw path).
	cb->push_constants.resize(p_first_index + p_data.size());
	for (uint32_t i = 0; i < p_data.size(); i++) {
		cb->push_constants[p_first_index + i] = p_data[i];
	}
}
