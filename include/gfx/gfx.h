#ifndef GFX_H_
#define GFX_H_

#ifndef GFX_FILENAME
  #define GFX_FILENAME                                                         \
    (strrchr(__FILE__, '/') ? strrchr(__FILE__, '/') + 1 : __FILE__)
#endif

#ifndef GFX_ASSERT
  #include <stdio.h>
  #include <stdlib.h>

  #define GFX_ASSERT(condition)                                                \
    do {                                                                       \
      if (!(condition)) {                                                      \
        fprintf(stderr, "[ASSERT_FAIL] [%s, %s, %d] (%s)\n", GFX_FILENAME,     \
          __func__, __LINE__, #condition);                                     \
        abort();                                                               \
      }                                                                        \
    } while (0)
#endif

//#define GFX_IMPL
//#define GFX_DEBUG
//#define GFX_OPENGL_CORE

#include <string.h>  // logging the filename
#include <stddef.h>  // size_t
#include <stdbool.h> // bool
#include <stdint.h>  // uintXX_t

#include <vecmath.h>

// Compile-time constants
enum {
  GFX_MAX_VERTEX_ATTRIBUTES       = 16,
  GFX_MAX_VERTEXBUFFER_BINDSLOTS  = 8,
  GFX_MAX_STORAGEBUFFER_BINDSLOTS = 8,
  GFX_MAX_UNIFORMBLOCK_BINDSLOTS  = 8,
  GFX_MAX_UNIFORMBLOCK_MEMBERS    = 16,
  GFX_MAX_COLOR_ATTACHMENTS       = 8,
  GFX_MAX_VIEW_BINDSLOTS          = 32,
  GFX_MAX_SAMPLER_BINDSLOTS       = 12,
  GFX_MAX_SHADER_TEXTURE_SAMPLERS = 32,
  GFX_MAX_SHADER_IMAGES           = 32,
  GFX_MAX_MIPMAPS                 = 16,
};

// Resource handles

typedef struct _gfx_buffer {
  uint32_t id;
} gfx_buffer;

typedef struct _gfx_shader {
  uint32_t id;
} gfx_shader;

typedef struct _gfx_pipeline {
  uint32_t id;
} gfx_pipeline;

typedef struct _gfx_image {
  uint32_t id;
} gfx_image;

typedef struct _gfx_view {
  uint32_t id;
} gfx_view;

typedef struct _gfx_sampler {
  uint32_t id;
} gfx_sampler;

// Public Types

typedef enum _gfx_pixel_format {
  GFX_PIXELFORMAT_INVALID,
  GFX_PIXELFORMAT_NONE,

  GFX_PIXELFORMAT_R8,
  GFX_PIXELFORMAT_RG8,
  GFX_PIXELFORMAT_RGBA8,
  GFX_PIXELFORMAT_BGRA8,

  GFX_PIXELFORMAT_R16F,
  GFX_PIXELFORMAT_RG16F,
  GFX_PIXELFORMAT_RGBA16F,

  GFX_PIXELFORMAT_R32F,
  GFX_PIXELFORMAT_RG32F,
  GFX_PIXELFORMAT_RGBA32F,

  GFX_PIXELFORMAT_DEPTH,
  GFX_PIXELFORMAT_DEPTH_STENCIL,

  GFX_PIXELFORMAT_SRGB8A8
} gfx_pixel_format;

typedef enum _gfx_image_type {
  GFX_IMAGETYPE_2D,
  GFX_IMAGETYPE_CUBE,
  GFX_IMAGETYPE_3D,
  GFX_IMAGETYPE_ARRAY,
} gfx_image_type;

typedef enum _gfx_view_type {
  GFX_VIEWTYPE_INVALID,
  GFX_VIEWTYPE_STORAGEBUFFER,
  GFX_VIEWTYPE_STORAGEIMAGE,
  GFX_VIEWTYPE_TEXTURE,
  GFX_VIEWTYPE_COLOR_ATTACHMENT,
  GFX_VIEWTYPE_RESOLVE_ATTACHMENT,
  GFX_VIEWTYPE_DEPTHSTENCIL_ATTACHMENT,
} gfx_view_type;

typedef enum _gfx_face_winding {
  GFX_FACEWIND_INVALID,
  GFX_FACEWIND_CCW,
  GFX_FACEWIND_CW
} gfx_face_winding;

typedef enum _gfx_cull_mode {
  GFX_CULL_NONE,
  GFX_CULL_FRONT,
  GFX_CULL_BACK
} gfx_cull;

typedef enum _gfx_compare_func {
  GFX_COMPARE_NEVER,
  GFX_COMPARE_LESS,
  GFX_COMPARE_EQUAL,
  GFX_COMPARE_LEQUAL,
  GFX_COMPARE_GREATER,
  GFX_COMPARE_NEQUAL,
  GFX_COMPARE_GEQUAL,
  GFX_COMPARE_ALWAYS
} gfx_compare_func;

// vertex layout state
// vertex attr state
// stencil face state
// color target state

typedef struct _gfx_depth {
  bool is_test;
  bool is_write;
  gfx_pixel_format pixel_format;
  gfx_compare_func compare_func;
} gfx_depth;

typedef enum _gfx_blend_factor {
  GFX_BLEND_FACTOR_INVALID,
  GFX_BLEND_ZERO,
  GFX_BLEND_ONE,
  GFX_BLEND_SRC_COLOR,
  GFX_BLEND_ONE_MINUS_SRC_COLOR,
  GFX_BLEND_SRC_ALPHA,
  GFX_BLEND_ONE_MINUS_SRC_ALPHA,
  GFX_BLEND_DST_COLOR,
  GFX_BLEND_ONE_MINUS_DST_COLOR,
  GFX_BLEND_DST_ALPHA,
  GFX_BLEND_ONE_MINUS_DST_ALPHA,
  GFX_BLEND_SRC_ALPHA_SATURATED,
  GFX_BLEND_BLEND_COLOR,
  GFX_BLEND_ONE_MINUS_BLEND_COLOR,
  GFX_BLEND_BLEND_ALPHA,
  GFX_BLEND_ONE_MINUS_BLEND_ALPHA
} gfx_blend_factor;

typedef enum _gfx_blend_operation {
  GFX_BLEND_OPERATION_INVALID,
  GFX_BLEND_ADD,
  GFX_BLEND_SUBTRACT,
  GFX_BLEND_REVERSE_SUBTRACT,
  GFX_BLEND_MIN,
  GFX_BLEND_MAX
} gfx_blend_operation;

typedef struct _gfx_blend {
  bool enabled;
  // gfx_blend_factor factor;
  // gfx_blend_operation operation;

  gfx_blend_factor src_factor_rgb;
  gfx_blend_factor dst_factor_rgb;
  gfx_blend_operation op_rgb;
  gfx_blend_factor src_factor_alpha;
  gfx_blend_factor dst_factor_alpha;
  gfx_blend_operation op_alpha;
} gfx_blend;

typedef struct _gfx_env_glcore {
  gfx_pixel_format color_format;
  gfx_pixel_format depth_format;
  uint16_t sample_count;
} gfx_env_glcore;

typedef struct gfx_env_vulkan {
  void *todo;
} gfx_env_vulkan;

typedef struct _gfx_env {
  gfx_env_glcore opengl;
  gfx_env_vulkan vulkan;
} gfx_env;

typedef struct _gfx_config {
  uint16_t buffer_pool_size;
  uint16_t image_pool_size;
  uint16_t view_pool_size;
  uint16_t sampler_pool_size;
  uint16_t shader_pool_size;
  uint16_t pipeline_pool_size;
  gfx_env env;
} gfx_config;

typedef enum _gfx_buffer_type {
  GFX_TYPE_VERTEX,
  GFX_TYPE_INDEX,
  GFX_TYPE_STORAGE,
} gfx_buffer_type;

typedef enum _gfx_buffer_usage {
  GFX_USAGE_STATIC,
  GFX_USAGE_DYNAMIC,
  GFX_USAGE_STREAM,
} gfx_buffer_usage;

typedef enum _gfx_readwrite_usage {
  GFX_READ_WRITE,
  GFX_READ_ONLY,
  GFX_WRITE_ONLY,
} gfx_readwrite_usage;

typedef enum _gfx_filter {
  GFX_FILTER_NEAREST,
  GFX_FILTER_LINEAR,
} gfx_filter;

typedef enum _gfx_wrap {
  GFX_WRAP_REPEAT,
  GFX_WRAP_CLAMP_TO_EDGE,
  GFX_WRAP_CLAMP_TO_BORDER,
  GFX_WRAP_MIRRORED_REPEAT,
} gfx_wrap;

typedef enum _gfx_vertex_format {
  GFX_VERTEX_FORMAT_INVALID,
  GFX_VERTEX_FORMAT_FLOAT,
  GFX_VERTEX_FORMAT_VEC2,
  GFX_VERTEX_FORMAT_VEC3,
  GFX_VERTEX_FORMAT_VEC4,
  GFX_VERTEX_FORMAT_INT,
} gfx_vertex_format;

typedef enum _gfx_vertex_step {
  GFX_VERTEXSTEP_PER_VERTEX,
  GFX_VERTEXSTEP_PER_INSTANCE,
} gfx_vertex_step;

typedef enum _gfx_uniform_format {
  GFX_UNIFORM_FORMAT_INVALID,
  GFX_UNIFORM_FORMAT_FLOAT,
  GFX_UNIFORM_FORMAT_FLOAT2,
  GFX_UNIFORM_FORMAT_FLOAT3,
  GFX_UNIFORM_FORMAT_FLOAT4,
  GFX_UNIFORM_FORMAT_INT,
  GFX_UNIFORM_FORMAT_INT2,
  GFX_UNIFORM_FORMAT_INT3,
  GFX_UNIFORM_FORMAT_INT4,
  GFX_UNIFORM_FORMAT_MAT4,
} gfx_uniform_format;

typedef enum _gfx_primitive_format {
  GFX_PRIMITIVE_INVALID,
  GFX_PRIMITIVE_POINTS,
  GFX_PRIMITIVE_LINES,
  GFX_PRIMITIVE_LINE_STRIP,
  GFX_PRIMITIVE_LINE_LOOP,
  GFX_PRIMITIVE_TRIANGLES,
  GFX_PRIMITIVE_TRIANGLE_STRIP,
} gfx_primitive_type;

typedef enum _gfx_index_format {
  GFX_INDEX_FORMAT_NONE,
  GFX_INDEX_FORMAT_UINT16,
  GFX_INDEX_FORMAT_UINT32,
} gfx_index_format;

typedef enum _gfx_shader_stage {
  GFX_STAGE_INVALID,
  GFX_STAGE_VERTEX,
  GFX_STAGE_FRAGMENT,
  GFX_STAGE_COMPUTE,
} gfx_shader_stage;

typedef struct _gfx_texture_sampler {
  const char *glsl_name;
  gfx_shader_stage stage;
  int view_slot;
  int sampler_slot;
} gfx_texture_sampler;

typedef struct _gfx_shader_storage {
  // const char *glsl_name;
  gfx_shader_stage stage;
  gfx_readwrite_usage access;
  // gfx_buffer_usage usage;
} gfx_shader_storage;

typedef struct _gfx_shader_image {
  const char *glsl_name;
  gfx_shader_stage stage;
  // int view_slot;
} gfx_shader_image;

typedef struct _gfx_vertex_layout {
  int stride;
  gfx_vertex_step step_func;
  int step_rate;
} gfx_vertex_layout;

typedef struct _gfx_vertex_shader_attribute {
  const char *glsl_name; // Temporary solution, until there is a system to
                         // automatically map these
  gfx_vertex_format format;
} gfx_vertex_shader_attribute;

typedef struct _gfx_vertex_pipeline_attribute {
  gfx_vertex_format format;
} gfx_vertex_pipeline_attribute;

typedef struct _gfx_glsl_uniform {
  const char *glsl_name;
  gfx_uniform_format format;
  uint16_t array_count;
} gfx_glsl_uniform;

typedef struct _gfx_uniform_block {
  gfx_shader_stage stage;
  gfx_buffer_usage usage;
  uint32_t size;
  // gfx_glsl_uniform glsl_uniforms[GFX_MAX_UNIFORMBLOCK_MEMBERS];
} gfx_uniform_block;

typedef struct _gfx_opengl_swapchain {
  uint32_t framebuffer;
} gfx_opengl_swapchain;

typedef struct _gfx_swapchain {
  gfx_opengl_swapchain opengl;
} gfx_swapchain;

typedef struct _gfx_bindings {
  gfx_buffer vertex_buffer;
  gfx_buffer index_buffer;
  gfx_buffer storage_buffers[GFX_MAX_STORAGEBUFFER_BINDSLOTS];
  gfx_view views[GFX_MAX_VIEW_BINDSLOTS];
  gfx_sampler samplers[GFX_MAX_SAMPLER_BINDSLOTS];
} gfx_bindings;

typedef struct _gfx_uniforms {
  int uniform_buffer_slot;
  const void *data;
  size_t size;
} gfx_uniforms;

typedef struct _gfx_attachments {
  gfx_view colors[GFX_MAX_COLOR_ATTACHMENTS];
  gfx_view resolves[GFX_MAX_COLOR_ATTACHMENTS];
  gfx_view depth_stencil;

} gfx_attachments;

typedef struct _gfx_pass {
  bool is_compute;
  int width;
  int height;
  gfx_pixel_format color_format;
  gfx_pixel_format depth_format;
  gfx_attachments attachments;
  gfx_swapchain swapchain;
} gfx_pass;

typedef struct _gfx_compute {
  gfx_shader shader;
  int local_size_x;
  int local_size_y;
  int local_size_z;
} gfx_compute;

// Function Description Structs

typedef struct _gfx_buffer_desc {
  const void *data;
  size_t size;
  gfx_buffer_type type;
  gfx_buffer_usage usage;
} gfx_buffer_desc;

typedef struct _gfx_shader_desc {
  const char *compute;
  const char *vert;
  const char *frag;
  gfx_vertex_shader_attribute attributes[GFX_MAX_VERTEX_ATTRIBUTES];
  gfx_texture_sampler texture_samplers[GFX_MAX_SHADER_TEXTURE_SAMPLERS];
  gfx_uniform_block uniform_blocks[GFX_MAX_UNIFORMBLOCK_BINDSLOTS];
  gfx_shader_storage storage_buffers[GFX_MAX_STORAGEBUFFER_BINDSLOTS];
  gfx_shader_image images[GFX_MAX_SHADER_IMAGES];
} gfx_shader_desc;

typedef struct _gfx_color_target_state {
  gfx_pixel_format pixel_format;
  // gfx_color_mask write_mask;
  gfx_blend blend;
} gfx_color_target_state;

typedef struct _gfx_pipeline_desc {
  bool is_compute;
  gfx_shader shader;
  gfx_vertex_pipeline_attribute attributes[GFX_MAX_VERTEX_ATTRIBUTES];
  gfx_primitive_type primitive;
  gfx_index_format index;
  gfx_color_target_state colors[GFX_MAX_COLOR_ATTACHMENTS];
  gfx_depth depth;
  gfx_cull cull;
  bool alpa_to_coverage;
  bool sample_shading;
  float min_sample_shading;
  bool polygon_offset;
  float polygon_offset_factor;
  float polygon_offset_units;

} gfx_pipeline_desc;

typedef struct _gfx_image_desc {
  const void *data;
  size_t size;
  int width;
  int height;
  int sample_count;
  gfx_image_type image_type;
  gfx_pixel_format pixel_format;
} gfx_image_desc;

typedef struct _gfx_view_desc {
  gfx_image image;
  gfx_view_type view_type;
  gfx_readwrite_usage rw_usage;
} gfx_view_desc;

typedef struct _gfx_sampler_desc {
  gfx_filter min_filter;
  gfx_filter mag_filter;
  gfx_filter mipmap_filter;
  gfx_wrap wrap_u;
  gfx_wrap wrap_v;
  gfx_wrap wrap_w;
  float min_lod;
  float max_lod;
  gfx_compare_func tex_compare;
  uint32_t max_anistropy;

  // wrap mode
  // border color
  // compare func
} gfx_sampler_desc;

// Public API

gfx_buffer gfx_make_buf(const gfx_buffer_desc *desc);
gfx_image gfx_make_image(const gfx_image_desc *desc);
gfx_view gfx_make_view(const gfx_view_desc *desc);
gfx_sampler gfx_make_sampler(const gfx_sampler_desc *desc);
gfx_shader gfx_make_shader(const gfx_shader_desc *desc);
gfx_pipeline gfx_make_pipeline(const gfx_pipeline_desc *desc);

void gfx_begin_pass(const gfx_pass *pass);
void gfx_end_pass(const gfx_pass *pass);
void gfx_use_pipeline(const gfx_pipeline *pip);
void gfx_use_bindings(const gfx_bindings *binds);
void gfx_use_uniforms(
  const int uniform_block_slot, const void *data, size_t size);
void gfx_dispatch(int num_groups_x, int num_groups_y, int num_groups_z);
void gfx_draw(
  uint32_t base_element, uint32_t num_elements, uint32_t num_instances);
void gfx_flush(void);

void gfx_init(const gfx_config *cfg);
void gfx_shut(void);

// Implementation

#ifdef GFX_IMPL

  #if !(defined(GFX_OPENGL_CORE) || defined(GFX_VULKAN))
    #error "No backend selected. Define GFX_OPENGL_CORE or GFX_VULKAN."
  #endif
  #if (defined(GFX_OPENGL_CORE) && defined(GFX_VULKAN))
    #error "Only one backend can be defined at a time."
  #endif

  #include <stdlib.h> // malloc, free
  #include <stdarg.h> // va_list...
  #include <stdio.h>  // printf

  #if defined(GFX_OPENGL_CORE)
    #include <glad/glad.h>
  #endif

// Logging

typedef enum {
  _GFX_LOG_LEVEL_DEBUG,
  _GFX_LOG_LEVEL_SUCCESS,
  _GFX_LOG_LEVEL_WARNING,
  _GFX_LOG_LEVEL_ERROR,
  _GFX_LOG_LEVEL_LEN
} _gfx_log_level;

static char *LOG_TYPE_STR[_GFX_LOG_LEVEL_LEN] = {
  "DEBUG",
  "SUCCESS",
  "WARNING",
  "ERROR",
};

void _gfx_log(_gfx_log_level level, const char *file, const char *func_name,
  uint32_t line, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);

  printf("[%s] [%s, %s, %u] ", LOG_TYPE_STR[level], file, func_name, line);

  vfprintf(stdout, fmt, args);
  printf("\n");

  va_end(args);
}

  #define _GFX_LOG_DEBUG(...)                                                  \
    _gfx_log(                                                                  \
      _GFX_LOG_LEVEL_DEBUG, GFX_FILENAME, __func__, __LINE__, __VA_ARGS__)

  #define _GFX_LOG_SUCCESS(...)                                                \
    _gfx_log(                                                                  \
      _GFX_LOG_LEVEL_SUCCESS, GFX_FILENAME, __func__, __LINE__, __VA_ARGS__)

  #define _GFX_LOG_WARN(...)                                                   \
    _gfx_log(                                                                  \
      _GFX_LOG_LEVEL_WARNING, GFX_FILENAME, __func__, __LINE__, __VA_ARGS__)

  #define _GFX_LOG_ERR(...)                                                    \
    _gfx_log(                                                                  \
      _GFX_LOG_LEVEL_ERROR, GFX_FILENAME, __func__, __LINE__, __VA_ARGS__)

  // Memory Pooling

  #define GFX_INVALID_ID 0
  #define GFX_POOL_MAX_CHUNKS 1024

