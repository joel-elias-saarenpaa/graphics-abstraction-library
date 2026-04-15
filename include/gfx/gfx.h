#define GFX_IMPL
#define GFX_DEBUG
#define GFX_OPENGL

#define GFX_CLANG_SYMBOLS

// #define GFX_VULKAN

//  ██████  ███████ ██   ██
// ██       ██       ██ ██
// ██   ███ █████     ███
// ██    ██ ██       ██ ██
//  ██████  ██      ██   ██
//
// A cross-platform graphics library abstraction layer.
//
// ├─ API Definitions
// │  ├─ Macros
// │  ├─ Constants
// │  ├─ Handles
// │  ├─ Enums
// │  ├─ Structs
// │  └─ Public Functions
// │
// ├─ Implementation
// │  ├─ Common
// │  │  ├─ Macros
// │  │  ├─ Constants
// │  │  ├─ Enums
// │  │  ├─ Structs
// │  │  └─ Helper Functions
// │  │
// │  ├─ Logging
// │  │
// │  ├─ Memory Pooling
// │  │
// │  ├─ GFX State
// │  │
// │  ├─ OpenGL Backend
// │  │  ├─ Macros
// │  │  ├─ Enums
// │  │  ├─ Structs & State
// │  │  └─ Backend Functions
// │  │
// │  ├─ Vulkan Backend
// │  │  ├─ Macros
// │  │  ├─ Enums
// │  │  ├─ Structs & State
// │  │  └─ Backend Functions
// │  │
// │  └─ Public API
// │     ├─ Resource Creation
// │     ├─ Render Commands
// │     └─ Init & Shutdown

#ifndef GFX_H_
#define GFX_H_

// ████▄  ▄▄▄▄▄ ▄▄▄▄  ▄▄▄▄▄ ▄▄  ▄▄ ▄▄▄▄  ▄▄▄▄▄ ▄▄  ▄▄  ▄▄▄▄ ▄▄ ▄▄▄▄▄  ▄▄▄▄
// ██  ██ ██▄▄  ██▄█▀ ██▄▄  ███▄██ ██▀██ ██▄▄  ███▄██ ██▀▀▀ ██ ██▄▄  ███▄▄
// ████▀  ██▄▄▄ ██    ██▄▄▄ ██ ▀██ ████▀ ██▄▄▄ ██ ▀██ ▀████ ██ ██▄▄▄ ▄▄██▀

// Standard

#include <stddef.h>  // size_t
#include <stdbool.h> // bool
#include <stdint.h>  // untXX_t

#ifndef GFX_ASSERT
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#endif

#ifdef GFX_DEBUG
#include <stdarg.h>
#endif

#ifdef GFX_OPENGL
#include <glad/glad.h>
#endif

#ifdef GFX_VULKAN
#include <vulkan/vulkan.h>
#endif

// External

#include <vecmath.h>

// ▄████▄ █████▄ ██   ████▄  ▄▄▄▄▄ ▄▄▄▄▄  ▄▄▄▄
// ██▄▄██ ██▄▄█▀ ██   ██  ██ ██▄▄  ██▄▄  ███▄▄
// ██  ██ ██     ██   ████▀  ██▄▄▄ ██    ▄▄██▀

// API Definitions - Macros

#ifndef GFX_FILENAME
#define GFX_FILENAME                                                           \
  (strrchr(__FILE__, '/') ? strrchr(__FILE__, '/') + 1 : __FILE__)
#endif

