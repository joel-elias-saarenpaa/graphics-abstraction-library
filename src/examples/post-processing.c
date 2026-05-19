#include "gfx/app/gfx_app.h"
#include "gfx/gfx_macros.h"
#include "gfx/platform/gfx_events.h"
#include "gfx/rendering/gfx_rendering.h"
#include <stddef.h>
#include <vecmath.h>

#include "geometry.glsl.h"
#include "postprocess.glsl.h"

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600

uint32_t grid_tex_pixels[4 * 4] = {
  0xFFFFFFFF, 0xFF808080, 0xFFFFFFFF, 0xFF808080, 0xFF808080, 0xFFFFFFFF,
  0xFF808080, 0xFFFFFFFF, 0xFFFFFFFF, 0xFF808080, 0xFFFFFFFF, 0xFF808080,
  0xFF808080, 0xFFFFFFFF, 0xFF808080, 0xFFFFFFFF,
};

typedef struct {
  vec3_t pos;
  vec2_t uv;
} vertex;

const vertex quad_vertices[] = {
  { .pos = { -0.5f, -0.5f, 0.5f }, .uv = { 0.0f, 0.0f } }, // bottom-left
  { .pos = { 0.5f, -0.5f, 0.5f }, .uv = { 1.0f, 0.0f } },  // bottom-right
  { .pos = { 0.5f, 0.5f, 0.5f }, .uv = { 1.0f, 1.0f } },   // top-right
  { .pos = { -0.5f, 0.5f, 0.5f }, .uv = { 0.0f, 1.0f } },  // top-left
};

const uint32_t quad_indices[] = {
  0, 1, 2, // bottom-left, bottom-right, top-right
  2, 3, 0  // top-right, top-left, bottom-left
};

typedef struct {
  mat44_t mvp;       /* column-major 4x4                     */
  uint64_t vertices; /* BDA pointer → Vertex[]               */
  uint64_t indices;
  uint32_t num_indices;
  uint32_t sampler_idx;
  uint32_t texture_idx;
  uint32_t _pad;
} geometry_root_t;
_Static_assert( sizeof( geometry_root_t ) % 8 == 0,
                "Root must be 8-byte aligned" );
_Static_assert( _Alignof( geometry_root_t ) >= 8,
                "Root alignment must be >= 8" );

typedef struct {
  float screen_w;
  float screen_h;
  float scan_intensity;
  float barrel_dist;
  float rgb_offset;
  float time;
  uint32_t scene_tex;
  uint32_t scene_samp;
} postprocess_root_t;
_Static_assert( sizeof( postprocess_root_t ) % 4 == 0,
                "Root must be 8-byte aligned" );
_Static_assert( _Alignof( postprocess_root_t ) >= 4,
                "Root alignment must be >= 4" );

typedef struct {
  vec3_t forward;
  vec3_t up;
  vec3_t pos;
} camera_t;

typedef struct {
  int window_width;
  int window_height;

  float time;
  camera_t cam;

  gfx_image grid_tex_image;
  gfx_view grid_tex_view;
  gfx_sampler grid_tex_sampler;

  gfx_image scene_tex_image;
  gfx_view scene_tex_view;
  gfx_sampler scene_tex_sampler;

  gfx_buffer vertex_buffer;
  gfx_buffer index_buffer;

  gfx_shader triangle_shader;
  gfx_pipeline geometry_pipeline;

  gfx_shader postprocess_shader;
  gfx_pipeline postprocess_pipeline;
} app_data_t;

static app_data_t *app = NULL;

static mat44_t calculate_mvp( void ) {
  mat44_t cam_view = mat44_look_at_rh(
    app->cam.pos, vec3_add( app->cam.pos, app->cam.forward ), app->cam.up );

  float aspect = (float)app->window_width / (float)app->window_height;
  float clip_near = 0.01f;
  float clip_far = 1000.0f;
  float view_height = 2.0f; // world units visible vertically
  float view_width = view_height * aspect;
  mat44_t cam_proj =
    mat44_ortho_rh( view_width, view_height, clip_near, clip_far );

  mat44_t model = mat44_identity();
  mat44_t mvp = mat44_mul_mat44( mat44_mul_mat44( model, cam_view ), cam_proj );

  return mvp;
}

