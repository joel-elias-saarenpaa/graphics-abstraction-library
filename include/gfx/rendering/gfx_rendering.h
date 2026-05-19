#ifndef GFX_RENDERING_TYPES_H_
#define GFX_RENDERING_TYPES_H_
#include "gfx/gfx_memory.h"
#include "gfx/platform/gfx_platform.h"
#include <stdint.h>
#include <vecmath.h>

#define GFX_MAX_FRAMES_IN_FLIGHT 2
#define BUMP_SIZE ( 4 * 1024 * 1024 ) /* 4 MB per frame for root structs */
#define MAX_BINDLESS_TEX 4096
#define MAX_BINDLESS_SAMP 64
#define GFX_MAX_COLOR_ATTACHMENTS 8

enum {
  IMAGE_POOL = 0,
  VIEW_POOL = 1,
  SAMPLER_POOL = 2,
  BUFFER_POOL = 3,
  SHADER_POOL = 4,
  PIPELINE_POOL = 5,
  NUM_POOLS = 6,
};

extern _gfx_mem_pool_t **_pools;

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
} gfx_buffer;
typedef struct {
  uint32_t id;
} gfx_shader;
typedef struct {
  uint32_t id;
} gfx_pipeline;

struct _gfx_image_t;
struct _gfx_view_t;
struct _gfx_sampler_t;
struct _gfx_buffer_t;
struct _gfx_shader_t;
struct _gfx_pipeline_t;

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
  GFX_PRIMITIVE_INVALID,
  GFX_PRIMITIVE_POINTS,
  GFX_PRIMITIVE_LINES,
  GFX_PRIMITIVE_LINE_STRIP,
  GFX_PRIMITIVE_LINE_LOOP,
  GFX_PRIMITIVE_TRIANGLES,
  GFX_PRIMITIVE_TRIANGLE_STRIP,
} gfx_primitive_type;

typedef enum {
  GFX_FACEWIND_INVALID,
  GFX_FACEWIND_CCW,
  GFX_FACEWIND_CW
} gfx_face_winding;

typedef enum { GFX_CULL_NONE, GFX_CULL_FRONT, GFX_CULL_BACK } gfx_cull;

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
  GFX_STAGE_VERTEX_BIT = 1 << 0,
  GFX_STAGE_FRAGMENT_BIT = 1 << 1,
  GFX_STAGE_COMPUTE_BIT = 1 << 2,
} gfx_shader_stage_flags;

typedef enum {
  GFX_LOAD_ACTION_LOAD,
  GFX_LOAD_ACTION_CLEAR,
  GFX_LOAD_ACTION_INVALIDATE,
} gfx_load_action;

typedef enum {
  GFX_STORE_ACTION_STORE,
  GFX_STORE_ACTION_INVALIDATE,
} gfx_store_action;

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
  GFX_FILTER_NEAREST,
  GFX_FILTER_LINEAR,
} gfx_filter;

typedef enum {
  GFX_WRAP_REPEAT,
  GFX_WRAP_CLAMP_TO_EDGE,
  GFX_WRAP_CLAMP_TO_BORDER,
  GFX_WRAP_MIRRORED_REPEAT,
} gfx_wrap;

typedef struct {
  bool enabled;
  gfx_blend_factor src_factor_rgb;
  gfx_blend_factor dst_factor_rgb;
  gfx_blend_operation op_rgb;
  gfx_blend_factor src_factor_alpha;
  gfx_blend_factor dst_factor_alpha;
  gfx_blend_operation op_alpha;
} gfx_blend;

typedef struct {
  bool is_test;
  bool is_write;
  gfx_pixel_format pixel_format;
  gfx_compare_func compare_func;
} gfx_depth;

typedef struct {
  uint32_t size;
  uint32_t stage_flags;
} gfx_push_constant_range;

typedef struct {
  gfx_pixel_format pixel_format;
  // gfx_color_mask write_mask;
  gfx_blend blend;
} gfx_color_attachment_desc;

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

typedef struct {
  uint8_t *cpu_base_ptr;  /* persistently mapped host ptr               */
  uint64_t gpu_base_addr; /* corresponding GPU virtual address */
  uint32_t offset;
  uint32_t capacity;
} gfx_bump_allocator_t;

typedef struct {
  void *cpu_ptr;
  uint64_t gpu_addr;
} gfx_bump_alloc_t;