#ifndef GFX_ASSERT
#define GFX_ASSERT(condition)                                                  \
  do {                                                                         \
    if (!(condition)) {                                                        \
      fprintf(stderr, "[ASSERT_FAIL] [%s, %s, %d] (%s)\n", GFX_FILENAME,       \
        __func__, __LINE__, #condition);                                       \
      abort();                                                                 \
    }                                                                          \
  } while (0)
#endif

#ifndef GFX_UNUSED
#define GFX_UNUSED(x) (void)x
#endif

#ifndef GFX_ALLOC
#define GFX_ALLOC(x) malloc(x)
#endif

#ifndef GFX_FREE
#define GFX_FREE(x) free(x)
#endif

// API Definitions - Constants

#define GFX_MAX_VERTEX_ATTRIBUTES 16
#define GFX_MAX_VERTEXBUFFER_BINDSLOTS 8
#define GFX_MAX_STORAGEBUFFER_BINDSLOTS 8
#define GFX_MAX_UNIFORMBLOCK_BINDSLOTS 8
#define GFX_MAX_UNIFORMBLOCK_MEMBERS 16
#define GFX_MAX_COLOR_ATTACHMENTS 8
#define GFX_MAX_VIEW_BINDSLOTS 32
#define GFX_MAX_SAMPLER_BINDSLOTS 12
#define GFX_MAX_SHADER_TEXTURE_SAMPLERS 32
#define GFX_MAX_SHADER_IMAGES 32
#define GFX_MAX_MIPMAPS 16

// API Definitions - Enums

typedef enum {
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

typedef enum {
  GFX_IMAGETYPE_2D,
  GFX_IMAGETYPE_CUBE,
  GFX_IMAGETYPE_3D,
  GFX_IMAGETYPE_ARRAY,
} gfx_image_type;

typedef enum {
  GFX_VIEWTYPE_INVALID,
  GFX_VIEWTYPE_STORAGEBUFFER,
  GFX_VIEWTYPE_STORAGEIMAGE,
  GFX_VIEWTYPE_TEXTURE,
  GFX_VIEWTYPE_COLOR_ATTACHMENT,
  GFX_VIEWTYPE_RESOLVE_ATTACHMENT,
  GFX_VIEWTYPE_DEPTHSTENCIL_ATTACHMENT,
} gfx_view_type;

typedef enum {
  GFX_FACEWIND_INVALID,
  GFX_FACEWIND_CCW,
  GFX_FACEWIND_CW
} gfx_face_winding;

typedef enum {
  GFX_CULL_NONE,
  GFX_CULL_FRONT,
  GFX_CULL_BACK
} gfx_cull;

typedef enum {
  GFX_COMPARE_NEVER,
  GFX_COMPARE_LESS,
  GFX_COMPARE_EQUAL,
  GFX_COMPARE_LEQUAL,
  GFX_COMPARE_GREATER,
  GFX_COMPARE_NEQUAL,
  GFX_COMPARE_GEQUAL,
  GFX_COMPARE_ALWAYS
} gfx_compare_func;

typedef enum {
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

typedef enum {
  GFX_BLEND_OPERATION_INVALID,
  GFX_BLEND_ADD,
  GFX_BLEND_SUBTRACT,
  GFX_BLEND_REVERSE_SUBTRACT,
  GFX_BLEND_MIN,
  GFX_BLEND_MAX
} gfx_blend_operation;

typedef enum {
  GFX_TYPE_VERTEX,
  GFX_TYPE_INDEX,
  GFX_TYPE_STORAGE,
} gfx_buffer_type;

typedef enum {
  GFX_USAGE_STATIC,
  GFX_USAGE_DYNAMIC,
  GFX_USAGE_STREAM,
} gfx_buffer_usage;

typedef enum {
  GFX_READ_WRITE,
  GFX_READ_ONLY,
  GFX_WRITE_ONLY,
} gfx_readwrite_usage;

typedef enum {
  GFX_FILTER_NEAREST,
  GFX_FILTER_LINEAR,
} gfx_filter;

typedef enum {
  GFX_WRAP_REPEAT,
  GFX_WRAP_CLAMP_TO_EDGE,
  GFX_WRAP_CLAMP_TO_BORDER,
  GFX_WRAP_MIRRORED_REPEAT,
} gfx_wrap;

typedef enum {
  GFX_VERTEX_FORMAT_INVALID,
  GFX_VERTEX_FORMAT_FLOAT,
  GFX_VERTEX_FORMAT_VEC2,
  GFX_VERTEX_FORMAT_VEC3,
  GFX_VERTEX_FORMAT_VEC4,
  GFX_VERTEX_FORMAT_INT,
} gfx_vertex_format;

typedef enum {
  GFX_VERTEXSTEP_PER_VERTEX,
  GFX_VERTEXSTEP_PER_INSTANCE,
} gfx_vertex_step;

typedef enum {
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

typedef enum {
  GFX_PRIMITIVE_INVALID,
  GFX_PRIMITIVE_POINTS,
  GFX_PRIMITIVE_LINES,
  GFX_PRIMITIVE_LINE_STRIP,
  GFX_PRIMITIVE_LINE_LOOP,
  GFX_PRIMITIVE_TRIANGLES,
  GFX_PRIMITIVE_TRIANGLE_STRIP,
} gfx_primitive_type;

typedef enum {
  GFX_INDEX_FORMAT_NONE,
  GFX_INDEX_FORMAT_UINT16,
  GFX_INDEX_FORMAT_UINT32,
} gfx_index_format;

typedef enum {
  GFX_STAGE_INVALID,
  GFX_STAGE_VERTEX,
  GFX_STAGE_FRAGMENT,
  GFX_STAGE_COMPUTE,
} gfx_shader_stage;

typedef enum {
  GFX_LOAD_ACTION_LOAD,
  GFX_LOAD_ACTION_CLEAR,
  GFX_LOAD_ACTION_INVALIDATE,
} gfx_load_action;

typedef enum {
  GFX_STORE_ACTION_STORE,
  GFX_STORE_ACTION_INVALIDATE,
} gfx_store_action;

// API Definitions - Structs

// Resource Handles

typedef struct {
  uint32_t id;
} gfx_swapchain;

typedef struct {
  uint32_t id;
} gfx_buffer;

typedef struct {
  uint32_t id;
} gfx_image;

typedef struct {
  uint32_t id;
} gfx_view;

typedef struct {
  uint32_t id;
} gfx_sampler;

typedef struct {
  uint32_t id;
} gfx_shader;

typedef struct {
  uint32_t id;
} gfx_render_pipeline;

typedef struct {
  uint32_t id;
} gfx_compute_pipeline;

// Render State

typedef struct {
  bool is_test;
  bool is_write;
  gfx_pixel_format pixel_format;
  gfx_compare_func compare_func;
} gfx_depth;

typedef struct {
  bool enabled;
  gfx_blend_factor src_factor_rgb;
  gfx_blend_factor dst_factor_rgb;
  gfx_blend_operation op_rgb;
  gfx_blend_factor src_factor_alpha;
  gfx_blend_factor dst_factor_alpha;
  gfx_blend_operation op_alpha;
} gfx_blend;

// Vertex Layout

typedef struct {
  int stride;
  gfx_vertex_step step_func;
  int step_rate;
} gfx_vertex_layout;

typedef struct {
  const char *glsl_name;
  gfx_vertex_format format;
} gfx_vertex_shader_attribute;

typedef struct {
  gfx_vertex_format format;
} gfx_vertex_pipeline_attribute;

// Shader Interface

typedef struct {
  const char *glsl_name;
  gfx_uniform_format format;
  uint16_t array_count;
} gfx_glsl_uniform;

typedef struct {
  gfx_shader_stage stage;
  gfx_buffer_usage usage;
  uint32_t size;
} gfx_uniform_block;

typedef struct {
  const char *glsl_name;
  gfx_shader_stage stage;
  int view_slot;
  int sampler_slot;
} gfx_texture_sampler;

typedef struct {
  gfx_shader_stage stage;
  gfx_readwrite_usage access;
} gfx_shader_storage;

typedef struct {
  const char *glsl_name;
  gfx_shader_stage stage;
} gfx_shader_image;

// Pass & Bindings

typedef struct {
  gfx_view view;
  gfx_load_action load_action;
  vec4_t clear_color;
  gfx_store_action store_action;
} gfx_color_attachment;

typedef struct {
  gfx_view view;

  gfx_load_action depth_load_action;
  float depth_clear_value;
  gfx_store_action depth_store_action;

  gfx_load_action stencil_load_action;
  uint8_t stencil_clear_value;
  gfx_store_action stencil_store_action;
} gfx_depthstencil_attachment;

// typedef struct {
//
// } gfx_attachments;

typedef struct {
  int32_t vp_x;
  int32_t vp_y;
  uint32_t vp_w;
  uint32_t vp_h;

  uint32_t sc_x;
  uint32_t sc_y;
  uint32_t sc_w;
  uint32_t sc_h;

  gfx_color_attachment color_attachments[GFX_MAX_COLOR_ATTACHMENTS];
  gfx_color_attachment resolve_attachments[GFX_MAX_COLOR_ATTACHMENTS];
  gfx_depthstencil_attachment depth_stencil_attachment;

  // gfx_pixel_format color_format;
  // gfx_pixel_format depth_format;
  // gfx_attachments attachments;
  // gfx_swapchain swapchain;
} gfx_pass;

typedef struct {
  gfx_shader shader;
  int local_size_x;
  int local_size_y;
  int local_size_z;
} gfx_compute;

typedef struct {
  gfx_buffer vertex_buffer;
  gfx_buffer index_buffer;
  gfx_buffer storage_buffers[GFX_MAX_STORAGEBUFFER_BINDSLOTS];
  gfx_view shader_images[GFX_MAX_SHADER_IMAGES];
  gfx_view views[GFX_MAX_VIEW_BINDSLOTS];
  gfx_sampler samplers[GFX_MAX_SAMPLER_BINDSLOTS];
} gfx_render_bindings;

typedef struct {
  gfx_buffer storage_buffers[GFX_MAX_STORAGEBUFFER_BINDSLOTS];
  gfx_view views[GFX_MAX_VIEW_BINDSLOTS];
  gfx_sampler samplers[GFX_MAX_SAMPLER_BINDSLOTS];
} gfx_comptue_bindings;

typedef struct {
  int uniform_buffer_slot;
  const void *data;
  size_t size;
} gfx_uniforms;

// Function Declarations

typedef struct {
  uint16_t buffer_pool_size;
  uint16_t image_pool_size;
  uint16_t view_pool_size;
  uint16_t sampler_pool_size;
  uint16_t shader_pool_size;
  uint16_t render_pipeline_pool_size;
  uint16_t compute_pipeline_pool_size;
  uint16_t swapchain_pool_size;
} gfx_desc;

typedef struct {
  const void *data;
  size_t size;
  gfx_buffer_type type;
  gfx_buffer_usage usage;
} gfx_buffer_desc;

typedef struct {
  const char *shader_str;
} gfx_shader_desc;

// typedef struct {
//   const char *shader_str;
//   gfx_vertex_shader_attribute attributes[GFX_MAX_VERTEX_ATTRIBUTES];
//   // gfx_texture_sampler texture_samplers[GFX_MAX_SHADER_TEXTURE_SAMPLERS];
//   // gfx_uniform_block uniform_blocks[GFX_MAX_UNIFORMBLOCK_BINDSLOTS];
//   // gfx_shader_storage storage_buffers[GFX_MAX_STORAGEBUFFER_BINDSLOTS];
//   // gfx_shader_image images[GFX_MAX_SHADER_IMAGES];
// } gfx_vertex_shader_desc;
//
// typedef struct {
//   const char *shader_str;
//   gfx_texture_sampler texture_samplers[GFX_MAX_SHADER_TEXTURE_SAMPLERS];
//   gfx_uniform_block uniform_blocks[GFX_MAX_UNIFORMBLOCK_BINDSLOTS];
//   gfx_shader_storage storage_buffers[GFX_MAX_STORAGEBUFFER_BINDSLOTS];
//   gfx_shader_image images[GFX_MAX_SHADER_IMAGES];
// } gfx_frag_shader_desc;
//
// typedef struct {
//   const char *shader_str;
//   gfx_texture_sampler texture_samplers[GFX_MAX_SHADER_TEXTURE_SAMPLERS];
//   gfx_uniform_block uniform_blocks[GFX_MAX_UNIFORMBLOCK_BINDSLOTS];
//   gfx_shader_storage storage_buffers[GFX_MAX_STORAGEBUFFER_BINDSLOTS];
//   gfx_shader_image images[GFX_MAX_SHADER_IMAGES];
// } gfx_compute_shader_desc;

// typedef struct {
//   const char *vert;
//   const char *frag;
//   gfx_vertex_shader_attribute attributes[GFX_MAX_VERTEX_ATTRIBUTES];
//   gfx_texture_sampler texture_samplers[GFX_MAX_SHADER_TEXTURE_SAMPLERS];
//   gfx_uniform_block uniform_blocks[GFX_MAX_UNIFORMBLOCK_BINDSLOTS];
//   gfx_shader_storage storage_buffers[GFX_MAX_STORAGEBUFFER_BINDSLOTS];
//   gfx_shader_image images[GFX_MAX_SHADER_IMAGES];
// } gfx_shader_desc;

// typedef struct {
//   const char *compute;
//   gfx_vertex_shader_attribute attributes[GFX_MAX_VERTEX_ATTRIBUTES];
//   gfx_texture_sampler texture_samplers[GFX_MAX_SHADER_TEXTURE_SAMPLERS];
//   gfx_uniform_block uniform_blocks[GFX_MAX_UNIFORMBLOCK_BINDSLOTS];
//   gfx_shader_storage storage_buffers[GFX_MAX_STORAGEBUFFER_BINDSLOTS];
//   gfx_shader_image images[GFX_MAX_SHADER_IMAGES];
// } gfx_compute_desc;

typedef struct {
  gfx_pixel_format pixel_format;
  // gfx_color_mask write_mask;
  gfx_blend blend;
} gfx_color_target_state;

typedef struct {
  gfx_shader vertex_shader;
  gfx_shader fragment_shader;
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
} gfx_render_pipeline_desc;

typedef struct {
  gfx_shader compute_shader;
} gfx_compute_pipeline_desc;

typedef struct {
  bool is_swapchain;
  const void *data;
  size_t size;
  int width;
  int height;
  int sample_count;
  gfx_image_type image_type;
  gfx_pixel_format pixel_format;
} gfx_image_desc;

typedef struct {
  gfx_image image;
  gfx_view_type view_type;
  gfx_readwrite_usage rw_usage;
} gfx_view_desc;

typedef struct {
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

typedef void (*gfx_gl_present_fn)(void *user_data);
typedef void (*gfx_gl_createctx_fn)(void *user_data);

typedef struct {
  uint32_t width;
  uint32_t height;
  gfx_pixel_format format;
  union {
    struct {
      void *user_data;
      gfx_gl_present_fn present;
      gfx_gl_createctx_fn createctx;
    } opengl;
    struct {
      void *surface;
    } vulkan;
  };
} gfx_swapchain_desc;

// API Definitions - Public Functions

// Resource Creation

gfx_buffer gfx_create_buf(const gfx_buffer_desc *desc);
gfx_buffer gfx_destroy_buf(const gfx_buffer *buf);

gfx_image gfx_create_image(const gfx_image_desc *desc);
gfx_image gfx_destroy_image(const gfx_image *img);

gfx_view gfx_create_view(const gfx_view_desc *desc);
gfx_view gfx_destroy_view(const gfx_view *view);

// gfx_sampler gfx_create_sampler(const gfx_sampler_desc *desc);

gfx_shader gfx_create_vertex_shader(const gfx_shader_desc *desc);
gfx_shader gfx_create_fragment_shader(const gfx_shader_desc *desc);
gfx_shader gfx_create_compute_shader(const gfx_shader_desc *desc);
gfx_shader gfx_destroy_shader(const gfx_shader shader);

gfx_render_pipeline gfx_create_render_pipeline(
  const gfx_render_pipeline_desc *desc);
gfx_render_pipeline gfx_destroy_render_pipeline(
  const gfx_render_pipeline *pipeline);
gfx_compute_pipeline gfx_create_compute_pipeline(
  const gfx_compute_pipeline_desc *desc);
gfx_render_pipeline gfx_destroy_compute_pipeline(
  const gfx_render_pipeline *pipeline);

gfx_swapchain gfx_create_swapchain(const gfx_swapchain_desc *desc);
gfx_swapchain gfx_destroy_swapchain(const gfx_swapchain *sc);

gfx_view gfx_swapchain_acquire(const gfx_swapchain sc);

// Render Commands

void gfx_begin_render(const gfx_pass *pass);
void gfx_end_render(const gfx_pass *pass);

void gfx_begin_compute(const gfx_compute *compute);
void gfx_end_compute(const gfx_compute *compute);

void gfx_use_render_pipeline(const gfx_render_pipeline *pipeline);
void gfx_use_render_bindings(const gfx_render_bindings *binds);

void gfx_use_uniforms(
  const int uniform_block_slot, const void *data, size_t size);
void gfx_dispatch(int num_groups_x, int num_groups_y, int num_groups_z);
void gfx_draw(
  uint32_t base_element, uint32_t num_elements, uint32_t num_instances);
void gfx_present(const gfx_swapchain *sc);

// GFX Library Management

void gfx_init(const gfx_desc *desc);
void gfx_shut(void);

//  ▄████  ██████ ██  ██   ██ ▄▄   ▄▄ ▄▄▄▄  ▄▄
// ██  ▄▄▄ ██▄▄    ████    ██ ██▀▄▀██ ██▄█▀ ██
//  ▀███▀  ██     ██  ██   ██ ██   ██ ██    ██▄▄▄

#ifdef GFX_IMPL

// GFX Implementation - Common

// Constants
#define GFX_INVALID_POOL_ID 0
#define GFX_POOL_MAX_CHUNKS 1024

// GFX Implementation - Logging

#ifdef GFX_DEBUG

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

#define _GFX_LOG_DEBUG(...)                                                    \
  _gfx_log(_GFX_LOG_LEVEL_DEBUG, GFX_FILENAME, __func__, __LINE__, __VA_ARGS__)

#define _GFX_LOG_SUCCESS(...)                                                  \
  _gfx_log(                                                                    \
    _GFX_LOG_LEVEL_SUCCESS, GFX_FILENAME, __func__, __LINE__, __VA_ARGS__)

#define _GFX_LOG_WARN(...)                                                     \
  _gfx_log(                                                                    \
    _GFX_LOG_LEVEL_WARNING, GFX_FILENAME, __func__, __LINE__, __VA_ARGS__)

#define _GFX_LOG_ERR(...)                                                      \
  _gfx_log(_GFX_LOG_LEVEL_ERROR, GFX_FILENAME, __func__, __LINE__, __VA_ARGS__)

#endif // GFX_DEBUG

// GFX Implementation - Memory Pooling

typedef struct {
  void *pool;        // raw memory for blocks
  size_t block_size; // size of each block
  uint32_t free_list[GFX_POOL_MAX_CHUNKS];
  uint8_t alive[GFX_POOL_MAX_CHUNKS]; // allocation state
  uint32_t free_count;
  uint32_t size; // number of chunks
} _gfx_mem_pool_t;

// block_size = size of the struct you want to store
// total_chunks = number of elements in the pool
void _gfx_mem_pool_init(
  _gfx_mem_pool_t *mp, size_t block_size, uint32_t total_chunks) {
  GFX_UNUSED(mp);
  GFX_ASSERT(mp);

  if (total_chunks > GFX_POOL_MAX_CHUNKS)
    total_chunks = GFX_POOL_MAX_CHUNKS;

  mp->size       = total_chunks;
  mp->block_size = block_size;
  mp->free_count = total_chunks;

  // allocate memory for the pool
  mp->pool = GFX_ALLOC(block_size * total_chunks);
  GFX_ASSERT(mp->pool);

  // initialize free list IDs (start at 1) and alive flags
  for (uint32_t i = 0; i < total_chunks; i++) {
    mp->free_list[i] = i + 1; // IDs 1..size
    mp->alive[i]     = 0;
  }
}

// reset pool (all slots free, IDs start at 1 again)
void _gfx_mem_pool_reset(_gfx_mem_pool_t *mp) {
  GFX_UNUSED(mp);
  GFX_ASSERT(mp);

  mp->free_count = mp->size;
  for (uint32_t i = 0; i < mp->size; i++) {
    mp->free_list[i] = i + 1;
    mp->alive[i]     = 0;
  }
}

// allocate a slot and return its ID (1..size), or 0 if pool is full
uint32_t _gfx_pool_alloc(_gfx_mem_pool_t *mp) {
  GFX_UNUSED(mp);
  GFX_ASSERT(mp);

  if (mp->free_count == 0)
    return GFX_INVALID_POOL_ID;

  uint32_t id       = mp->free_list[--mp->free_count];
  mp->alive[id - 1] = 1; // mark slot alive
  return id;
}

// free a previously allocated slot by ID
void _gfx_pool_free(_gfx_mem_pool_t *mp, uint32_t id) {
  GFX_UNUSED(mp);
  GFX_UNUSED(id);
  GFX_ASSERT(mp);
  GFX_ASSERT(id != GFX_INVALID_POOL_ID);
  GFX_ASSERT(id > 0 && id <= mp->size);
  GFX_ASSERT(mp->alive[id - 1]);

  mp->alive[id - 1]               = 0;
  mp->free_list[mp->free_count++] = id;
}

// get a pointer to the allocated struct by ID
void *_gfx_pool_ptr(_gfx_mem_pool_t *mp, uint32_t id) {
  GFX_UNUSED(mp);
  GFX_UNUSED(id);
  GFX_ASSERT(mp);
  GFX_ASSERT(id != GFX_INVALID_POOL_ID);
  GFX_ASSERT(id > 0 && id <= mp->size);
  GFX_ASSERT(mp->alive[id - 1]);

  return (uint8_t *)mp->pool + (id - 1) * mp->block_size;
}

// destroy pool
void _gfx_mem_pool_destroy(_gfx_mem_pool_t *mp) {
  GFX_ASSERT(mp);
  GFX_FREE(mp->pool);
  mp->pool       = NULL;
  mp->size       = 0;
  mp->free_count = 0;
}

void _gfx_mem_pool_foreach_alive(
  _gfx_mem_pool_t *mp, void (*func)(void *pool_ptr)) {
  GFX_ASSERT(mp);
  uint32_t snapshot[GFX_POOL_MAX_CHUNKS];
  uint32_t count = 0;

  for (uint32_t i = 0; i < mp->size; i++) {
    if (mp->alive[i])
      snapshot[count++] = i;
  }

  for (uint32_t j = 0; j < count; j++) {
    func(_gfx_pool_ptr(mp, snapshot[j] + 1));
  }
}

#define _GFX_POOL_GET(pool, id, type) ((type *)_gfx_pool_ptr((pool), (id)))

// GFX Implementation - GFX State

static bool _GFX_IS_INITIALIZED;

static _gfx_mem_pool_t *_GFX_POOL_BUFFERS;
static _gfx_mem_pool_t *_GFX_POOL_IMAGES;
static _gfx_mem_pool_t *_GFX_POOL_VIEWS;
static _gfx_mem_pool_t *_GFX_POOL_SAMPLERS;
static _gfx_mem_pool_t *_GFX_POOL_SHADERS;
static _gfx_mem_pool_t *_GFX_POOL_RENDER_PIPELINES;
static _gfx_mem_pool_t *_GFX_POOL_COMPUTE_PIPELINES;
static _gfx_mem_pool_t *_GFX_POOL_SWAPCHAINS;

// GFX Implementation - OpenGL Backend

#ifdef GFX_OPENGL

// OpenGL Backend - Debugging

#ifdef GFX_DEBUG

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
#define _GFX_CHECK_GL_SHADER_ERROR(shader, status_code)                        \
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
#define _GFX_CHECK_GL_PROGRAM_ERROR(prog, status_code)                         \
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

#define _GFX_CHECK_GL_FRAMEBUFFER()                                            \
  _gfx_check_framebuffer_status(__FUNCTION__, __LINE__)

#else
#define _GFX_CHECK_GL_ERROR()
#define _GFX_CHECK_GL_SHADER_ERROR(shader, status_code)
#define _GFX_CHECK_GL_PROGRAM_ERROR(program, status_code)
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
  void *user_data;
  gfx_gl_present_fn present;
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
//   _gfx_gl_uniform_block_t gl_uniform_blocks[GFX_MAX_UNIFORMBLOCK_BINDSLOTS];
//   _gfx_gl_shader_attribute_t gl_attributes[GFX_MAX_VERTEX_ATTRIBUTES];
//   _gfx_gl_shader_storage_t
//   gl_shader_storages[GFX_MAX_STORAGEBUFFER_BINDSLOTS]; int8_t
//   gl_texture_slots[GFX_MAX_SHADER_TEXTURE_SAMPLERS]; int8_t
//   gl_image_slots[GFX_MAX_SHADER_IMAGES];
// } _gfx_gl_shader_t;
// typedef _gfx_gl_shader_t _gfx_shader_t;
//
// typedef struct {
//   int view_slots[GFX_MAX_SHADER_TEXTURE_SAMPLERS];
//   int sampler_slots[GFX_MAX_SHADER_TEXTURE_SAMPLERS];
//   GLuint gl_program;
//   _gfx_gl_uniform_block_t gl_uniform_blocks[GFX_MAX_UNIFORMBLOCK_BINDSLOTS];
//   _gfx_gl_shader_storage_t
//   gl_shader_storages[GFX_MAX_STORAGEBUFFER_BINDSLOTS]; int8_t
//   gl_texture_slots[GFX_MAX_SHADER_TEXTURE_SAMPLERS]; int8_t
//   gl_image_slots[GFX_MAX_SHADER_IMAGES];
// } _gfx_gl_program_t;
// typedef _gfx_gl_program_t _gfx_program_t;

// Pipeline Types

typedef struct {
  gfx_vertex_format format;
  GLint size;
  GLenum type;
  GLboolean normalized;
  GLsizei stride;
  const GLvoid *pointer;
} _gfx_gl_pipeline_attribute_t;

// typedef struct {
//   bool is_compute;
//   _gfx_program_t shader;
//   _gfx_gl_pipeline_attribute_t attributes[GFX_MAX_VERTEX_ATTRIBUTES];
//   GLenum gl_primitive_format;
//   GLenum gl_index_format;
//   gfx_blend gl_blend[GFX_MAX_COLOR_ATTACHMENTS];
//   gfx_depth depth;
//   gfx_cull cull;
//   bool alpa_to_coverage;
//   bool sample_shading;
//   float min_sample_shading;
//   bool polygon_offset;
//   float polygon_offset_factor;
//   float polygon_offset_units;
// } _gfx_gl_pipeline_t;
// typedef _gfx_gl_pipeline_t _gfx_pipeline_t;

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
typedef _gfx_gl_compute_pipeline_t _gfx_gl_compute_pipeline_t;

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
static GLenum _gfx_gl_target(const gfx_buffer_type type) {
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
static GLenum _gfx_gl_usage(const gfx_buffer_usage usage) {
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

static GLenum _gfx_gl_image_type_to_gl_target(int image_type, bool is_msaa) {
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

static GLenum _gfx_gl_pixel_format_to_gl_internalformat(int pixel_format) {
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

static GLenum _gfx_gl_pixel_format_to_gl_format(int pixel_format) {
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

static GLenum _gfx_gl_pixel_format_to_gl_type(int pixel_format) {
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

static GLenum _gfx_gl_min_filter(
  gfx_filter min_filter, gfx_filter mipmap_filter) {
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

static GLenum _gfx_gl_mag_filter(gfx_filter mag_filter) {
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

static size_t _gfx_gl_bytes_per_pixel(gfx_pixel_format fmt) {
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

void _gfx_gl_bind_texture(const _gfx_image_t *image, GLenum gl_attachment,
  GLuint mip_level, GLuint layer) {
  GFX_UNUSED(image);
  GFX_UNUSED(gl_attachment);
  GFX_ASSERT(image);

  const GLuint gl_target  = image->gl_target;
  const GLuint gl_texture = image->gl_texture;

  GFX_ASSERT(image->width > 0);
  GFX_ASSERT(image->height > 0);
  GFX_ASSERT(gl_texture != 0);

  GFX_ASSERT(glIsTexture(gl_texture)); // texture exists
  GFX_ASSERT(mip_level >= 0);          // mip must be >= 0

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
    _GFX_CHECK_GL_ERROR();
    break;
  }
  default: {
    glFramebufferTextureLayer(
      GL_FRAMEBUFFER, gl_attachment, gl_texture, mip_level, layer);
    _GFX_CHECK_GL_ERROR();
    break;
  }
  }
}

void _gfx_gl_unbind_texture(GLenum gl_attachment) {
  glFramebufferTexture2D(GL_FRAMEBUFFER, gl_attachment, GL_TEXTURE_2D, 0, 0);
  _GFX_CHECK_GL_ERROR();
}

// Resource Creation

_gfx_buffer_t *_gfx_gl_create_buf(
  _gfx_buffer_t *buf, const gfx_buffer_desc *desc) {
  GFX_UNUSED(buf);
  GFX_ASSERT(buf);

  const GLenum gl_target = _gfx_gl_target(desc->type);
  const GLenum gl_usage  = _gfx_gl_usage(desc->usage);

  GLuint gl_buf = 0;
  glGenBuffers(1, &gl_buf);
  _GFX_CHECK_GL_ERROR();

  glBindBuffer(gl_target, gl_buf);
  _GFX_CHECK_GL_ERROR();

  glBufferData(gl_target, desc->size, desc->data, gl_usage);
  _GFX_CHECK_GL_ERROR();

  glBindBuffer(gl_target, 0);
  _GFX_CHECK_GL_ERROR();

  buf->gl_buf = gl_buf;

  return buf;
}

void _gfx_gl_destroy_buf(_gfx_buffer_t *buf) {
  GFX_UNUSED(buf);
  GFX_ASSERT(buf);

  glDeleteBuffers(1, &buf->gl_buf);
  _GFX_CHECK_GL_ERROR();

  *buf = (_gfx_buffer_t){0};
}

_gfx_image_t *_gfx_gl_create_img(
  _gfx_image_t *img, const gfx_image_desc *desc) {
  GFX_UNUSED(img);
  GFX_UNUSED(desc);
  GFX_ASSERT(img);
  GFX_ASSERT(desc);

  const bool is_msaa = desc->sample_count > 1;

  GLenum target = _gfx_gl_image_type_to_gl_target(desc->image_type, is_msaa);
  GFX_ASSERT(target != 0);

  GLuint gl_tex = 0;
  glGenTextures(1, &gl_tex);
  _GFX_CHECK_GL_ERROR();
  GFX_ASSERT(gl_tex != 0);

  glBindTexture(target, gl_tex);
  _GFX_CHECK_GL_ERROR();

  GLenum internalformat =
    _gfx_gl_pixel_format_to_gl_internalformat(desc->pixel_format);
  GFX_ASSERT(internalformat != 0);
  GLenum format = _gfx_gl_pixel_format_to_gl_format(desc->pixel_format);
  GFX_ASSERT(format != 0);
  GLenum type = _gfx_gl_pixel_format_to_gl_type(desc->pixel_format);
  GFX_ASSERT(type != 0);

  const int num_slices = desc->image_type == GFX_IMAGETYPE_CUBE ? 6 : 1;

  int max_dim  = desc->width > desc->height ? desc->width : desc->height;
  int num_mips = 1 + (int)floor(log2((double)max_dim));

  const GLsizei image_w     = desc->width;
  const GLsizei image_h     = desc->height;
  const GLsizei image_depth = num_slices;

  // Allocate storage for image
  if (is_msaa) {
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

  // Upload image data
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
                               _gfx_gl_bytes_per_pixel(desc->pixel_format);
      for (int i = 0; i < 6; i++) {
        const GLenum gl_cubeface_target = GL_TEXTURE_CUBE_MAP_POSITIVE_X + i;
        const GLvoid *face_data = (const uint8_t *)desc->data + i * face_size;
        glTexSubImage2D(gl_cubeface_target, 0, 0, 0, desc->width, desc->height,
          format, type, face_data);
        _GFX_CHECK_GL_ERROR();
      }
      break;
    }
    case GFX_IMAGETYPE_3D:
    case GFX_IMAGETYPE_ARRAY: {
      glTexSubImage3D(target, 0, 0, 0, 0, desc->width, desc->height, num_slices,
        format, type, desc->data);
      _GFX_CHECK_GL_ERROR();
      break;
    }
    }

    glGenerateMipmap(target);
    _GFX_CHECK_GL_ERROR();
  }

  glBindTexture(target, 0);
  _GFX_CHECK_GL_ERROR();

  img->is_swapchain = desc->is_swapchain;
  img->sample_count = desc->sample_count;
  img->pixel_format = desc->pixel_format;
  img->image_type   = desc->image_type;
  img->width        = desc->width;
  img->height       = desc->height;
  img->num_slices   = num_slices;
  img->num_mips     = num_mips;
  img->gl_target    = target;
  img->gl_texture   = gl_tex;

  return img;
}

void _gfx_gl_destroy_img(_gfx_image_t *img) {
  GFX_UNUSED(img);
  GFX_ASSERT(img);

  // Swapchain images are externally owned
  if (!img->is_swapchain) {
    if (img->gl_texture != 0) {
      glDeleteTextures(1, &img->gl_texture);
      _GFX_CHECK_GL_ERROR();
      img->gl_texture = 0;
    }
  }
}

_gfx_view_t *_gfx_gl_create_view(_gfx_view_t *view, const gfx_view_desc *desc) {
  GFX_UNUSED(view);
  GFX_UNUSED(desc);
  GFX_ASSERT(view);
  GFX_ASSERT(desc);

  _gfx_image_t *img =
    _GFX_POOL_GET(_GFX_POOL_IMAGES, desc->image.id, _gfx_image_t);
  GFX_ASSERT(img);

  if (desc->view_type == GFX_VIEWTYPE_TEXTURE) {
    GLuint gl_tex_view = 0;
    glGenTextures(1, &gl_tex_view);
    _GFX_CHECK_GL_ERROR();
    GFX_ASSERT(gl_tex_view != 0);
    view->gl_tex_view = gl_tex_view;

    GLenum internalformat =
      _gfx_gl_pixel_format_to_gl_internalformat(img->pixel_format);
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

    GLenum mip_level = 0; // TODO
    GLuint layer     = 0; // TODO
    _gfx_gl_bind_texture(img, GL_COLOR_ATTACHMENT0, mip_level, layer);

    // Setup color attachments for the framebuffer
    static const GLenum gl_draw_buf = GL_COLOR_ATTACHMENT0;
    glDrawBuffers(1, &gl_draw_buf);
    _GFX_CHECK_GL_ERROR();

    _GFX_CHECK_GL_FRAMEBUFFER();

    // Bind original framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, gl_orig_fb);
    _GFX_CHECK_GL_ERROR();
  }

  view->image_ref = desc->image;
  view->rw_usage  = desc->rw_usage;
  view->view_type = desc->view_type;

  return view;
}

void _gfx_gl_destroy_view(_gfx_view_t *view) {
  GFX_UNUSED(view);
  GFX_ASSERT(view);

  if (view->view_type == GFX_VIEWTYPE_TEXTURE) {
    if (view->gl_tex_view != 0) {
      glDeleteTextures(1, &view->gl_tex_view);
      _GFX_CHECK_GL_ERROR();
      view->gl_tex_view = 0;
    }

  } else if (view->view_type == GFX_VIEWTYPE_COLOR_ATTACHMENT ||
             view->view_type == GFX_VIEWTYPE_DEPTHSTENCIL_ATTACHMENT) {

    // Deleter allocated renderbuffers or textures here...

  } else if (view->view_type == GFX_VIEWTYPE_RESOLVE_ATTACHMENT) {
    if (view->gl_msaa_resolve_buffer != 0) {
      glDeleteFramebuffers(1, &view->gl_msaa_resolve_buffer);
      _GFX_CHECK_GL_ERROR();
      view->gl_msaa_resolve_buffer = 0;
    }
  }

  // Clear references
  view->image_ref.id = 0;
  view->rw_usage     = 0;
  view->view_type    = 0;
}

_gfx_shader_t *_gfx_gl_create_vertex_shader(
  _gfx_shader_t *shader, const gfx_shader_desc *desc) {
  GLuint vert = glCreateShader(GL_VERTEX_SHADER);
  _GFX_CHECK_GL_ERROR();
  glShaderSource(vert, 1, &desc->shader_str, NULL);
  _GFX_CHECK_GL_ERROR();
  glCompileShader(vert);
  _GFX_CHECK_GL_ERROR();
  _GFX_CHECK_GL_SHADER_ERROR(vert, GL_COMPILE_STATUS);

  shader->gl_shader = vert;

  return shader;
}

_gfx_shader_t *_gfx_gl_create_fragment_shader(
  _gfx_shader_t *shader, const gfx_shader_desc *desc) {

  GLuint frag = glCreateShader(GL_FRAGMENT_SHADER);
  _GFX_CHECK_GL_ERROR();
  glShaderSource(frag, 1, &desc->shader_str, NULL);
  _GFX_CHECK_GL_ERROR();
  glCompileShader(frag);
  _GFX_CHECK_GL_ERROR();
  _GFX_CHECK_GL_SHADER_ERROR(frag, GL_COMPILE_STATUS);

  shader->gl_shader = frag;

  return shader;
}

_gfx_shader_t *_gfx_gl_create_compute_shader(
  _gfx_shader_t *shader, const gfx_shader_desc *desc) {

  GLuint compute = glCreateShader(GL_COMPUTE_SHADER);
  _GFX_CHECK_GL_ERROR();
  _GFX_CHECK_GL_ERROR();
  glShaderSource(compute, 1, &desc->shader_str, NULL);
  _GFX_CHECK_GL_ERROR();
  glCompileShader(compute);
  _GFX_CHECK_GL_ERROR();
  _GFX_CHECK_GL_SHADER_ERROR(compute, GL_COMPILE_STATUS);

  shader->gl_shader = compute;

  return shader;
}

void _gfx_gl_destroy_shader(_gfx_shader_t *shader) {
  glDeleteShader(shader->gl_shader);
  _GFX_CHECK_GL_ERROR();
}

_gfx_render_pipeline_t *_gfx_gl_create_render_pipeline(
  _gfx_render_pipeline_t *pipeline, const gfx_render_pipeline_desc *desc) {
  GFX_UNUSED(pipeline);
  GFX_UNUSED(desc);
  GFX_ASSERT(pipeline);
  GFX_ASSERT(desc);

  GLuint gl_program = glCreateProgram();
  _GFX_CHECK_GL_ERROR();
  GFX_ASSERT((int)gl_program > 0);

  glAttachShader(gl_program, pipeline->gl_vert);
  _GFX_CHECK_GL_ERROR();
  glAttachShader(gl_program, pipeline->gl_frag);
  _GFX_CHECK_GL_ERROR();
  glLinkProgram(gl_program);
  _GFX_CHECK_GL_ERROR();
  _GFX_CHECK_GL_PROGRAM_ERROR(gl_program, GL_LINK_STATUS);

  // Blend mode
  for (int i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++) {
    if (desc->colors[i].pixel_format != GFX_PIXELFORMAT_INVALID) {
      pipeline->gl_blend[i] = desc->colors[i].blend;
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
      continue;
    }

    const gfx_vertex_pipeline_attribute *attr = &desc->attributes[i];

    GLint size  = 0;        // Number of components, e.g. vec4 = 4 components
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

    pipeline->gl_attributes[i].format     = attr->format;
    pipeline->gl_attributes[i].size       = size;
    pipeline->gl_attributes[i].type       = type;
    pipeline->gl_attributes[i].normalized = normalized;
    pipeline->gl_attributes[i].stride     = stride;
    pipeline->gl_attributes[i].pointer    = pointer;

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

  pipeline->gl_program            = gl_program;
  pipeline->gl_primitive_format   = primitive;
  pipeline->gl_index_format       = gl_index_format;
  pipeline->depth                 = desc->depth;
  pipeline->cull                  = desc->cull;
  pipeline->alpa_to_coverage      = desc->alpa_to_coverage;
  pipeline->sample_shading        = desc->sample_shading;
  pipeline->min_sample_shading    = desc->min_sample_shading;
  pipeline->polygon_offset        = desc->polygon_offset;
  pipeline->polygon_offset_factor = desc->polygon_offset_factor;
  pipeline->polygon_offset_units  = desc->polygon_offset_units;

  return pipeline;
}

void _gfx_gl_destroy_render_pipeline(_gfx_render_pipeline_t *pipeline) {
  GFX_UNUSED(pipeline);
  GFX_ASSERT(pipeline);

  glDeleteProgram(pipeline->gl_program);
  _GFX_CHECK_GL_ERROR();
}

_gfx_swapchain_t *_gfx_gl_create_swapchain(_gfx_swapchain_t *sc) {
  GFX_UNUSED(sc);
  GFX_ASSERT(sc);

  // These images are not used for drawing to, they are just there for the
  // image's is_swapchain flag
  // This enables consistent API for the user through the swapchain object and
  // the acquire swapchain view function

  gfx_image swapchain_image = gfx_create_image(&(gfx_image_desc){
    .is_swapchain = true,
    .width        = sc->width,
    .height       = sc->height,
    .pixel_format = sc->format,
    .image_type   = GFX_IMAGETYPE_2D,
    .data         = NULL,
    .size         = 0,
    .sample_count = 0,
  });

  sc->default_framebuffer_view = gfx_create_view(&(gfx_view_desc){
    .view_type = GFX_VIEWTYPE_COLOR_ATTACHMENT,
    .image     = swapchain_image,
    .rw_usage  = GFX_READ_WRITE,
  });

  return sc;
}

void _gfx_gl_destroy_swapchain(_gfx_gl_swapchain_t *sc) {
  GFX_UNUSED(sc);
  GFX_ASSERT(sc);
  GFX_ASSERT(sc->default_framebuffer_view.id != GFX_INVALID_POOL_ID);

  _gfx_view_t *view = _GFX_POOL_GET(
    _GFX_POOL_VIEWS, sc->default_framebuffer_view.id, _gfx_view_t);
  GFX_ASSERT(view);

  // gfx_destroy_image(&view->image_ref);
  // gfx_destroy_view(&sc->default_framebuffer_view);
}

gfx_view _gfx_gl_swapchain_acquire(const _gfx_gl_swapchain_t *sc) {
  GFX_UNUSED(sc);
  return sc->default_framebuffer_view;
}

// Render Commands

void _gfx_gl_begin_render(const gfx_pass *pass) {
  GFX_UNUSED(pass);

  bool is_swapchain  = false; // Set later
  bool is_draw_color = false; // Set later
  bool is_draw_depthstencil =
    pass->depth_stencil_attachment.view.id != GFX_INVALID_POOL_ID;

  // Check for swapchain pass
  int num_color_attachments = 0;
  for (int i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++) {
    const gfx_view *color_view_handle = &pass->color_attachments[i].view;
    if (color_view_handle->id == GFX_INVALID_POOL_ID) {
      continue;
    }

    _gfx_view_t *color_view =
      _GFX_POOL_GET(_GFX_POOL_VIEWS, color_view_handle->id, _gfx_view_t);
    _gfx_image_t *color_img =
      _GFX_POOL_GET(_GFX_POOL_IMAGES, color_view->image_ref.id, _gfx_image_t);

    if (color_img->is_swapchain) {
      // Only 1 swapchain attachment is allowed and must be at colors[0]
      GFX_ASSERT(i == 0);
      is_swapchain = true;
    }
    num_color_attachments++;
  }

  // Bind OpenGL framebuffers
  if (is_swapchain) {
    // Only swapchain color attachment allowed when rendering to swapchain
    GFX_ASSERT(num_color_attachments == 1);

    // Bind default framebuffer for screen rendering
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    _GFX_CHECK_GL_ERROR();
  } else {
    // Bind global offscreen framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, _gfx_gl_state->gl_framebuffer);
    _GFX_CHECK_GL_ERROR();

    GLenum draw_buffers[GFX_MAX_COLOR_ATTACHMENTS] = {0};

    // Bind non-swapchain color attachments
    for (int i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++) {
      const GLenum gl_attachment        = GL_COLOR_ATTACHMENT0 + i;
      const gfx_view *color_view_handle = &pass->color_attachments[i].view;

      if (color_view_handle->id != GFX_INVALID_POOL_ID) {
        _gfx_view_t *color_view =
          _GFX_POOL_GET(_GFX_POOL_VIEWS, color_view_handle->id, _gfx_view_t);
        _gfx_image_t *color_img = _GFX_POOL_GET(
          _GFX_POOL_IMAGES, color_view->image_ref.id, _gfx_image_t);

        // TODO: Mip-level and layer should come from the view
        _gfx_gl_bind_texture(color_img, gl_attachment, 0, 0);
        draw_buffers[i] = gl_attachment;

        is_draw_color = true;
      } else { // Unbind unused color attachments
        _gfx_gl_unbind_texture(gl_attachment);
        draw_buffers[i] = GL_NONE;
      }
    }

    // Assign draw buffers
    if (is_draw_color) {
      glDrawBuffers(GFX_MAX_COLOR_ATTACHMENTS, draw_buffers);
      _GFX_CHECK_GL_ERROR();
    } else {
      glDrawBuffer(GL_NONE);
      _GFX_CHECK_GL_ERROR();
    }

    // Bind depth-stencil attachments
    if (is_draw_depthstencil) {
      _gfx_view_t *depthstencil_view = _GFX_POOL_GET(
        _GFX_POOL_VIEWS, pass->depth_stencil_attachment.view.id, _gfx_view_t);
      _gfx_image_t *depthstencil_img = _GFX_POOL_GET(
        _GFX_POOL_IMAGES, depthstencil_view->image_ref.id, _gfx_image_t);

      GLenum gl_attachment = 0;
      switch (depthstencil_img->pixel_format) {
      case GFX_PIXELFORMAT_DEPTH:
        gl_attachment = GL_DEPTH_ATTACHMENT;
        break;
      case GFX_PIXELFORMAT_DEPTH_STENCIL:
        gl_attachment = GL_DEPTH_STENCIL_ATTACHMENT;
        break;
      default:
        gl_attachment = 0;
        break;
      }
      GFX_ASSERT(gl_attachment != 0);

      // TODO: Mip-level and layer should come from the view
      _gfx_gl_bind_texture(depthstencil_img, gl_attachment, 0, 0);
    } else { // Unbind unused depth-stencil attachments
      _gfx_gl_unbind_texture(GL_DEPTH_ATTACHMENT);
      _gfx_gl_unbind_texture(GL_DEPTH_STENCIL_ATTACHMENT);
    }
  } // End of "if(swapchain){}"

  // Check for valid framebuffer setup before drawing
  _GFX_CHECK_GL_FRAMEBUFFER();

  // Set viewport transform space
  glViewport(pass->vp_x, pass->vp_y, pass->vp_w, pass->vp_h);
  _GFX_CHECK_GL_ERROR();

  // Set viewport draw area
  if (pass->sc_w > 0 && pass->sc_h > 0) {
    glScissor(pass->sc_x, pass->sc_y, pass->sc_w, pass->sc_h);
    _GFX_CHECK_GL_ERROR();
  }

  if (is_draw_depthstencil) {
    glDepthMask(GL_TRUE);
    _GFX_CHECK_GL_ERROR();
  } else {
    glDepthMask(GL_FALSE);
    _GFX_CHECK_GL_ERROR();
  }

  if (is_swapchain) {
    const gfx_color_attachment *color_attachment = &pass->color_attachments[0];

    switch (color_attachment->load_action) {
    case GFX_LOAD_ACTION_LOAD: {
      break;
    }
    case GFX_LOAD_ACTION_CLEAR: {
      // When using swapchain, we enforce the user to have only one swapchain
      // color in slot 0
      const vec4_t *clear_color_v4 = &pass->color_attachments[0].clear_color;
      glClearColor(clear_color_v4->x, clear_color_v4->y, clear_color_v4->z,
        clear_color_v4->w);
      _GFX_CHECK_GL_ERROR();
      glClear(GL_COLOR_BUFFER_BIT);
      _GFX_CHECK_GL_ERROR();
      break;
    }
    case GFX_LOAD_ACTION_INVALIDATE: {
      break;
    }
    }
  } else {
    for (int i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++) {
      const gfx_color_attachment *color_attachment =
        &pass->color_attachments[i];
      if (color_attachment->view.id == GFX_INVALID_POOL_ID) {
        continue;
      }

      switch (color_attachment->load_action) {
      case GFX_LOAD_ACTION_LOAD:
        break;
      case GFX_LOAD_ACTION_CLEAR:
        const vec4_t *clear_color_v4 = &color_attachment->clear_color;
        GLfloat clear_color[4]       = {
          clear_color_v4->x,
          clear_color_v4->y,
          clear_color_v4->z,
          clear_color_v4->w,
        };
        glClearBufferfv(GL_COLOR, i, clear_color);
        _GFX_CHECK_GL_ERROR();
        break;
      case GFX_LOAD_ACTION_INVALIDATE:
        break;
      }
    }
  }

  if (is_draw_depthstencil) {
    gfx_load_action depth_load_action =
      pass->depth_stencil_attachment.depth_load_action;
    gfx_load_action stencil_load_action =
      pass->depth_stencil_attachment.stencil_load_action;

    GLfloat depth_clear_value =
      pass->depth_stencil_attachment.depth_clear_value;
    GLuint stencil_clear_value =
      pass->depth_stencil_attachment.stencil_clear_value;

    if (depth_load_action == GFX_LOAD_ACTION_CLEAR &&
        stencil_load_action == GFX_LOAD_ACTION_CLEAR) {
      glClearBufferfi(
        GL_DEPTH_STENCIL, 0, depth_clear_value, stencil_clear_value);
      _GFX_CHECK_GL_ERROR();
    } else {
      switch (depth_load_action) {
      case GFX_LOAD_ACTION_LOAD:
        break;
      case GFX_LOAD_ACTION_CLEAR:
        glClearBufferfv(GL_DEPTH, 0, &depth_clear_value);
        _GFX_CHECK_GL_ERROR();
        break;
      case GFX_LOAD_ACTION_INVALIDATE:
        break;
      }
      switch (stencil_load_action) {
      case GFX_LOAD_ACTION_LOAD:
        break;
      case GFX_LOAD_ACTION_CLEAR:
        glClearBufferuiv(GL_STENCIL, 0, &stencil_clear_value);
        _GFX_CHECK_GL_ERROR();
        break;
      case GFX_LOAD_ACTION_INVALIDATE:
        break;
      }
    }
  }

  _gfx_gl_state->is_swapchain = is_swapchain;
}

void _gfx_gl_end_render(const gfx_pass *pass) {
  GFX_UNUSED(pass);
}

void _gfx_gl_use_render_pipeline(const _gfx_render_pipeline_t *pipeline) {
  GFX_UNUSED(pipeline);
  GFX_ASSERT(pipeline);
  GFX_ASSERT((int)pipeline->gl_program > 0);

  glUseProgram(pipeline->gl_program);
  _GFX_CHECK_GL_ERROR();

  // Depth test
  if (pipeline->depth.is_test) {
    glEnable(GL_DEPTH_TEST);
    _GFX_CHECK_GL_ERROR();
  } else {
    glDisable(GL_DEPTH_TEST);
    _GFX_CHECK_GL_ERROR();
  }

  // Depth func
  GLenum gl_depth_func = _gfx_gl_compare_func(pipeline->depth.compare_func);
  GFX_ASSERT(gl_depth_func != 0);
  glDepthFunc(gl_depth_func);
  _GFX_CHECK_GL_ERROR();

  // Depth mask
  glDepthMask(pipeline->depth.is_write ? GL_TRUE : GL_FALSE);
  _GFX_CHECK_GL_ERROR();

  // Alpha to coverage
  if (pipeline->alpa_to_coverage) {
    glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    _GFX_CHECK_GL_ERROR();
  } else {
    glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    _GFX_CHECK_GL_ERROR();
  }

  // Sample shading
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

  // Polygon offset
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
  if (_gfx_gl_state->is_swapchain) {

    // If is swapchain pass, there should be only one color (swapchain)
    // attachment, which should always be in slot 0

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
  } else {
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
  }

  // Cull mode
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
    if (pipeline->gl_attributes[i].format == GFX_VERTEX_FORMAT_INVALID) {
      glDisableVertexAttribArray(i);
      _GFX_CHECK_GL_ERROR();
    } else {
      glEnableVertexAttribArray(i);
      _GFX_CHECK_GL_ERROR();
    }
  }

  _gfx_gl_state->render_pipeline = pipeline;
}

void _gfx_gl_use_render_bindings(const gfx_render_bindings *binds) {
  GFX_UNUSED(binds);
  GFX_ASSERT(binds);

  // Vertex buffer must be bound for rendering vertices
  GFX_ASSERT(binds->vertex_buffer.id != GFX_INVALID_POOL_ID);

  const _gfx_render_pipeline_t *pipeline = _gfx_gl_state->render_pipeline;

  // TODO: Barriers
  // TODO: vertex attributes: glVertexAttribDivisor
  GFX_ASSERT(pipeline);
  GFX_ASSERT(pipeline->gl_program > 0);

  // Bind texture samplers
  for (int i = 0; i < GFX_MAX_SHADER_TEXTURE_SAMPLERS; i++) {
    // glActiveTexture(GL_TEXTURE0 + gl_tex_slot);
    // _GFX_CHECK_GL_ERROR();
    // glBindTexture(gl_target, gl_texture);
    // _GFX_CHECK_GL_ERROR();
    // glBindSampler(gl_tex_slot, gl_sampler);
    // _GFX_CHECK_GL_ERROR();
  }

  // Bind shader images
  for (int i = 0; i < GFX_MAX_SHADER_IMAGES; i++) {
    // glBindTexture(GL_TEXTURE_2D, texture);
    // _GFX_CHECK_GL_ERROR();
    // glGetTexLevelParameteriv(
    //   GL_TEXTURE_2D, mip_level, GL_TEXTURE_WIDTH, &tex_width);
    // GFX_ASSERT(tex_width > 0);
    // glBindImageTexture(
    //   unit, texture, mip_level, layered, layer, access, internalformat);
    // _GFX_CHECK_GL_ERROR();
  }

  // Bind storage buffers
  for (int i = 0; i < GFX_MAX_STORAGEBUFFER_BINDSLOTS; i++) {
    if (binds->storage_buffers[i].id == GFX_INVALID_POOL_ID) {
      continue;
    }

    _gfx_buffer_t *buf = _GFX_POOL_GET(
      _GFX_POOL_BUFFERS, binds->storage_buffers[i].id, _gfx_buffer_t);
    GFX_ASSERT(buf);
    GFX_ASSERT(buf->gl_buf > 0);

    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, i, buf->gl_buf);
    _GFX_CHECK_GL_ERROR();
  }

  // Bind vertex buffer
  _gfx_buffer_t *vbuf =
    _GFX_POOL_GET(_GFX_POOL_BUFFERS, binds->vertex_buffer.id, _gfx_buffer_t);
  GFX_ASSERT(vbuf);
  GFX_ASSERT(vbuf->gl_buf > 0);

  glBindBuffer(GL_ARRAY_BUFFER, vbuf->gl_buf);
  _GFX_CHECK_GL_ERROR();

  // Bind index buffer
  if (pipeline->gl_index_format != GFX_INDEX_FORMAT_NONE) {
    GFX_ASSERT(binds->index_buffer.id != GFX_INVALID_POOL_ID);

    _gfx_buffer_t *ibuf =
      _GFX_POOL_GET(_GFX_POOL_BUFFERS, binds->index_buffer.id, _gfx_buffer_t);
    GFX_ASSERT(ibuf);
    GFX_ASSERT(ibuf->gl_buf > 0);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibuf->gl_buf);
    _GFX_CHECK_GL_ERROR();
  } else {
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    _GFX_CHECK_GL_ERROR();
  }

  // Assign vertex attribute pointers
  for (int i = 0; i < GFX_MAX_VERTEX_ATTRIBUTES; i++) {
    if (pipeline->gl_attributes[i].format == GFX_VERTEX_FORMAT_INVALID) {
      continue;
    }

    GLuint index          = i;
    GLint size            = pipeline->gl_attributes[i].size;
    GLenum type           = pipeline->gl_attributes[i].type;
    GLboolean normalized  = pipeline->gl_attributes[i].normalized;
    GLsizei stride        = pipeline->gl_attributes[i].stride;
    const GLvoid *pointer = pipeline->gl_attributes[i].pointer;

    glVertexAttribPointer(index, size, type, normalized, stride, pointer);
    _GFX_CHECK_GL_ERROR();
  }
}

void _gfx_gl_draw(
  uint32_t base_element, uint32_t num_elements, uint32_t num_instances) {
  GFX_UNUSED(base_element);
  GFX_UNUSED(num_elements);
  GFX_UNUSED(num_instances);

  const _gfx_render_pipeline_t *pipeline = _gfx_gl_state->render_pipeline;
  GFX_ASSERT(pipeline);
  GFX_ASSERT(pipeline->gl_program > 0);

#if defined(GFX_DEBUG)
  GLint bound_vbo = 0;
  glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &bound_vbo);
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
}

void _gfx_gl_set_default_gl_state(void) {
  _gfx_gl_state->is_swapchain    = false;
  _gfx_gl_state->render_pipeline = NULL;

  glFrontFace(GL_CCW);
  _GFX_CHECK_GL_ERROR();

  glDepthMask(GL_FALSE);
  _GFX_CHECK_GL_ERROR();
}

void _gfx_gl_present(const gfx_swapchain *sc) {
  GFX_UNUSED(sc);

  _gfx_gl_swapchain_t *_sc =
    _GFX_POOL_GET(_GFX_POOL_SWAPCHAINS, sc->id, _gfx_gl_swapchain_t);
  GFX_ASSERT(_sc);

  _sc->present(_sc->user_data);

  _gfx_gl_set_default_gl_state();
}

// Backend Management

void _gfx_gl_init_backend(const gfx_desc *desc) {
  GFX_UNUSED(desc);

  _GFX_CHECK_GL_ERROR();

  _gfx_gl_state = GFX_ALLOC(sizeof(_gfx_gl_state_t));
  GFX_ASSERT(_gfx_gl_state);

  // Initialize global vao
  glGenVertexArrays(
    1, &_gfx_gl_state->gl_vao); // global mutable vertex array object
  _GFX_CHECK_GL_ERROR();

  glBindVertexArray(_gfx_gl_state->gl_vao);
  _GFX_CHECK_GL_ERROR();

  // Initialize global framebuffer
  glGenFramebuffers(
    1, &_gfx_gl_state->gl_framebuffer); // global mutable framebuffer
  _GFX_CHECK_GL_ERROR();

  // Set defaults
  _gfx_gl_set_default_gl_state();
  _GFX_CHECK_GL_ERROR();
}

void _gfx_gl_shut_backend(void) {
  GFX_ASSERT(_gfx_gl_state);
  GFX_FREE(_gfx_gl_state);
}

#endif // GFX_OPENGL

// GFX Implementation - Vulkan Backend

#ifdef GFX_VULKAN

// Vulkan Backend - Structs

// Resources

typedef struct {

} _gfx_vk_swapchain_t;
typedef _gfx_vk_swapchain_t _gfx_swapchain_t;

// Vulkan Backend - Functions

// Backend Management

void _gfx_vk_init_backend(const gfx_desc *desc) {
  GFX_UNUSED(desc);
}

#endif // GFX_VULKAN

// GFX Implementation - Public API

// Defaults

gfx_desc _gfx_desc_defaults(const gfx_desc *desc) {
  GFX_UNUSED(desc);
  GFX_ASSERT(desc);
  gfx_desc _desc;
  _desc.buffer_pool_size           = max(desc->buffer_pool_size, 64);
  _desc.image_pool_size            = max(desc->image_pool_size, 64);
  _desc.view_pool_size             = max(desc->view_pool_size, 64);
  _desc.sampler_pool_size          = max(desc->sampler_pool_size, 64);
  _desc.shader_pool_size           = max(desc->shader_pool_size, 64);
  _desc.render_pipeline_pool_size  = max(desc->render_pipeline_pool_size, 64);
  _desc.compute_pipeline_pool_size = max(desc->compute_pipeline_pool_size, 64);
  _desc.swapchain_pool_size        = max(desc->swapchain_pool_size, 64);
  return _desc;
}

_gfx_buffer_t *_gfx_buffer_defaults(
  _gfx_buffer_t *buf, const gfx_buffer_desc *desc) {
  GFX_UNUSED(buf);
  GFX_UNUSED(desc);
  GFX_ASSERT(buf);
  GFX_ASSERT(desc);

  *buf        = (_gfx_buffer_t){0};
  buf->gl_buf = 0;

  return buf;
}

_gfx_view_t *_gfx_view_defaults(_gfx_view_t *view, const gfx_view_desc *desc) {
  GFX_UNUSED(view);
  GFX_UNUSED(desc);
  GFX_ASSERT(view);
  GFX_ASSERT(desc);

  *view = (_gfx_view_t){0};

  view->gl_tex_view = 0;

  GFX_ASSERT(desc->view_type != GFX_VIEWTYPE_INVALID);

  return view;
}

gfx_pass _gfx_pass_defaults(const gfx_pass *pass) {
  GFX_UNUSED(pass);
  GFX_ASSERT(pass);

  GFX_ASSERT(pass->vp_w > 0);
  GFX_ASSERT(pass->vp_h > 0);

  return *pass;
}
_gfx_swapchain_t *_gfx_swapchain_defaults(
  _gfx_swapchain_t *sc, const gfx_swapchain_desc *desc) {
  GFX_UNUSED(sc);
  GFX_UNUSED(desc);
  GFX_ASSERT(sc);
  GFX_ASSERT(desc);

  *sc = (_gfx_swapchain_t){0};

#if defined(GFX_OPENGL)
  sc->width                    = desc->width;
  sc->height                   = desc->height;
  sc->format                   = desc->format;
  sc->default_framebuffer_view = (gfx_view){0};
  sc->present                  = desc->opengl.present;
  sc->user_data                = desc->opengl.user_data;
#elif defined(GFX_VULKAN)
#endif

  return sc;
}

_gfx_shader_t *_gfx_shader_defaults(
  _gfx_shader_t *shader, const gfx_shader_desc *desc) {
  GFX_UNUSED(shader);
  GFX_UNUSED(desc);
  GFX_ASSERT(shader);
  GFX_ASSERT(desc);

  *shader = (_gfx_shader_t){0};

#if defined(GFX_OPENGL)
#elif defined(GFX_VULKAN)
#endif

  return shader;
}

_gfx_render_pipeline_t *_gfx_render_pipeline_defaults(
  _gfx_render_pipeline_t *pipeline, const gfx_render_pipeline_desc *desc) {
  GFX_UNUSED(pipeline);
  GFX_UNUSED(desc);
  GFX_ASSERT(pipeline);
  GFX_ASSERT(desc);
  GFX_ASSERT(desc->primitive != GFX_PRIMITIVE_INVALID);

  *pipeline = (_gfx_render_pipeline_t){0};

  // Blend mode
  for (int i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++) {
    pipeline->gl_blend[i].enabled          = false;
    pipeline->gl_blend[i].src_factor_rgb   = GFX_BLEND_FACTOR_INVALID;
    pipeline->gl_blend[i].src_factor_alpha = GFX_BLEND_FACTOR_INVALID;
    pipeline->gl_blend[i].op_rgb           = GFX_BLEND_OPERATION_INVALID;
    pipeline->gl_blend[i].dst_factor_rgb   = GFX_BLEND_FACTOR_INVALID;
    pipeline->gl_blend[i].dst_factor_alpha = GFX_BLEND_FACTOR_INVALID;
    pipeline->gl_blend[i].op_alpha         = GFX_BLEND_OPERATION_INVALID;
  }

  // Vertex attributes
  for (int i = 0; i < GFX_MAX_VERTEX_ATTRIBUTES; i++) {
    pipeline->gl_attributes[i].format     = GFX_VERTEX_FORMAT_INVALID;
    pipeline->gl_attributes[i].size       = 0;
    pipeline->gl_attributes[i].type       = 0;
    pipeline->gl_attributes[i].normalized = 0;
    pipeline->gl_attributes[i].stride     = 0;
    pipeline->gl_attributes[i].pointer    = NULL;
  }

#if defined(GFX_OPENGL)

  _gfx_shader_t *vert =
    _GFX_POOL_GET(_GFX_POOL_SHADERS, desc->vertex_shader.id, _gfx_shader_t);
  GFX_ASSERT(vert);
  GFX_ASSERT(vert->gl_shader != 0);
  pipeline->gl_vert = vert->gl_shader;

  _gfx_shader_t *frag =
    _GFX_POOL_GET(_GFX_POOL_SHADERS, desc->fragment_shader.id, _gfx_shader_t);
  GFX_ASSERT(frag);
  GFX_ASSERT(frag->gl_shader != 0);
  pipeline->gl_frag = frag->gl_shader;

  // typedef struct {
  //   gfx_vertex_format format;
  //   GLint size;
  //   GLenum type;
  //   GLboolean normalized;
  //   GLsizei stride;
  //   const GLvoid *pointer;
  // } _gfx_gl_pipeline_attribute_t;

  // for (int i = 0; i < GFX_MAX_VERTEX_ATTRIBUTES; i++) {
  //   pipeline->attributes[i].format = GFX_VERTEX_FORMAT_INVALID;
  // }

#elif defined(GFX_VULKAN)
#endif

  return pipeline;
}

// Resource Creation

gfx_buffer gfx_create_buf(const gfx_buffer_desc *desc) {
  GFX_UNUSED(desc);
  uint32_t id = _gfx_pool_alloc(_GFX_POOL_BUFFERS);
  GFX_ASSERT(id != GFX_INVALID_POOL_ID);

  _gfx_buffer_t *buf = _GFX_POOL_GET(_GFX_POOL_BUFFERS, id, _gfx_buffer_t);
  GFX_ASSERT(buf);

  buf = _gfx_buffer_defaults(buf, desc);

#if defined(GFX_OPENGL)
  buf = _gfx_gl_create_buf(buf, desc);
#elif defined(GFX_VULKAN)
#endif

  return (gfx_buffer){id};
}

gfx_buffer gfx_destroy_buf(const gfx_buffer *buf) {
  GFX_UNUSED(buf);
  GFX_ASSERT(buf->id != GFX_INVALID_POOL_ID);

  _gfx_buffer_t *_buf =
    _GFX_POOL_GET(_GFX_POOL_BUFFERS, buf->id, _gfx_buffer_t);
  GFX_ASSERT(_buf);

#if defined(GFX_OPENGL)
  _gfx_gl_destroy_buf(_buf);
#elif defined(GFX_VULKAN)
#endif

  _gfx_pool_free(_GFX_POOL_BUFFERS, buf->id);

  return (gfx_buffer){GFX_INVALID_POOL_ID};
}

gfx_image gfx_create_image(const gfx_image_desc *desc) {
  GFX_UNUSED(desc);
  GFX_ASSERT(desc);

  uint32_t id = _gfx_pool_alloc(_GFX_POOL_IMAGES);
  GFX_ASSERT(id != GFX_INVALID_POOL_ID);

  _gfx_image_t *img = _GFX_POOL_GET(_GFX_POOL_IMAGES, id, _gfx_image_t);
  GFX_ASSERT(img);

#if defined(GFX_OPENGL)
  img = _gfx_gl_create_img(img, desc);
#elif defined(GFX_VULKAN)
#endif

  return (gfx_image){id};
}

gfx_image gfx_destroy_image(const gfx_image *img) {
  GFX_UNUSED(img);
  GFX_ASSERT(img);
  GFX_ASSERT(img->id != GFX_INVALID_POOL_ID);

  _gfx_image_t *_img = _GFX_POOL_GET(_GFX_POOL_IMAGES, img->id, _gfx_image_t);
  GFX_ASSERT(_img);

#if defined(GFX_OPENGL)
  _gfx_gl_destroy_img(_img);
#elif defined(GFX_VULKAN)
#endif

  _gfx_pool_free(_GFX_POOL_IMAGES, img->id);

  return (gfx_image){GFX_INVALID_POOL_ID};
}

gfx_view gfx_create_view(const gfx_view_desc *desc) {
  GFX_UNUSED(desc);
  GFX_ASSERT(desc);

  uint32_t id = _gfx_pool_alloc(_GFX_POOL_VIEWS);
  GFX_ASSERT(id != GFX_INVALID_POOL_ID);

  _gfx_view_t *view = _GFX_POOL_GET(_GFX_POOL_VIEWS, id, _gfx_view_t);
  GFX_ASSERT(view);

  view = _gfx_view_defaults(view, desc);

#if defined(GFX_OPENGL)
  view = _gfx_gl_create_view(view, desc);
#elif defined(GFX_VULKAN)
#endif

  return (gfx_view){id};
}

gfx_view gfx_destroy_view(const gfx_view *view) {
  GFX_UNUSED(view);
  GFX_ASSERT(view);

  _gfx_view_t *_view = _GFX_POOL_GET(_GFX_POOL_VIEWS, view->id, _gfx_view_t);
  GFX_ASSERT(_view);

#if defined(GFX_OPENGL)
  _gfx_gl_destroy_view(_view);
#elif defined(GFX_VULKAN)
#endif

  _gfx_pool_free(_GFX_POOL_VIEWS, view->id);

  return (gfx_view){GFX_INVALID_POOL_ID};
}

// gfx_sampler gfx_create_sampler(const gfx_sampler_desc *desc) {
//   GFX_UNUSED(desc);
// }

gfx_shader gfx_create_vertex_shader(const gfx_shader_desc *desc) {
  GFX_UNUSED(desc);
  GFX_ASSERT(desc);

  uint32_t id = _gfx_pool_alloc(_GFX_POOL_SHADERS);
  GFX_ASSERT(id != GFX_INVALID_POOL_ID);

  _gfx_shader_t *shader = _GFX_POOL_GET(_GFX_POOL_SHADERS, id, _gfx_shader_t);
  GFX_ASSERT(shader);

  shader = _gfx_shader_defaults(shader, desc);

#if defined(GFX_OPENGL)
  shader = _gfx_gl_create_vertex_shader(shader, desc);
#elif defined(GFX_VULKAN)
#endif

  return (gfx_shader){id};
}

gfx_shader gfx_create_fragment_shader(const gfx_shader_desc *desc) {
  GFX_UNUSED(desc);
  GFX_ASSERT(desc);

  uint32_t id = _gfx_pool_alloc(_GFX_POOL_SHADERS);
  GFX_ASSERT(id != GFX_INVALID_POOL_ID);

  _gfx_shader_t *shader = _GFX_POOL_GET(_GFX_POOL_SHADERS, id, _gfx_shader_t);
  GFX_ASSERT(shader);

  shader = _gfx_shader_defaults(shader, desc);

#if defined(GFX_OPENGL)
  shader = _gfx_gl_create_fragment_shader(shader, desc);
#elif defined(GFX_VULKAN)
#endif

  return (gfx_shader){id};
}

gfx_shader gfx_create_compute_shader(const gfx_shader_desc *desc) {
  GFX_UNUSED(desc);
  GFX_ASSERT(desc);

  uint32_t id = _gfx_pool_alloc(_GFX_POOL_SHADERS);
  GFX_ASSERT(id != GFX_INVALID_POOL_ID);

  _gfx_shader_t *shader = _GFX_POOL_GET(_GFX_POOL_SHADERS, id, _gfx_shader_t);
  GFX_ASSERT(shader);

  shader = _gfx_shader_defaults(shader, desc);

#if defined(GFX_OPENGL)
  shader = _gfx_gl_create_compute_shader(shader, desc);
#elif defined(GFX_VULKAN)
#endif

  return (gfx_shader){id};
}

gfx_shader gfx_destroy_shader(const gfx_shader shader) {
  GFX_UNUSED(shader);
  GFX_ASSERT(shader.id != GFX_INVALID_POOL_ID);

  _gfx_shader_t *_shader =
    _GFX_POOL_GET(_GFX_POOL_SHADERS, shader.id, _gfx_shader_t);
  GFX_ASSERT(_shader);

#if defined(GFX_OPENGL)
  _gfx_gl_destroy_shader(_shader);
#elif defined(GFX_VULKAN)
#endif

  _gfx_pool_free(_GFX_POOL_SHADERS, shader.id);

  return (gfx_shader){GFX_INVALID_POOL_ID};
}

gfx_render_pipeline gfx_create_render_pipeline(
  const gfx_render_pipeline_desc *desc) {
  GFX_UNUSED(desc);
  GFX_ASSERT(desc);

  uint32_t id = _gfx_pool_alloc(_GFX_POOL_RENDER_PIPELINES);
  GFX_ASSERT(id != GFX_INVALID_POOL_ID);

  _gfx_render_pipeline_t *pipeline =
    _GFX_POOL_GET(_GFX_POOL_RENDER_PIPELINES, id, _gfx_render_pipeline_t);
  GFX_ASSERT(pipeline);

  pipeline = _gfx_render_pipeline_defaults(pipeline, desc);

#if defined(GFX_OPENGL)
  pipeline = _gfx_gl_create_render_pipeline(pipeline, desc);
#elif defined(GFX_VULKAN)
#endif

  return (gfx_render_pipeline){id};
}

gfx_render_pipeline gfx_destroy_render_pipeline(
  const gfx_render_pipeline *pipeline) {
  GFX_UNUSED(pipeline);
  GFX_ASSERT(pipeline->id != GFX_INVALID_POOL_ID);

  _gfx_render_pipeline_t *_pipeline = _GFX_POOL_GET(
    _GFX_POOL_RENDER_PIPELINES, pipeline->id, _gfx_render_pipeline_t);
  GFX_ASSERT(_pipeline);

#if defined(GFX_OPENGL)
  _gfx_gl_destroy_render_pipeline(_pipeline);
#elif defined(GFX_VULKAN)
#endif

  _gfx_pool_free(_GFX_POOL_RENDER_PIPELINES, pipeline->id);

  return (gfx_render_pipeline){GFX_INVALID_POOL_ID};
}

gfx_compute_pipeline gfx_create_compute_pipeline(
  const gfx_compute_pipeline_desc *desc) {
}

gfx_swapchain gfx_create_swapchain(const gfx_swapchain_desc *desc) {
  GFX_UNUSED(desc);
  GFX_ASSERT(desc);

  uint32_t id = _gfx_pool_alloc(_GFX_POOL_SWAPCHAINS);

  // invalid id = out of memory
  // out of memory = program should not continue
  GFX_ASSERT(id != GFX_INVALID_POOL_ID);

  _gfx_swapchain_t *sc =
    _GFX_POOL_GET(_GFX_POOL_SWAPCHAINS, id, _gfx_swapchain_t);
  GFX_ASSERT(sc);

  sc = _gfx_swapchain_defaults(sc, desc);

#if defined(GFX_OPENGL)
  sc = _gfx_gl_create_swapchain(sc);
#elif defined(GFX_VULKAN)
#endif

  return (gfx_swapchain){id};
}

gfx_swapchain gfx_destroy_swapchain(const gfx_swapchain *sc) {
  GFX_UNUSED(sc);
  GFX_ASSERT(sc->id != GFX_INVALID_POOL_ID);

  _gfx_swapchain_t *_pipeline =
    _GFX_POOL_GET(_GFX_POOL_SWAPCHAINS, sc->id, _gfx_swapchain_t);
  GFX_ASSERT(_pipeline);

#if defined(GFX_OPENGL)
  _gfx_gl_destroy_swapchain(_pipeline);
#elif defined(GFX_VULKAN)
#endif

  _gfx_pool_free(_GFX_POOL_SWAPCHAINS, sc->id);

  return (gfx_swapchain){GFX_INVALID_POOL_ID};
}

gfx_view gfx_swapchain_acquire(const gfx_swapchain sc) {
  GFX_UNUSED(sc);

  _gfx_swapchain_t *_sc =
    _GFX_POOL_GET(_GFX_POOL_SWAPCHAINS, sc.id, _gfx_swapchain_t);
  GFX_ASSERT(_sc);

#if defined(GFX_OPENGL)
  return _gfx_gl_swapchain_acquire(_sc);
#elif defined(GFX_VULKAN)
  return _gfx_vk_swapchain_acquire(sc);
#endif
}

// Render Commands

// Swapchain image must be at colors[0], because  OpenGL enforces this via
// framebuffer 0 and it keeps the API consistent across backends
void gfx_begin_render(const gfx_pass *pass) {
  GFX_UNUSED(pass);
  GFX_ASSERT(_GFX_IS_INITIALIZED);
  GFX_ASSERT(pass);

  gfx_pass _pass = _gfx_pass_defaults(pass);

#if defined(GFX_OPENGL)
  _gfx_gl_begin_render(&_pass);
#elif defined(GFX_VULKAN)
#endif
}

void gfx_end_render(const gfx_pass *pass) {
  GFX_UNUSED(pass);
  GFX_ASSERT(_GFX_IS_INITIALIZED);
  GFX_ASSERT(pass);
  const gfx_pass _pass = _gfx_pass_defaults(pass);

#if defined(GFX_OPENGL)
  _gfx_gl_end_render(&_pass);
#elif defined(GFX_VULKAN)
#endif
}

void gfx_begin_compute(const gfx_compute *compute) {
  GFX_UNUSED(compute);
  GFX_ASSERT(_GFX_IS_INITIALIZED);
  GFX_ASSERT(compute);

#if defined(GFX_OPENGL)
#elif defined(GFX_VULKAN)
#endif
}

void gfx_end_compute(const gfx_compute *compute) {
  GFX_UNUSED(compute);
  GFX_ASSERT(_GFX_IS_INITIALIZED);
  GFX_ASSERT(compute);

#if defined(GFX_OPENGL)
#elif defined(GFX_VULKAN)
#endif
}

void gfx_use_render_pipeline(const gfx_render_pipeline *pipeline) {
  GFX_UNUSED(pipeline);
  GFX_ASSERT(_GFX_IS_INITIALIZED);
  GFX_ASSERT(pipeline);

  _gfx_render_pipeline_t *_pipeline = _GFX_POOL_GET(
    _GFX_POOL_RENDER_PIPELINES, pipeline->id, _gfx_render_pipeline_t);
  GFX_ASSERT(_pipeline);

#if defined(GFX_OPENGL)
  _gfx_gl_use_render_pipeline(_pipeline);
#elif defined(GFX_VULKAN)
#endif
}

void gfx_use_render_bindings(const gfx_render_bindings *binds) {
  GFX_UNUSED(binds);
  GFX_ASSERT(_GFX_IS_INITIALIZED);
  GFX_ASSERT(binds);

#if defined(GFX_OPENGL)
  _gfx_gl_use_render_bindings(binds);
#elif defined(GFX_VULKAN)
#endif
}

void gfx_use_uniforms(
  const int uniform_block_slot, const void *data, size_t size) {
  GFX_UNUSED(uniform_block_slot);
  GFX_UNUSED(data);
  GFX_UNUSED(size);
  GFX_ASSERT(_GFX_IS_INITIALIZED);
  GFX_ASSERT(uniform_block_slot >= 0 ||
             uniform_block_slot < GFX_MAX_UNIFORMBLOCK_BINDSLOTS);
  GFX_ASSERT(data);

#if defined(GFX_OPENGL)
#elif defined(GFX_VULKAN)
#endif
}

void gfx_dispatch(int num_groups_x, int num_groups_y, int num_groups_z) {
  GFX_UNUSED(num_groups_x);
  GFX_UNUSED(num_groups_y);
  GFX_UNUSED(num_groups_z);
  GFX_ASSERT(_GFX_IS_INITIALIZED);

#if defined(GFX_OPENGL)
#elif defined(GFX_VULKAN)
#endif
}

void gfx_draw(
  uint32_t base_element, uint32_t num_elements, uint32_t num_instances) {
  GFX_UNUSED(base_element);
  GFX_UNUSED(num_elements);
  GFX_UNUSED(num_instances);
  GFX_ASSERT(_GFX_IS_INITIALIZED);

#if defined(GFX_OPENGL)
  _gfx_gl_draw(base_element, num_elements, num_instances);
#elif defined(GFX_VULKAN)
#endif
}

void gfx_present(const gfx_swapchain *sc) {
  GFX_UNUSED(sc);
  GFX_ASSERT(_GFX_IS_INITIALIZED);

#if defined(GFX_OPENGL)
  _gfx_gl_present(sc);
#elif defined(GFX_VULKAN)
#endif
}

// GFX Library Management

void _gfx_init_memory_pools(const gfx_desc *desc) {
  GFX_UNUSED(desc);
  GFX_ASSERT(desc);

  _GFX_POOL_BUFFERS           = GFX_ALLOC(sizeof(_gfx_mem_pool_t));
  _GFX_POOL_IMAGES            = GFX_ALLOC(sizeof(_gfx_mem_pool_t));
  _GFX_POOL_VIEWS             = GFX_ALLOC(sizeof(_gfx_mem_pool_t));
  _GFX_POOL_SAMPLERS          = GFX_ALLOC(sizeof(_gfx_mem_pool_t));
  _GFX_POOL_SHADERS           = GFX_ALLOC(sizeof(_gfx_mem_pool_t));
  _GFX_POOL_RENDER_PIPELINES  = GFX_ALLOC(sizeof(_gfx_mem_pool_t));
  _GFX_POOL_COMPUTE_PIPELINES = GFX_ALLOC(sizeof(_gfx_mem_pool_t));
  _GFX_POOL_SWAPCHAINS        = GFX_ALLOC(sizeof(_gfx_mem_pool_t));

  GFX_ASSERT(_GFX_POOL_BUFFERS);
  GFX_ASSERT(_GFX_POOL_IMAGES);
  GFX_ASSERT(_GFX_POOL_VIEWS);
  GFX_ASSERT(_GFX_POOL_SAMPLERS);
  GFX_ASSERT(_GFX_POOL_SHADERS);
  GFX_ASSERT(_GFX_POOL_RENDER_PIPELINES);
  GFX_ASSERT(_GFX_POOL_COMPUTE_PIPELINES);
  GFX_ASSERT(_GFX_POOL_SWAPCHAINS);

  _gfx_mem_pool_init(
    _GFX_POOL_BUFFERS, sizeof(_gfx_buffer_t), desc->buffer_pool_size);
  _gfx_mem_pool_init(
    _GFX_POOL_IMAGES, sizeof(_gfx_image_t), desc->image_pool_size);
  _gfx_mem_pool_init(
    _GFX_POOL_VIEWS, sizeof(_gfx_view_t), desc->view_pool_size);
  _gfx_mem_pool_init(
    _GFX_POOL_SAMPLERS, sizeof(_gfx_sampler_t), desc->sampler_pool_size);
  _gfx_mem_pool_init(
    _GFX_POOL_SHADERS, sizeof(_gfx_shader_t), desc->shader_pool_size);
  _gfx_mem_pool_init(_GFX_POOL_RENDER_PIPELINES, sizeof(_gfx_render_pipeline_t),
    desc->render_pipeline_pool_size);
  _gfx_mem_pool_init(_GFX_POOL_COMPUTE_PIPELINES,
    sizeof(_gfx_gl_compute_pipeline_t), desc->compute_pipeline_pool_size);
  _gfx_mem_pool_init(
    _GFX_POOL_SWAPCHAINS, sizeof(_gfx_swapchain_t), desc->swapchain_pool_size);
}

void _gfx_shut_memory_pools(void) {
  GFX_ASSERT(_GFX_POOL_BUFFERS);
  GFX_ASSERT(_GFX_POOL_IMAGES);
  GFX_ASSERT(_GFX_POOL_VIEWS);
  GFX_ASSERT(_GFX_POOL_SAMPLERS);
  GFX_ASSERT(_GFX_POOL_SHADERS);
  GFX_ASSERT(_GFX_POOL_RENDER_PIPELINES);
  GFX_ASSERT(_GFX_POOL_COMPUTE_PIPELINES);
  GFX_ASSERT(_GFX_POOL_SWAPCHAINS);

  _gfx_mem_pool_destroy(_GFX_POOL_BUFFERS);
  _gfx_mem_pool_destroy(_GFX_POOL_IMAGES);
  _gfx_mem_pool_destroy(_GFX_POOL_VIEWS);
  _gfx_mem_pool_destroy(_GFX_POOL_SAMPLERS);
  _gfx_mem_pool_destroy(_GFX_POOL_SHADERS);
  _gfx_mem_pool_destroy(_GFX_POOL_RENDER_PIPELINES);
  _gfx_mem_pool_destroy(_GFX_POOL_COMPUTE_PIPELINES);
  _gfx_mem_pool_destroy(_GFX_POOL_SWAPCHAINS);

  GFX_FREE(_GFX_POOL_BUFFERS);
  GFX_FREE(_GFX_POOL_IMAGES);
  GFX_FREE(_GFX_POOL_VIEWS);
  GFX_FREE(_GFX_POOL_SAMPLERS);
  GFX_FREE(_GFX_POOL_SHADERS);
  GFX_FREE(_GFX_POOL_RENDER_PIPELINES);
  GFX_FREE(_GFX_POOL_COMPUTE_PIPELINES);
  GFX_FREE(_GFX_POOL_SWAPCHAINS);
}

void _gfx_destroy_resources(void) {
  GFX_ASSERT(_GFX_POOL_BUFFERS);
  GFX_ASSERT(_GFX_POOL_IMAGES);
  GFX_ASSERT(_GFX_POOL_VIEWS);
  GFX_ASSERT(_GFX_POOL_SAMPLERS);
  GFX_ASSERT(_GFX_POOL_SHADERS);
  GFX_ASSERT(_GFX_POOL_RENDER_PIPELINES);
  GFX_ASSERT(_GFX_POOL_COMPUTE_PIPELINES);
  GFX_ASSERT(_GFX_POOL_SWAPCHAINS);

  _gfx_mem_pool_foreach_alive(
    _GFX_POOL_BUFFERS, (void (*)(void *))_gfx_gl_destroy_buf);
  _gfx_mem_pool_foreach_alive(
    _GFX_POOL_IMAGES, (void (*)(void *))_gfx_gl_destroy_img);
  _gfx_mem_pool_foreach_alive(
    _GFX_POOL_VIEWS, (void (*)(void *))_gfx_gl_destroy_view);
  // _gfx_mem_pool_foreach_alive(
  //   _GFX_POOL_SAMPLERS, (void (*)(void *))_gfx_gl_destroy_sampler);
  _gfx_mem_pool_foreach_alive(
    _GFX_POOL_SHADERS, (void (*)(void *))_gfx_gl_destroy_shader);
  _gfx_mem_pool_foreach_alive(_GFX_POOL_RENDER_PIPELINES,
    (void (*)(void *))_gfx_gl_destroy_render_pipeline);
  // _gfx_mem_pool_foreach_alive(_GFX_POOL_COMPUTE_PIPELINES,
  //   (void (*)(void *))_gfx_gl_destroy_compute_pipeline);
  _gfx_mem_pool_foreach_alive(
    _GFX_POOL_SWAPCHAINS, (void (*)(void *))_gfx_gl_destroy_swapchain);
}

void _gfx_init_backend(const gfx_desc *desc) {
  GFX_UNUSED(desc);
  GFX_ASSERT(desc);

#if defined(GFX_OPENGL)
  _gfx_gl_init_backend(desc);
#elif defined(GFX_VULKAN)
  _gfx_vk_init_backend(desc);
#endif
}

void _gfx_shut_backend(void) {
#if defined(GFX_OPENGL)
  _gfx_gl_shut_backend();
#elif defined(GFX_VULKAN)
#endif
}

void gfx_init(const gfx_desc *desc) {
  GFX_UNUSED(desc);
  GFX_ASSERT(!_GFX_IS_INITIALIZED);
  gfx_desc _desc = _gfx_desc_defaults(desc);

  _gfx_init_memory_pools(&_desc);
  _gfx_init_backend(&_desc);

  _GFX_IS_INITIALIZED = true;
}

void gfx_shut(void) {
  GFX_ASSERT(_GFX_IS_INITIALIZED);

  _gfx_destroy_resources();
  _gfx_shut_backend();
  _gfx_shut_memory_pools();

  _GFX_IS_INITIALIZED = false;
}

#endif // GFX_IMPL

#endif // GFX_H_
