#ifndef GFX_OPENGL_H_
#define GFX_OPENGL_H_

#ifdef GFX_OPENGL

#include "gfx_common.h"
#include "gfx_logging.h"
#include "gfx_memory.h"
#include "rendering/gfx_rendering.h"

#include <glad/glad.h>

#ifdef GFX_DEBUG

void _gfx_check_gl_error( const char *func_name, uint32_t line ) {
  GLenum error_code = 0;
  while ( ( error_code = glGetError() ) != GL_NO_ERROR ) {
    char *error;
    switch ( error_code ) {
    case GL_INVALID_ENUM:
      error = "INVALID_ENUM";
      break;
    case GL_INVALID_VALUE:
      error = "INVALID_VALUE";
      break;
    case GL_INVALID_OPERATION:
      error = "INVALID_OPERATION";
      break;
    case GL_STACK_OVERFLOW:
      error = "STACK_OVERFLOW";
      break;
    case GL_STACK_UNDERFLOW:
      error = "STACK_UNDERFLOW";
      break;
    case GL_OUT_OF_MEMORY:
      error = "OUT_OF_MEMORY";
      break;
    case GL_INVALID_FRAMEBUFFER_OPERATION:
      error = "INVALID_FRAMEBUFFER_OPERATION";
      break;
    default:
      error = "Unhandled error string";
      break;
    }

    _GFX_LOG_ERR( "[OpenGL][%s, %i]\n"
                  "   Code: %i, Str: %s",
                  func_name, line, error_code, error );
    GFX_ASSERT( error_code == 0 );
  }
}
#define _GFX_CHECK_GL_ERROR() _gfx_check_gl_error( __FUNCTION__, __LINE__ )

void _gfx_check_gl_shader_error( GLuint shader, GLenum status_code,
                                 const char *func_name, uint32_t line ) {
  int success;
  char log_buffer[512];

  glGetShaderiv( shader, status_code, &success );
  _GFX_CHECK_GL_ERROR();
  if ( !success ) {
    glGetShaderInfoLog( shader, 512, NULL, log_buffer );
    _GFX_CHECK_GL_ERROR();

    _GFX_LOG_ERR( "[OpenGL][%s, %i]\n"
                  "   Shader Error: %i\n    Str: %s",
                  func_name, line, status_code, log_buffer );
  };
}
#define _GFX_CHECK_GL_SHADER_ERROR( shader, status_code )                      \
  _gfx_check_gl_shader_error( shader, status_code, __FUNCTION__, __LINE__ )

void _gfx_check_gl_program_error( GLuint prog, GLenum status_code,
                                  const char *func_name, uint32_t line ) {
  int success;
  char log_buffer[512];

  glGetProgramiv( prog, status_code, &success );
  _GFX_CHECK_GL_ERROR();
  if ( !success ) {
    glGetProgramInfoLog( prog, 512, NULL, log_buffer );
    _GFX_CHECK_GL_ERROR();

    _GFX_LOG_ERR( "[OpenGL][%s, %i]\n"
                  "    Program Error: %i\n    Str: %s",
                  func_name, line, status_code, log_buffer );
  };
}
#define _GFX_CHECK_GL_PROGRAM_ERROR( prog, status_code )                       \
  _gfx_check_gl_program_error( prog, status_code, __FUNCTION__, __LINE__ )

void _gfx_check_framebuffer_status( const char *func_name, uint32_t line ) {
  GLenum status = glCheckFramebufferStatus( GL_FRAMEBUFFER );

  if ( status == GL_FRAMEBUFFER_COMPLETE )
    return;

  const char *error = "UNKNOWN";

  switch ( status ) {
  case GL_FRAMEBUFFER_UNDEFINED:
    error = "FRAMEBUFFER_UNDEFINED";
    break;
  case GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT:
    error = "INCOMPLETE_ATTACHMENT";
    break;
  case GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT:
    error = "INCOMPLETE_MISSING_ATTACHMENT";
    break;
  case GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER:
    error = "INCOMPLETE_DRAW_BUFFER";
    break;
  case GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER:
    error = "INCOMPLETE_READ_BUFFER";
    break;
  case GL_FRAMEBUFFER_UNSUPPORTED:
    error = "UNSUPPORTED";
    break;
  case GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE:
    error = "INCOMPLETE_MULTISAMPLE";
    break;
  case GL_FRAMEBUFFER_INCOMPLETE_LAYER_TARGETS:
    error = "INCOMPLETE_LAYER_TARGETS";
    break;
  }

  GLint max_color_attachments = 0;
  glGetIntegerv( GL_MAX_COLOR_ATTACHMENTS, &max_color_attachments );

  int color_count = 0;

  for ( int i = 0; i < max_color_attachments; ++i ) {
    GLint type = GL_NONE;
    glGetFramebufferAttachmentParameteriv(
      GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i,
      GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE, &type );
    if ( type != GL_NONE )
      color_count++;
  }

  GLint depth_type = GL_NONE;
  glGetFramebufferAttachmentParameteriv( GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                                         GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,
                                         &depth_type );

  GLint stencil_type = GL_NONE;
  glGetFramebufferAttachmentParameteriv( GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT,
                                         GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,
                                         &stencil_type );

  GLint depth_stencil_type = GL_NONE;
  glGetFramebufferAttachmentParameteriv(
    GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT,
    GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE, &depth_stencil_type );

  _GFX_LOG_ERR( "[OpenGL][%s, %u]\n"
                "    Framebuffer error: %s (0x%x)\n"
                "    Attachments:\n"
                "      Color attachments         : %d\n"
                "      Depth attachment          : %s\n"
                "      Stencil attachment        : %s\n"
                "      Depth-Stencil attachment  : %s\n",
                func_name, line, error, status, color_count,
                depth_type != GL_NONE ? "YES" : "NO",
                stencil_type != GL_NONE ? "YES" : "NO",
                depth_stencil_type != GL_NONE ? "YES" : "NO" );

  GFX_ASSERT( status == GL_FRAMEBUFFER_COMPLETE );
}

