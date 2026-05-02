#include <assert.h>
#include <stdint.h> // uint16_t
#include <stdlib.h> // exit(), EXIT_FAILURE, EXIT_SUCCESS

#include "gfx.h"

#include "generated/shaders/post-processing/geometry.glsl.h"
#include "generated/shaders/post-processing/postprocess.glsl.h"

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600

uint32_t grid_image_pixels[4 * 4] = {
  0xFFFFFFFF, 0xFF808080, 0xFFFFFFFF, 0xFF808080, 0xFF808080, 0xFFFFFFFF,
  0xFF808080, 0xFFFFFFFF, 0xFFFFFFFF, 0xFF808080, 0xFFFFFFFF, 0xFF808080,
  0xFF808080, 0xFFFFFFFF, 0xFF808080, 0xFFFFFFFF,
};

typedef struct {
  vec3_t pos;
  vec2_t uv;
} vertex;

const vertex quad_verices[] = {
  { .pos = { -0.5f, -0.5f, 0.5f }, .uv = { 0.0f, 0.0f } }, // bottom-left
  { .pos = { 0.5f, -0.5f, 0.5f }, .uv = { 1.0f, 0.0f } },  // bottom-right
  { .pos = { 0.5f, 0.5f, 0.5f }, .uv = { 1.0f, 1.0f } },   // top-right
  { .pos = { -0.5f, 0.5f, 0.5f }, .uv = { 0.0f, 1.0f } },  // top-left
};

const uint16_t quad_indices[] = {
  0, 1, 2, // bottom-left, bottom-right, top-right
  2, 3, 0  // top-right, top-left, bottom-left
};

typedef struct {
  float time;

  gfx_image render_image;
  gfx_view render_image_view;
  gfx_sampler render_image_sampler;

  gfx_image grid_image;
  gfx_view grid_image_view;
  gfx_sampler grid_image_sampler;

  gfx_buffer quad_vertex_buffer;
  gfx_buffer quad_index_buffer;

  gfx_shader geometry_shader;
  gfx_pipeline geometry_pipeline;

  gfx_shader postprocess_shader;
  gfx_pipeline postprocess_pipeline;
} app_data_t;

static app_data_t *app = NULL;

static void init() {
  app = malloc( sizeof( app_data_t ) );
  assert( app );

  gfx_image render_image = gfx_create_image( &( gfx_image_desc ){
    .data = NULL,
    .size = 0,
    .width = WINDOW_WIDTH,
    .height = WINDOW_HEIGHT,
    .image_type = GFX_IMAGETYPE_2D,
    .pixel_format = GFX_PIXELFORMAT_RGBA8,
  } );

  gfx_view render_image_view = gfx_create_view( &( gfx_view_desc ){
    .image = render_image,
    .view_type = GFX_VIEWTYPE_COLOR_ATTACHMENT,
    .rw_usage = GFX_WRITE_ONLY,
  } );

  gfx_sampler render_image_sampler = gfx_create_sampler( &( gfx_sampler_desc ){
    .min_filter = GFX_FILTER_LINEAR,
    .mag_filter = GFX_FILTER_LINEAR,
    .mipmap_filter = GFX_FILTER_LINEAR,
    .wrap_u = GFX_WRAP_CLAMP_TO_EDGE,
    .wrap_v = GFX_WRAP_CLAMP_TO_EDGE,
  } );

  gfx_image grid_image = gfx_create_image( &( gfx_image_desc ){
    .data = grid_image_pixels,
    .size = sizeof( grid_image_pixels ),
    .width = 4,
    .height = 4,
    .image_type = GFX_IMAGETYPE_2D,
    .pixel_format = GFX_PIXELFORMAT_RGBA8,
  } );

  gfx_view grid_image_view = gfx_create_view( &( gfx_view_desc ){
    .image = grid_image,
    .view_type = GFX_VIEWTYPE_TEXTURE,
    .rw_usage = GFX_WRITE_ONLY,
  } );

  gfx_sampler grid_image_sampler = gfx_create_sampler( &( gfx_sampler_desc ){
    .min_filter = GFX_FILTER_NEAREST,
    .mag_filter = GFX_FILTER_NEAREST,
    .mipmap_filter = GFX_FILTER_NEAREST,
    .wrap_u = GFX_WRAP_REPEAT,
    .wrap_v = GFX_WRAP_REPEAT,
  } );

  gfx_buffer quad_vertex_buffer = gfx_create_buffer( &( gfx_buffer_desc ){
    .data = quad_verices,
    .size = sizeof( quad_verices ),
    .type = GFX_BUFFER_TYPE_VERTEX,
    .usage = GFX_BUFFER_USAGE_DYNAMIC,
  } );

  gfx_buffer quad_index_buffer = gfx_create_buffer( &( gfx_buffer_desc ){
    .data = quad_indices,
    .size = sizeof( quad_indices ),
    .type = GFX_BUFFER_TYPE_INDEX,
    .usage = GFX_BUFFER_USAGE_DYNAMIC,
  } );

  gfx_shader geometry_shader = gfx_create_shader( geometry_shader_desc() );

  gfx_pipeline geometry_pipeline = gfx_create_pipeline( &( gfx_pipeline_desc ){
    .shader = geometry_shader,
    .color_attachments =
      {
        [0] =
          {
            .pixel_format = GFX_PIXELFORMAT_RGBA8,
            .blend = { 0 },
          },
      },
    .layout =
      {
        .attrs =
          {
            {
              .binding = 0,
              .layout_location = 0,
              .offset = offsetof( vertex, pos ),
              .format = GFX_VERTEX_FORMAT_VEC3,
            },
            {
              .binding = 0,
              .layout_location = 1,
              .offset = offsetof( vertex, uv ),
              .format = GFX_VERTEX_FORMAT_VEC2,
            },
          },
        .buffers =
          {
            {
              .binding = 0,
              .stride = sizeof( vertex ),
              .step_rate = 1,
              .step_func = GFX_VERTEXSTEP_PER_VERTEX,
            },
          },
      },
    .primitive = GFX_PRIMITIVE_TRIANGLES,
    .index = GFX_INDEX_FORMAT_UINT16,
  } );

  gfx_shader postprocess_shader =
    gfx_create_shader( postprocess_shader_desc() );

  gfx_pipeline postprocess_pipeline =
    gfx_create_pipeline( &( gfx_pipeline_desc ){
      .shader = postprocess_shader,
    } );

  app->time = 0;

  app->render_image = render_image;
  app->render_image_view = render_image_view;
  app->render_image_sampler = render_image_sampler;

  app->grid_image = grid_image;
  app->grid_image_view = grid_image_view;
  app->grid_image_sampler = grid_image_sampler;

  app->quad_vertex_buffer = quad_vertex_buffer;
  app->quad_index_buffer = quad_index_buffer;

  app->postprocess_shader = postprocess_shader;
  app->postprocess_pipeline = postprocess_pipeline;

  app->geometry_shader = geometry_shader;
  app->geometry_pipeline = geometry_pipeline;
}