typedef struct {
  void *pool;        // raw memory for blocks
  size_t block_size; // size of each block
  uint32_t free_list[GFX_POOL_MAX_CHUNKS];
  uint8_t alive[GFX_POOL_MAX_CHUNKS]; // allocation state
  uint32_t free_count;
  uint32_t size; // number of chunks
} _gfx_mem_pool_t;

// initialize pool
// block_size = size of the struct you want to store
// total_chunks = number of elements in the pool
void _gfx_mem_pool_init(
  _gfx_mem_pool_t *mp, size_t block_size, uint32_t total_chunks) {
  if (total_chunks > GFX_POOL_MAX_CHUNKS)
    total_chunks = GFX_POOL_MAX_CHUNKS;

  mp->size       = total_chunks;
  mp->block_size = block_size;
  mp->free_count = total_chunks;

  // allocate memory for the pool
  mp->pool = malloc(block_size * total_chunks);
  if (!mp->pool) {
    fprintf(stderr, "Failed to allocate pool memory\n");
    mp->size       = 0;
    mp->free_count = 0;
    return;
  }

  // initialize free list IDs (start at 1) and alive flags
  for (uint32_t i = 0; i < total_chunks; i++) {
    mp->free_list[i] = i + 1; // IDs 1..size
    mp->alive[i]     = 0;
  }
}

// reset pool (all slots free, IDs start at 1 again)
void _gfx_mem_pool_reset(_gfx_mem_pool_t *mp) {
  mp->free_count = mp->size;
  for (uint32_t i = 0; i < mp->size; i++) {
    mp->free_list[i] = i + 1;
    mp->alive[i]     = 0;
  }
}

// allocate a slot and return its ID (1..size), or 0 if pool is full
uint32_t _gfx_pool_alloc(_gfx_mem_pool_t *mp) {
  if (mp->free_count == 0)
    return GFX_INVALID_ID;

  uint32_t id       = mp->free_list[--mp->free_count];
  mp->alive[id - 1] = 1; // mark slot alive
  return id;
}

// free a previously allocated slot by ID
void _gfx_pool_free(_gfx_mem_pool_t *mp, uint32_t id) {
  if (id == GFX_INVALID_ID || id > mp->size || !mp->alive[id - 1])
    return;
  mp->alive[id - 1]               = 0;
  mp->free_list[mp->free_count++] = id;
}

// get a pointer to the allocated struct by ID
void *_gfx_pool_ptr(_gfx_mem_pool_t *mp, uint32_t id) {
  if (id == GFX_INVALID_ID || id > mp->size || !mp->alive[id - 1])
    return NULL;
  return (uint8_t *)mp->pool + (id - 1) * mp->block_size;
}

// destroy pool
void _gfx_mem_pool_destroy(_gfx_mem_pool_t *mp) {
  free(mp->pool);
  mp->pool       = NULL;
  mp->size       = 0;
  mp->free_count = 0;
}
  // Backend Specific Implementations

  #if defined(GFX_OPENGL_CORE)

    #if defined(GFX_DEBUG)

void _gfx_check_gl_error(const char *func_name, uint32_t line) {
  GLenum error_code = 0;
  while ((error_code = glGetError()) != GL_NO_ERROR) {
    char *error;
    switch (error_code) {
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

    _GFX_LOG_ERR("[OpenGL][%s, %i]\n"
                 "   Code: %i, Str: %s",
      func_name, line, error_code, error);
    GFX_ASSERT(error_code == 0);
  }
}
      #define _GFX_CHECK_GL_ERROR() _gfx_check_gl_error(__FUNCTION__, __LINE__)

void _gfx_check_gl_shader_error(
  GLuint shader, GLenum status_code, const char *func_name, uint32_t line) {
  int success;
  char log_buffer[512];

  glGetShaderiv(shader, status_code, &success);
  _GFX_CHECK_GL_ERROR();
  if (!success) {
    glGetShaderInfoLog(shader, 512, NULL, log_buffer);
    _GFX_CHECK_GL_ERROR();

    _GFX_LOG_ERR("[OpenGL][%s, %i]\n"
                 "   Shader Error: %i\n    Str: %s",
      func_name, line, status_code, log_buffer);
  };
}
      #define _GFX_CHECK_GL_SHADER_ERROR(shader, status_code)                  \
        _gfx_check_gl_shader_error(shader, status_code, __FUNCTION__, __LINE__)

void _gfx_check_gl_program_error(
  GLuint prog, GLenum status_code, const char *func_name, uint32_t line) {
  int success;
  char log_buffer[512];

  glGetProgramiv(prog, status_code, &success);
  _GFX_CHECK_GL_ERROR();
  if (!success) {
    glGetProgramInfoLog(prog, 512, NULL, log_buffer);
    _GFX_CHECK_GL_ERROR();

    _GFX_LOG_ERR("[OpenGL][%s, %i]\n"
                 "    Program Error: %i\n    Str: %s",
      func_name, line, status_code, log_buffer);
  };
}
      #define _GFX_CHECK_GL_PROGRAM_ERROR(prog, status_code)                   \
        _gfx_check_gl_program_error(prog, status_code, __FUNCTION__, __LINE__)

void _gfx_check_framebuffer_status(const char *func_name, uint32_t line) {
  GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);

  if (status == GL_FRAMEBUFFER_COMPLETE)
    return;

  const char *error = "UNKNOWN";

  switch (status) {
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
  glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS, &max_color_attachments);

  int color_count = 0;

  for (int i = 0; i < max_color_attachments; ++i) {
    GLint type = GL_NONE;
    glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER,
      GL_COLOR_ATTACHMENT0 + i, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE, &type);
    if (type != GL_NONE)
      color_count++;
  }

  GLint depth_type = GL_NONE;
  glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
    GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE, &depth_type);

  GLint stencil_type = GL_NONE;
  glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT,
    GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE, &stencil_type);

  GLint depth_stencil_type = GL_NONE;
  glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER,
    GL_DEPTH_STENCIL_ATTACHMENT, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,
    &depth_stencil_type);

  _GFX_LOG_ERR("[OpenGL][%s, %u]\n"
               "    Framebuffer error: %s (0x%x)\n"
               "    Attachments:\n"
               "      Color attachments         : %d\n"
               "      Depth attachment          : %s\n"
               "      Stencil attachment        : %s\n"
               "      Depth-Stencil attachment  : %s\n",
    func_name, line, error, status, color_count,
    depth_type != GL_NONE ? "YES" : "NO",
    stencil_type != GL_NONE ? "YES" : "NO",
    depth_stencil_type != GL_NONE ? "YES" : "NO");

  GFX_ASSERT(status == GL_FRAMEBUFFER_COMPLETE);
}

      #define _GFX_CHECK_GL_FRAMEBUFFER()                                      \
        _gfx_check_framebuffer_status(__FUNCTION__, __LINE__)

    #else
      #define _GFX_CHECK_GL_ERROR()
      #define _GFX_CHECK_GL_SHADER_ERROR(shader, status_code)
      #define _GFX_CHECK_GL_PROGRAM_ERROR(program, status_code)
      #define _GFX_CHECK_GL_FRAMEBUFFER()
    #endif

    #define GL_INVALID_TARGET 0
GLenum _gfx_gl_target(const gfx_buffer_type type) {
  switch (type) {
  case GFX_TYPE_VERTEX:
    return GL_ARRAY_BUFFER;
  case GFX_TYPE_INDEX:
    return GL_ELEMENT_ARRAY_BUFFER;
  case GFX_TYPE_STORAGE:
    return GL_SHADER_STORAGE_BUFFER;
  }
  return GL_INVALID_TARGET;
}

    #define GL_INVALID_USAGE 0
GLenum _gfx_gl_usage(const gfx_buffer_usage usage) {
  switch (usage) {
  case GFX_USAGE_STATIC:
    return GL_STATIC_DRAW;
  case GFX_USAGE_DYNAMIC:
    return GL_DYNAMIC_DRAW;
  case GFX_USAGE_STREAM:
    return GL_STREAM_DRAW;
  }
  return GL_INVALID_USAGE;
}

typedef struct _gfx_gl_buffer_t {
  size_t size;
  gfx_buffer_usage usage;

  GLuint gl_buf;
} _gfx_gl_buffer_t;
typedef _gfx_gl_buffer_t _gfx_buffer_t;

typedef struct _gfx_gl_image_t {
  int width;
  int height;
  gfx_image_type image_type;
  // gfx_image_usage usage;
  gfx_pixel_format pixel_format;
  int sample_count;

  int num_slices;
  int num_mips;

  GLenum gl_target;
  GLuint gl_texture;
} _gfx_gl_image_t;
typedef _gfx_gl_image_t _gfx_image_t;

typedef struct _gfx_gl_view_t {
  gfx_readwrite_usage rw_usage;
  gfx_view_type view_type;
  gfx_image image_ref;
  GLuint gl_tex_view;
  // GLuint gl_msaa_render_buffer;
  GLuint gl_msaa_resolve_buffer;
} _gfx_gl_view_t;
typedef _gfx_gl_view_t _gfx_view_t;

typedef struct _gfx_gl_texture_view_t {
  GLuint gl_tex;
} _gfx_gl_texture_view_t;
typedef _gfx_gl_texture_view_t _gfx_texture_view_t;

typedef struct _gfx_gl_sampler_t {
  gfx_filter min_filter;
  gfx_filter mag_filter;
  gfx_filter mipmap_filter;
  // wrapping ...

  GLuint gl_sampler;
} _gfx_gl_sampler_t;
typedef _gfx_gl_sampler_t _gfx_sampler_t;

typedef struct _gfx_gl_shader_attribute_t {
  gfx_vertex_format format;
  GLuint location;
  const GLchar *name;
} gfx_gl_shader_attribute_t;