#define _GFX_CHECK_GL_FRAMEBUFFER()                                            \
  _gfx_check_framebuffer_status( __FUNCTION__, __LINE__ )

#else
#define _GFX_CHECK_GL_ERROR()
#define _GFX_CHECK_GL_SHADER_ERROR( shader, status_code )
#define _GFX_CHECK_GL_PROGRAM_ERROR( program, status_code )
#define _GFX_CHECK_GL_FRAMEBUFFER()
#endif // GFX_DEBUG

// OpenGL Backend - Structs

// Resource Types

typedef struct {
  GLuint gl_buf;
  // const void *data;
  // size_t size;
  // GLenum gl_target;
  // GLenum gl_usage;
} _gfx_gl_buffer_t;
typedef _gfx_gl_buffer_t _gfx_buffer_t;

typedef struct {
  bool is_swapchain;
  int width;
  int height;
  gfx_image_type image_type;
  gfx_pixel_format pixel_format;
  int sample_count;
  int num_slices;
  int num_mips;
  GLenum gl_target;
  GLuint gl_texture;
} _gfx_gl_image_t;
typedef _gfx_gl_image_t _gfx_image_t;

typedef struct {
  gfx_readwrite_usage rw_usage;
  gfx_view_type view_type;
  gfx_image image_ref;
  GLuint gl_tex_view;
  GLuint gl_msaa_resolve_buffer;
} _gfx_gl_view_t;
typedef _gfx_gl_view_t _gfx_view_t;

typedef struct {
  GLuint gl_tex;
} _gfx_gl_texture_view_t;
typedef _gfx_gl_texture_view_t _gl_texture_view_t;

typedef struct {
  gfx_filter min_filter;
  gfx_filter mag_filter;
  gfx_filter mipmap_filter;
  GLuint gl_sampler;
} _gfx_gl_sampler_t;
typedef _gfx_gl_sampler_t _gfx_sampler_t;

typedef struct {
  uint32_t width;
  uint32_t height;
  gfx_pixel_format format;
  gfx_view default_framebuffer_view; // the "0" fbo
} _gfx_gl_swapchain_t;
typedef _gfx_gl_swapchain_t _gfx_swapchain_t;

// Shader Types

typedef struct {
  gfx_vertex_format format;
  GLuint location;
  const GLchar *name;
} _gfx_gl_shader_attribute_t;

typedef struct {
  GLint gl_loc;
  gfx_uniform_format format;
  uint16_t count;
  uint16_t offset;
} _gfx_gl_uniform_t;

typedef struct {
  GLuint gl_ubo;
  int bind_slot;
  gfx_buffer_usage usage;
  void *mapped_range_ptr;
} _gfx_gl_uniform_block_t;

typedef struct {
  GLint gl_bindslot;
  gfx_readwrite_usage access;
} _gfx_gl_shader_storage_t;

typedef struct {
  GLint gl_bindslot;
  gfx_readwrite_usage usage;
} _gfx_gl_shader_image_t;

typedef struct {
  GLuint gl_shader;
} _gfx_gl_shader_t;
typedef _gfx_gl_shader_t _gfx_shader_t;

// typedef struct {
//   int view_slots[GFX_MAX_SHADER_TEXTURE_SAMPLERS];
//   int sampler_slots[GFX_MAX_SHADER_TEXTURE_SAMPLERS];
//   GLuint gl_program;
//   _gfx_gl_uniform_block_t
// gl_uniform_blocks[GFX_MAX_UNIFORMBLOCK_BINDSLOTS];
//   _gfx_gl_shader_attribute_t gl_attributes[GFX_MAX_VERTEX_ATTRIBUTES];
//   _gfx_gl_shader_storage_t
//   gl_shader_storages[GFX_MAX_STORAGEBUFFER_BINDSLOTS]; int8_t
//   gl_texture_slots[GFX_MAX_SHADER_TEXTURE_SAMPLERS]; int8_t
//   gl_image_slots[GFX_MAX_SHADER_IMAGES];
// } _gfx_gl_shader_t;
// typedef _gfx_gl_shader_t _gfx_shader_t;
//
typedef struct {
  GLuint gl_program;
  // int view_slots[GFX_MAX_SHADER_TEXTURE_SAMPLERS];
  // int sampler_slots[GFX_MAX_SHADER_TEXTURE_SAMPLERS];
  // _gfx_gl_uniform_block_t gl_uniform_blocks[GFX_MAX_UNIFORMBLOCK_BINDSLOTS];
  // _gfx_gl_shader_storage_t
  // gl_shader_storages[GFX_MAX_STORAGEBUFFER_BINDSLOTS]; int8_t
  // gl_texture_slots[GFX_MAX_SHADER_TEXTURE_SAMPLERS]; int8_t
  // gl_image_slots[GFX_MAX_SHADER_IMAGES];
} _gfx_gl_program_t;
typedef _gfx_gl_program_t _gfx_program_t;

