#include "gfx/app/gfx_app.h"
#include "gfx/gfx_macros.h"
#include "gfx/platform/gfx_events.h"
#include "gfx/rendering/gfx_rendering.h"
#include <stddef.h>
#include <vecmath.h>

#include "postprocess.glsl.h"
#include "raymarch.glsl.h"

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600

/* Field order matches the shader's RaymarchRoot block exactly.
   All floats, so 4-byte alignment is satisfied trivially. */
typedef struct {
  float screen_w;
  float screen_h;
  float time;
  float fall_speed;
  float lens_strength;
  float hue_offset;
  float spaghetti;
  float chaos;
  float mouse_x;
  float mouse_y;
} raymarch_root_t;
_Static_assert( sizeof( raymarch_root_t ) % 4 == 0,
                "raymarch_root_t must be 4-byte aligned" );
_Static_assert( _Alignof( raymarch_root_t ) >= 4,
                "raymarch_root_t alignment must be >= 4" );

typedef struct {
  float screen_w;
  float screen_h;
  uint32_t scene_tex;
  uint32_t scene_samp;
} postprocess_root_t;
_Static_assert( sizeof( postprocess_root_t ) % 4 == 0,
                "postprocess_root_t must be 4-byte aligned" );
_Static_assert( _Alignof( postprocess_root_t ) >= 4,
                "postprocess_root_t alignment must be >= 4" );

typedef struct {
  int window_width;
  int window_height;
  float time;

  /* Shader knobs */
  float fall_speed;
  float lens_strength;
  float hue_offset;
  float spaghetti;
  float chaos;

  /* Mouse state, normalised to -1..1 */
  float mouse_x;
  float mouse_y;

  gfx_image scene_image;
  gfx_view scene_view;
  gfx_sampler scene_sampler;

  gfx_shader raymarch_shader;
  gfx_pipeline raymarch_pipeline;

  gfx_shader postprocess_shader;
  gfx_pipeline postprocess_pipeline;
} app_data_t;

static app_data_t *app = NULL;

static void create_scene_tex( int w, int h ) {
  app->scene_image = gfx_create_image( &( gfx_image_desc ){
    .data = NULL,
    .size = 0,
    .width = w,
    .height = h,
    .image_type = GFX_IMAGETYPE_2D,
    .pixel_format = GFX_PIXELFORMAT_RGBA8,
  } );

  app->scene_view = gfx_create_view( &( gfx_view_desc ){
    .image = app->scene_image,
    .view_type = GFX_VIEWTYPE_COLOR_ATTACHMENT,
  } );

  app->scene_sampler = gfx_create_sampler( &( gfx_sampler_desc ){
    .min_filter = GFX_FILTER_LINEAR,
    .mag_filter = GFX_FILTER_LINEAR,
    .mipmap_filter = GFX_FILTER_LINEAR,
    .wrap_u = GFX_WRAP_CLAMP_TO_EDGE,
    .wrap_v = GFX_WRAP_CLAMP_TO_EDGE,
  } );
}

static void destroy_scene_tex( void ) {
  gfx_destroy_image( &app->scene_image );
  gfx_destroy_view( &app->scene_view );
  gfx_destroy_sampler( &app->scene_sampler );
}