static void frame( const float dt ) {
  (void)dt;

  app->time += dt;

  gfx_event_t e = { 0 };
  while ( gfx_poll_event( &e ) ) {
    if ( e.type == EVENT_KEY_DOWN && e.key.type == KEY_ESCAPE ) {
      gfx_request_quit();
    }
  }

  // Render geometry to app render image
  {
    gfx_begin_render( &( gfx_render ){
      .color_attachments =
        {
          [0] =
            {
              .view = app->render_image_view,
              .clear_color = { 0, 0, 0.66f, 1.0f },
              .load_action = GFX_LOAD_ACTION_CLEAR,
              .store_action = GFX_STORE_ACTION_STORE,
            },
        },
    } );

    gfx_use_pipeline( &app->geometry_pipeline );

    gfx_bind_geometry_buffers( &( gfx_geometry_buffer_binds ){
      .vertex_buffers[0] = app->quad_vertex_buffer,
      .index_buffer = app->quad_index_buffer,
    } );

    gfx_set_geometry_grid_sampler( &( gfx_image_sampler ){
      .view = app->grid_image_view,
      .sampler = app->grid_image_sampler,
    } );

    gfx_set_geometry_vs_params( &( geometry_vs_params_t ){
      .mvp = mat44_identity(),
    } );

    gfx_draw( &( gfx_draw_desc ){
      .base_element = 0,
      .num_elements = 6,
      .num_instances = 1,
    } );

    gfx_end_render();
  }

  // Render app render image square to swapchain image with post-processing
  {
    gfx_begin_render( &( gfx_render ){
      .color_attachments =
        {
          [0] =
            {
              .view = gfx_get_swapchain_view(),
              .clear_color = { 0, 0, 0.66f, 1.0f },
              .load_action = GFX_LOAD_ACTION_CLEAR,
              .store_action = GFX_STORE_ACTION_STORE,
            },
        },
    } );

    gfx_use_pipeline( &app->postprocess_pipeline );

    gfx_set_postprocess_scene_color( &( gfx_image_sampler ){
      .view = app->render_image_view,
      .sampler = app->render_image_sampler,
    } );

    gfx_set_postprocess_fs_params( &( postprocess_fs_params_t ){
      .screen_width = WINDOW_WIDTH,
      .screen_height = WINDOW_HEIGHT,
      .scanline_intensity = 0.1,
      .barrel_distortion = 1.0,
      .rgb_offset = 0.005,
      .time = app->time,
    } );

    gfx_draw( &( gfx_draw_desc ){
      .base_element = 0,
      .num_elements = 3,
      .num_instances = 1,
    } );

    gfx_end_render();
  }
}

static void shut() {
  assert( app );
  free( app );
}

gfx_app_config_t gfx_app_main( int argc, char **argv ) {
  (void)argc;
  (void)argv;
  return ( gfx_app_config_t ){
    .title = "Post-Processing",
    .width = WINDOW_WIDTH,
    .height = WINDOW_HEIGHT,
    .init = init,
    .frame = frame,
    .shut = shut,
  };
}