// Pipeline Types

typedef struct {
  gfx_vertex_format format;
  GLint size;
  GLenum type;
  GLboolean normalized;
  GLsizei stride;
  const GLvoid *pointer;
} _gfx_gl_pipeline_attribute_t;

typedef struct {
  bool is_compute;
  _gfx_program_t shader;
  // _gfx_gl_pipeline_attribute_t attributes[GFX_MAX_VERTEX_ATTRIBUTES];
  // GLenum gl_primitive_format;
  // GLenum gl_index_format;
  // gfx_blend gl_blend[GFX_MAX_COLOR_ATTACHMENTS];
  // gfx_depth depth;
  // gfx_cull cull;
  // bool alpa_to_coverage;
  // bool sample_shading;
  // float min_sample_shading;
  // bool polygon_offset;
  // float polygon_offset_factor;
  // float polygon_offset_units;
} _gfx_gl_pipeline_t;
typedef _gfx_gl_pipeline_t _gfx_pipeline_t;

typedef struct {
  GLuint gl_vert;
  GLuint gl_frag;
  GLuint gl_program;

  _gfx_gl_pipeline_attribute_t gl_attributes[GFX_MAX_VERTEX_ATTRIBUTES];
  GLenum gl_primitive_format;
  GLenum gl_index_format;
  gfx_blend gl_blend[GFX_MAX_COLOR_ATTACHMENTS];
  gfx_depth depth;
  gfx_cull cull;
  bool alpa_to_coverage;
  bool sample_shading;
  float min_sample_shading;
  bool polygon_offset;
  float polygon_offset_factor;
  float polygon_offset_units;
} _gfx_gl_render_pipeline_t;
typedef _gfx_gl_render_pipeline_t _gfx_render_pipeline_t;

typedef struct {
  GLuint program;
} _gfx_gl_compute_pipeline_t;
typedef _gfx_gl_compute_pipeline_t _gfx_compute_pipeline_t;

// OpenGL Backend - OpenGL State

typedef struct {
  GLuint gl_vao;         // global mutated vertex-array-object
  GLuint gl_framebuffer; // global mutated framebuffer
  bool is_swapchain;
  const _gfx_render_pipeline_t *render_pipeline;
} _gfx_gl_state_t;

static _gfx_gl_state_t *_gfx_gl_state;

// OpenGL Backend - Functions

// State

// Helpers

#define GL_INVALID_TARGET 0
static GLenum _gfx_gl_target( const gfx_buffer_type type ) {
  switch ( type ) {
  case GFX_BUFFER_TYPE_VERTEX:
    return GL_ARRAY_BUFFER;
  case GFX_BUFFER_TYPE_INDEX:
    return GL_ELEMENT_ARRAY_BUFFER;
  case GFX_BUFFER_TYPE_STORAGE:
    return GL_SHADER_STORAGE_BUFFER;
  }
  return GL_INVALID_TARGET;
}

#define GL_INVALID_USAGE 0
static GLenum _gfx_gl_usage( const gfx_buffer_usage usage ) {
  switch ( usage ) {
  case GFX_BUFFER_USAGE_IMMUTABLE:
    return GL_STATIC_DRAW;
  case GFX_BUFFER_USAGE_DYNAMIC:
    return GL_DYNAMIC_DRAW;
  case GFX_BUFFER_USAGE_STREAM:
    return GL_STREAM_DRAW;
  }
  return GL_INVALID_USAGE;
}

static GLenum _gfx_gl_cubeface_target( int face_index ) {
  switch ( face_index ) {
  case 0:
    return GL_TEXTURE_CUBE_MAP_POSITIVE_X;
  case 1:
    return GL_TEXTURE_CUBE_MAP_NEGATIVE_X;
  case 2:
    return GL_TEXTURE_CUBE_MAP_POSITIVE_Y;
  case 3:
    return GL_TEXTURE_CUBE_MAP_NEGATIVE_Y;
  case 4:
    return GL_TEXTURE_CUBE_MAP_POSITIVE_Z;
  case 5:
    return GL_TEXTURE_CUBE_MAP_NEGATIVE_Z;
  default:
    return 0;
  }
}

static GLenum _gfx_gl_image_type_to_gl_target( int image_type, bool is_msaa ) {
  if ( is_msaa ) {
    switch ( image_type ) {
    case GFX_IMAGETYPE_2D:
      return GL_TEXTURE_2D_MULTISAMPLE;
    case GFX_IMAGETYPE_ARRAY:
      return GL_TEXTURE_2D_MULTISAMPLE_ARRAY;
    default:
      return 0;
    }
  } else {
    switch ( image_type ) {
    case GFX_IMAGETYPE_2D:
      return GL_TEXTURE_2D;
    case GFX_IMAGETYPE_CUBE:
      return GL_TEXTURE_CUBE_MAP;
    case GFX_IMAGETYPE_3D:
      return GL_TEXTURE_3D;
    case GFX_IMAGETYPE_ARRAY:
      return GL_TEXTURE_2D_ARRAY;
    default:
      return 0;
    }
  }
}