static void init( void ) {
  app = GFX_ALLOC( sizeof( app_data_t ) );
  *app = ( app_data_t ){ 0 };
  GFX_ASSERT( app );

  app->window_width = WINDOW_WIDTH;
  app->window_height = WINDOW_HEIGHT;

  app->fall_speed = 0.5f;
  app->lens_strength = 2.35f;
  app->hue_offset = 0.0f;
  app->spaghetti = 1.0f;
  app->chaos = 1.0f;
  app->mouse_x = 0.0f;
  app->mouse_y = 0.12f;

  create_scene_tex( WINDOW_WIDTH, WINDOW_HEIGHT );

  /* Raymarch: VS generates a fullscreen triangle; FS ray-marches the scene */
  app->raymarch_shader = gfx_create_shader( raymarch_shader_desc() );
  app->raymarch_pipeline = gfx_create_pipeline( &( gfx_pipeline_desc ){
    .shader = app->raymarch_shader,
    .primitive = GFX_PRIMITIVE_TRIANGLES,
    .color_attachments[0] = { .pixel_format = GFX_PIXELFORMAT_RGBA8 },
  } );

  /* Post-process: same fullscreen triangle trick, reads scene texture */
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
    } else if ( e.type == EVENT_MOUSE_MOVE ) {
      /* Normalise mouse to -1..1, with (0,0) at the centre.
         If your event struct uses different field names, adjust here. */
      float nx = ( e.mouse.x / (float)app->window_width ) * 2.0f - 1.0f;
      float ny = ( e.mouse.y / (float)app->window_height ) * 2.0f - 1.0f;
      app->mouse_x = nx;
      app->mouse_y = ny;
    }
  }

  app->time += dt;

  gfx_bump_reset();

  /* Raymarch to offscreen texture */
  {
    gfx_begin_offscreen_render( &( gfx_offscreen_render ){
      .colors[0] =
        {
          .view = app->scene_view,
          .clear_color = { 0.0f, 0.0f, 0.0f, 1.0f },
          .load_action = GFX_LOAD_ACTION_CLEAR,
          .store_action = GFX_STORE_ACTION_STORE,
        },
    } );

    gfx_bump_alloc_t rm_alloc = gfx_bump_alloc( sizeof( raymarch_root_t ), 4 );
    raymarch_root_t *rm_r = (raymarch_root_t *)rm_alloc.cpu_ptr;

    *rm_r = ( raymarch_root_t ){
      .screen_w = (float)app->window_width,
      .screen_h = (float)app->window_height,
      .time = app->time,
      .fall_speed = app->fall_speed,
      .lens_strength = app->lens_strength,
      .hue_offset = app->hue_offset,
      .spaghetti = app->spaghetti,
      .chaos = app->chaos,
      .mouse_x = app->mouse_x,
      .mouse_y = app->mouse_y,
    };

    gfx_draw( &( gfx_draw_desc ){
      .pipeline = app->raymarch_pipeline,
      .root_addr = rm_alloc.gpu_addr,
      .num_elements = 3, /* fullscreen triangle — 3 vertices, no index buffer */
      .num_instances = 1,
    } );

    gfx_end_offscreen_render();
  }

  /* Post-process scene texture to swapchain */
  {
    gfx_begin_swapchain_render( &( gfx_swapchain_render ){
      .clear_color = { 0.0f, 0.0f, 0.0f, 1.0f },
      .load_action = GFX_LOAD_ACTION_CLEAR,
      .store_action = GFX_STORE_ACTION_STORE,
    } );

    gfx_bump_alloc_t pp_alloc =
      gfx_bump_alloc( sizeof( postprocess_root_t ), 4 );
    postprocess_root_t *pp_r = (postprocess_root_t *)pp_alloc.cpu_ptr;

    *pp_r = ( postprocess_root_t ){
      .screen_w = (float)app->window_width,
      .screen_h = (float)app->window_height,
      .scene_tex = gfx_get_texture_heap_idx( &app->scene_view ),
      .scene_samp = gfx_get_sampler_heap_idx( &app->scene_sampler ),
    };

    gfx_draw( &( gfx_draw_desc ){
      .pipeline = app->postprocess_pipeline,
      .root_addr = pp_alloc.gpu_addr,
      .num_elements = 3,
      .num_instances = 1,
    } );

    gfx_end_swapchain_render();
  }
}

static void shut( void ) {
  destroy_scene_tex();
  gfx_destroy_shader( &app->raymarch_shader );
  gfx_destroy_pipeline( &app->raymarch_pipeline );
  gfx_destroy_shader( &app->postprocess_shader );
  gfx_destroy_pipeline( &app->postprocess_pipeline );
  GFX_FREE( app );
}

gfx_app_config_t gfx_app_main( int argc, char **argv ) {
  return ( gfx_app_config_t ){
    .title = "Black Hole",
    .width = WINDOW_WIDTH,
    .height = WINDOW_HEIGHT,
    .init = init,
    .frame = frame,
    .shut = shut,
  };
}
