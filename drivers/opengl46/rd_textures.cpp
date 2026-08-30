#include "rendering_device_driver_gl46.h"
#include "gl46_loader.h"
#ifndef GLSAMPLERPARAMETERFV
#define GLSAMPLERPARAMETERFV glSamplerParameterfv
#endif
#ifndef glSamplerParameterfv
// Fallback: not in loader, declare directly via glext
#endif
#include "core/string/print_string.h"

#include "core/templates/hash_map.h"
#include "core/templates/hash_set.h"
#include "core/templates/span.h"

namespace {

// File-local ID counters (one per resource type, as required).
static uint64_t s_texture_counter = 1;
static uint64_t s_sampler_counter = 1;
static uint64_t s_vertex_array_counter = 1;

// Extra bookkeeping needed by the draw agent / size queries.
static HashMap<uint64_t, RenderingDeviceCommons::TextureFormat> s_texture_formats;
static HashMap<uint64_t, Vector<RenderingDeviceCommons::VertexAttribute>> s_vertex_attributes;
static HashMap<uint64_t, RenderingDeviceCommons::VertexAttributeBindingsMap> s_vertex_bindings;
static HashSet<uint64_t> s_external_textures;

#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif

GLenum gl_texture_target(RenderingDeviceCommons::TextureType p_type) {
	switch (p_type) {
		case RenderingDeviceCommons::TEXTURE_TYPE_1D:
			return GL_TEXTURE_1D;
		case RenderingDeviceCommons::TEXTURE_TYPE_2D:
			return GL_TEXTURE_2D;
		case RenderingDeviceCommons::TEXTURE_TYPE_3D:
			return GL_TEXTURE_3D;
		case RenderingDeviceCommons::TEXTURE_TYPE_CUBE:
			return GL_TEXTURE_CUBE_MAP;
		case RenderingDeviceCommons::TEXTURE_TYPE_1D_ARRAY:
			return GL_TEXTURE_1D_ARRAY;
		case RenderingDeviceCommons::TEXTURE_TYPE_2D_ARRAY:
			return GL_TEXTURE_2D_ARRAY;
		case RenderingDeviceCommons::TEXTURE_TYPE_CUBE_ARRAY:
			return GL_TEXTURE_CUBE_MAP_ARRAY;
		default:
			return GL_TEXTURE_2D;
	}
}

GLenum gl_texture_target(RenderingDeviceCommons::TextureSliceType p_type) {
	switch (p_type) {
		case RenderingDeviceCommons::TEXTURE_SLICE_2D:
			return GL_TEXTURE_2D;
		case RenderingDeviceCommons::TEXTURE_SLICE_CUBEMAP:
			return GL_TEXTURE_CUBE_MAP;
		case RenderingDeviceCommons::TEXTURE_SLICE_3D:
			return GL_TEXTURE_3D;
		case RenderingDeviceCommons::TEXTURE_SLICE_2D_ARRAY:
			return GL_TEXTURE_2D_ARRAY;
		default:
			return GL_TEXTURE_2D;
	}
}

// Map a Godot DataFormat to an OpenGL 4.6 sized/internal format (DSA storage).
GLenum gl_internalformat(RenderingDeviceCommons::DataFormat p_format) {
	switch (p_format) {
		// 8-bit normalized / integer
		case RenderingDeviceCommons::DATA_FORMAT_R8_UNORM:
		case RenderingDeviceCommons::DATA_FORMAT_R8_SNORM:
			return GL_R8;
		case RenderingDeviceCommons::DATA_FORMAT_R8_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8_SINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8_USCALED:
		case RenderingDeviceCommons::DATA_FORMAT_R8_SSCALED:
			return GL_R8UI;
		case RenderingDeviceCommons::DATA_FORMAT_R8_SRGB:
			return GL_R8; // TODO(GL46): no core single-channel sRGB; approximate.

		case RenderingDeviceCommons::DATA_FORMAT_R8G8_UNORM:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8_SNORM:
			return GL_RG8;
		case RenderingDeviceCommons::DATA_FORMAT_R8G8_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8_SINT:
			return GL_RG8UI;

		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8_UNORM:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8_SNORM:
			return GL_RGB8;
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8_SINT:
			return GL_RGB8UI;
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8_SRGB:
			return GL_RGB8; // TODO(GL46): no core single-channel sRGB; approximate.

		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8A8_UNORM:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8A8_SNORM:
			return GL_RGBA8;
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8A8_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8A8_SINT:
			return GL_RGBA8UI;
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8A8_SRGB:
			return GL_SRGB8_ALPHA8;
		case RenderingDeviceCommons::DATA_FORMAT_B8G8R8A8_UNORM:
			return GL_RGBA8; // GLES-style; layout differs from Vulkan but acceptable for now.
		case RenderingDeviceCommons::DATA_FORMAT_B8G8R8A8_SRGB:
			return GL_SRGB8_ALPHA8;

		// 16-bit
		case RenderingDeviceCommons::DATA_FORMAT_R16_UNORM:
		case RenderingDeviceCommons::DATA_FORMAT_R16_SNORM:
			return GL_R16;
		case RenderingDeviceCommons::DATA_FORMAT_R16_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R16_SINT:
			return GL_R16UI;
		case RenderingDeviceCommons::DATA_FORMAT_R16_SFLOAT:
			return GL_R16F;

		case RenderingDeviceCommons::DATA_FORMAT_R16G16_UNORM:
		case RenderingDeviceCommons::DATA_FORMAT_R16G16_SNORM:
			return GL_RG16;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R16G16_SINT:
			return GL_RG16UI;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16_SFLOAT:
			return GL_RG16F;

		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16_UNORM:
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16_SNORM:
			return GL_RGB16;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16_SINT:
			return GL_RGB16UI;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16_SFLOAT:
			return GL_RGB16F;

		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16A16_UNORM:
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16A16_SNORM:
			return GL_RGBA16;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16A16_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16A16_SINT:
			return GL_RGBA16UI;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16A16_SFLOAT:
			return GL_RGBA16F;

		// 32-bit
		case RenderingDeviceCommons::DATA_FORMAT_R32_UINT:
			return GL_R32UI;
		case RenderingDeviceCommons::DATA_FORMAT_R32_SINT:
			return GL_R32I;
		case RenderingDeviceCommons::DATA_FORMAT_R32_SFLOAT:
			return GL_R32F;

		case RenderingDeviceCommons::DATA_FORMAT_R32G32_UINT:
			return GL_RG32UI;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32_SINT:
			return GL_RG32I;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32_SFLOAT:
			return GL_RG32F;

		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32_UINT:
			return GL_RGB32UI;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32_SINT:
			return GL_RGB32I;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32_SFLOAT:
			return GL_RGB32F;

		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32A32_UINT:
			return GL_RGBA32UI;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32A32_SINT:
			return GL_RGBA32I;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32A32_SFLOAT:
			return GL_RGBA32F;

		// Packed float
		case RenderingDeviceCommons::DATA_FORMAT_B10G11R11_UFLOAT_PACK32:
			return GL_R11F_G11F_B10F;
		case RenderingDeviceCommons::DATA_FORMAT_E5B9G9R9_UFLOAT_PACK32:
			return GL_RGB9_E5;

		// Depth / stencil
		case RenderingDeviceCommons::DATA_FORMAT_D16_UNORM:
			return GL_DEPTH_COMPONENT16;
		case RenderingDeviceCommons::DATA_FORMAT_X8_D24_UNORM_PACK32:
			return GL_DEPTH_COMPONENT24;
		case RenderingDeviceCommons::DATA_FORMAT_D32_SFLOAT:
			return GL_DEPTH_COMPONENT32F;
		case RenderingDeviceCommons::DATA_FORMAT_S8_UINT:
			return GL_STENCIL_INDEX8;
		case RenderingDeviceCommons::DATA_FORMAT_D16_UNORM_S8_UINT:
			return GL_DEPTH24_STENCIL8; // Approximate.
		case RenderingDeviceCommons::DATA_FORMAT_D24_UNORM_S8_UINT:
			return GL_DEPTH24_STENCIL8;
		case RenderingDeviceCommons::DATA_FORMAT_D32_SFLOAT_S8_UINT:
			return GL_DEPTH32F_STENCIL8;

		default:
			// TODO(GL46): expand format coverage (compressed, etc.).
			return GL_RGBA8;
	}
}

// Map a DataFormat to (size, gltype, normalized) for vertex attribs.
void gl_vertex_format(RenderingDeviceCommons::DataFormat p_format, GLint &r_size, GLenum &r_type, GLboolean &r_normalized) {
	r_size = 4;
	r_type = GL_FLOAT;
	r_normalized = GL_FALSE;

	switch (p_format) {
		case RenderingDeviceCommons::DATA_FORMAT_R8_UNORM:
			r_size = 1;
			r_type = GL_UNSIGNED_BYTE;
			r_normalized = GL_TRUE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R8_UINT:
			r_size = 1;
			r_type = GL_UNSIGNED_BYTE;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R8_SINT:
			r_size = 1;
			r_type = GL_BYTE;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R8G8_UNORM:
			r_size = 2;
			r_type = GL_UNSIGNED_BYTE;
			r_normalized = GL_TRUE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R8G8_UINT:
			r_size = 2;
			r_type = GL_UNSIGNED_BYTE;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R8G8_SINT:
			r_size = 2;
			r_type = GL_BYTE;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8_UNORM:
			r_size = 3;
			r_type = GL_UNSIGNED_BYTE;
			r_normalized = GL_TRUE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8_UINT:
			r_size = 3;
			r_type = GL_UNSIGNED_BYTE;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8A8_UNORM:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8A8_SNORM:
			r_size = 4;
			r_type = GL_UNSIGNED_BYTE;
			r_normalized = GL_TRUE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8A8_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8A8_SINT:
			r_size = 4;
			r_type = GL_UNSIGNED_BYTE;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_B8G8R8A8_UNORM:
			r_size = 4;
			r_type = GL_UNSIGNED_BYTE;
			r_normalized = GL_TRUE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16_UNORM:
			r_size = 1;
			r_type = GL_UNSIGNED_SHORT;
			r_normalized = GL_TRUE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16_UINT:
			r_size = 1;
			r_type = GL_UNSIGNED_SHORT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16_SINT:
			r_size = 1;
			r_type = GL_SHORT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16_SFLOAT:
			r_size = 1;
			r_type = GL_HALF_FLOAT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16_UNORM:
			r_size = 2;
			r_type = GL_UNSIGNED_SHORT;
			r_normalized = GL_TRUE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16_UINT:
			r_size = 2;
			r_type = GL_UNSIGNED_SHORT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16_SINT:
			r_size = 2;
			r_type = GL_SHORT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16_SFLOAT:
			r_size = 2;
			r_type = GL_HALF_FLOAT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16_UNORM:
			r_size = 3;
			r_type = GL_UNSIGNED_SHORT;
			r_normalized = GL_TRUE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16_SFLOAT:
			r_size = 3;
			r_type = GL_HALF_FLOAT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16A16_UNORM:
			r_size = 4;
			r_type = GL_UNSIGNED_SHORT;
			r_normalized = GL_TRUE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16A16_UINT:
			r_size = 4;
			r_type = GL_UNSIGNED_SHORT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16A16_SINT:
			r_size = 4;
			r_type = GL_SHORT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16A16_SFLOAT:
			r_size = 4;
			r_type = GL_HALF_FLOAT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R32_UINT:
			r_size = 1;
			r_type = GL_UNSIGNED_INT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R32_SINT:
			r_size = 1;
			r_type = GL_INT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R32_SFLOAT:
			r_size = 1;
			r_type = GL_FLOAT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32_UINT:
			r_size = 2;
			r_type = GL_UNSIGNED_INT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32_SINT:
			r_size = 2;
			r_type = GL_INT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32_SFLOAT:
			r_size = 2;
			r_type = GL_FLOAT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32_UINT:
			r_size = 3;
			r_type = GL_UNSIGNED_INT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32_SINT:
			r_size = 3;
			r_type = GL_INT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32_SFLOAT:
			r_size = 3;
			r_type = GL_FLOAT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32A32_UINT:
			r_size = 4;
			r_type = GL_UNSIGNED_INT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32A32_SINT:
			r_size = 4;
			r_type = GL_INT;
			r_normalized = GL_FALSE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32A32_SFLOAT:
			r_size = 4;
			r_type = GL_FLOAT;
			r_normalized = GL_FALSE;
			break;
		default:
			// TODO(GL46): expand vertex format coverage.
			r_size = 4;
			r_type = GL_FLOAT;
			r_normalized = GL_FALSE;
			break;
	}
}

GLenum gl_swizzle(RenderingDeviceCommons::TextureSwizzle p_swizzle) {
	switch (p_swizzle) {
		case RenderingDeviceCommons::TEXTURE_SWIZZLE_ZERO:
			return GL_ZERO;
		case RenderingDeviceCommons::TEXTURE_SWIZZLE_ONE:
			return GL_ONE;
		case RenderingDeviceCommons::TEXTURE_SWIZZLE_R:
			return GL_RED;
		case RenderingDeviceCommons::TEXTURE_SWIZZLE_G:
			return GL_GREEN;
		case RenderingDeviceCommons::TEXTURE_SWIZZLE_B:
			return GL_BLUE;
		case RenderingDeviceCommons::TEXTURE_SWIZZLE_A:
			return GL_ALPHA;
		default:
			return GL_RED;
	}
}

GLenum gl_texture_compare_op(RenderingDeviceCommons::CompareOperator p_op) {
	switch (p_op) {
		case RenderingDeviceCommons::COMPARE_OP_NEVER:
			return GL_NEVER;
		case RenderingDeviceCommons::COMPARE_OP_LESS:
			return GL_LESS;
		case RenderingDeviceCommons::COMPARE_OP_EQUAL:
			return GL_EQUAL;
		case RenderingDeviceCommons::COMPARE_OP_LESS_OR_EQUAL:
			return GL_LEQUAL;
		case RenderingDeviceCommons::COMPARE_OP_GREATER:
			return GL_GREATER;
		case RenderingDeviceCommons::COMPARE_OP_NOT_EQUAL:
			return GL_NOTEQUAL;
		case RenderingDeviceCommons::COMPARE_OP_GREATER_OR_EQUAL:
			return GL_GEQUAL;
		case RenderingDeviceCommons::COMPARE_OP_ALWAYS:
		default:
			return GL_ALWAYS;
	}
}

// Map a DataFormat to a (format, type) pair suitable for glGetTextureImage / tex subImage.
void gl_format_and_type(RenderingDeviceCommons::DataFormat p_format, GLenum &r_format, GLenum &r_type) {
	switch (p_format) {
		case RenderingDeviceCommons::DATA_FORMAT_R8_UNORM:
		case RenderingDeviceCommons::DATA_FORMAT_R8_SNORM:
		case RenderingDeviceCommons::DATA_FORMAT_R8_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8_SINT:
			r_format = GL_RED;
			r_type = GL_UNSIGNED_BYTE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R8G8_UNORM:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8_SINT:
			r_format = GL_RG;
			r_type = GL_UNSIGNED_BYTE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8_UNORM:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8_SINT:
			r_format = GL_RGB;
			r_type = GL_UNSIGNED_BYTE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8A8_UNORM:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8A8_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8A8_SINT:
			r_format = GL_RGBA;
			r_type = GL_UNSIGNED_BYTE;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16_SFLOAT:
			r_format = GL_RED;
			r_type = GL_HALF_FLOAT;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16_SFLOAT:
			r_format = GL_RG;
			r_type = GL_HALF_FLOAT;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16_SFLOAT:
			r_format = GL_RGB;
			r_type = GL_HALF_FLOAT;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16A16_SFLOAT:
			r_format = GL_RGBA;
			r_type = GL_HALF_FLOAT;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R32_SFLOAT:
			r_format = GL_RED;
			r_type = GL_FLOAT;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32_SFLOAT:
			r_format = GL_RG;
			r_type = GL_FLOAT;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32_SFLOAT:
			r_format = GL_RGB;
			r_type = GL_FLOAT;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32A32_SFLOAT:
			r_format = GL_RGBA;
			r_type = GL_FLOAT;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_D32_SFLOAT:
			r_format = GL_DEPTH_COMPONENT;
			r_type = GL_FLOAT;
			break;
		case RenderingDeviceCommons::DATA_FORMAT_D24_UNORM_S8_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_D32_SFLOAT_S8_UINT:
			r_format = GL_DEPTH_STENCIL;
			r_type = GL_UNSIGNED_INT_24_8;
			break;
		default:
			// TODO(GL46): expand readback coverage.
			r_format = GL_RGBA;
			r_type = GL_UNSIGNED_BYTE;
			break;
	}
}

bool format_is_integer(RenderingDeviceCommons::DataFormat p_format) {
	switch (p_format) {
		case RenderingDeviceCommons::DATA_FORMAT_R8_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8_SINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8_SINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8_SINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8A8_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R8G8B8A8_SINT:
		case RenderingDeviceCommons::DATA_FORMAT_R16_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R16_SINT:
		case RenderingDeviceCommons::DATA_FORMAT_R16G16_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R16G16_SINT:
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16_SINT:
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16A16_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R16G16B16A16_SINT:
		case RenderingDeviceCommons::DATA_FORMAT_R32_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R32_SINT:
		case RenderingDeviceCommons::DATA_FORMAT_R32G32_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R32G32_SINT:
		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32_SINT:
		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32A32_UINT:
		case RenderingDeviceCommons::DATA_FORMAT_R32G32B32A32_SINT:
			return true;
		default:
			return false;
	}
}

void apply_swizzle(GLuint p_texture, const RenderingDeviceDriver::TextureView &p_view) {
	if (p_view.swizzle_r != RenderingDeviceCommons::TEXTURE_SWIZZLE_IDENTITY) {
		GLTEXTUREPARAMETERI(p_texture, GL_TEXTURE_SWIZZLE_R, gl_swizzle(p_view.swizzle_r));
	}
	if (p_view.swizzle_g != RenderingDeviceCommons::TEXTURE_SWIZZLE_IDENTITY) {
		GLTEXTUREPARAMETERI(p_texture, GL_TEXTURE_SWIZZLE_G, gl_swizzle(p_view.swizzle_g));
	}
	if (p_view.swizzle_b != RenderingDeviceCommons::TEXTURE_SWIZZLE_IDENTITY) {
		GLTEXTUREPARAMETERI(p_texture, GL_TEXTURE_SWIZZLE_B, gl_swizzle(p_view.swizzle_b));
	}
	if (p_view.swizzle_a != RenderingDeviceCommons::TEXTURE_SWIZZLE_IDENTITY) {
		GLTEXTUREPARAMETERI(p_texture, GL_TEXTURE_SWIZZLE_A, gl_swizzle(p_view.swizzle_a));
	}
}

void apply_usage_filters(GLuint p_texture, const RenderingDeviceCommons::TextureFormat &p_format) {
	if (p_format.usage_bits & RenderingDeviceCommons::TEXTURE_USAGE_SAMPLING_BIT) {
		GLenum mag = GL_LINEAR;
		GLenum min = (p_format.mipmaps > 1) ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR;
		GLTEXTUREPARAMETERI(p_texture, GL_TEXTURE_MAG_FILTER, mag);
		GLTEXTUREPARAMETERI(p_texture, GL_TEXTURE_MIN_FILTER, min);
	} else {
		GLTEXTUREPARAMETERI(p_texture, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		GLTEXTUREPARAMETERI(p_texture, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	}
	GLTEXTUREPARAMETERI(p_texture, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	GLTEXTUREPARAMETERI(p_texture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	GLTEXTUREPARAMETERI(p_texture, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
}

} // namespace

RenderingDeviceDriver::TextureID RenderingDeviceDriverGL46::texture_create(const TextureFormat &p_format, const TextureView &p_view) {
	GLuint texture = 0;
	GLenum target = gl_texture_target(p_format.texture_type);
	GLCREATETEXTURES(target, 1, &texture);

	GLenum internalformat = gl_internalformat(p_format.format);
	uint32_t mipmaps = p_format.mipmaps > 0 ? p_format.mipmaps : 1;

	if (p_format.texture_type == RenderingDeviceCommons::TEXTURE_TYPE_3D) {
		GLTEXTURESTORAGE3D(texture, mipmaps, internalformat, p_format.width, p_format.height, p_format.depth);
	} else {
		GLTEXTURESTORAGE2D(texture, mipmaps, internalformat, p_format.width, p_format.height);
	}

	apply_swizzle(texture, p_view);
	apply_usage_filters(texture, p_format);

	uint64_t id = s_texture_counter++;
	TextureID texture_id = TextureID(id);
	textures.insert(id, texture);
	s_texture_formats.insert(id, p_format);
	return texture_id;
}

RenderingDeviceDriver::TextureID RenderingDeviceDriverGL46::texture_create_from_extension(uint64_t p_native_texture, TextureType p_type, DataFormat p_format, uint32_t p_array_layers, bool p_depth_stencil, uint32_t p_mipmaps) {
	// The native handle is already a live GL texture; we simply adopt it.
	GLuint texture = (GLuint)p_native_texture;

	uint64_t id = s_texture_counter++;
	TextureID texture_id = TextureID(id);
	textures.insert(id, texture);
	s_external_textures.insert(id);

	// Store a synthetic format so size/layout queries remain functional.
	TextureFormat fmt;
	fmt.format = p_format;
	fmt.texture_type = p_type;
	fmt.array_layers = p_array_layers;
	fmt.mipmaps = p_mipmaps > 0 ? p_mipmaps : 1;
	// Width/height/depth are unknown; leave at defaults. TODO(GL46): query via glGetTextureLevelParameteriv.
	s_texture_formats.insert(id, fmt);
	return texture_id;
}

RenderingDeviceDriver::TextureID RenderingDeviceDriverGL46::texture_create_shared(TextureID p_original_texture, const TextureView &p_view) {
	GLuint *original = textures.getptr((uint64_t)p_original_texture.id);
	if (!original) {
		return TextureID((uint64_t)0);
	}

	GLuint view = 0;
	GLenum target = GL_TEXTURE_2D; // Sensible default.
	if (const TextureFormat *orig_fmt = s_texture_formats.getptr((uint64_t)p_original_texture.id)) {
		target = gl_texture_target(orig_fmt->texture_type);
	}
	DataFormat view_format = p_view.format;
	if (view_format == RenderingDeviceCommons::DATA_FORMAT_MAX) {
		if (const TextureFormat *orig_fmt = s_texture_formats.getptr((uint64_t)p_original_texture.id)) {
			view_format = orig_fmt->format;
		} else {
			view_format = RenderingDeviceCommons::DATA_FORMAT_R8_UNORM;
		}
	}
	GLenum internalformat = gl_internalformat(view_format);

	GLCREATETEXTUREVIEW(view, target, *original, internalformat, 0, 1, 0, 1);
	apply_swizzle(view, p_view);

	uint64_t id = s_texture_counter++;
	TextureID texture_id = TextureID(id);
	textures.insert(id, view);
	return texture_id;
}

RenderingDeviceDriver::TextureID RenderingDeviceDriverGL46::texture_create_shared_from_slice(TextureID p_original_texture, const TextureView &p_view, TextureSliceType p_slice_type, uint32_t p_layer, uint32_t p_layers, uint32_t p_mipmap, uint32_t p_mipmaps) {
	GLuint *original = textures.getptr((uint64_t)p_original_texture.id);
	if (!original) {
		return TextureID((uint64_t)0);
	}

	GLuint view = 0;
	GLenum target = gl_texture_target(p_slice_type);
	DataFormat view_format = p_view.format;
	if (view_format == RenderingDeviceCommons::DATA_FORMAT_MAX) {
		if (const TextureFormat *orig_fmt = s_texture_formats.getptr((uint64_t)p_original_texture.id)) {
			view_format = orig_fmt->format;
		} else {
			view_format = RenderingDeviceCommons::DATA_FORMAT_R8_UNORM;
		}
	}
	GLenum internalformat = gl_internalformat(view_format);
	uint32_t num_levels = p_mipmaps > 0 ? p_mipmaps : 1;
	uint32_t num_layers = p_layers > 0 ? p_layers : 1;

	GLCREATETEXTUREVIEW(view, target, *original, internalformat, p_mipmap, num_levels, p_layer, num_layers);
	apply_swizzle(view, p_view);

	uint64_t id = s_texture_counter++;
	TextureID texture_id = TextureID(id);
	textures.insert(id, view);
	return texture_id;
}

void RenderingDeviceDriverGL46::texture_free(TextureID p_texture) {
	uint64_t id = (uint64_t)p_texture.id;
	GLuint *texture = textures.getptr(id);
	if (texture) {
		if (!s_external_textures.has(id)) {
			GLDELETETEXTURES(1, texture);
		}
		textures.erase(id);
	}
	s_texture_formats.erase(id);
	s_external_textures.erase(id);
}

uint64_t RenderingDeviceDriverGL46::texture_get_allocation_size(TextureID p_texture) {
	TextureFormat *fmt = s_texture_formats.getptr((uint64_t)p_texture.id);
	if (!fmt) {
		return 0;
	}
	uint32_t mipmaps = fmt->mipmaps > 0 ? fmt->mipmaps : 1;
	// get_image_format_required_size is a protected static of RenderingDeviceCommons (our base).
	return get_image_format_required_size(fmt->format, fmt->width, fmt->height, fmt->depth, mipmaps);
}

void RenderingDeviceDriverGL46::texture_get_copyable_layout(TextureID p_texture, const TextureSubresource &p_subresource, TextureCopyableLayout *r_layout) {
	if (!r_layout) {
		return;
	}
	*r_layout = TextureCopyableLayout();
	TextureFormat *fmt = s_texture_formats.getptr((uint64_t)p_texture.id);
	if (!fmt) {
		return;
	}
	uint32_t pixel_size = get_image_format_pixel_size(fmt->format);
	uint32_t mip = p_subresource.mipmap;
	uint32_t w = MAX(1u, fmt->width >> mip);
	uint32_t h = MAX(1u, fmt->height >> mip);
	uint32_t d = MAX(1u, fmt->depth >> mip);
	r_layout->row_pitch = (uint64_t)w * pixel_size;
	r_layout->size = r_layout->row_pitch * h * d;
}

Vector<uint8_t> RenderingDeviceDriverGL46::texture_get_data(TextureID p_texture, uint32_t p_layer) {
	Vector<uint8_t> data;
	GLuint *texture = textures.getptr((uint64_t)p_texture.id);
	TextureFormat *fmt = s_texture_formats.getptr((uint64_t)p_texture.id);
	if (!texture || !fmt) {
		return data;
	}

	// TODO(GL46): honor p_layer for array textures. For now read mip 0.
	GLenum format = GL_RGBA;
	GLenum type = GL_UNSIGNED_BYTE;
	gl_format_and_type(fmt->format, format, type);

	TextureCopyableLayout layout;
	texture_get_copyable_layout(p_texture, TextureSubresource(), &layout);
	if (layout.size == 0) {
		return data;
	}
	data.resize(layout.size);
	GLGETTEXTUREIMAGE(*texture, 0, format, type, layout.size, data.ptrw());
	return data;
}

BitField<RenderingDeviceDriver::TextureUsageBits> RenderingDeviceDriverGL46::texture_get_usages_supported_by_format(DataFormat p_format, bool p_cpu_readable) {
	// TODO(GL46): query actual format support; assume broad support for now.
	BitField<TextureUsageBits> usages;
	usages.set_flag(TEXTURE_USAGE_SAMPLING_BIT);
	usages.set_flag(TEXTURE_USAGE_COLOR_ATTACHMENT_BIT);
	usages.set_flag(TEXTURE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
	usages.set_flag(TEXTURE_USAGE_STORAGE_BIT);
	usages.set_flag(TEXTURE_USAGE_CAN_UPDATE_BIT);
	usages.set_flag(TEXTURE_USAGE_CAN_COPY_FROM_BIT);
	usages.set_flag(TEXTURE_USAGE_CAN_COPY_TO_BIT);
	usages.set_flag(TEXTURE_USAGE_INPUT_ATTACHMENT_BIT);
	if (p_cpu_readable) {
		usages.set_flag(TEXTURE_USAGE_CPU_READ_BIT);
	}
	return usages;
}

bool RenderingDeviceDriverGL46::texture_can_make_shared_with_format(TextureID p_texture, DataFormat p_format, bool &r_raw_reinterpretation) {
	TextureFormat *fmt = s_texture_formats.getptr((uint64_t)p_texture.id);
	if (!fmt) {
		r_raw_reinterpretation = false;
		return false;
	}
	// TODO(GL46): proper compatibility check; for now allow sharing and treat
	// different formats as a raw reinterpretation.
	if (fmt->format == p_format) {
		r_raw_reinterpretation = false;
	} else {
		r_raw_reinterpretation = true;
	}
	return true;
}

RenderingDeviceDriver::SamplerID RenderingDeviceDriverGL46::sampler_create(const SamplerState &p_state) {
	GLuint sampler = 0;
	GLCREATESAMPLERS(1, &sampler);

	GLenum mag_filter = (p_state.mag_filter == SAMPLER_FILTER_LINEAR) ? GL_LINEAR : GL_NEAREST;

	GLenum min_filter;
	if (p_state.min_filter == SAMPLER_FILTER_LINEAR) {
		if (p_state.mip_filter == SAMPLER_FILTER_LINEAR) {
			min_filter = GL_LINEAR_MIPMAP_LINEAR;
		} else if (p_state.mip_filter == SAMPLER_FILTER_NEAREST) {
			min_filter = GL_LINEAR_MIPMAP_NEAREST;
		} else {
			min_filter = GL_LINEAR;
		}
	} else {
		if (p_state.mip_filter == SAMPLER_FILTER_LINEAR) {
			min_filter = GL_NEAREST_MIPMAP_LINEAR;
		} else if (p_state.mip_filter == SAMPLER_FILTER_NEAREST) {
			min_filter = GL_NEAREST_MIPMAP_NEAREST;
		} else {
			min_filter = GL_NEAREST;
		}
	}
	GLSAMPLERPARAMETERI(sampler, GL_TEXTURE_MIN_FILTER, min_filter);
	GLSAMPLERPARAMETERI(sampler, GL_TEXTURE_MAG_FILTER, mag_filter);

	auto repeat_mode = [](SamplerRepeatMode p_mode) -> GLenum {
		switch (p_mode) {
			case SAMPLER_REPEAT_MODE_REPEAT:
				return GL_REPEAT;
			case SAMPLER_REPEAT_MODE_MIRRORED_REPEAT:
				return GL_MIRRORED_REPEAT;
			case SAMPLER_REPEAT_MODE_CLAMP_TO_EDGE:
				return GL_CLAMP_TO_EDGE;
			case SAMPLER_REPEAT_MODE_CLAMP_TO_BORDER:
				return GL_CLAMP_TO_BORDER;
			case SAMPLER_REPEAT_MODE_MIRROR_CLAMP_TO_EDGE:
				return GL_MIRROR_CLAMP_TO_EDGE;
			default:
				return GL_CLAMP_TO_EDGE;
		}
	};
	GLSAMPLERPARAMETERI(sampler, GL_TEXTURE_WRAP_S, repeat_mode(p_state.repeat_u));
	GLSAMPLERPARAMETERI(sampler, GL_TEXTURE_WRAP_T, repeat_mode(p_state.repeat_v));
	GLSAMPLERPARAMETERI(sampler, GL_TEXTURE_WRAP_R, repeat_mode(p_state.repeat_w));

	if (p_state.use_anisotropy) {
		GLSAMPLERPARAMETERF(sampler, GL_TEXTURE_MAX_ANISOTROPY_EXT, p_state.anisotropy_max);
	}

	if (p_state.enable_compare) {
		GLSAMPLERPARAMETERI(sampler, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
		GLSAMPLERPARAMETERI(sampler, GL_TEXTURE_COMPARE_FUNC, gl_texture_compare_op(p_state.compare_op));
	} else {
		GLSAMPLERPARAMETERI(sampler, GL_TEXTURE_COMPARE_MODE, GL_NONE);
	}

	GLSAMPLERPARAMETERF(sampler, GL_TEXTURE_LOD_BIAS, p_state.lod_bias);
	GLSAMPLERPARAMETERF(sampler, GL_TEXTURE_MIN_LOD, p_state.min_lod);
	GLSAMPLERPARAMETERF(sampler, GL_TEXTURE_MAX_LOD, p_state.max_lod);

	Color border = SAMPLER_BORDER_COLOR_VALUE[p_state.border_color];
	float bc[4] = { border.r, border.g, border.b, border.a };
	GLSAMPLERPARAMETERFV(sampler, GL_TEXTURE_BORDER_COLOR, bc);

	uint64_t id = s_sampler_counter++;
	SamplerID sampler_id = SamplerID(id);
	samplers.insert(id, sampler);
	return sampler_id;
}

void RenderingDeviceDriverGL46::sampler_free(SamplerID p_sampler) {
	uint64_t id = (uint64_t)p_sampler.id;
	GLuint *sampler = samplers.getptr(id);
	if (sampler) {
		GLDELETESAMPLERS(1, sampler);
		samplers.erase(id);
	}
}

bool RenderingDeviceDriverGL46::sampler_is_format_supported_for_filter(DataFormat p_format, SamplerFilter p_filter) {
	if (p_filter == SAMPLER_FILTER_LINEAR && format_is_integer(p_format)) {
		// Integer formats are not filterable with LINEAR.
		return false;
	}
	// TODO(GL46): query actual support via GL internalformat query.
	return true;
}

RenderingDeviceDriver::VertexFormatID RenderingDeviceDriverGL46::vertex_format_create(Span<VertexAttribute> p_vertex_attribs, const VertexAttributeBindingsMap &p_vertex_bindings) {
	GLuint vao = 0;
	GLCREATEVERTEXARRAYS(1, &vao);

	Vector<VertexAttribute> attribs;
	for (uint32_t i = 0; i < p_vertex_attribs.size(); i++) {
		const VertexAttribute &attrib = p_vertex_attribs[i];
		uint32_t binding = (attrib.binding == UINT32_MAX) ? i : attrib.binding;

		GLint size = 4;
		GLenum type = GL_FLOAT;
		GLboolean normalized = GL_FALSE;
		gl_vertex_format(attrib.format, size, type, normalized);

		GLVERTEXARRAYATTRIBFORMAT(vao, attrib.location, size, type, normalized, attrib.offset);
		GLVERTEXARRAYATTRIBBINDING(vao, attrib.location, binding);
		GLENABLEVERTEXARRAYATTRIB(vao, attrib.location);

		VertexAttributeBinding binding_info;
		if (const VertexAttributeBinding *bi = p_vertex_bindings.getptr(binding)) {
			binding_info = *bi;
		}
		uint32_t divisor = (binding_info.frequency == VERTEX_FREQUENCY_INSTANCE) ? 1 : 0;
		GLVERTEXARRAYBINDINGDIVISOR(vao, binding, divisor);

		attribs.push_back(attrib);
	}

	uint64_t id = s_vertex_array_counter++;
	VertexFormatID vertex_format_id = VertexFormatID(id);
	vertex_arrays.insert(id, vao);
	s_vertex_attributes.insert(id, attribs);
	s_vertex_bindings.insert(id, p_vertex_bindings);
	return vertex_format_id;
}

void RenderingDeviceDriverGL46::vertex_format_free(VertexFormatID p_vertex_format) {
	uint64_t id = (uint64_t)p_vertex_format.id;
	GLuint *vao = vertex_arrays.getptr(id);
	if (vao) {
		GLDELETEVERTEXARRAYS(1, vao);
		vertex_arrays.erase(id);
	}
	s_vertex_attributes.erase(id);
	s_vertex_bindings.erase(id);
}