static GLenum _gfx_gl_pixel_format_to_gl_internalformat( int pixel_format ) {
  switch ( pixel_format ) {
  case GFX_PIXELFORMAT_R8:
    return GL_R8;
  case GFX_PIXELFORMAT_RG8:
    return GL_RG8;
  case GFX_PIXELFORMAT_RGBA8:
    return GL_RGBA8;
  case GFX_PIXELFORMAT_BGRA8:
    return GL_RGBA8;
  case GFX_PIXELFORMAT_R16F:
    return GL_R16F;
  case GFX_PIXELFORMAT_RG16F:
    return GL_RG16F;
  case GFX_PIXELFORMAT_RGBA16F:
    return GL_RGBA16F;
  case GFX_PIXELFORMAT_R32F:
    return GL_R32F;
  case GFX_PIXELFORMAT_RG32F:
    return GL_RG32F;
  case GFX_PIXELFORMAT_RGBA32F:
    return GL_RGBA32F;
  case GFX_PIXELFORMAT_DEPTH:
    return GL_DEPTH_COMPONENT24;
  case GFX_PIXELFORMAT_DEPTH_STENCIL:
    return GL_DEPTH24_STENCIL8;
  case GFX_PIXELFORMAT_SRGB8A8:
    return GL_SRGB8_ALPHA8;
  default:
    return 0;
  }
}

static GLenum _gfx_gl_pixel_format_to_gl_format( int pixel_format ) {
  switch ( pixel_format ) {
  case GFX_PIXELFORMAT_R8:
  case GFX_PIXELFORMAT_R16F:
  case GFX_PIXELFORMAT_R32F:
    return GL_RED;
  case GFX_PIXELFORMAT_RG8:
  case GFX_PIXELFORMAT_RG16F:
  case GFX_PIXELFORMAT_RG32F:
    return GL_RG;
  case GFX_PIXELFORMAT_RGBA8:
  case GFX_PIXELFORMAT_RGBA16F:
  case GFX_PIXELFORMAT_RGBA32F:
  case GFX_PIXELFORMAT_SRGB8A8:
    return GL_RGBA;
  case GFX_PIXELFORMAT_BGRA8:
    return GL_BGRA;
  case GFX_PIXELFORMAT_DEPTH:
    return GL_DEPTH_COMPONENT;
  case GFX_PIXELFORMAT_DEPTH_STENCIL:
    return GL_DEPTH_STENCIL;
  default:
    return 0;
  }
}

static GLenum _gfx_gl_pixel_format_to_gl_type( int pixel_format ) {
  switch ( pixel_format ) {
  case GFX_PIXELFORMAT_R8:
  case GFX_PIXELFORMAT_RG8:
  case GFX_PIXELFORMAT_RGBA8:
  case GFX_PIXELFORMAT_BGRA8:
  case GFX_PIXELFORMAT_SRGB8A8:
    return GL_UNSIGNED_BYTE;
  case GFX_PIXELFORMAT_R16F:
  case GFX_PIXELFORMAT_RG16F:
  case GFX_PIXELFORMAT_RGBA16F:
    return GL_HALF_FLOAT;
  case GFX_PIXELFORMAT_R32F:
  case GFX_PIXELFORMAT_RG32F:
  case GFX_PIXELFORMAT_RGBA32F:
    return GL_FLOAT;
  case GFX_PIXELFORMAT_DEPTH:
    return GL_UNSIGNED_INT;
  case GFX_PIXELFORMAT_DEPTH_STENCIL:
    return GL_UNSIGNED_INT_24_8;
  default:
    return 0;
  }
}

static GLenum _gfx_gl_min_filter( gfx_filter min_filter,
                                  gfx_filter mipmap_filter ) {
  switch ( min_filter ) {
  case GFX_FILTER_NEAREST: {
    switch ( mipmap_filter ) {
    case GFX_FILTER_NEAREST:
      return GL_NEAREST_MIPMAP_NEAREST;
    case GFX_FILTER_LINEAR:
      return GL_NEAREST_MIPMAP_LINEAR;
    }
  }
  case GFX_FILTER_LINEAR: {
    switch ( mipmap_filter ) {
    case GFX_FILTER_NEAREST:
      return GL_LINEAR_MIPMAP_NEAREST;
    case GFX_FILTER_LINEAR:
      return GL_LINEAR_MIPMAP_LINEAR;
    }
  }
  default:
    return (GLenum)0;
  }
}

static GLenum _gfx_gl_mag_filter( gfx_filter mag_filter ) {
  return mag_filter == GFX_FILTER_NEAREST ? GL_NEAREST : GL_LINEAR;
}

static GLenum _gfx_gl_wrap( gfx_wrap w ) {
  switch ( w ) {
  case GFX_WRAP_CLAMP_TO_EDGE:
    return GL_CLAMP_TO_EDGE;
  case GFX_WRAP_CLAMP_TO_BORDER:
    return GL_CLAMP_TO_BORDER;
  case GFX_WRAP_REPEAT:
    return GL_REPEAT;
  case GFX_WRAP_MIRRORED_REPEAT:
    return GL_MIRRORED_REPEAT;
  default:
    return (GLenum)0;
  }
}