/* Returns {cpu_ptr, gpu_addr} for 'size' bytes aligned to 'align'. */
gfx_bump_alloc_t gfx_bump_alloc( uint32_t size, uint32_t align );
void gfx_bump_reset( void );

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
gfx_image gfx_create_image( const gfx_image_desc *desc );
void gfx_destroy_image( gfx_image *image );

typedef struct {
  gfx_image image;
  gfx_view_type view_type;
} gfx_view_desc;
gfx_view gfx_create_view( const gfx_view_desc *desc );
void gfx_destroy_view( gfx_view *view );
uint32_t gfx_get_texture_heap_idx( const gfx_view *view );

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
  // TODO: border color
} gfx_sampler_desc;
gfx_sampler gfx_create_sampler( const gfx_sampler_desc *desc );
void gfx_destroy_sampler( gfx_sampler *sampler );
uint32_t gfx_get_sampler_heap_idx( const gfx_sampler *sampler );

typedef struct {
  const void *data;
  size_t size;
} gfx_buffer_desc;
gfx_buffer gfx_create_buffer( const gfx_buffer_desc *desc );
void gfx_destroy_buffer( gfx_buffer *buffer );
uint64_t gfx_get_buffer_gpu_address( const gfx_buffer *buffer );

typedef struct {
  bool has_fs;
  bool has_vs;
  bool has_cs;

  struct {
#if defined( GFX_OPENGL )
    const char *glsl;
#elif defined( GFX_VULKAN )
    const uint32_t *spirv;
    uint32_t spirv_size;
#endif
  } vs;
  struct {
#if defined( GFX_OPENGL )
    const char *glsl;
#elif defined( GFX_VULKAN )
    const uint32_t *spirv;
    uint32_t spirv_size;
#endif
  } fs;
  struct {
#if defined( GFX_OPENGL )
    const char *glsl;
#elif defined( GFX_VULKAN )
    const uint32_t *spirv;
    uint32_t spirv_size;
#endif
  } cs;

#if defined( GFX_VULKAN )
  gfx_push_constant_range push_constant; // size=0 means none
#elif defined( GFX_OPENGL )
  const gfx_gl_binding *gl_bindings;
  uint32_t num_gl_bindings;
#endif
} gfx_shader_desc;
gfx_shader gfx_create_shader( const gfx_shader_desc *desc );
void gfx_destroy_shader( gfx_shader *shader );

typedef struct {
  gfx_shader shader;
  gfx_primitive_type primitive;
  gfx_color_attachment_desc color_attachments[GFX_MAX_COLOR_ATTACHMENTS];
  gfx_depth depth;
  gfx_cull cull;
  gfx_blend blend;
} gfx_pipeline_desc;
gfx_pipeline gfx_create_pipeline( const gfx_pipeline_desc *desc );
void gfx_destroy_pipeline( gfx_pipeline *pipeline );

typedef struct {
  vec4_t viewport_rect;
  vec4_t scissor_rect;
  gfx_color_attachment colors[GFX_MAX_COLOR_ATTACHMENTS];
  gfx_color_attachment resolves[GFX_MAX_COLOR_ATTACHMENTS];
  gfx_depthstencil_attachment depthstencils;
} gfx_offscreen_render;
void gfx_begin_offscreen_render( const gfx_offscreen_render *render );
void gfx_end_offscreen_render( void );

typedef struct {
  vec4_t viewport_rect;
  vec4_t scissor_rect;
  gfx_load_action load_action;
  vec4_t clear_color;
  gfx_store_action store_action;
} gfx_swapchain_render;
void gfx_begin_swapchain_render( const gfx_swapchain_render *render );
void gfx_end_swapchain_render( void );

void gfx_begin_compute( void );
void gfx_end_compute( void );

typedef struct {
  gfx_pipeline pipeline;
  uint64_t root_addr;
  uint32_t group_count_x;
  uint32_t group_count_y;
  uint32_t group_count_z;
} gfx_dispatch_desc;
void gfx_dispatch( const gfx_dispatch_desc *desc );

typedef struct {
  gfx_pipeline pipeline;
  uint64_t root_addr;
  uint32_t num_elements;
  uint32_t num_instances;
} gfx_draw_desc;
void gfx_draw( const gfx_draw_desc *desc );

void _gfx_rendering_begin_frame( void );
void _gfx_rendering_end_frame( void );
void _gfx_init_rendering( const _gfx_platform_environment_t *e );
void _gfx_shut_rendering( void );

#endif
