#include <assert.h>
#include <stdint.h> // uint16_t
#include <stdlib.h> // exit(), EXIT_FAILURE, EXIT_SUCCESS

#include "gfx.h"

#include "generated/shaders/hello-triangle/triangle.glsl.h"

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600

typedef struct {
  vec3_t pos; // GFX_VERTEX_FORMAT_VEC3
  vec4_t col; // GFX_VERTEX_FORMAT_VEC4
} vertex;

const vertex tri_verts[] = {
  { .pos = { 0.0f, -0.5f, 0.5f }, .col = { 1.0f, 0.0f, 0.0f, 1.0f } },
  { .pos = { 0.5f, 0.5f, 0.5f }, .col = { 0.0f, 1.0f, 0.0f, 1.0f } },
  { .pos = { -0.5f, 0.5f, 0.5f }, .col = { 0.0f, 0.0f, 1.0f, 1.0f } },
};

typedef struct {
  float time;

  vec3_t forward;
  vec3_t up;
  vec3_t cam_pos;

  gfx_buffer triangle_vertex_buffer;
  gfx_shader triangle_shader;
  triangle_vs_params_t triangle_vs_params;
  gfx_pipeline render_pipeline;
} app_data_t;

static app_data_t *app = NULL;

static void init() {
  app = malloc( sizeof( app_data_t ) );
  assert( app );

  app->time = 0;

  app->forward = ( vec3_t ){ 0, 0, 1 };
  app->up = ( vec3_t ){ 0, 1, 0 };
  app->cam_pos = ( vec3_t ){ 0, 0, -1 };

  app->triangle_vertex_buffer = gfx_create_buffer( &( gfx_buffer_desc ){
    .data = tri_verts,
    .size = sizeof( tri_verts ),
    .type = GFX_BUFFER_TYPE_VERTEX,
    .usage = GFX_BUFFER_USAGE_DYNAMIC,
  } );

  app->triangle_shader = gfx_create_shader( triangle_shader_desc() );
  app->triangle_vs_params = ( triangle_vs_params_t ){ 0 };

  app->render_pipeline = gfx_create_pipeline( &( gfx_pipeline_desc ){
    .shader = app->triangle_shader,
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
              .offset = offsetof( vertex, col ),
              .format = GFX_VERTEX_FORMAT_VEC4,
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
  } );
}

static mat44_t calculate_mvp( vec3_t cam_pos, vec3_t forward, vec3_t up,
                              float time, float width, float height ) {
  mat44_t cam_view =
    mat44_look_at_rh( cam_pos, vec3_add( cam_pos, forward ), up );

  float aspect = width / height;
  float clip_near = 0.01f;
  float clip_far = 1000.0f;
  float view_height = 2.0f; // world units visible vertically
  float view_width = view_height * aspect;
  mat44_t cam_proj =
    mat44_ortho_rh( view_width, view_height, clip_near, clip_far );

  mat44_t model = mat44_identity();
  model = mat44_mul_mat44( mat44_rotation_axis( forward, time ), model );

  mat44_t mvp = mat44_mul_mat44( mat44_mul_mat44( cam_view, model ), cam_proj );

  return mvp;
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

  gfx_use_pipeline( &app->render_pipeline );

  gfx_use_graphics_bindings( &( gfx_graphics_bindings ){
    .vertex_buffers[0] = app->triangle_vertex_buffer,
  } );

  app->triangle_vs_params.mvp =
    calculate_mvp( app->cam_pos, app->forward, app->up, app->time,
                   (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT );
  gfx_use_uniforms( &( gfx_uniforms ){
    .data = &app->triangle_vs_params,
    .size = sizeof( app->triangle_vs_params ),
  } );
  gfx_draw( &( gfx_draw_desc ){
    .base_element = 0,
    .num_elements = 3,
    .num_instances = 1,
  } );

  gfx_end_render();
}

static void shut() {
  assert( app );

  gfx_destroy_pipeline( &app->render_pipeline );
  gfx_destroy_shader( &app->triangle_shader );
  gfx_destroy_buffer( &app->triangle_vertex_buffer );

  free( app );
}

gfx_app_config_t gfx_app_main( int argc, char **argv ) {
  (void)argc;
  (void)argv;
  return ( gfx_app_config_t ){
    .title = "Hello Triangle",
    .width = WINDOW_WIDTH,
    .height = WINDOW_HEIGHT,
    .init = init,
    .frame = frame,
    .shut = shut,
  };
}