static GLenum _gfx_gl_compare_func( gfx_compare_func compare ) {
  switch ( compare ) {
  case GFX_COMPARE_NEVER:
    return GL_NEVER;
  case GFX_COMPARE_LESS:
    return GL_LESS;
  case GFX_COMPARE_EQUAL:
    return GL_EQUAL;
  case GFX_COMPARE_LEQUAL:
    return GL_LEQUAL;
  case GFX_COMPARE_GREATER:
    return GL_GREATER;
  case GFX_COMPARE_NEQUAL:
    return GL_NOTEQUAL;
  case GFX_COMPARE_GEQUAL:
    return GL_GEQUAL;
  case GFX_COMPARE_ALWAYS:
    return GL_ALWAYS;
  default:
    return (GLenum)0;
  }
}

static size_t _gfx_gl_bytes_per_pixel( gfx_pixel_format fmt ) {
  switch ( fmt ) {
  case GFX_PIXELFORMAT_R8:
    return 1;
  case GFX_PIXELFORMAT_RG8:
    return 2;
  case GFX_PIXELFORMAT_RGBA8:
    return 4;
  case GFX_PIXELFORMAT_BGRA8:
    return 4;
  case GFX_PIXELFORMAT_R16F:
    return 2;
  case GFX_PIXELFORMAT_RG16F:
    return 4;
  case GFX_PIXELFORMAT_RGBA16F:
    return 8;
  case GFX_PIXELFORMAT_R32F:
    return 4;
  case GFX_PIXELFORMAT_RG32F:
    return 8;
  case GFX_PIXELFORMAT_RGBA32F:
    return 16;
  case GFX_PIXELFORMAT_DEPTH:
    return 4; // typically 32-bit float depth
  case GFX_PIXELFORMAT_DEPTH_STENCIL:
    return 4; // 24+8 bits
  case GFX_PIXELFORMAT_SRGB8A8:
    return 4;
  case GFX_PIXELFORMAT_INVALID:
  case GFX_PIXELFORMAT_NONE:
  default:
    return 0;
  }
}

GLenum _gfx_gl_blend_factor( gfx_blend_factor f ) {
  switch ( f ) {
  case GFX_BLEND_ZERO:
    return GL_ZERO;
  case GFX_BLEND_ONE:
    return GL_ONE;
  case GFX_BLEND_SRC_COLOR:
    return GL_SRC_COLOR;
  case GFX_BLEND_ONE_MINUS_SRC_COLOR:
    return GL_ONE_MINUS_SRC_COLOR;
  case GFX_BLEND_SRC_ALPHA:
    return GL_SRC_ALPHA;
  case GFX_BLEND_ONE_MINUS_SRC_ALPHA:
    return GL_ONE_MINUS_SRC_ALPHA;
  case GFX_BLEND_DST_COLOR:
    return GL_DST_COLOR;
  case GFX_BLEND_ONE_MINUS_DST_COLOR:
    return GL_ONE_MINUS_DST_COLOR;
  case GFX_BLEND_DST_ALPHA:
    return GL_DST_ALPHA;
  case GFX_BLEND_ONE_MINUS_DST_ALPHA:
    return GL_ONE_MINUS_DST_ALPHA;
  case GFX_BLEND_SRC_ALPHA_SATURATED:
    return GL_SRC_ALPHA_SATURATE;
  case GFX_BLEND_BLEND_COLOR:
    return GL_CONSTANT_COLOR;
  case GFX_BLEND_ONE_MINUS_BLEND_COLOR:
    return GL_ONE_MINUS_CONSTANT_COLOR;
  case GFX_BLEND_BLEND_ALPHA:
    return GL_CONSTANT_ALPHA;
  case GFX_BLEND_ONE_MINUS_BLEND_ALPHA:
    return GL_ONE_MINUS_CONSTANT_ALPHA;
  default:
    return 0;
  }
}

GLenum _gfx_gl_blend_op( gfx_blend_operation op ) {
  switch ( op ) {
  case GFX_BLEND_ADD:
    return GL_FUNC_ADD;
  case GFX_BLEND_SUBTRACT:
    return GL_FUNC_SUBTRACT;
  case GFX_BLEND_REVERSE_SUBTRACT:
    return GL_FUNC_REVERSE_SUBTRACT;
  case GFX_BLEND_MIN:
    return GL_MIN;
  case GFX_BLEND_MAX:
    return GL_MAX;
  default:
    return 0;
  }
}