void create_scene_tex( int w, int h ) {
  app->scene_tex_image = gfx_create_image( &( gfx_image_desc ){
    .data = NULL,
    .size = 0,
    .width = w,
    .height = h,
    .image_type = GFX_IMAGETYPE_2D,
    .pixel_format = GFX_PIXELFORMAT_RGBA8,
  } );
  app->scene_tex_view = gfx_create_view( &( gfx_view_desc ){
    .image = app->scene_tex_image,
    .view_type = GFX_VIEWTYPE_COLOR_ATTACHMENT,
  } );
  app->scene_tex_sampler = gfx_create_sampler( &( gfx_sampler_desc ){
    .min_filter = GFX_FILTER_LINEAR,
    .mag_filter = GFX_FILTER_LINEAR,
    .mipmap_filter = GFX_FILTER_LINEAR,
    .wrap_u = GFX_WRAP_CLAMP_TO_EDGE,
    .wrap_v = GFX_WRAP_CLAMP_TO_EDGE,
  } );
}

void destroy_scene_tex( void ) {
  gfx_destroy_image( &app->scene_tex_image );
  gfx_destroy_view( &app->scene_tex_view );
  gfx_destroy_sampler( &app->scene_tex_sampler );
}

static void init( void ) {
  app = GFX_ALLOC( sizeof( app_data_t ) );
  *app = ( app_data_t ){ 0 };
  GFX_ASSERT( app );

  app->window_width = WINDOW_WIDTH;
  app->window_height = WINDOW_HEIGHT;

  app->cam = ( camera_t ){
    .forward = { 0, 0, 1 },
    .up = { 0, 1, 0 },
    .pos = { 0, 0, -1 },
  };

  create_scene_tex( WINDOW_WIDTH, WINDOW_HEIGHT );

  app->grid_tex_image = gfx_create_image( &( gfx_image_desc ){
    .data = grid_tex_pixels,
    .size = sizeof( grid_tex_pixels ),
    .width = 4,
    .height = 4,
    .image_type = GFX_IMAGETYPE_2D,
    .pixel_format = GFX_PIXELFORMAT_RGBA8,
  } );
  app->grid_tex_view = gfx_create_view( &( gfx_view_desc ){
    .image = app->grid_tex_image,
    .view_type = GFX_VIEWTYPE_TEXTURE,
  } );
  app->grid_tex_sampler = gfx_create_sampler( &( gfx_sampler_desc ){
    .min_filter = GFX_FILTER_NEAREST,
    .mag_filter = GFX_FILTER_NEAREST,
    .mipmap_filter = GFX_FILTER_NEAREST,
    .wrap_u = GFX_WRAP_REPEAT,
    .wrap_v = GFX_WRAP_REPEAT,
  } );

  app->vertex_buffer = gfx_create_buffer( &( gfx_buffer_desc ){
    .data = quad_vertices,
    .size = sizeof( quad_vertices ),
  } );
  app->index_buffer = gfx_create_buffer( &( gfx_buffer_desc ){
    .data = quad_indices,
    .size = sizeof( quad_indices ),
  } );

  app->triangle_shader = gfx_create_shader( geometry_shader_desc() );
  app->geometry_pipeline = gfx_create_pipeline( &( gfx_pipeline_desc ){
    .shader = app->triangle_shader,
    .primitive = GFX_PRIMITIVE_TRIANGLES,
    .color_attachments[0] = { .pixel_format = GFX_PIXELFORMAT_RGBA8 },
  } );

  app->postprocess_shader = gfx_create_shader( postprocess_shader_desc() );
  app->postprocess_pipeline = gfx_create_pipeline( &( gfx_pipeline_desc ){
    .shader = app->postprocess_shader,
  } );
}

