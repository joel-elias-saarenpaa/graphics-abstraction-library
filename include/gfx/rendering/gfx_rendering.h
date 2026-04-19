#ifndef GFX_RENDERING_TYPES_H_
#define GFX_RENDERING_TYPES_H_

#include "gfx_common.h"
#include "gfx_memory.h"

extern _gfx_mem_pool_t *_GFX_POOL_BUFFERS;
extern _gfx_mem_pool_t *_GFX_POOL_IMAGES;
extern _gfx_mem_pool_t *_GFX_POOL_VIEWS;
extern _gfx_mem_pool_t *_GFX_POOL_SAMPLERS;
extern _gfx_mem_pool_t *_GFX_POOL_SHADERS;
extern _gfx_mem_pool_t *_GFX_POOL_RENDER_PIPELINES;
extern _gfx_mem_pool_t *_GFX_POOL_COMPUTE_PIPELINES;
extern _gfx_mem_pool_t *_GFX_POOL_SWAPCHAINS;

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

typedef enum
{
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

typedef enum
{
  GFX_IMAGETYPE_2D,
  GFX_IMAGETYPE_CUBE,
  GFX_IMAGETYPE_3D,
  GFX_IMAGETYPE_ARRAY,
} gfx_image_type;

typedef enum
{
  GFX_VIEWTYPE_INVALID,
  GFX_VIEWTYPE_STORAGEBUFFER,
  GFX_VIEWTYPE_STORAGEIMAGE,
  GFX_VIEWTYPE_TEXTURE,
  GFX_VIEWTYPE_COLOR_ATTACHMENT,
  GFX_VIEWTYPE_RESOLVE_ATTACHMENT,
  GFX_VIEWTYPE_DEPTHSTENCIL_ATTACHMENT,
} gfx_view_type;

typedef enum
{
  GFX_FACEWIND_INVALID,
  GFX_FACEWIND_CCW,
  GFX_FACEWIND_CW
} gfx_face_winding;

typedef enum
{
  GFX_CULL_NONE,
  GFX_CULL_FRONT,
  GFX_CULL_BACK
} gfx_cull;

typedef enum
{
  GFX_COMPARE_NEVER,
  GFX_COMPARE_LESS,
  GFX_COMPARE_EQUAL,
  GFX_COMPARE_LEQUAL,
  GFX_COMPARE_GREATER,
  GFX_COMPARE_NEQUAL,
  GFX_COMPARE_GEQUAL,
  GFX_COMPARE_ALWAYS
} gfx_compare_func;

typedef enum
{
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

typedef enum
{
  GFX_BLEND_OPERATION_INVALID,
  GFX_BLEND_ADD,
  GFX_BLEND_SUBTRACT,
  GFX_BLEND_REVERSE_SUBTRACT,
  GFX_BLEND_MIN,
  GFX_BLEND_MAX
} gfx_blend_operation;

typedef enum
{
  GFX_TYPE_VERTEX,
  GFX_TYPE_INDEX,
  GFX_TYPE_STORAGE,
} gfx_buffer_type;

typedef enum
{
  GFX_USAGE_STATIC,
  GFX_USAGE_DYNAMIC,
  GFX_USAGE_STREAM,
} gfx_buffer_usage;

typedef enum
{
  GFX_READ_WRITE,
  GFX_READ_ONLY,
  GFX_WRITE_ONLY,
} gfx_readwrite_usage;

typedef enum
{
  GFX_FILTER_NEAREST,
  GFX_FILTER_LINEAR,
} gfx_filter;

typedef enum
{
  GFX_WRAP_REPEAT,
  GFX_WRAP_CLAMP_TO_EDGE,
  GFX_WRAP_CLAMP_TO_BORDER,
  GFX_WRAP_MIRRORED_REPEAT,
} gfx_wrap;

typedef enum
{
  GFX_VERTEX_FORMAT_INVALID,
  GFX_VERTEX_FORMAT_FLOAT,
  GFX_VERTEX_FORMAT_VEC2,
  GFX_VERTEX_FORMAT_VEC3,
  GFX_VERTEX_FORMAT_VEC4,
  GFX_VERTEX_FORMAT_INT,
} gfx_vertex_format;

typedef enum
{
  GFX_VERTEXSTEP_PER_VERTEX,
  GFX_VERTEXSTEP_PER_INSTANCE,
} gfx_vertex_step;

typedef enum
{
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

typedef enum
{
  GFX_PRIMITIVE_INVALID,
  GFX_PRIMITIVE_POINTS,
  GFX_PRIMITIVE_LINES,
  GFX_PRIMITIVE_LINE_STRIP,
  GFX_PRIMITIVE_LINE_LOOP,
  GFX_PRIMITIVE_TRIANGLES,
  GFX_PRIMITIVE_TRIANGLE_STRIP,
} gfx_primitive_type;

typedef enum
{
  GFX_INDEX_FORMAT_NONE,
  GFX_INDEX_FORMAT_UINT16,
  GFX_INDEX_FORMAT_UINT32,
} gfx_index_format;

typedef enum
{
  GFX_STAGE_INVALID,
  GFX_STAGE_VERTEX,
  GFX_STAGE_FRAGMENT,
  GFX_STAGE_COMPUTE,
} gfx_shader_stage;

typedef enum
{
  GFX_LOAD_ACTION_LOAD,
  GFX_LOAD_ACTION_CLEAR,
  GFX_LOAD_ACTION_INVALIDATE,
} gfx_load_action;

typedef enum
{
  GFX_STORE_ACTION_STORE,
  GFX_STORE_ACTION_INVALIDATE,
} gfx_store_action;

// API Definitions - Structs

// Resource Handles

typedef struct
{
  uint32_t id;
} gfx_swapchain;

typedef struct
{
  uint32_t id;
} gfx_buffer;

typedef struct
{
  uint32_t id;
} gfx_image;

typedef struct
{
  uint32_t id;
} gfx_view;

typedef struct
{
  uint32_t id;
} gfx_sampler;

typedef struct
{
  uint32_t id;
} gfx_shader;

typedef struct
{
  uint32_t id;
} gfx_render_pipeline;

typedef struct
{
  uint32_t id;
} gfx_compute_pipeline;

// Render State

typedef struct
{
  bool is_test;
  bool is_write;
  gfx_pixel_format pixel_format;
  gfx_compare_func compare_func;
} gfx_depth;

typedef struct
{
  bool enabled;
  gfx_blend_factor src_factor_rgb;
  gfx_blend_factor dst_factor_rgb;
  gfx_blend_operation op_rgb;
  gfx_blend_factor src_factor_alpha;
  gfx_blend_factor dst_factor_alpha;
  gfx_blend_operation op_alpha;
} gfx_blend;

// Vertex Layout

typedef struct
{
  int stride;
  gfx_vertex_step step_func;
  int step_rate;
} gfx_vertex_layout;

typedef struct
{
  const char *glsl_name;
  gfx_vertex_format format;
} gfx_vertex_shader_attribute;

typedef struct
{
  gfx_vertex_format format;
} gfx_vertex_pipeline_attribute;

// Shader Interface

typedef struct
{
  const char *glsl_name;
  gfx_uniform_format format;
  uint16_t array_count;
} gfx_glsl_uniform;

typedef struct
{
  gfx_shader_stage stage;
  gfx_buffer_usage usage;
  uint32_t size;
} gfx_uniform_block;

typedef struct
{
  const char *glsl_name;
  gfx_shader_stage stage;
  int view_slot;
  int sampler_slot;
} gfx_texture_sampler;

typedef struct
{
  gfx_shader_stage stage;
  gfx_readwrite_usage access;
} gfx_shader_storage;

typedef struct
{
  const char *glsl_name;
  gfx_shader_stage stage;
} gfx_shader_image;

// Pass & Bindings

typedef struct
{
  gfx_view view;
  gfx_load_action load_action;
  vec4_t clear_color;
  gfx_store_action store_action;
} gfx_color_attachment;

typedef struct
{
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

typedef struct
{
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

typedef struct
{
  gfx_shader shader;
  int local_size_x;
  int local_size_y;
  int local_size_z;
} gfx_compute;

typedef struct
{
  gfx_buffer vertex_buffer;
  gfx_buffer index_buffer;
  gfx_buffer storage_buffers[GFX_MAX_STORAGEBUFFER_BINDSLOTS];
  gfx_view shader_images[GFX_MAX_SHADER_IMAGES];
  gfx_view views[GFX_MAX_VIEW_BINDSLOTS];
  gfx_sampler samplers[GFX_MAX_SAMPLER_BINDSLOTS];
} gfx_render_bindings;

typedef struct
{
  gfx_buffer storage_buffers[GFX_MAX_STORAGEBUFFER_BINDSLOTS];
  gfx_view views[GFX_MAX_VIEW_BINDSLOTS];
  gfx_sampler samplers[GFX_MAX_SAMPLER_BINDSLOTS];
} gfx_comptue_bindings;

typedef struct
{
  int uniform_buffer_slot;
  const void *data;
  size_t size;
} gfx_uniforms;

// Function Declarations

typedef struct
{
  const void *data;
  size_t size;
  gfx_buffer_type type;
  gfx_buffer_usage usage;
} gfx_buffer_desc;

typedef struct
{
  struct
  {
#if defined( GFX_OPENGL )
#elif defined( GFX_VULKAN )
    const uint32_t *spirv;
    uint32_t spirv_size;
#endif
  } vs;
  struct
  {
#if defined( GFX_OPENGL )
#elif defined( GFX_VULKAN )
    const uint32_t *spirv;
    uint32_t spirv_size;
#endif
  } fs;
} gfx_shader_desc;

typedef struct
{
  gfx_pixel_format pixel_format;
  // gfx_color_mask write_mask;
  gfx_blend blend;
} gfx_color_target_state;

typedef struct
{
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

typedef struct
{
  gfx_shader compute_shader;
} gfx_compute_pipeline_desc;

typedef struct
{
  bool is_swapchain;
  const void *data;
  size_t size;
  int width;
  int height;
  int sample_count;
  gfx_image_type image_type;
  gfx_pixel_format pixel_format;
} gfx_image_desc;

typedef struct
{
  gfx_image image;
  gfx_view_type view_type;
  gfx_readwrite_usage rw_usage;
} gfx_view_desc;

typedef struct
{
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

typedef struct
{
  uint32_t width;
  uint32_t height;
  gfx_pixel_format format;
  union
  {
    struct
    {
    } opengl;
    struct
    {
      void *surface;
    } vulkan;
  };
} gfx_swapchain_desc;

typedef struct
{
  uint16_t buffer_pool_size;
  uint16_t image_pool_size;
  uint16_t view_pool_size;
  uint16_t sampler_pool_size;
  uint16_t shader_pool_size;
  uint16_t render_pipeline_pool_size;
  uint16_t compute_pipeline_pool_size;
  uint16_t swapchain_pool_size;

  union
  {
    struct
    {
    } opengl;
    struct
    {
      const char **required_instance_extensions;
      uint32_t required_instance_extension_count;
    } vulkan;
  } backend;
} gfx_render_environment_desc;

// Limits

typedef struct
{
  bool supports_swapchain_format_selection; // false for GL
  bool supports_hdr10;                      // false for GL typically
  bool supports_hdr_scrgb;                  // true for GL on Win + NV/AMD
  bool supports_10bit_sdr;
  bool supports_hdr_metadata; // false for GL
  bool supports_fullscreen_exclusive;
  bool supports_tearing_control;
  uint32_t max_swapchain_images;
} gfx_backend_capabilities_t;

// API Definitions - Public Functions

// Resource Creation

gfx_buffer gfx_create_buf( const gfx_buffer_desc *desc );
gfx_buffer gfx_destroy_buf( const gfx_buffer *buf );

gfx_image gfx_create_image( const gfx_image_desc *desc );
gfx_image gfx_destroy_image( const gfx_image *img );

gfx_view gfx_create_view( const gfx_view_desc *desc );
gfx_view gfx_destroy_view( const gfx_view *view );

// gfx_sampler gfx_create_sampler(const gfx_sampler_desc *desc);

gfx_shader gfx_create_vertex_shader( const gfx_shader_desc *desc );
gfx_shader gfx_create_fragment_shader( const gfx_shader_desc *desc );
gfx_shader gfx_create_compute_shader( const gfx_shader_desc *desc );
gfx_shader gfx_destroy_shader( const gfx_shader shader );

gfx_render_pipeline gfx_create_render_pipeline(
  const gfx_render_pipeline_desc *desc );
gfx_render_pipeline gfx_destroy_render_pipeline(
  const gfx_render_pipeline *pipeline );
gfx_compute_pipeline gfx_create_compute_pipeline(
  const gfx_compute_pipeline_desc *desc );
gfx_render_pipeline gfx_destroy_compute_pipeline(
  const gfx_render_pipeline *pipeline );

gfx_swapchain gfx_create_swapchain( const gfx_swapchain_desc *desc );
gfx_swapchain gfx_destroy_swapchain( const gfx_swapchain *sc );

gfx_view gfx_swapchain_acquire( const gfx_swapchain *sc );

// Render Commands

void gfx_begin_render( const gfx_pass *pass );
void gfx_end_render( const gfx_pass *pass );

void gfx_begin_compute( const gfx_compute *compute );
void gfx_end_compute( const gfx_compute *compute );

void gfx_use_render_pipeline( const gfx_render_pipeline *pipeline );
void gfx_use_render_bindings( const gfx_render_bindings *binds );

void gfx_use_uniforms(
  const int uniform_block_slot, const void *data, size_t size );
void gfx_dispatch( int num_groups_x, int num_groups_y, int num_groups_z );
void gfx_draw(
  uint32_t base_element, uint32_t num_elements, uint32_t num_instances );
void gfx_present( const gfx_swapchain *sc );

void _gfx_init_rendering( const gfx_render_environment_desc *desc );
void _gfx_shut_rendering( void );

#endif