void _gfx_gl_bind_texture( const _gfx_image_t *image, GLenum gl_attachment,
                           GLuint mip_level, GLuint layer ) {
  GFX_UNUSED( image );
  GFX_UNUSED( gl_attachment );
  GFX_ASSERT( image );

  const GLuint gl_target = image->gl_target;
  const GLuint gl_texture = image->gl_texture;

  GFX_ASSERT( image->width > 0 );
  GFX_ASSERT( image->height > 0 );
  GFX_ASSERT( gl_texture != 0 );

  GFX_ASSERT( glIsTexture( gl_texture ) ); // texture exists
  GFX_ASSERT( mip_level >= 0 );            // mip must be >= 0

  switch ( image->image_type ) {
  case GFX_IMAGETYPE_2D: {
    glFramebufferTexture2D( GL_FRAMEBUFFER, gl_attachment, gl_target,
                            gl_texture, mip_level );
    _GFX_CHECK_GL_ERROR();
    break;
  }
  case GFX_IMAGETYPE_CUBE: {
    glFramebufferTexture2D( GL_FRAMEBUFFER, gl_attachment,
                            _gfx_gl_cubeface_target( layer ), gl_texture,
                            mip_level );
    _GFX_CHECK_GL_ERROR();
    break;
  }
  default: {
    glFramebufferTextureLayer( GL_FRAMEBUFFER, gl_attachment, gl_texture,
                               mip_level, layer );
    _GFX_CHECK_GL_ERROR();
    break;
  }
  }
}

void _gfx_gl_unbind_texture( GLenum gl_attachment ) {
  glFramebufferTexture2D( GL_FRAMEBUFFER, gl_attachment, GL_TEXTURE_2D, 0, 0 );
  _GFX_CHECK_GL_ERROR();
}

void _gfx_gl_set_default_gl_state( void ) {
  _gfx_gl_state->is_swapchain = false;
  _gfx_gl_state->render_pipeline = NULL;

  glFrontFace( GL_CCW );
  _GFX_CHECK_GL_ERROR();

  glDepthMask( GL_FALSE );
  _GFX_CHECK_GL_ERROR();
}

_gfx_buffer_t *_gfx_gl_buffer_defaults( _gfx_buffer_t *buf,
                                        const gfx_buffer_desc *desc ) {
  GFX_UNUSED( buf );
  GFX_UNUSED( desc );
  GFX_ASSERT( buf );
  GFX_ASSERT( desc );

  *buf = ( _gfx_buffer_t ){ 0 };

  buf->gl_buf = 0;

  return buf;
}

_gfx_buffer_t *_gfx_gl_create_buffer( _gfx_buffer_t *buf,
                                      const gfx_buffer_desc *desc ) {
  GFX_UNUSED( buf );
  GFX_ASSERT( buf );

  buf = _gfx_gl_buffer_defaults( buf, desc );

  const GLenum gl_target = _gfx_gl_target( desc->type );
  const GLenum gl_usage = _gfx_gl_usage( desc->usage );

  GLuint gl_buf = 0;
  glGenBuffers( 1, &gl_buf );
  _GFX_CHECK_GL_ERROR();

  glBindBuffer( gl_target, gl_buf );
  _GFX_CHECK_GL_ERROR();

  glBufferData( gl_target, desc->size, desc->data, gl_usage );
  _GFX_CHECK_GL_ERROR();

  glBindBuffer( gl_target, 0 );
  _GFX_CHECK_GL_ERROR();

  buf->gl_buf = gl_buf;

  return buf;
}

void _gfx_gl_destroy_buffer( _gfx_buffer_t *buf ) {
  GFX_UNUSED( buf );
  GFX_ASSERT( buf );

  glDeleteBuffers( 1, &buf->gl_buf );
  _GFX_CHECK_GL_ERROR();

  *buf = ( _gfx_buffer_t ){ 0 };
}