typedef struct _gfx_gl_pipeline_attribute_t {
  gfx_vertex_format format;

  // GLuint index;          // Attribute index
  GLint size;            // Number of components, e.g. vec4 = 4 components
  GLenum type;           // E.g. GL_FLOAT
  GLboolean normalized;  // E.g GL_FALSE
  GLsizei stride;        // Byte offset of attribute, 0 = tightly packed
  const GLvoid *pointer; // Offset to the first attribute in GL_ARRAY_BUFFER
} gfx_gl_pipeline_attribute_t;

typedef struct _gfx_gl_uniform {
  GLint gl_loc;
  gfx_uniform_format format;
  uint16_t count;
  uint16_t offset;
} gfx_gl_uniform_t;

typedef struct _gfx_gl_uniform_block_t {
  // int num_uniforms;
  // gfx_gl_uniform_t uniforms[GFX_MAX_UNIFORMBLOCK_MEMBERS];
  GLuint gl_ubo;
  int bind_slot;
  gfx_buffer_usage usage;
  void *mapped_range_ptr;
} gfx_gl_uniform_block_t;

typedef struct _gfx_gl_shader_storage_t {
  GLint gl_bindslot;
  gfx_readwrite_usage access;
} gfx_gl_shader_storage_t;

typedef struct _gfx_gl_shader_storage_image_t {
  GLint gl_bindslot;
  gfx_readwrite_usage usage;
} gfx_gl_shader_image_t;

typedef struct _gfx_gl_shader_t {
  int view_slots[GFX_MAX_SHADER_TEXTURE_SAMPLERS];
  int sampler_slots[GFX_MAX_SHADER_TEXTURE_SAMPLERS];
  GLuint gl_program;
  gfx_gl_uniform_block_t gl_uniform_blocks[GFX_MAX_UNIFORMBLOCK_BINDSLOTS];
  gfx_gl_shader_attribute_t gl_attributes[GFX_MAX_VERTEX_ATTRIBUTES];
  gfx_gl_shader_storage_t gl_shader_storages[GFX_MAX_STORAGEBUFFER_BINDSLOTS];
  int8_t gl_texture_slots[GFX_MAX_SHADER_TEXTURE_SAMPLERS];
  int8_t gl_image_slots[GFX_MAX_SHADER_IMAGES];
} _gfx_gl_shader_t;
typedef _gfx_gl_shader_t _gfx_shader_t;

typedef struct _gfx_gl_pipeline_t {
  bool is_compute;
  gfx_shader shader;

  gfx_gl_pipeline_attribute_t attributes[GFX_MAX_VERTEX_ATTRIBUTES];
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
} _gfx_gl_pipeline_t;

typedef _gfx_gl_pipeline_t _gfx_pipeline_t;

typedef struct _gfx_gl_state_t {
  bool init;
  _gfx_mem_pool_t pool_buffers;
  _gfx_mem_pool_t pool_images;
  _gfx_mem_pool_t pool_views;
  _gfx_mem_pool_t pool_samplers;
  _gfx_mem_pool_t pool_shaders;
  _gfx_mem_pool_t pool_pipelines;

  // OpenGL state
  GLuint gl_vao;         // global mutated vertex-array-object
  GLuint gl_framebuffer; // global mutated framebuffer
  gfx_face_winding wind;
  gfx_cull cull;
  gfx_depth depth;
  gfx_blend blend;

  const gfx_pipeline *pipeline;
  const gfx_bindings *bindings;

  bool has_color;
  bool has_depth;
  bool is_offscreen;

  bool prev_pass_wrote_to_ssbo;
  bool prev_pass_wrote_to_image;
} _gfx_gl_state_t;
typedef _gfx_gl_state_t _gfx_state_t;

  #endif

  #if defined(GFX_VULKAN)

typedef struct _gfx_vulkan_buffer_t {
  size_t size;
  gfx_buffer_usage usage;

  // TODO: Vulkan specific buffer implementation
} _gfx_vulkan_buffer_t;
typedef _gfx_vulkan_buffer_t _gfx_buffer_t;

typedef struct _gfx_vulkan_shader_t {
  void *todo;
  // TODO: Vulkan specific buffer implementation
} _gfx_vulkan_shader_t;
typedef _gfx_vulkan_shader_t _gfx_shader_t;

typedef struct _gfx_vulkan_pipeline_t {
  gfx_shader shader;
} _gfx_vulkan_pipeline_t;
typedef _gfx_vulkan_pipeline_t _gfx_pipeline_t;

typedef struct _gfx_vulkan_state_t {
  bool init;
  _gfx_mem_pool_t pool_buffers;
  _gfx_mem_pool_t pool_shaders;
  _gfx_mem_pool_t pool_pipelines;

  const gfx_pipeline *pipeline;

} _gfx_vulkan_state_t;
typedef _gfx_vulkan_state_t _gfx_state_t;

  #endif

// GFX State

static _gfx_state_t _gfx;

// General helpers

int gfx_pixel_format_channels(gfx_pixel_format fmt) {
  switch (fmt) {
  case GFX_PIXELFORMAT_R8:
  case GFX_PIXELFORMAT_R16F:
  case GFX_PIXELFORMAT_R32F:
    return 1;

  case GFX_PIXELFORMAT_RG8:
  case GFX_PIXELFORMAT_RG16F:
  case GFX_PIXELFORMAT_RG32F:
    return 2;

  case GFX_PIXELFORMAT_RGBA8:
  case GFX_PIXELFORMAT_BGRA8:
  case GFX_PIXELFORMAT_RGBA16F:
  case GFX_PIXELFORMAT_RGBA32F:
  case GFX_PIXELFORMAT_SRGB8A8:
    return 4;

  case GFX_PIXELFORMAT_DEPTH:
  case GFX_PIXELFORMAT_DEPTH_STENCIL:
  case GFX_PIXELFORMAT_INVALID:
  case GFX_PIXELFORMAT_NONE:
  default:
    return 0; // unsupported or non-color formats
  }
}

  // API type to backend type helpers

  #ifdef GFX_OPENGL_CORE