static void frame( const float dt ) {
  gfx_event_t e = { 0 };
  while ( gfx_poll_event( &e ) ) {
    if ( e.type == EVENT_KEY_DOWN && e.key.type == KEY_ESCAPE ) {
      gfx_app_request_quit();
    } else if ( e.type == EVENT_RESIZE ) {
      int w = e.resize.width;
      int h = e.resize.height;
      if ( w > 0 && h > 0 ) {
        destroy_scene_tex();
        create_scene_tex( w, h );
        app->window_width = w;
        app->window_height = h;
      }
    }
  }

  app->time += dt;

  gfx_bump_reset();

  // Render geometry to offscreen texture
  {
    gfx_begin_offscreen_render( &( gfx_offscreen_render ){
      .colors[0] = { .view = app->scene_tex_view,
                     .clear_color = { 0, 0, 0.66f, 0 },
                     .load_action = GFX_LOAD_ACTION_CLEAR,
                     .store_action = GFX_STORE_ACTION_STORE },
    } );

    gfx_bump_alloc_t g_root_alloc =
      gfx_bump_alloc( sizeof( geometry_root_t ), 8 );
    geometry_root_t *g_r = (geometry_root_t *)g_root_alloc.cpu_ptr;

    *g_r = ( geometry_root_t ){
      .mvp = calculate_mvp(),
      .vertices = gfx_get_buffer_gpu_address( &app->vertex_buffer ),
      .indices = gfx_get_buffer_gpu_address( &app->index_buffer ),
      .num_indices = 6, /* for shader read safety */
      .sampler_idx = gfx_get_sampler_heap_idx( &app->grid_tex_sampler ),
      .texture_idx = gfx_get_texture_heap_idx( &app->grid_tex_view ),
    };

    gfx_draw_desc d = {
      .pipeline = app->geometry_pipeline,
      .root_addr = g_root_alloc.gpu_addr,
      .num_elements = 6, /* indices */
      .num_instances = 1,
    };
    gfx_draw( &d );

    gfx_end_offscreen_render();
  }

  // Render offscreen texture to swapchain with post-processing
  {
    gfx_begin_swapchain_render( &( gfx_swapchain_render ){
      .clear_color = { 0, 0, 0, 1 },
      .load_action = GFX_LOAD_ACTION_CLEAR,
      .store_action = GFX_STORE_ACTION_STORE,
    } );

    gfx_bump_alloc_t pp_root_alloc =
      gfx_bump_alloc( sizeof( postprocess_root_t ), 4 );
    postprocess_root_t *pp_r = (postprocess_root_t *)pp_root_alloc.cpu_ptr;

    *pp_r = ( postprocess_root_t ){
      .screen_w = app->window_width,
      .screen_h = app->window_height,
      .scan_intensity = 0.5,
      .barrel_dist = 1.0,
      .rgb_offset = 0.002,
      .time = app->time,
      .scene_samp = gfx_get_sampler_heap_idx( &app->scene_tex_sampler ),
      .scene_tex = gfx_get_texture_heap_idx( &app->scene_tex_view ),
    };

    gfx_draw_desc d = {
      .pipeline = app->postprocess_pipeline,
      .root_addr = pp_root_alloc.gpu_addr,
      .num_elements = 3,
      .num_instances = 1,
    };
    gfx_draw( &d );

    gfx_end_swapchain_render();
  }
}

static void shut( void ) {
  destroy_scene_tex();

  gfx_destroy_image( &app->grid_tex_image );
  gfx_destroy_view( &app->grid_tex_view );
  gfx_destroy_sampler( &app->grid_tex_sampler );

  gfx_destroy_buffer( &app->vertex_buffer );
  gfx_destroy_buffer( &app->index_buffer );

  gfx_destroy_shader( &app->triangle_shader );
  gfx_destroy_shader( &app->postprocess_shader );

  gfx_destroy_pipeline( &app->geometry_pipeline );
  gfx_destroy_pipeline( &app->postprocess_pipeline );
  GFX_FREE( app );
}

gfx_app_config_t gfx_app_main( int argc, char **argv ) {
  return ( gfx_app_config_t ){
    .title = "Post-Processing",
    .width = WINDOW_WIDTH,
    .height = WINDOW_HEIGHT,
    .init = init,
    .frame = frame,
    .shut = shut,
  };
}