_gfx_image_t *_gfx_gl_create_image( _gfx_image_t *img,
                                    const gfx_image_desc *desc ) {
  GFX_UNUSED( img );
  GFX_UNUSED( desc );
  GFX_ASSERT( img );
  GFX_ASSERT( desc );

  const bool is_msaa = desc->sample_count > 1;

  GLenum target = _gfx_gl_image_type_to_gl_target( desc->image_type, is_msaa );
  GFX_ASSERT( target != 0 );

  GLuint gl_tex = 0;
  glGenTextures( 1, &gl_tex );
  _GFX_CHECK_GL_ERROR();
  GFX_ASSERT( gl_tex != 0 );

  glBindTexture( target, gl_tex );
  _GFX_CHECK_GL_ERROR();

  GLenum internalformat =
    _gfx_gl_pixel_format_to_gl_internalformat( desc->pixel_format );
  GFX_ASSERT( internalformat != 0 );
  GLenum format = _gfx_gl_pixel_format_to_gl_format( desc->pixel_format );
  GFX_ASSERT( format != 0 );
  GLenum type = _gfx_gl_pixel_format_to_gl_type( desc->pixel_format );
  GFX_ASSERT( type != 0 );

  const int num_slices = desc->image_type == GFX_IMAGETYPE_CUBE ? 6 : 1;

  int max_dim = desc->width > desc->height ? desc->width : desc->height;
  int num_mips = 1 + (int)floor( log2( (double)max_dim ) );

  const GLsizei image_w = desc->width;
  const GLsizei image_h = desc->height;
  const GLsizei image_depth = num_slices;

  // Allocate storage for image
  if ( is_msaa ) {
    GFX_ASSERT( desc->sample_count > 1 );
    GLboolean fixedsamplelocations = GL_TRUE;
    switch ( desc->image_type ) {
    case GFX_IMAGETYPE_2D:
    case GFX_IMAGETYPE_CUBE: {
      glTexStorage2DMultisample( target, desc->sample_count, internalformat,
                                 image_w, image_h, fixedsamplelocations );
      _GFX_CHECK_GL_ERROR();
      break;
    }
    case GFX_IMAGETYPE_3D:
    case GFX_IMAGETYPE_ARRAY: {
      glTexStorage3DMultisample( target, desc->sample_count, internalformat,
                                 image_w, image_h, image_depth,
                                 fixedsamplelocations );
      _GFX_CHECK_GL_ERROR();
      break;
    }
    }
  } else {
    switch ( desc->image_type ) {
    case GFX_IMAGETYPE_2D:
    case GFX_IMAGETYPE_CUBE: {
      // Cube maps are treated as 6 layers of a 2D
      // texture in OpenGL, "glTexStorage2D" allocates
      // all 6 automatically if target is
      // GL_TEXTURE_CUBE_MAP
      glTexStorage2D( target, num_mips, internalformat, image_w, image_h );
      _GFX_CHECK_GL_ERROR();

      break;
    }
    case GFX_IMAGETYPE_3D:
    case GFX_IMAGETYPE_ARRAY: {
      // Arrays are width * height * num_layers
      glTexStorage3D( target, num_mips, internalformat, image_w, image_h,
                      image_depth );
      _GFX_CHECK_GL_ERROR();
      break;
    }
    }
  }

  // Upload image data
  if ( desc->data && !is_msaa ) {
    switch ( desc->image_type ) {
    case GFX_IMAGETYPE_2D: {
      glTexSubImage2D( target, 0, 0, 0, desc->width, desc->height, format, type,
                       desc->data );
      _GFX_CHECK_GL_ERROR();
      break;
    }
    case GFX_IMAGETYPE_CUBE: {
      const size_t face_size = (size_t)desc->width * desc->height *
                               _gfx_gl_bytes_per_pixel( desc->pixel_format );
      for ( int i = 0; i < 6; i++ ) {
        const GLenum gl_cubeface_target = GL_TEXTURE_CUBE_MAP_POSITIVE_X + i;
        const GLvoid *face_data = (const uint8_t *)desc->data + i * face_size;
        glTexSubImage2D( gl_cubeface_target, 0, 0, 0, desc->width, desc->height,
                         format, type, face_data );
        _GFX_CHECK_GL_ERROR();
      }
      break;
    }
    case GFX_IMAGETYPE_3D:
    case GFX_IMAGETYPE_ARRAY: {
      glTexSubImage3D( target, 0, 0, 0, 0, desc->width, desc->height,
                       num_slices, format, type, desc->data );
      _GFX_CHECK_GL_ERROR();
      break;
    }
    }

    glGenerateMipmap( target );
    _GFX_CHECK_GL_ERROR();
  }

  glBindTexture( target, 0 );
  _GFX_CHECK_GL_ERROR();

  img->is_swapchain = desc->is_swapchain;
  img->sample_count = desc->sample_count;
  img->pixel_format = desc->pixel_format;
  img->image_type = desc->image_type;
  img->width = desc->width;
  img->height = desc->height;
  img->num_slices = num_slices;
  img->num_mips = num_mips;
  img->gl_target = target;
  img->gl_texture = gl_tex;

  return img;
}

void _gfx_gl_destroy_image( _gfx_image_t *img ) {
  GFX_UNUSED( img );
  GFX_ASSERT( img );

  // Swapchain images are externally owned
  if ( !img->is_swapchain ) {
    if ( img->gl_texture != 0 ) {
      glDeleteTextures( 1, &img->gl_texture );
      _GFX_CHECK_GL_ERROR();
      img->gl_texture = 0;
    }
  }
}

_gfx_view_t *_gfx_gl_view_defaults( _gfx_view_t *view,
                                    const gfx_view_desc *desc ) {
  GFX_UNUSED( view );
  GFX_UNUSED( desc );
  GFX_ASSERT( view );
  GFX_ASSERT( desc );

  *view = ( _gfx_view_t ){ 0 };

  view->gl_tex_view = 0;

  GFX_ASSERT( desc->view_type != GFX_VIEWTYPE_INVALID );

  return view;
}