static GLenum _gfx_image_type_to_gl_target(int image_type, bool is_msaa) {
  if (is_msaa) {
    switch (image_type) {
    case GFX_IMAGETYPE_2D:
      return GL_TEXTURE_2D_MULTISAMPLE;
    case GFX_IMAGETYPE_ARRAY:
      return GL_TEXTURE_2D_MULTISAMPLE_ARRAY;
    default:
      return 0;
    }
  } else {
    switch (image_type) {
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

static GLenum _gfx_pixel_format_to_gl_internalformat(int pixel_format) {
  switch (pixel_format) {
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

static GLenum _gfx_pixel_format_to_gl_format(int pixel_format) {
  switch (pixel_format) {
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

static GLenum _gfx_pixel_format_to_gl_type(int pixel_format) {
  switch (pixel_format) {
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

static GLenum _gfx_min_filter(gfx_filter min_filter, gfx_filter mipmap_filter) {
  switch (min_filter) {
  case GFX_FILTER_NEAREST: {
    switch (mipmap_filter) {
    case GFX_FILTER_NEAREST:
      return GL_NEAREST_MIPMAP_NEAREST;
    case GFX_FILTER_LINEAR:
      return GL_NEAREST_MIPMAP_LINEAR;
    }
  }
  case GFX_FILTER_LINEAR: {
    switch (mipmap_filter) {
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

static GLenum _gfx_mag_filter(gfx_filter mag_filter) {
  return mag_filter == GFX_FILTER_NEAREST ? GL_NEAREST : GL_LINEAR;
}

static GLenum _gfx_gl_wrap(gfx_wrap w) {
  switch (w) {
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

static GLenum _gfx_gl_compare_func(gfx_compare_func compare) {
  switch (compare) {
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

static size_t _gfx_bytes_per_pixel(gfx_pixel_format fmt) {
  switch (fmt) {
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

static GLenum _gfx_gl_cubeface_target(int face_index) {
  switch (face_index) {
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

  #endif // GFX_OPENGL_CORE

// GFX Buffers

gfx_buffer gfx_make_buf(const gfx_buffer_desc *desc) {
  (void)desc;
  uint32_t id = _gfx_pool_alloc(&_gfx.pool_buffers);

  if (id != GFX_INVALID_ID) {
    _gfx_buffer_t *buf = (_gfx_buffer_t *)_gfx_pool_ptr(&_gfx.pool_buffers, id);
    (void)buf;

  #if defined(GFX_OPENGL_CORE)
    GLuint gl_buf = 0;
    glGenBuffers(1, &gl_buf);
    _GFX_CHECK_GL_ERROR();

    const GLenum gl_target = _gfx_gl_target(desc->type);
    const GLenum gl_usage  = _gfx_gl_usage(desc->usage);
    GLsizeiptr size        = desc->size;
    const void *data       = desc->data;

    glBindBuffer(gl_target, gl_buf);
    _GFX_CHECK_GL_ERROR();

    glBufferData(gl_target, size, data, gl_usage);
    _GFX_CHECK_GL_ERROR();

    glBindBuffer(gl_target, 0);
    _GFX_CHECK_GL_ERROR();

    buf->gl_buf = gl_buf;
    buf->size   = desc->size;
    buf->usage  = desc->usage;

  #elif defined(GFX_VULKAN)
        // TODO
  #endif
  }
  return (gfx_buffer){.id = id};
}

// GFX Images

gfx_image gfx_make_image(const gfx_image_desc *desc) {
  GFX_ASSERT(desc);

  uint32_t id = _gfx_pool_alloc(&_gfx.pool_images);
  if (id != GFX_INVALID_ID) {

  #if defined(GFX_OPENGL_CORE)
    _gfx_image_t *img = (_gfx_image_t *)_gfx_pool_ptr(&_gfx.pool_images, id);
    *img              = (_gfx_image_t){0};

    const bool is_msaa = desc->sample_count > 1;

    GLenum target = _gfx_image_type_to_gl_target(desc->image_type, is_msaa);
    GFX_ASSERT(target != 0);

    GLuint gl_tex = 0;
    glGenTextures(1, &gl_tex);
    _GFX_CHECK_GL_ERROR();
    GFX_ASSERT(gl_tex != 0);

    glBindTexture(target, gl_tex);
    _GFX_CHECK_GL_ERROR();

    GLenum internalformat =
      _gfx_pixel_format_to_gl_internalformat(desc->pixel_format);
    GFX_ASSERT(internalformat != 0);
    GLenum format = _gfx_pixel_format_to_gl_format(desc->pixel_format);
    GFX_ASSERT(format != 0);
    GLenum type = _gfx_pixel_format_to_gl_type(desc->pixel_format);
    GFX_ASSERT(type != 0);

    // const int channels = gfx_pixel_format_channels(desc->pixel_format);
    // GFX_ASSERT(channels != 0);

    const int num_slices = desc->image_type == GFX_IMAGETYPE_CUBE ? 6 : 1;

    int max_dim  = desc->width > desc->height ? desc->width : desc->height;
    int num_mips = 1 + (int)floor(log2((double)max_dim));

    const GLsizei image_w     = desc->width;
    const GLsizei image_h     = desc->height;
    const GLsizei image_depth = num_slices;

    // Allocating immutable image storage for deterministic behavior across the
    // API, this is how the API works elsewhere (immutable pipelines etc.)

    // MSAA works only for array textures, not 3D textures

    if (desc->data && is_msaa) {
      GFX_ASSERT(desc->sample_count > 1);
      GLboolean fixedsamplelocations = GL_TRUE;
      switch (desc->image_type) {
      case GFX_IMAGETYPE_2D:
      case GFX_IMAGETYPE_CUBE: {
        glTexStorage2DMultisample(target, desc->sample_count, internalformat,
          image_w, image_h, fixedsamplelocations);
        _GFX_CHECK_GL_ERROR();
        break;
      }
      case GFX_IMAGETYPE_3D:
      case GFX_IMAGETYPE_ARRAY: {
        glTexStorage3DMultisample(target, desc->sample_count, internalformat,
          image_w, image_h, image_depth, fixedsamplelocations);
        _GFX_CHECK_GL_ERROR();
        break;
      }
      }
    } else {
      switch (desc->image_type) {
      case GFX_IMAGETYPE_2D:
      case GFX_IMAGETYPE_CUBE: {
        // Cube maps are treated as 6 layers of a 2D
        // texture in OpenGL, "glTexStorage2D" allocates
        // all 6 automatically if target is
        // GL_TEXTURE_CUBE_MAP
        glTexStorage2D(target, num_mips, internalformat, image_w, image_h);
        _GFX_CHECK_GL_ERROR();

        break;
      }
      case GFX_IMAGETYPE_3D:
      case GFX_IMAGETYPE_ARRAY: {
        // Arrays are width * height * num_layers
        glTexStorage3D(
          target, num_mips, internalformat, image_w, image_h, image_depth);
        _GFX_CHECK_GL_ERROR();
        break;
      }
      }
    }

    if (desc->data && !is_msaa) {
      switch (desc->image_type) {
      case GFX_IMAGETYPE_2D: {
        glTexSubImage2D(
          target, 0, 0, 0, desc->width, desc->height, format, type, desc->data);
        _GFX_CHECK_GL_ERROR();
        break;
      }
      case GFX_IMAGETYPE_CUBE: {
        const size_t face_size = (size_t)desc->width * desc->height *
                                 _gfx_bytes_per_pixel(desc->pixel_format);
        for (int i = 0; i < 6; i++) {
          const GLenum gl_cubeface_target = GL_TEXTURE_CUBE_MAP_POSITIVE_X + i;
          const GLvoid *face_data = (const uint8_t *)desc->data + i * face_size;
          glTexSubImage2D(gl_cubeface_target, 0, 0, 0, desc->width,
            desc->height, format, type, face_data);
          _GFX_CHECK_GL_ERROR();
        }
        break;
      }
      case GFX_IMAGETYPE_3D:
      case GFX_IMAGETYPE_ARRAY: {
        glTexSubImage3D(target, 0, 0, 0, 0, desc->width, desc->height,
          num_slices, format, type, desc->data);
        _GFX_CHECK_GL_ERROR();
        break;
      }
      }

      glGenerateMipmap(target);
      _GFX_CHECK_GL_ERROR();
    }

    glBindTexture(target, 0);
    _GFX_CHECK_GL_ERROR();

    img->sample_count = desc->sample_count;
    img->pixel_format = desc->pixel_format;
    img->image_type   = desc->image_type;
    img->width        = desc->width;
    img->height       = desc->height;

    img->num_slices = num_slices;
    img->num_mips   = num_mips;

    img->gl_target  = target;
    img->gl_texture = gl_tex;

  #elif defined(GFX_VULKAN)
        // TODO
  #endif
  }

  return (gfx_image){.id = id};
}

void _gfx_gl_attach_texture(const _gfx_image_t *image, GLenum gl_attachment) {

  const int mip_level     = 0; // TODO
  const int layer         = 0; // TODO
  const GLuint gl_target  = image->gl_target;
  const GLuint gl_texture = image->gl_texture;

  GFX_ASSERT(image->width > 0);
  GFX_ASSERT(image->height > 0);
  GFX_ASSERT(gl_texture != 0);

  GFX_ASSERT(glIsTexture(gl_texture)); // texture exists
  GFX_ASSERT(mip_level >= 0);          // mip must be >= 0
                                       //
  switch (image->image_type) {
  case GFX_IMAGETYPE_2D: {
    glFramebufferTexture2D(
      GL_FRAMEBUFFER, gl_attachment, gl_target, gl_texture, mip_level);
    _GFX_CHECK_GL_ERROR();
    break;
  }
  case GFX_IMAGETYPE_CUBE: {
    glFramebufferTexture2D(GL_FRAMEBUFFER, gl_attachment,
      _gfx_gl_cubeface_target(layer), gl_texture, mip_level);
    break;
  }
  default: {
    // TODO (layer is not initialized)
    glFramebufferTextureLayer(
      GL_FRAMEBUFFER, gl_attachment, gl_texture, mip_level, layer);
    _GFX_CHECK_GL_ERROR();
    break;
  }
  }
}

gfx_view gfx_make_view(const gfx_view_desc *desc) {
  (void)desc;
  uint32_t id = _gfx_pool_alloc(&_gfx.pool_views);

  if (id != GFX_INVALID_ID) {
  #if defined(GFX_OPENGL_CORE)

    _gfx_view_t *view = (_gfx_view_t *)_gfx_pool_ptr(&_gfx.pool_views, id);
    GFX_ASSERT(view);

    _gfx_image_t *img =
      (_gfx_image_t *)_gfx_pool_ptr(&_gfx.pool_images, desc->image.id);
    GFX_ASSERT(img);

    GFX_ASSERT(desc->view_type != GFX_VIEWTYPE_INVALID);

    view->gl_tex_view = 0;
    view->image_ref   = desc->image;
    view->rw_usage    = desc->rw_usage;
    view->view_type   = desc->view_type;

    if (desc->view_type == GFX_VIEWTYPE_TEXTURE) {
      GLuint gl_tex_view = 0;
      glGenTextures(1, &gl_tex_view);
      _GFX_CHECK_GL_ERROR();
      GFX_ASSERT(gl_tex_view != 0);
      view->gl_tex_view = gl_tex_view;

      GLenum internalformat =
        _gfx_pixel_format_to_gl_internalformat(img->pixel_format);
      GFX_ASSERT(internalformat != 0);

      // https://wikis.khronos.org/opengl/GLAPI/glTextureView

      GLenum target      = img->gl_target;
      GLuint origtexture = img->gl_texture;

      // Specifies lowest level of detail of the view.
      GLuint minlevel = 0;
      // Specifies the number of levels of detail to include in the view.
      GLuint numlevels = img->num_mips;
      // Specifies the index of the first layer to include in the view.
      GLuint minlayer = 0;
      // Specifies the number of layers to include in the view.
      GLuint numlayers = img->num_slices;

      glTextureView(gl_tex_view, target, origtexture, internalformat, minlevel,
        numlevels, minlayer, numlayers);
      _GFX_CHECK_GL_ERROR();

    } else if (desc->view_type == GFX_VIEWTYPE_COLOR_ATTACHMENT ||
               desc->view_type == GFX_VIEWTYPE_DEPTHSTENCIL_ATTACHMENT) {
      // TODO:
      // create MSAA render buffer if MSAA textures are not supported
    } else if (desc->view_type == GFX_VIEWTYPE_RESOLVE_ATTACHMENT) {
      // Store current framebuffer binding (restored at end of block)
      GLuint gl_orig_fb;
      glGetIntegerv(GL_FRAMEBUFFER_BINDING, (GLint *)&gl_orig_fb);
      _GFX_CHECK_GL_ERROR();

      // Create MSAA resolve framebuffer
      glGenFramebuffers(1, &view->gl_msaa_resolve_buffer);
      _GFX_CHECK_GL_ERROR();
      glBindFramebuffer(GL_FRAMEBUFFER, view->gl_msaa_resolve_buffer);
      _GFX_CHECK_GL_ERROR();

      GFX_ASSERT(img->sample_count == 1);
      _gfx_gl_attach_texture(img, GL_COLOR_ATTACHMENT0);

      // Setup color attachments for the framebuffer
      static const GLenum gl_draw_buf = GL_COLOR_ATTACHMENT0;
      glDrawBuffers(1, &gl_draw_buf);
      _GFX_CHECK_GL_ERROR();

      _GFX_CHECK_GL_FRAMEBUFFER();

      // Bind original framebuffer
      glBindFramebuffer(GL_FRAMEBUFFER, gl_orig_fb);
      _GFX_CHECK_GL_ERROR();
    }

  #elif defined(GFX_VULKAN)
        // TODO
  #endif
  }
  return (gfx_view){.id = id};
}

gfx_sampler gfx_make_sampler(const gfx_sampler_desc *desc) {
  (void)desc;
  uint32_t id = _gfx_pool_alloc(&_gfx.pool_samplers);

  if (id != GFX_INVALID_ID) {
  #if defined(GFX_OPENGL_CORE)
    _gfx_sampler_t *sampler =
      (_gfx_sampler_t *)_gfx_pool_ptr(&_gfx.pool_samplers, id);

    GLuint gl_sampler = 0;
    glGenSamplers(1, &gl_sampler);
    _GFX_CHECK_GL_ERROR();

    const GLint gl_min_filter =
      (GLint)_gfx_min_filter(desc->min_filter, desc->mipmap_filter);
    GFX_ASSERT(gl_min_filter != (GLenum)0);
    const GLint gl_mag_filter = (GLint)_gfx_mag_filter(desc->mag_filter);
    GFX_ASSERT(gl_mag_filter != (GLenum)0);

    glSamplerParameteri(gl_sampler, GL_TEXTURE_MIN_FILTER, gl_min_filter);
    _GFX_CHECK_GL_ERROR();
    glSamplerParameteri(gl_sampler, GL_TEXTURE_MAG_FILTER, gl_mag_filter);
    _GFX_CHECK_GL_ERROR();

    GLint gl_max_lod;
    glGetIntegerv(GL_MAX_TEXTURE_LOD_BIAS, &gl_max_lod);
    _GFX_CHECK_GL_ERROR();

    // OpenGL requires mipmap lod min/max to be -1000 to +1000
    float max_lod = min(desc->max_lod, gl_max_lod);
    if (max_lod <= 0) {
      max_lod = gl_max_lod;
    }
    const float min_lod = min(desc->min_lod, max_lod);
    glSamplerParameterf(gl_sampler, GL_TEXTURE_MIN_LOD, min_lod);
    _GFX_CHECK_GL_ERROR();
    glSamplerParameterf(gl_sampler, GL_TEXTURE_MAX_LOD, max_lod);
    _GFX_CHECK_GL_ERROR();

    const GLint gl_wrap_u = (GLint)_gfx_gl_wrap(desc->wrap_u);
    const GLint gl_wrap_v = (GLint)_gfx_gl_wrap(desc->wrap_v);
    const GLint gl_wrap_w = (GLint)_gfx_gl_wrap(desc->wrap_w);
    glSamplerParameteri(gl_sampler, GL_TEXTURE_WRAP_S, gl_wrap_u);
    _GFX_CHECK_GL_ERROR();
    glSamplerParameteri(gl_sampler, GL_TEXTURE_WRAP_T, gl_wrap_v);
    _GFX_CHECK_GL_ERROR();
    glSamplerParameteri(gl_sampler, GL_TEXTURE_WRAP_R, gl_wrap_w);
    _GFX_CHECK_GL_ERROR();

    // TODO: Handle border
    // float border[4];
    // glSamplerParameterfv(gl_sampler, GL_TEXTURE_BORDER_COLOR, border);

    // if (desc->tex_compare == GFX_COMPARE_NEVER) {
    //   glSamplerParameteri(
    //     gl_sampler, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    //   _GFX_CHECK_GL_ERROR();
    //
    //   const GLint gl_compare_func =
    //     (GLint)_gfx_gl_compare_func(desc->tex_compare);
    //   glSamplerParameteri(gl_sampler, GL_TEXTURE_COMPARE_FUNC,
    //   gl_compare_func); _GFX_CHECK_GL_ERROR();
    // } else {
    //   glSamplerParameteri(gl_sampler, GL_TEXTURE_COMPARE_MODE, GL_NONE);
    //   _GFX_CHECK_GL_ERROR();
    // }

    // Anistroy only works in OpenGL core older than 4.6 with
    // EXT_texture_filter_anisotropic
    //
    // Anisotropic filtering does not replace mipmaps and should be combined
    // with mipmapping for best results
    // - https://wikis.khronos.org/opengl/Sampler_Object

    if (desc->max_anistropy > 1) {
      GLint max_supported = 0;
      glGetIntegerv(GL_MAX_TEXTURE_MAX_ANISOTROPY, &max_supported);
      _GFX_CHECK_GL_ERROR();

      // TODO: When initializing limits, record max anisotropy amount and
      // clamp to it here:
      GLint aniso = min(max(1, (GLint)desc->max_anistropy), max_supported);

      glSamplerParameteri(gl_sampler, GL_TEXTURE_MAX_ANISOTROPY, aniso);
      _GFX_CHECK_GL_ERROR();
    }

    sampler->min_filter    = desc->min_filter;
    sampler->mag_filter    = desc->mag_filter;
    sampler->mipmap_filter = desc->mipmap_filter;
    sampler->gl_sampler    = gl_sampler;
  #elif defined(GFX_VULKAN)
        // TODO
  #endif
  }

  return (gfx_sampler){.id = id};
}

// GFX Shaders

uint32_t _gfx_uniform_alignment(gfx_uniform_format format, int count) {
  // TODO: Return 1 if native uniform layout

  if (count == 1) {
    switch (format) {
    case GFX_UNIFORM_FORMAT_FLOAT:
    case GFX_UNIFORM_FORMAT_INT:
      return 4;
    case GFX_UNIFORM_FORMAT_FLOAT2:
    case GFX_UNIFORM_FORMAT_INT2:
      return 8;
    case GFX_UNIFORM_FORMAT_FLOAT3:
    case GFX_UNIFORM_FORMAT_FLOAT4:
    case GFX_UNIFORM_FORMAT_INT3:
    case GFX_UNIFORM_FORMAT_INT4:
      return 16;
    case GFX_UNIFORM_FORMAT_MAT4:
      return 16;
    default:
      return 1;
    }
  } else {
    return 16;
  }
}

uint32_t _gfx_uniform_size(gfx_uniform_format format, int count) {
  if (count == 1) {
    switch (format) {
    case GFX_UNIFORM_FORMAT_FLOAT:
    case GFX_UNIFORM_FORMAT_INT:
      return 4;
    case GFX_UNIFORM_FORMAT_FLOAT2:
    case GFX_UNIFORM_FORMAT_INT2:
      return 8;
    case GFX_UNIFORM_FORMAT_FLOAT3:
    case GFX_UNIFORM_FORMAT_INT3:
      return 12;
    case GFX_UNIFORM_FORMAT_FLOAT4:
    case GFX_UNIFORM_FORMAT_INT4:
      return 16;
    case GFX_UNIFORM_FORMAT_MAT4:
      return 64;
    default:
      return 0;
    }
  } else {
    // TODO: handle native layout

    return 0;
    // bool native = false;
    // if (native) {
    //   switch (format) {
    //   case GFX_UNIFORM_FORMAT_FLOAT:
    //   case GFX_UNIFORM_FORMAT_INT:
    //     return 4 * (uint32_t)count;
    //   case GFX_UNIFORM_FORMAT_FLOAT2:
    //   case GFX_UNIFORM_FORMAT_INT2:
    //     return 8 * (uint32_t)count;
    //   case GFX_UNIFORM_FORMAT_FLOAT3:
    //   case GFX_UNIFORM_FORMAT_INT3:
    //     return 12 * (uint32_t)count;
    //   case GFX_UNIFORM_FORMAT_FLOAT4:
    //   case GFX_UNIFORM_FORMAT_INT4:
    //     return 16 * (uint32_t)count;
    //   case GFX_UNIFORM_FORMAT_MAT4:
    //     return 64 * (uint32_t)count;
    //   default:
    //     return 0;
    //   }
    // } else {
    //   switch (format) {
    //   case GFX_UNIFORM_FORMAT_FLOAT:
    //   case GFX_UNIFORM_FORMAT_INT:
    //   case GFX_UNIFORM_FORMAT_FLOAT2:
    //   case GFX_UNIFORM_FORMAT_INT2:
    //   case GFX_UNIFORM_FORMAT_FLOAT3:
    //   case GFX_UNIFORM_FORMAT_INT3:
    //   case GFX_UNIFORM_FORMAT_FLOAT4:
    //   case GFX_UNIFORM_FORMAT_INT4:
    //     return 16 * (uint32_t)count;
    //   case GFX_UNIFORM_FORMAT_MAT4:
    //     return 64 * (uint32_t)count;
    //   default:
    //     return 0;
    //   }
    // }
  }
}

uint32_t _gfx_align_u32(uint32_t val, uint32_t align) {
  GFX_ASSERT((align > 0) && ((align & (align - 1)) == 0));
  return (val + (align - 1)) & ~(align - 1);
}

gfx_shader gfx_make_shader(const gfx_shader_desc *desc) {
  (void)desc;
  uint32_t id = _gfx_pool_alloc(&_gfx.pool_shaders);
  if (id != GFX_INVALID_ID) {
  #if defined(GFX_OPENGL_CORE)
    _gfx_shader_t *shader =
      (_gfx_shader_t *)_gfx_pool_ptr(&_gfx.pool_shaders, id);
    *shader = (_gfx_shader_t){0};

    GFX_ASSERT((desc->compute && !desc->vert && !desc->frag) ||
               (!desc->compute && desc->vert && desc->frag));

    GLuint gl_prog = glCreateProgram();
    _GFX_CHECK_GL_ERROR();
    GFX_ASSERT((int)gl_prog > 0);

    if (desc->compute) {
      GLuint compute = glCreateShader(GL_COMPUTE_SHADER);
      _GFX_CHECK_GL_ERROR();
      _GFX_CHECK_GL_ERROR();
      glShaderSource(compute, 1, &desc->compute, NULL);
      _GFX_CHECK_GL_ERROR();
      glCompileShader(compute);
      _GFX_CHECK_GL_ERROR();
      _GFX_CHECK_GL_SHADER_ERROR(compute, GL_COMPILE_STATUS);

      glAttachShader(gl_prog, compute);
      _GFX_CHECK_GL_ERROR();

      glLinkProgram(gl_prog);
      _GFX_CHECK_GL_ERROR();
      _GFX_CHECK_GL_PROGRAM_ERROR(gl_prog, GL_LINK_STATUS);

      glDeleteShader(compute);
      _GFX_CHECK_GL_ERROR();
    } else {
      GLuint vert = glCreateShader(GL_VERTEX_SHADER);
      _GFX_CHECK_GL_ERROR();
      glShaderSource(vert, 1, &desc->vert, NULL);
      _GFX_CHECK_GL_ERROR();
      glCompileShader(vert);
      _GFX_CHECK_GL_ERROR();
      _GFX_CHECK_GL_SHADER_ERROR(vert, GL_COMPILE_STATUS);

      GLuint frag = glCreateShader(GL_FRAGMENT_SHADER);
      _GFX_CHECK_GL_ERROR();
      glShaderSource(frag, 1, &desc->frag, NULL);
      _GFX_CHECK_GL_ERROR();
      glCompileShader(frag);
      _GFX_CHECK_GL_ERROR();
      _GFX_CHECK_GL_SHADER_ERROR(frag, GL_COMPILE_STATUS);

      glAttachShader(gl_prog, vert);
      _GFX_CHECK_GL_ERROR();
      glAttachShader(gl_prog, frag);
      _GFX_CHECK_GL_ERROR();
      glLinkProgram(gl_prog);
      _GFX_CHECK_GL_ERROR();
      _GFX_CHECK_GL_PROGRAM_ERROR(gl_prog, GL_LINK_STATUS);

      glDeleteShader(vert);
      _GFX_CHECK_GL_ERROR();
      glDeleteShader(frag);
      _GFX_CHECK_GL_ERROR();
    }

    glUseProgram(gl_prog);
    _GFX_CHECK_GL_ERROR();

    // Resolve shader attributes
    for (int i = 0; i < GFX_MAX_VERTEX_ATTRIBUTES; i++) {
      if (desc->attributes[i].format != GFX_VERTEX_FORMAT_INVALID) {
        const gfx_vertex_shader_attribute *attr = &desc->attributes[i];
        const GLchar *attr_name                 = attr->glsl_name;

        GLint attr_loc = glGetAttribLocation(gl_prog, attr_name);
        _GFX_CHECK_GL_ERROR();

        shader->gl_attributes[i].format   = attr->format;
        shader->gl_attributes[i].location = attr_loc;
        shader->gl_attributes[i].name     = strdup(attr_name);
      } else {
        shader->gl_attributes[i].format   = GFX_VERTEX_FORMAT_INVALID;
        shader->gl_attributes[i].location = -1;
        shader->gl_attributes[i].name     = "INVALID";
      }
    }
    GFX_ASSERT((int)gl_prog > 0);

    // TODO: Check the max texture slots in initialize_limits later
    GLint gl_max_tex_units = 0;
    glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &gl_max_tex_units);
    _GFX_CHECK_GL_ERROR();
    GFX_ASSERT(gl_max_tex_units != 0);

    GLint gl_tex_slot = 0;
    for (int i = 0; i < GFX_MAX_SHADER_TEXTURE_SAMPLERS; i++) {
      // Only textures that have a valid gl_loc and texture_sampler stage are
      // to be used
      shader->gl_texture_slots[i] = -1;
      shader->view_slots[i]       = -1;
      shader->sampler_slots[i]    = -1;

      if (desc->texture_samplers[i].stage == GFX_STAGE_INVALID) {
        continue;
      }

      GLint gl_loc =
        glGetUniformLocation(gl_prog, desc->texture_samplers[i].glsl_name);
      _GFX_CHECK_GL_ERROR();
      // gl_loc -1 can mean that the uniform exists in the shader
      // but is not used, which is fine

      if (gl_loc >= 0) {
        glUniform1i(gl_loc, gl_tex_slot);
        _GFX_CHECK_GL_ERROR();
        shader->gl_texture_slots[i] = (int8_t)gl_tex_slot++;
        GFX_ASSERT(gl_tex_slot <= gl_max_tex_units);

        shader->view_slots[i]    = desc->texture_samplers[i].view_slot;
        shader->sampler_slots[i] = desc->texture_samplers[i].sampler_slot;
      }
    }
    GFX_ASSERT((int)gl_prog > 0);

    // Resolve uniform blocks
    for (int i = 0; i < GFX_MAX_UNIFORMBLOCK_BINDSLOTS; i++) {
      gfx_gl_uniform_block_t *shader_ub = &shader->gl_uniform_blocks[i];

      if (desc->uniform_blocks[i].stage == GFX_STAGE_INVALID) {
        shader_ub->bind_slot = -1;
        shader_ub->gl_ubo    = 0;
        shader_ub->usage     = GFX_USAGE_STATIC;
        continue;
      }

      const gfx_uniform_block *desc_ub = &desc->uniform_blocks[i];

      GLuint ubo = 0;
      void *ptr  = NULL;

      switch (desc_ub->usage) {
      case GFX_USAGE_STATIC:
        // Create and upload the UBO
        glCreateBuffers(1, &ubo);
        _GFX_CHECK_GL_ERROR();
        glNamedBufferStorage(ubo, desc_ub->size, NULL, GL_DYNAMIC_STORAGE_BIT);
        _GFX_CHECK_GL_ERROR();
        break;
      case GFX_USAGE_DYNAMIC:
      case GFX_USAGE_STREAM:
        glNamedBufferStorage(ubo, desc_ub->size, NULL,
          GL_DYNAMIC_STORAGE_BIT | GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT |
            GL_MAP_COHERENT_BIT);
        _GFX_CHECK_GL_ERROR();
        ptr = glMapNamedBufferRange(ubo, 0, desc_ub->size,
          GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT);
        _GFX_CHECK_GL_ERROR();
        break;
      }

      shader_ub->bind_slot        = i;
      shader_ub->gl_ubo           = ubo;
      shader_ub->usage            = desc_ub->usage;
      shader_ub->mapped_range_ptr = ptr;
    }

    // for (int i = 0; i < GFX_MAX_UNIFORMBLOCK_BINDSLOTS; i++) {
    //   if (desc->uniform_blocks[i].stage == GFX_SHADERSTAGE_INVALID)
    //     continue;
    //
    //   const gfx_uniform_block *desc_ub  = &desc->uniform_blocks[i];
    //   gfx_gl_uniform_block_t *shader_ub = &shader->gl_uniform_blocks[i];
    //   shader_ub->num_uniforms           = 0;
    //
    //   uint32_t uniform_offset = 0;
    //   for (int j = 0; j < GFX_MAX_UNIFORMBLOCK_MEMBERS; j++) {
    //     const gfx_glsl_uniform *desc_uf = &desc_ub->glsl_uniforms[j];
    //     gfx_gl_uniform_t *shader_uf     = &shader_ub->uniforms[j];
    //
    //     if (desc->uniform_blocks[i].glsl_uniforms[j].format ==
    //         GFX_UNIFORM_FORMAT_INVALID) {
    //       shader_uf->gl_loc = -1;
    //       shader_uf->count  = 0;
    //       shader_uf->offset = 0;
    //       shader_uf->format = GFX_UNIFORM_FORMAT_INVALID;
    //       continue;
    //     }
    //
    //     GLint gl_loc = glGetUniformLocation(gl_prog, desc_uf->glsl_name);
    //     _GFX_CHECK_GL_ERROR();
    //
    //     // gl_loc -1 can mean that the uniform exists in the shader buf is
    //     not
    //     // used, which is fine
    //
    //     const int count =
    //       1; // TODO: Assuming that there are no array types for now
    //     uint32_t u_alignment = _gfx_uniform_alignment(desc_uf->format,
    //     count); uniform_offset       = _gfx_align_u32(uniform_offset,
    //     u_alignment);
    //
    //     shader_uf->gl_loc = gl_loc;
    //     shader_uf->format = desc_uf->format;
    //     shader_uf->count  = (uint16_t)count;
    //     shader_uf->offset = (uint16_t)uniform_offset;
    //
    //     uniform_offset += _gfx_uniform_size(desc_uf->format, count);
    //     shader_ub->num_uniforms++;
    //   }
    // }

    // Resolve shader storages
    for (int i = 0; i < GFX_MAX_STORAGEBUFFER_BINDSLOTS; i++) {
      if (desc->storage_buffers[i].stage == GFX_STAGE_INVALID) {
        shader->gl_shader_storages[i] = (gfx_gl_shader_storage_t){0};
        shader->gl_shader_storages[i].gl_bindslot = -1;
        shader->gl_shader_storages[i].access      = GFX_READ_ONLY;
        continue;
      }

      const gfx_shader_storage *ss = &desc->storage_buffers[i];

      // GFX_ASSERT(ss->glsl_name != NULL);

      // Get the block index
      // GLuint blockIndex = glGetProgramResourceIndex(
      //   gl_prog, GL_SHADER_STORAGE_BLOCK, ss->glsl_name);

      // Query its binding point
      // GLint binding;
      // GLenum prop = GL_BUFFER_BINDING;
      // glGetProgramResourceiv(gl_prog, GL_SHADER_STORAGE_BLOCK, blockIndex, 1,
      // &prop, 1, NULL, &binding);

      // Or set/override the binding point
      // glShaderStorageBlockBinding(gl_prog, blockIndex, newBindingPoint);

      // if (binding == -1) {
      //   // Unused but declard
      //   continue;
      // }

      // shader->gl_shader_storages[i].gl_bindslot = binding;
      shader->gl_shader_storages[i].access = ss->access;
    }

    GLint gl_max_image_units = 0;
    glGetIntegerv(GL_MAX_IMAGE_UNITS, &gl_max_image_units);
    _GFX_CHECK_GL_ERROR();
    GFX_ASSERT(gl_max_image_units != 0);

    GLint gl_image_slot = 0;
    for (int i = 0; i < GFX_MAX_SHADER_IMAGES; i++) {
      shader->gl_image_slots[i] = -1;

      if (desc->images[i].stage == GFX_STAGE_INVALID)
        continue;

      GLint gl_loc = glGetUniformLocation(gl_prog, desc->images[i].glsl_name);
      _GFX_CHECK_GL_ERROR();

      // gl_loc -1 can mean that the uniform exists in the shader
      // but is not used, which is fine

      if (gl_loc != -1) {
        glUniform1i(gl_loc, gl_image_slot);
        _GFX_CHECK_GL_ERROR();
        shader->gl_image_slots[i] = (int8_t)gl_image_slot++;
        GFX_ASSERT(gl_image_slot <= gl_max_tex_units);
      }
    }

    glUseProgram(0);
    _GFX_CHECK_GL_ERROR();

    GFX_ASSERT((int)gl_prog > 0);
    shader->gl_program = gl_prog;

  #elif defined(GFX_VULKAN)
        // TODO
  #endif
  }
  return (gfx_shader){.id = id};
}

// GFX Pipelines

gfx_pipeline gfx_make_pipeline(const gfx_pipeline_desc *desc) {
  (void)desc;
  uint32_t id = _gfx_pool_alloc(&_gfx.pool_pipelines);
  if (id != GFX_INVALID_ID) {

  #if defined(GFX_OPENGL_CORE)
    _gfx_pipeline_t *pipeline =
      (_gfx_pipeline_t *)_gfx_pool_ptr(&_gfx.pool_pipelines, id);
    *pipeline = (_gfx_pipeline_t){0};

    pipeline->shader                = desc->shader;
    pipeline->is_compute            = desc->is_compute;
    pipeline->alpa_to_coverage      = desc->alpa_to_coverage;
    pipeline->sample_shading        = desc->sample_shading;
    pipeline->min_sample_shading    = desc->min_sample_shading;
    pipeline->polygon_offset        = desc->polygon_offset;
    pipeline->polygon_offset_factor = desc->polygon_offset_factor;
    pipeline->polygon_offset_units  = desc->polygon_offset_units;

    if (!desc->is_compute) {
      // primitive type
      // depth
      // stencil
      // cull mode
      // face winding
      // sample count
      // alpha to coverage

      // Blend mode
      for (int i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++) {
        if (desc->colors[i].pixel_format != GFX_PIXELFORMAT_INVALID) {
          pipeline->gl_blend[i] = desc->colors[i].blend;
        } else {
          pipeline->gl_blend[i].enabled          = false;
          pipeline->gl_blend[i].src_factor_rgb   = GFX_BLEND_FACTOR_INVALID;
          pipeline->gl_blend[i].src_factor_alpha = GFX_BLEND_FACTOR_INVALID;
          pipeline->gl_blend[i].op_rgb           = GFX_BLEND_OPERATION_INVALID;
          pipeline->gl_blend[i].dst_factor_rgb   = GFX_BLEND_FACTOR_INVALID;
          pipeline->gl_blend[i].dst_factor_alpha = GFX_BLEND_FACTOR_INVALID;
          pipeline->gl_blend[i].op_alpha         = GFX_BLEND_OPERATION_INVALID;
        }
      }

      // TODO: Implement sturct of arrays type alternative
      // Array of structs -type stride (size of the entire vertex struct):
      GLsizei stride = 0;
      for (int i = 0; i < GFX_MAX_VERTEX_ATTRIBUTES; i++) {
        if (desc->attributes[i].format == GFX_VERTEX_FORMAT_INVALID)
          continue;

        switch (desc->attributes[i].format) {
        case GFX_VERTEX_FORMAT_INVALID:
          break;
        case GFX_VERTEX_FORMAT_FLOAT:
          stride += sizeof(float) * 1;
          break;
        case GFX_VERTEX_FORMAT_VEC2:
          stride += sizeof(float) * 2;
          break;
        case GFX_VERTEX_FORMAT_VEC3:
          stride += sizeof(float) * 3;
          break;
        case GFX_VERTEX_FORMAT_VEC4:
          stride += sizeof(float) * 4;
          break;
        case GFX_VERTEX_FORMAT_INT:
          stride += sizeof(int);
          break;
        }
      }

      size_t offset = 0;
      for (int i = 0; i < GFX_MAX_VERTEX_ATTRIBUTES; i++) {
        if (desc->attributes[i].format == GFX_VERTEX_FORMAT_INVALID) {
          pipeline->attributes[i].format     = 0;
          pipeline->attributes[i].size       = 0;
          pipeline->attributes[i].type       = 0;
          pipeline->attributes[i].normalized = 0;
          pipeline->attributes[i].stride     = 0;
          pipeline->attributes[i].pointer    = 0;
          continue;
        }

        const gfx_vertex_pipeline_attribute *attr = &desc->attributes[i];

        GLint size  = 0; // Number of components, e.g. vec4 = 4 components
        GLenum type = GL_FLOAT; // E.g. GL_FLOAT

        // TODO:
        GLboolean normalized = GL_FALSE; // E.g GL_FALSE

        // TODO:
        // Byte offset of attribute, 0 = tightly packed
        // GLsizei stride = 0; Using array of structures for now...

        const GLvoid *pointer = (const void *)offset;

        switch (attr->format) {
        case GFX_VERTEX_FORMAT_INVALID:
          break;
        case GFX_VERTEX_FORMAT_FLOAT:
          size = 1;
          type = GL_FLOAT;
          offset += sizeof(float) * 1;
          break;
        case GFX_VERTEX_FORMAT_VEC2:
          size = 2;
          type = GL_FLOAT;
          offset += sizeof(float) * 2;
          break;
        case GFX_VERTEX_FORMAT_VEC3:
          size = 3;
          type = GL_FLOAT;
          offset += sizeof(float) * 3;
          break;
        case GFX_VERTEX_FORMAT_VEC4:
          size = 4;
          type = GL_FLOAT;
          offset += sizeof(float) * 4;
          break;
        case GFX_VERTEX_FORMAT_INT:
          size = 1;
          type = GL_INT;
          offset += sizeof(int);
          break;
        }

        pipeline->attributes[i].format     = attr->format;
        pipeline->attributes[i].size       = size;
        pipeline->attributes[i].type       = type;
        pipeline->attributes[i].normalized = normalized;
        pipeline->attributes[i].stride     = stride;
        pipeline->attributes[i].pointer    = pointer;

        // TODO: divisor and step func
      } // end of for loop

      GLenum primitive = GL_TRIANGLES;
      GFX_ASSERT(desc->primitive != GFX_PRIMITIVE_INVALID);
      switch (desc->primitive) {
      case GFX_PRIMITIVE_INVALID:
        break;
      case GFX_PRIMITIVE_POINTS:
        primitive = GL_POINTS;
        break;
      case GFX_PRIMITIVE_LINES:
        primitive = GL_LINES;
        break;
      case GFX_PRIMITIVE_LINE_LOOP:
        primitive = GL_LINE_LOOP;
        break;
      case GFX_PRIMITIVE_LINE_STRIP:
        primitive = GL_LINE_STRIP;
        break;
      case GFX_PRIMITIVE_TRIANGLES:
        primitive = GL_TRIANGLES;
        break;
      case GFX_PRIMITIVE_TRIANGLE_STRIP:
        primitive = GL_TRIANGLE_STRIP;
        break;
      }
      pipeline->gl_primitive_format = primitive;

      GLenum gl_index_format = 0;
      switch (desc->index) {
      case GFX_INDEX_FORMAT_NONE:
        gl_index_format = 0;
        break;
      case GFX_INDEX_FORMAT_UINT16:
        gl_index_format = GL_UNSIGNED_SHORT;
        break;
      case GFX_INDEX_FORMAT_UINT32:
        gl_index_format = GL_UNSIGNED_INT;
        break;
      }

      pipeline->gl_index_format = gl_index_format;

      pipeline->depth = desc->depth;

      pipeline->cull = desc->cull;
    }

  #elif defined(GFX_VULKAN)
        // TODO
  #endif
  }
  return (gfx_pipeline){.id = id};
}

// GFX Rendering

void gfx_begin_pass(const gfx_pass *pass) {
  (void)pass;
  #if defined(GFX_OPENGL_CORE)

  _GFX_CHECK_GL_ERROR();

  if (pass->is_compute) {
    // Early out for compute passes
    return;
  }

  bool has_color = false;
  for (int i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++) {
    if (pass->attachments.colors[i].id != GFX_INVALID_ID) {
      has_color = true;
      break;
    }
  }
  const bool has_depth = (pass->attachments.depth_stencil.id != GFX_INVALID_ID);
  const bool is_offscreen = has_color || has_depth;

  _gfx.has_color    = has_color;
  _gfx.has_depth    = has_depth;
  _gfx.is_offscreen = is_offscreen;

  GLbitfield barriers = 0;
  if (_gfx.prev_pass_wrote_to_image && is_offscreen) {
    barriers |= GL_FRAMEBUFFER_BARRIER_BIT;
  }
  if (barriers != 0) {
    glMemoryBarrier(barriers);
    _GFX_CHECK_GL_ERROR();
  }

  // glEnable(GL_LINE_SMOOTH);
  // _GFX_CHECK_GL_ERROR();

  if (is_offscreen) {
    // Bind global offscreen framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, _gfx.gl_framebuffer);
    _GFX_CHECK_GL_ERROR();

    // Attach color attachments
    for (int i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++) {
      const GLenum gl_att = GL_COLOR_ATTACHMENT0 + i;
      if (pass->attachments.colors[i].id != GFX_INVALID_ID) {
        _gfx_view_t *view = (_gfx_view_t *)_gfx_pool_ptr(
          &_gfx.pool_views, pass->attachments.colors[i].id);
        GFX_ASSERT(view);
        _gfx_image_t *img =
          (_gfx_image_t *)_gfx_pool_ptr(&_gfx.pool_images, view->image_ref.id);
        GFX_ASSERT(img);

        // TODO: Implement if MSAA textures are not supported
        // Attach MSAA renderbuffer if it exists
        // if (view->gl_msaa_resolve_buffer != 0) {
        //   glFramebufferRenderbuffer(GL_FRAMEBUFFER, gl_att, GL_RENDERBUFFER,
        //     view->gl_msaa_render_buffer);
        //   _GFX_CHECK_GL_ERROR();
        // } else {
        //   _gfx_attach_texture(img, gl_att);
        // }
        _gfx_gl_attach_texture(img, gl_att);
      } else {

        // Detach unused attachments
        // glFramebufferRenderbuffer(GL_FRAMEBUFFER, gl_att, GL_RENDERBUFFER,
        // 0); _GFX_CHECK_GL_ERROR();
        glFramebufferTexture2D(GL_FRAMEBUFFER, gl_att, GL_TEXTURE_2D, 0, 0);
        _GFX_CHECK_GL_ERROR();
      }
      _GFX_CHECK_GL_ERROR();
    }

    // Attach depth-stencil
    if (has_depth) {
      _gfx_view_t *view = (_gfx_view_t *)_gfx_pool_ptr(
        &_gfx.pool_views, pass->attachments.depth_stencil.id);
      _gfx_image_t *img =
        (_gfx_image_t *)_gfx_pool_ptr(&_gfx.pool_images, view->image_ref.id);

      GLenum gl_att = 0;
      switch (img->pixel_format) {
      case GFX_PIXELFORMAT_DEPTH:
        gl_att = GL_DEPTH_ATTACHMENT;
        break;
      case GFX_PIXELFORMAT_DEPTH_STENCIL:
        gl_att = GL_DEPTH_STENCIL_ATTACHMENT;
        break;
      default:
        break;
      }
      GFX_ASSERT(gl_att != 0);

      // TODO: Implement if MSAA textures are not supported
      // if (view->gl_msaa_resolve_buffer != 0) {
      //   glFramebufferRenderbuffer(GL_FRAMEBUFFER, gl_att, GL_RENDERBUFFER,
      //     view->gl_msaa_render_buffer);
      //   _GFX_CHECK_GL_ERROR();
      // } else {
      //   _gfx_attach_texture(img, gl_att);
      // }

      _gfx_gl_attach_texture(img, gl_att);
    } else {
      // Detach unused depth-stencil
      // glFramebufferRenderbuffer(
      //   GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, 0);
      // _GFX_CHECK_GL_ERROR();
      glFramebufferTexture2D(
        GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_TEXTURE_2D, 0, 0);
      _GFX_CHECK_GL_ERROR();
    }

    // Set draw buffers
    GLenum draw_buffers[GFX_MAX_COLOR_ATTACHMENTS];
    int num_draw_buffers = 0;
    for (int i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++) {
      if (pass->attachments.colors[i].id != GFX_INVALID_ID) {
        draw_buffers[num_draw_buffers++] = GL_COLOR_ATTACHMENT0 + i;
      }
    }
    if (num_draw_buffers > 0) {
      glDrawBuffers(num_draw_buffers, draw_buffers);
      _GFX_CHECK_GL_ERROR();
    } else {
      glDrawBuffer(GL_NONE);
      _GFX_CHECK_GL_ERROR();
    }

  } else {
    // Swapchain pass
    glBindFramebuffer(GL_FRAMEBUFFER, pass->swapchain.opengl.framebuffer);
    _GFX_CHECK_GL_ERROR();
  }

  _GFX_CHECK_GL_FRAMEBUFFER();

  // Set viewport and scissor
  glViewport(0, 0, pass->width, pass->height);
  _GFX_CHECK_GL_ERROR();
  glScissor(0, 0, pass->width, pass->height);
  _GFX_CHECK_GL_ERROR();

  // Determine clear bits
  GLbitfield clear_bits = 0;
  if (pass->color_format != GFX_PIXELFORMAT_NONE &&
      pass->color_format != GFX_PIXELFORMAT_DEPTH &&
      pass->color_format != GFX_PIXELFORMAT_DEPTH_STENCIL) {
    clear_bits |= GL_COLOR_BUFFER_BIT;
  }
  if (pass->depth_format == GFX_PIXELFORMAT_DEPTH) {
    clear_bits |= GL_DEPTH_BUFFER_BIT;
  } else if (pass->depth_format == GFX_PIXELFORMAT_DEPTH_STENCIL) {
    clear_bits |= GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT;
  }

  // TODO: Figure out why this needs to exist here:
  glDepthMask(GL_TRUE);
  _GFX_CHECK_GL_ERROR();
  glDepthFunc(GL_ALWAYS);
  _GFX_CHECK_GL_ERROR();

  if (clear_bits != 0) {
    glClear(clear_bits);
    _GFX_CHECK_GL_ERROR();
  }

  _GFX_CHECK_GL_ERROR();

  #elif defined(GFX_VULKAN)
      // TODO
  #endif
}

void gfx_end_pass(const gfx_pass *pass) {
  (void)pass;

  #ifdef GFX_OPENGL_CORE

  _GFX_CHECK_GL_ERROR();

  // Resolve multipass render targets
  bool fb_read_bound = false;
  bool fb_draw_bound = false;
  for (int i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++) {
    const gfx_view *color_view_handle = &pass->attachments.colors[i];
    if (color_view_handle->id == GFX_INVALID_ID) {
      continue;
    }
    const gfx_view *resolve_view_handle = &pass->attachments.resolves[i];
    if (resolve_view_handle->id == GFX_INVALID_ID) {
      continue;
    }

    if (!fb_read_bound) {
      glBindFramebuffer(GL_READ_FRAMEBUFFER, _gfx.gl_framebuffer);
      _GFX_CHECK_GL_ERROR();
      fb_read_bound = true;
    }

    const _gfx_view_t *resolve_view =
      (_gfx_view_t *)_gfx_pool_ptr(&_gfx.pool_views, resolve_view_handle->id);
    GFX_ASSERT(resolve_view);
    GFX_ASSERT(resolve_view->image_ref.id != GFX_INVALID_ID);

    const _gfx_image_t *resolve_image = (_gfx_image_t *)_gfx_pool_ptr(
      &_gfx.pool_images, resolve_view->image_ref.id);
    GFX_ASSERT(resolve_image);

    const int w = resolve_image->width;
    const int h = resolve_image->height;
    GFX_ASSERT(w > 0);
    GFX_ASSERT(h > 0);
    GFX_ASSERT(resolve_view->gl_msaa_resolve_buffer != 0);

    glBindFramebuffer(
      GL_DRAW_FRAMEBUFFER, resolve_view->gl_msaa_resolve_buffer);
    _GFX_CHECK_GL_ERROR();

    glReadBuffer((GLenum)(GL_COLOR_ATTACHMENT0 + i));
    _GFX_CHECK_GL_ERROR();

    glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    _GFX_CHECK_GL_ERROR();
    fb_draw_bound = true;
  }
  (void)fb_draw_bound;

  _GFX_CHECK_GL_ERROR();

  #elif defined(GFX_VULKAN)
      // TODO
  #endif
}

GLenum _gfx_gl_blend_factor(gfx_blend_factor f) {
  switch (f) {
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

GLenum _gfx_gl_blend_op(gfx_blend_operation op) {
  switch (op) {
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

void gfx_use_pipeline(const gfx_pipeline *pip) {
  (void)pip;
  #if defined(GFX_OPENGL_CORE)

  _GFX_CHECK_GL_ERROR();

  // TODO:
  // glDepthFunc
  // glDepthMask
  // glPolygonOffset
  // glEnable(GL_STENCIL_TEST)
  // glColorMask
  // glBlendColor
  // glEnable(GL_CULL_FACE);
  // glFrontFace
  // glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
  // glEnable(GL_MULTISAMPLE);

  GFX_ASSERT(pip);
  GFX_ASSERT(pip->id != GFX_INVALID_ID);
  _gfx_pipeline_t *pipeline =
    (_gfx_pipeline_t *)_gfx_pool_ptr(&_gfx.pool_pipelines, pip->id);
  GFX_ASSERT(pipeline);

  GFX_ASSERT(pipeline->shader.id != GFX_INVALID_ID);
  _gfx_shader_t *shader =
    (_gfx_shader_t *)_gfx_pool_ptr(&_gfx.pool_shaders, pipeline->shader.id);
  GFX_ASSERT(shader);

  GFX_ASSERT((int)shader->gl_program > 0);
  glUseProgram(shader->gl_program);
  _GFX_CHECK_GL_ERROR();

  if (!pipeline->is_compute) {

    // Set depth
    if (pipeline->depth.is_test) {
      glEnable(GL_DEPTH_TEST);
      _GFX_CHECK_GL_ERROR();
    } else {
      glDisable(GL_DEPTH_TEST);
      _GFX_CHECK_GL_ERROR();
    }

    GLenum gl_depth_func = _gfx_gl_compare_func(pipeline->depth.compare_func);
    GFX_ASSERT(gl_depth_func != 0);
    if (gl_depth_func == 0)
      gl_depth_func = GL_LESS;

    glDepthFunc(gl_depth_func);
    _GFX_CHECK_GL_ERROR();

    glDepthMask(pipeline->depth.is_write ? GL_TRUE : GL_FALSE);
    _GFX_CHECK_GL_ERROR();

    if (pipeline->alpa_to_coverage) {
      glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
      _GFX_CHECK_GL_ERROR();
    } else {
      glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
      _GFX_CHECK_GL_ERROR();
    }

    if (pipeline->sample_shading) {
      // 0.0  = Default behavior, shader runs once per pixel
      // 0.25 = 1 / 4 of 4 = 1, same as 0.0 effectively
      // 0.5  = 2 unique shades, shared across 4 samples
      // 1.0  = Full per - sample shading, max quality
      glEnable(GL_SAMPLE_SHADING);
      _GFX_CHECK_GL_ERROR();
      glMinSampleShading(pipeline->min_sample_shading);
      _GFX_CHECK_GL_ERROR();
    } else {
      glDisable(GL_SAMPLE_SHADING);
      _GFX_CHECK_GL_ERROR();
    }

    if (pipeline->polygon_offset) {
      glEnable(GL_POLYGON_OFFSET_FILL);
      _GFX_CHECK_GL_ERROR();
      glPolygonOffset(
        pipeline->polygon_offset_factor, pipeline->polygon_offset_units);
      _GFX_CHECK_GL_ERROR();
    } else {
      glDisable(GL_POLYGON_OFFSET_FILL);
      _GFX_CHECK_GL_ERROR();
    }

    // TODO: Implement depth bias etc.

    // Set blend state (per color state is only available in 4.0+ OpenGL)
    if (_gfx.is_offscreen) {
      for (int i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++) {
        const gfx_blend *blend = &pipeline->gl_blend[i];
        if (blend->op_rgb == GFX_BLEND_OPERATION_INVALID ||
            blend->op_alpha == GFX_BLEND_OPERATION_INVALID) {
          glDisablei(GL_BLEND, i); // Only in OpenGL 4.0+
          continue;
        }

        if (blend->enabled) {
          glEnablei(GL_BLEND, i); // Only in OpenGL 4.0+
          _GFX_CHECK_GL_ERROR();
        } else {
          glDisablei(GL_BLEND, i); // Only in OpenGL 4.0+
          _GFX_CHECK_GL_ERROR();
        }

        GLenum src_factor_rgb = _gfx_gl_blend_factor(blend->src_factor_rgb);
        GLenum dst_factor_rgb = _gfx_gl_blend_factor(blend->dst_factor_rgb);
        GLenum src_factor_a   = _gfx_gl_blend_factor(blend->src_factor_alpha);
        GLenum dst_factor_a   = _gfx_gl_blend_factor(blend->dst_factor_alpha);
        glBlendFuncSeparatei(
          i, src_factor_rgb, dst_factor_rgb, src_factor_a, dst_factor_a);
        _GFX_CHECK_GL_ERROR();

        GLenum mode_rgb = _gfx_gl_blend_op(blend->op_rgb);
        GLenum mode_a   = _gfx_gl_blend_op(blend->op_alpha);
        glBlendEquationSeparatei(i, mode_rgb, mode_a);
        _GFX_CHECK_GL_ERROR();
      }
    } else {
      const gfx_blend *blend = &pipeline->gl_blend[0];
      if (blend->op_rgb != GFX_BLEND_OPERATION_INVALID &&
          blend->op_alpha != GFX_BLEND_OPERATION_INVALID) {
        glEnable(GL_BLEND);
        _GFX_CHECK_GL_ERROR();

        GLenum src_factor_rgb = _gfx_gl_blend_factor(blend->src_factor_rgb);
        GLenum dst_factor_rgb = _gfx_gl_blend_factor(blend->dst_factor_rgb);
        GLenum src_factor_a   = _gfx_gl_blend_factor(blend->src_factor_alpha);
        GLenum dst_factor_a   = _gfx_gl_blend_factor(blend->dst_factor_alpha);
        glBlendFuncSeparate(
          src_factor_rgb, dst_factor_rgb, src_factor_a, dst_factor_a);
        _GFX_CHECK_GL_ERROR();

        GLenum mode_rgb = _gfx_gl_blend_op(blend->op_rgb);
        GLenum mode_a   = _gfx_gl_blend_op(blend->op_alpha);
        glBlendEquationSeparate(mode_rgb, mode_a);
        _GFX_CHECK_GL_ERROR();
      } else {
        glDisable(GL_BLEND);
        _GFX_CHECK_GL_ERROR();
      }
    }

    switch (pipeline->cull) {
    case GFX_CULL_NONE: {
      glDisable(GL_CULL_FACE);
      break;
    }
    case GFX_CULL_FRONT: {
      glEnable(GL_CULL_FACE);
      glCullFace(GL_FRONT);
      break;
    }
    case GFX_CULL_BACK: {
      glEnable(GL_CULL_FACE);
      glCullFace(GL_BACK);
      break;
    }
    }

    // Toggle vertex attributes
    // VAO is already bound globally
    for (int i = 0; i < GFX_MAX_VERTEX_ATTRIBUTES; i++) {
      if (shader->gl_attributes[i].format == GFX_VERTEX_FORMAT_INVALID) {
        glDisableVertexAttribArray(i);
        _GFX_CHECK_GL_ERROR();
      } else {
        glEnableVertexAttribArray(i);
        _GFX_CHECK_GL_ERROR();
      }
    }
  }

  _gfx.pipeline = pip;

  _GFX_CHECK_GL_ERROR();

  #elif defined(GFX_VULKAN)
  // TODO

  _gfx.pipeline = pip;
  #endif
}

void gfx_use_bindings(const gfx_bindings *binds) {
  (void)binds;

  #if defined(GFX_OPENGL_CORE)

  _GFX_CHECK_GL_ERROR();

  _gfx.bindings = binds;

  GFX_ASSERT(_gfx.pipeline);
  _gfx_pipeline_t *pipeline =
    (_gfx_pipeline_t *)_gfx_pool_ptr(&_gfx.pool_pipelines, _gfx.pipeline->id);
  GFX_ASSERT(pipeline != NULL);
  _gfx_shader_t *shader =
    (_gfx_shader_t *)_gfx_pool_ptr(&_gfx.pool_shaders, pipeline->shader.id);

  GFX_ASSERT(shader != NULL);

  bool this_pass_reads_from_texture = false;
  bool this_pass_reads_from_ssbo    = false;
  bool this_pass_reads_from_image   = false;

  for (int i = 0; i < GFX_MAX_STORAGEBUFFER_BINDSLOTS; i++) {
    if (shader->gl_shader_storages[i].gl_bindslot != -1) {
      this_pass_reads_from_ssbo = true;
      break;
    }
  }
  for (int i = 0; i < GFX_MAX_SHADER_IMAGES; i++) {
    if (shader->gl_image_slots[i] != -1) {
      this_pass_reads_from_image = true;
      break;
    }
  }
  for (int i = 0; i < GFX_MAX_SHADER_TEXTURE_SAMPLERS; i++) {
    if (shader->gl_texture_slots[i] != -1) {
      this_pass_reads_from_texture = true;
      break;
    }
  }

  GLbitfield barriers = 0;
  if (_gfx.prev_pass_wrote_to_ssbo && this_pass_reads_from_ssbo) {
    barriers |= GL_SHADER_STORAGE_BARRIER_BIT;
  }
  if (_gfx.prev_pass_wrote_to_image && this_pass_reads_from_image) {
    barriers |= GL_SHADER_IMAGE_ACCESS_BARRIER_BIT;
  }
  if (_gfx.prev_pass_wrote_to_image && this_pass_reads_from_texture) {
    barriers |= GL_TEXTURE_FETCH_BARRIER_BIT;
  }
  if (barriers != 0) {
    glMemoryBarrier(barriers);
    _GFX_CHECK_GL_ERROR();
  }

  // TODO:
  // vertex attributes:
  // - glVertexAttribDivisor

  for (int i = 0; i < GFX_MAX_SHADER_TEXTURE_SAMPLERS; i++) {
    if (shader->gl_texture_slots[i] < 0) { // where -1 is invalid
      continue;
    }

    GLuint gl_tex_slot = (GLuint)shader->gl_texture_slots[i];

    int view_slot = shader->view_slots[i];
    GFX_ASSERT(view_slot >= 0);
    int sampler_slot = shader->sampler_slots[i];
    GFX_ASSERT(sampler_slot >= 0);

    const gfx_view view_handle       = binds->views[view_slot];
    const gfx_sampler sampler_handle = binds->samplers[sampler_slot];

    if (view_handle.id == GFX_INVALID_ID ||
        sampler_handle.id == GFX_INVALID_ID) {
      // TODO: Enforce valid views and samplers
      continue;
    }

    _gfx_view_t *tex_view =
      (_gfx_view_t *)_gfx_pool_ptr(&_gfx.pool_views, view_handle.id);
    GFX_ASSERT(tex_view);
    _gfx_image_t *image =
      (_gfx_image_t *)_gfx_pool_ptr(&_gfx.pool_images, tex_view->image_ref.id);
    GFX_ASSERT(image);
    _gfx_sampler_t *sampler =
      (_gfx_sampler_t *)_gfx_pool_ptr(&_gfx.pool_samplers, sampler_handle.id);
    GFX_ASSERT(sampler);

    GLuint gl_texture = tex_view->gl_tex_view;
    GLenum gl_target  = image->gl_target;
    glActiveTexture(GL_TEXTURE0 + gl_tex_slot);
    _GFX_CHECK_GL_ERROR();
    glBindTexture(gl_target, gl_texture);
    _GFX_CHECK_GL_ERROR();

    GLuint gl_sampler = sampler->gl_sampler;
    glBindSampler(gl_tex_slot, gl_sampler);
    _GFX_CHECK_GL_ERROR();
  }

  for (int i = 0; i < GFX_MAX_SHADER_IMAGES; i++) {
    if (shader->gl_image_slots[i] == -1)
      continue;

    const gfx_view view_handle = binds->views[i];
    GFX_ASSERT(view_handle.id != GFX_INVALID_ID);

    _gfx_view_t *view =
      (_gfx_view_t *)_gfx_pool_ptr(&_gfx.pool_views, view_handle.id);
    GFX_ASSERT(view);
    GFX_ASSERT(view->image_ref.id != GFX_INVALID_ID);

    _gfx_image_t *image =
      (_gfx_image_t *)_gfx_pool_ptr(&_gfx.pool_images, view->image_ref.id);
    GFX_ASSERT(image);

    GLuint unit = shader->gl_image_slots[i];
    GLint max_image_units;
    glGetIntegerv(GL_MAX_IMAGE_UNITS, &max_image_units);
    GFX_ASSERT((GLint)unit < max_image_units);

    GLuint texture = image->gl_texture;
    GFX_ASSERT(glIsTexture(texture));

    GLuint mip_level = 0;

    GLboolean layered =
      GL_FALSE;      // TODO: Support array textures, cubemaps, 3D textures
    GLint layer = 0; // Layer when using array, cubemap or 3D texture

    GLenum internalformat =
      _gfx_pixel_format_to_gl_internalformat(image->pixel_format);
    GFX_ASSERT(internalformat != 0);

    GLenum access = 0;
    switch (view->rw_usage) {
    case GFX_READ_WRITE:
      access = GL_READ_WRITE;
      break;
    case GFX_READ_ONLY:
      access = GL_READ_ONLY;
      break;
    case GFX_WRITE_ONLY:
      access = GL_WRITE_ONLY;
      break;
    }
    GFX_ASSERT(access != 0);

    // Check texture has storage allocated
    GLint tex_width;
    glBindTexture(GL_TEXTURE_2D, texture);
    _GFX_CHECK_GL_ERROR();
    glGetTexLevelParameteriv(
      GL_TEXTURE_2D, mip_level, GL_TEXTURE_WIDTH, &tex_width);
    GFX_ASSERT(tex_width > 0);

    glBindImageTexture(
      unit, texture, mip_level, layered, layer, access, internalformat);
    _GFX_CHECK_GL_ERROR();
  }

  for (int i = 0; i < GFX_MAX_STORAGEBUFFER_BINDSLOTS; i++) {
    // if (shader->gl_shader_storages[i].gl_bindslot == -1) {
    //   continue;
    // }

    gfx_buffer ssbo_handle = binds->storage_buffers[i];
    if (ssbo_handle.id == GFX_INVALID_ID)
      continue;

    _gfx_buffer_t *buf =
      (_gfx_buffer_t *)_gfx_pool_ptr(&_gfx.pool_buffers, ssbo_handle.id);
    GLuint gl_buf = buf->gl_buf;

    // TODO: Implement buffer offsets: "glBindBufferRange"

    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, i, gl_buf);
    _GFX_CHECK_GL_ERROR();
  }

  if (!pipeline->is_compute) {
    _gfx_buffer_t *vbuf = (_gfx_buffer_t *)_gfx_pool_ptr(
      &_gfx.pool_buffers, binds->vertex_buffer.id);

    GLuint gl_vbuf = vbuf->gl_buf;

    glBindBuffer(GL_ARRAY_BUFFER, gl_vbuf);
    _GFX_CHECK_GL_ERROR();

    if (pipeline->gl_index_format != GFX_INDEX_FORMAT_NONE) {
      _gfx_buffer_t *ibuf = (_gfx_buffer_t *)_gfx_pool_ptr(
        &_gfx.pool_buffers, binds->index_buffer.id);
      GFX_ASSERT(ibuf);

      glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibuf->gl_buf);
      _GFX_CHECK_GL_ERROR();
    } else {
      glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
      _GFX_CHECK_GL_ERROR();
    }

    for (int i = 0; i < GFX_MAX_VERTEX_ATTRIBUTES; i++) {
      if (shader->gl_attributes[i].format == GFX_VERTEX_FORMAT_INVALID)
        continue; // Do nothing with attributes that are not found in the
                  // shader

      // TODO:
      // Should the index be "i" or should it be cached somehow?
      // How does this affect the vertex attribute orderer differences in
      // shader and pipeline creation?

      GLuint index          = i;
      GLint size            = pipeline->attributes[i].size;
      GLenum type           = pipeline->attributes[i].type;
      GLboolean normalized  = pipeline->attributes[i].normalized;
      GLsizei stride        = pipeline->attributes[i].stride;
      const GLvoid *pointer = pipeline->attributes[i].pointer;

      GFX_ASSERT(size >= 1 && size <= 4);
      GFX_ASSERT(type == GL_BYTE || type == GL_UNSIGNED_BYTE ||
                 type == GL_SHORT || type == GL_UNSIGNED_SHORT ||
                 type == GL_INT || type == GL_UNSIGNED_INT ||
                 type == GL_FLOAT || type == GL_DOUBLE);
      GFX_ASSERT(stride >= 0);

      glVertexAttribPointer(index, size, type, normalized, stride, pointer);
      _GFX_CHECK_GL_ERROR();
    }
  }

  _GFX_CHECK_GL_ERROR();

  #elif defined(GFX_VULKAN)
      // TODO
  #endif
}

void gfx_use_uniforms(
  const int uniform_block_slot, const void *data, size_t size) {
  (void)uniform_block_slot;
  (void)data;
  (void)size;

  #if defined(GFX_OPENGL_CORE)

  _GFX_CHECK_GL_ERROR();

  GFX_ASSERT(_gfx.pipeline);
  _gfx_pipeline_t *pipeline =
    (_gfx_pipeline_t *)_gfx_pool_ptr(&_gfx.pool_pipelines, _gfx.pipeline->id);

  GFX_ASSERT(pipeline->shader.id != GFX_INVALID_ID);
  _gfx_shader_t *shader =
    (_gfx_shader_t *)_gfx_pool_ptr(&_gfx.pool_shaders, pipeline->shader.id);

  const gfx_gl_uniform_block_t *ub =
    &shader->gl_uniform_blocks[uniform_block_slot];

  GFX_ASSERT(ub->bind_slot != -1);
  GFX_ASSERT(ub->gl_ubo != 0);

  switch (ub->usage) {
  case GFX_USAGE_STATIC:
    glBindBufferBase(GL_UNIFORM_BUFFER, ub->bind_slot, ub->gl_ubo);
    _GFX_CHECK_GL_ERROR();
    GLintptr offset = 0;
    glNamedBufferSubData(ub->gl_ubo, offset, size, data);
    _GFX_CHECK_GL_ERROR();
    break;
  case GFX_USAGE_DYNAMIC:
  case GFX_USAGE_STREAM:
    memcpy(ub->mapped_range_ptr, data, size);
    break;
  }

  // GFX_ASSERT(ub->uniforms >= 0);

  // for (int i = 0; i < ub->num_uniforms; i++) {
  //   if (ub->uniforms[i].format == GFX_UNIFORM_FORMAT_INVALID)
  //     continue;
  //
  //   if (ub->uniforms[i].gl_loc < 0) {
  //     // gl_loc -1 can mean that the uniform exists in the shader buf is
  //     not
  //     // used, which is fine
  //
  //     continue;
  //   }
  //
  //   const gfx_gl_uniform_t *uf = &ub->uniforms[i];
  //   const GLint gl_loc         = uf->gl_loc;
  //
  //   // Number of elements that are to be modified
  //   const GLsizei gl_count = uf->count;
  //
  //   GLfloat *gl_float_value = (GLfloat *)(((uint8_t *)data) +
  //   uf->offset); GLint *gl_int_value     = (GLint *)(((uint8_t *)data) +
  //   uf->offset);
  //
  //   switch (uf->format) {
  //   case GFX_UNIFORM_FORMAT_INVALID:
  //     break;
  //   case GFX_UNIFORM_FORMAT_FLOAT:
  //     glUniform1fv(gl_loc, gl_count, gl_float_value);
  //     break;
  //   case GFX_UNIFORM_FORMAT_FLOAT2:
  //     glUniform2fv(gl_loc, gl_count, gl_float_value);
  //     break;
  //   case GFX_UNIFORM_FORMAT_FLOAT3:
  //     glUniform3fv(gl_loc, gl_count, gl_float_value);
  //     break;
  //   case GFX_UNIFORM_FORMAT_FLOAT4:
  //     glUniform4fv(gl_loc, gl_count, gl_float_value);
  //     break;
  //   case GFX_UNIFORM_FORMAT_INT:
  //     glUniform1iv(gl_loc, gl_count, gl_int_value);
  //     break;
  //   case GFX_UNIFORM_FORMAT_INT2:
  //     glUniform2iv(gl_loc, gl_count, gl_int_value);
  //     break;
  //   case GFX_UNIFORM_FORMAT_INT3:
  //     glUniform3iv(gl_loc, gl_count, gl_int_value);
  //     break;
  //   case GFX_UNIFORM_FORMAT_INT4:
  //     glUniform4iv(gl_loc, gl_count, gl_int_value);
  //     break;
  //   case GFX_UNIFORM_FORMAT_MAT4:
  //     glUniformMatrix4fv(gl_loc, gl_count, GL_FALSE, gl_float_value);
  //     break;
  //   default:
  //     _GFX_LOG_ERR("UNDEFINED UNIFORM FORMAT");
  //     break;
  //   }
  // }

  _GFX_CHECK_GL_ERROR();

  #elif defined(GFX_VULKAN)
      // TODO
  #endif
}

void gfx_dispatch(int num_groups_x, int num_groups_y, int num_groups_z) {
  (void)num_groups_x;
  (void)num_groups_y;
  (void)num_groups_z;

  #if defined(GFX_OPENGL_CORE)

  _GFX_CHECK_GL_ERROR();

  if (num_groups_x == 0 || num_groups_y == 0 || num_groups_z == 0) {
    // Skip frame
    // This can happen if working on Window dimensions and a fullscreen window
    // loses focus, which results to width and height of 0 (beign the
    // num_groups_x and y)
    return;
  }

  glDispatchCompute(
    (GLuint)num_groups_x, (GLuint)num_groups_y, (GLuint)num_groups_z);
  _GFX_CHECK_GL_ERROR();

  if (_gfx.bindings) {
    // GLbitfield barriers = 0;

    bool wrote_to_ssbo  = false;
    bool wrote_to_image = false;

    for (int i = 0; i < GFX_MAX_STORAGEBUFFER_BINDSLOTS; i++) {
      if (_gfx.bindings->storage_buffers[i].id != GFX_INVALID_ID) {
        // barriers |= GL_SHADER_STORAGE_BARRIER_BIT;
        wrote_to_ssbo = true;
        break;
      }
    }

    for (int i = 0; i < GFX_MAX_VIEW_BINDSLOTS; i++) {
      if (_gfx.bindings->views[i].id != GFX_INVALID_ID) {
        const _gfx_view_t *view = (_gfx_view_t *)_gfx_pool_ptr(
          &_gfx.pool_views, _gfx.bindings->views[i].id);
        GFX_ASSERT(view);
        GFX_ASSERT(view->view_type != GFX_INVALID_ID);

        switch (view->view_type) {
        case GFX_VIEWTYPE_STORAGEIMAGE:
          wrote_to_image = true;
          break;
        default:
          break;
        }

        break;
      }
    }

    _gfx.prev_pass_wrote_to_image = wrote_to_image;
    _gfx.prev_pass_wrote_to_ssbo  = wrote_to_ssbo;

    // if (image_access_barrier)
    //   barriers |= GL_SHADER_IMAGE_ACCESS_BARRIER_BIT;
    // if (texture_fetch_barrier)
    //   barriers |= GL_TEXTURE_FETCH_BARRIER_BIT;

    // GFX_ASSERT(barriers != 0);
    // if (barriers != 0) {
    //   glMemoryBarrier(barriers);
    // }

    _GFX_CHECK_GL_ERROR();
  }

  #elif defined(GFX_VULKAN)
      // TODO
  #endif
}

void gfx_draw(
  uint32_t base_element, uint32_t num_elements, uint32_t num_instances) {
  (void)base_element;
  (void)num_elements;
  (void)num_instances;

  GFX_ASSERT(_gfx.pipeline); // Pipeline must be bound when calling gfx_draw

  _gfx_pipeline_t *pipeline =
    (_gfx_pipeline_t *)_gfx_pool_ptr(&_gfx.pool_pipelines, _gfx.pipeline->id);
  (void)pipeline;

  #if defined(GFX_OPENGL_CORE)

  _GFX_CHECK_GL_ERROR();

      // https://wikis.khronos.org/opengl/Vertex_Rendering
      // TODO: Primitive Restart

    #if defined(GFX_DEBUG)
  GLint bound_vbo = 0;
  glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &bound_vbo);
  _GFX_CHECK_GL_ERROR();
  GFX_ASSERT(bound_vbo != 0);
    #endif

  const bool is_instanced     = num_instances > 1;
  const bool is_indexed       = pipeline->gl_index_format != 0;
  const GLenum mode           = pipeline->gl_primitive_format;
  const GLint first           = base_element;
  const GLsizei count         = num_elements;
  const GLsizei instancecount = num_instances;

  if (is_indexed) {
    #if defined(GFX_DEBUG)
    GLint bound_ibo = 0;
    glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &bound_ibo);
    _GFX_CHECK_GL_ERROR();
    GFX_ASSERT(bound_ibo != 0);
    #endif

    const GLenum type   = pipeline->gl_index_format;
    const void *indices = (void *)(intptr_t)(first * sizeof(unsigned int));

    if (is_instanced) {
      glDrawElementsInstanced(mode,
        count, // number of indices to draw
        type,
        indices, // offset into index buffer
        instancecount);
      _GFX_CHECK_GL_ERROR();
    } else {
      glDrawElements(mode, count, type, indices);
      _GFX_CHECK_GL_ERROR();
    }
  } else {
    if (is_instanced) {
      glDrawArraysInstanced(mode, first, count, instancecount);
      _GFX_CHECK_GL_ERROR();
    } else {
      glDrawArrays(mode, first, count);
      _GFX_CHECK_GL_ERROR();
    }
  }

  _GFX_CHECK_GL_ERROR();

  #elif defined(GFX_VULKAN)
      // TODO
  #endif
}

void gfx_flush() {
  #if defined(GFX_OPENGL_CORE)
      // Reset state
  #elif defined(GFX_VULKAN)
      // TODO
  #endif
}

// GFX Initialization

void _gfx_init_backend(const gfx_config *cfg) {
  (void)cfg;
  #if defined(GFX_OPENGL_CORE)

  _GFX_CHECK_GL_ERROR();

  glGenVertexArrays(1, &_gfx.gl_vao); // global mutable vertex array object
  _GFX_CHECK_GL_ERROR();
  glBindVertexArray(_gfx.gl_vao);
  _GFX_CHECK_GL_ERROR();

  glGenFramebuffers(1, &_gfx.gl_framebuffer); // global mutable framebuffer
  _GFX_CHECK_GL_ERROR();

  glFrontFace(GL_CCW);
  _GFX_CHECK_GL_ERROR();
      // glDisable(GL_CULL_FACE);
      // _GFX_CHECK_GL_ERROR();

      // for (int i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++) {
      //   glDisablei(GL_BLEND, i); // Only in OpenGL 4.0+
      //   _GFX_CHECK_GL_ERROR();
      // }
      //

      // glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS); ?

  #elif defined(GFX_VULKAN)
  // TODO
  #endif
}

void _gfx_init_mem_pools(const gfx_config *cfg) {
  size_t buffer_pool_size   = 64;
  size_t image_pool_size    = 64;
  size_t view_pool_size     = 64;
  size_t sampler_pool_size  = 64;
  size_t shader_pool_size   = 64;
  size_t pipeline_pool_size = 64;

  if (cfg->buffer_pool_size > 0)
    buffer_pool_size = cfg->buffer_pool_size;

  if (cfg->image_pool_size > 0)
    image_pool_size = cfg->image_pool_size;

  if (cfg->view_pool_size > 0)
    view_pool_size = cfg->view_pool_size;

  if (cfg->sampler_pool_size > 0)
    sampler_pool_size = cfg->sampler_pool_size;

  if (cfg->shader_pool_size > 0)
    shader_pool_size = cfg->shader_pool_size;

  if (cfg->pipeline_pool_size > 0)
    pipeline_pool_size = cfg->pipeline_pool_size;

  _gfx_mem_pool_init(
    &_gfx.pool_buffers, sizeof(_gfx_buffer_t), buffer_pool_size);
  _gfx_mem_pool_init(&_gfx.pool_images, sizeof(_gfx_image_t), image_pool_size);

  // TODO
  _gfx_mem_pool_init(&_gfx.pool_views, sizeof(_gfx_view_t), view_pool_size);

  _gfx_mem_pool_init(
    &_gfx.pool_samplers, sizeof(_gfx_sampler_t), sampler_pool_size);
  _gfx_mem_pool_init(
    &_gfx.pool_shaders, sizeof(_gfx_shader_t), shader_pool_size);
  _gfx_mem_pool_init(
    &_gfx.pool_pipelines, sizeof(_gfx_pipeline_t), pipeline_pool_size);
}

void gfx_init(const gfx_config *cfg) {
  GFX_ASSERT(!_gfx.init);

  _gfx_init_mem_pools(cfg);
  _gfx_init_backend(cfg);

  _gfx.init = true;
}

// GFX Shutdown

void _gfx_shut_backend(void) {
  for (uint32_t i = 0; i < _gfx.pool_buffers.size; i++) {
    if (!_gfx.pool_buffers.alive[i])
      continue;

  #if defined(GFX_OPENGL_CORE)
        // _gfx_buffer_t *buf = (_gfx_buffer_t
        // *)_gfx_pool_ptr(&_gfx.pool_buffers, i); glDeleteBuffers(1,
        // &buf->gl_buf); _GFX_CHECK_GL_ERROR();

  #elif defined(GFX_VULKAN)

  #endif
    // TODO
  }

  for (uint32_t i = 0; i < _gfx.pool_shaders.size; i++) {
    if (!_gfx.pool_shaders.alive[i])
      continue;

  #if defined(GFX_OPENGL_CORE)

        // _gfx_shader_t *shader =
        //   (_gfx_shader_t *)_gfx_pool_ptr(&_gfx.pool_shaders, i);
        // glDeleteProgram(shader->gl_program);
        // _GFX_CHECK_GL_ERROR();

  #elif defined(GFX_VULKAN)

  #endif
    // TODO
  }

  for (uint32_t i = 0; i < _gfx.pool_pipelines.size; i++) {
    if (!_gfx.pool_pipelines.alive[i])
      continue;

  #if defined(GFX_OPENGL_CORE)

        // _gfx_pipeline_t *pipeline= (_gfx_pipeline_t
        // *)_gfx.pool_pipelines.pool[i];

  #elif defined(GFX_VULKAN)

  #endif
    // TODO
  }

  #if defined(GFX_OPENGL_CORE)

  glDeleteVertexArrays(1, &_gfx.gl_vao);
  _GFX_CHECK_GL_ERROR();
  glDeleteFramebuffers(1, &_gfx.gl_framebuffer);
  _GFX_CHECK_GL_ERROR();

  #elif defined(GFX_VULKAN)
      // TODO
  #endif
}

void _gfx_shut_mem_pools(void) {
  _gfx_mem_pool_reset(&_gfx.pool_buffers);
  _gfx_mem_pool_reset(&_gfx.pool_images);
  _gfx_mem_pool_reset(&_gfx.pool_views);
  _gfx_mem_pool_reset(&_gfx.pool_samplers);
  _gfx_mem_pool_reset(&_gfx.pool_shaders);
  _gfx_mem_pool_reset(&_gfx.pool_pipelines);
}

void gfx_shut(void) {
  GFX_ASSERT(_gfx.init);

  _gfx_shut_backend();
  _gfx_shut_mem_pools();

  _gfx.init = false;
}

#endif // GFX_IMPL
#endif // GFX_H_