_gfx_view_t *_gfx_gl_create_view( _gfx_view_t *view,
                                  const gfx_view_desc *desc ) {
  GFX_UNUSED( view );
  GFX_UNUSED( desc );
  GFX_ASSERT( view );
  GFX_ASSERT( desc );

  view = _gfx_gl_view_defaults( view, desc );

  _gfx_image_t *img =
    _GFX_POOL_GET( _GFX_POOL_IMAGES, desc->image.id, _gfx_image_t );
  GFX_ASSERT( img );

  if ( desc->view_type == GFX_VIEWTYPE_TEXTURE ) {
    GLuint gl_tex_view = 0;
    glGenTextures( 1, &gl_tex_view );
    _GFX_CHECK_GL_ERROR();
    GFX_ASSERT( gl_tex_view != 0 );
    view->gl_tex_view = gl_tex_view;

    GLenum internalformat =
      _gfx_gl_pixel_format_to_gl_internalformat( img->pixel_format );
    GFX_ASSERT( internalformat != 0 );

    // https://wikis.khronos.org/opengl/GLAPI/glTextureView

    GLenum target = img->gl_target;
    GLuint origtexture = img->gl_texture;

    // Specifies lowest level of detail of the view.
    GLuint minlevel = 0;
    // Specifies the number of levels of detail to include in the view.
    GLuint numlevels = img->num_mips;
    // Specifies the index of the first layer to include in the view.
    GLuint minlayer = 0;
    // Specifies the number of layers to include in the view.
    GLuint numlayers = img->num_slices;

    glTextureView( gl_tex_view, target, origtexture, internalformat, minlevel,
                   numlevels, minlayer, numlayers );
    _GFX_CHECK_GL_ERROR();
  } else if ( desc->view_type == GFX_VIEWTYPE_COLOR_ATTACHMENT ||
              desc->view_type == GFX_VIEWTYPE_DEPTHSTENCIL_ATTACHMENT ) {
    // TODO:
    // create MSAA render buffer if MSAA textures are not supported
  } else if ( desc->view_type == GFX_VIEWTYPE_RESOLVE_ATTACHMENT ) {
    // Store current framebuffer binding (restored at end of block)
    GLuint gl_orig_fb;
    glGetIntegerv( GL_FRAMEBUFFER_BINDING, (GLint *)&gl_orig_fb );
    _GFX_CHECK_GL_ERROR();

    // Create MSAA resolve framebuffer
    glGenFramebuffers( 1, &view->gl_msaa_resolve_buffer );
    _GFX_CHECK_GL_ERROR();
    glBindFramebuffer( GL_FRAMEBUFFER, view->gl_msaa_resolve_buffer );
    _GFX_CHECK_GL_ERROR();

    GFX_ASSERT( img->sample_count == 1 );

    GLenum mip_level = 0; // TODO
    GLuint layer = 0;     // TODO
    _gfx_gl_bind_texture( img, GL_COLOR_ATTACHMENT0, mip_level, layer );

    // Setup color attachments for the framebuffer
    static const GLenum gl_draw_buf = GL_COLOR_ATTACHMENT0;
    glDrawBuffers( 1, &gl_draw_buf );
    _GFX_CHECK_GL_ERROR();

    _GFX_CHECK_GL_FRAMEBUFFER();

    // Bind original framebuffer
    glBindFramebuffer( GL_FRAMEBUFFER, gl_orig_fb );
    _GFX_CHECK_GL_ERROR();
  }

  view->image_ref = desc->image;
  view->rw_usage = desc->rw_usage;
  view->view_type = desc->view_type;

  return view;
}

void _gfx_gl_destroy_view( _gfx_view_t *view ) {
  GFX_UNUSED( view );
  GFX_ASSERT( view );

  if ( view->view_type == GFX_VIEWTYPE_TEXTURE ) {
    if ( view->gl_tex_view != 0 ) {
      glDeleteTextures( 1, &view->gl_tex_view );
      _GFX_CHECK_GL_ERROR();
      view->gl_tex_view = 0;
    }
  } else if ( view->view_type == GFX_VIEWTYPE_COLOR_ATTACHMENT ||
              view->view_type == GFX_VIEWTYPE_DEPTHSTENCIL_ATTACHMENT ) {

    // Deleter allocated renderbuffers or textures here...
  } else if ( view->view_type == GFX_VIEWTYPE_RESOLVE_ATTACHMENT ) {
    if ( view->gl_msaa_resolve_buffer != 0 ) {
      glDeleteFramebuffers( 1, &view->gl_msaa_resolve_buffer );
      _GFX_CHECK_GL_ERROR();
      view->gl_msaa_resolve_buffer = 0;
    }
  }

  // Clear references
  view->image_ref.id = 0;
  view->rw_usage = 0;
  view->view_type = 0;
}

void _gfx_gl_create_shader( _gfx_shader_t *shader,
                            const gfx_shader_desc *desc ) {
  if ( desc->has_vs ) {
    // TODO:
  }
}

void _gfx_gl_destroy_shader( _gfx_shader_t *shader ) {}

void _gfx_gl_rendering_begin_frame( void ) {}
void _gfx_gl_rendering_end_frame( void ) {}

void _gfx_gl_init_backend( const gfx_platform_environment_t *e ) {
  GFX_UNUSED( e );

  _GFX_CHECK_GL_ERROR();

  _gfx_gl_state = GFX_ALLOC( sizeof( _gfx_gl_state_t ) );
  GFX_ASSERT( _gfx_gl_state );

  // Initialize global vao
  glGenVertexArrays(
    1, &_gfx_gl_state->gl_vao ); // global mutable vertex array object
  _GFX_CHECK_GL_ERROR();

  glBindVertexArray( _gfx_gl_state->gl_vao );
  _GFX_CHECK_GL_ERROR();

  // Initialize global framebuffer
  glGenFramebuffers(
    1, &_gfx_gl_state->gl_framebuffer ); // global mutable framebuffer
  _GFX_CHECK_GL_ERROR();

  // Set defaults
  _gfx_gl_set_default_gl_state();

  _GFX_CHECK_GL_ERROR();
}

void _gfx_gl_shut_backend( void ) {
  // TODO:
}

#endif // GFX_OPENGL

#endif // GFX_OPENGL_H_
