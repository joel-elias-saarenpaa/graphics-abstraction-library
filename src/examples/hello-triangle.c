#include <assert.h>
#include <stdint.h> // uint16_t
#include <stdlib.h> // exit(), EXIT_FAILURE, EXIT_SUCCESS

#include "gfx.h"

#include "generated/shaders/hello-triangle/triangle.glsl.h"

typedef struct
{
  vec3_t pos; // GFX_VERTEX_FORMAT_VEC3
  vec4_t col; // GFX_VERTEX_FORMAT_VEC4
} vertex;

const vertex tri_verts[] = {
  { .pos = { 0.0f, -0.5f, 0.5f }, .col = { 1.0f, 0.0f, 0.0f, 1.0f } },
  { .pos = { 0.5f, 0.5f, 0.5f },  .col = { 0.0f, 1.0f, 0.0f, 1.0f } },
  { .pos = { -0.5f, 0.5f, 0.5f }, .col = { 0.0f, 0.0f, 1.0f, 1.0f } },
};

typedef struct
{
  gfx_buffer triangle_vertex_buffer;
  gfx_shader triangle_shader;
  gfx_pipeline render_pipeline;
} app_data_t;

static app_data_t *d = NULL;

static void init()
{
  d = malloc( sizeof( app_data_t ) );
  assert( d );

  d->triangle_vertex_buffer = gfx_create_buffer( &(gfx_buffer_desc){
    .data  = tri_verts,
    .size  = sizeof( tri_verts ),
    .type  = GFX_BUFFER_TYPE_VERTEX,
    .usage = GFX_BUFFER_USAGE_DYNAMIC,
  } );

  d->triangle_shader = gfx_create_shader( triangle_shader_desc() );

  d->render_pipeline = gfx_create_pipeline( &(gfx_pipeline_desc) {
    .shader = d->triangle_shader,
    .layout = {
      .attrs = {
        {
          .buffer_index = 0,
          .layout_location = 0,
          .offset = offsetof(vertex, pos),
          .format = GFX_VERTEX_FORMAT_VEC3,
        },
        {
          .buffer_index = 0,
          .layout_location = 1,
          .offset = offsetof(vertex, col),
          .format = GFX_VERTEX_FORMAT_VEC4,
        },
      },
      .buffers = {
        {
          .buffer_index = 0,
          .stride = sizeof(vertex),
          .step_rate = 1,
          .step_func = GFX_VERTEXSTEP_PER_VERTEX,
        },
      },
    },
    .primitive = GFX_PRIMITIVE_TRIANGLES,
  } );
}

static void frame( const float dt )
{
  (void)dt;

  gfx_event_t e = { 0 };
  while ( gfx_poll_event( &e ) )
  {
    if ( e.type == EVENT_KEY_DOWN && e.key.type == KEY_ESCAPE )
    {
      gfx_request_quit();
    }
  }

  gfx_swap swap = {
    .clear_color  = { 0, 0, 0.66f, 1.0f },
    .load_action  = GFX_LOAD_ACTION_CLEAR,
    .store_action = GFX_STORE_ACTION_STORE,
  };
  gfx_begin_swap( &swap );
  {
    gfx_use_pipeline( &d->render_pipeline );

    gfx_graphics_bindings graphics_bindings = {
      .vertex_buffers[0] = d->triangle_vertex_buffer,
    };
    gfx_use_graphics_bindings( &graphics_bindings );

    // gfx_uniforms u = {
    //   .data =,
    //   .size =,
    // };
    // gfx_use_uniforms( u );
    gfx_draw( 0, 3, 1 );
  }
  gfx_end_swap( &swap );
}

static void shut()
{
  assert( d );

  gfx_destroy_pipeline( &d->render_pipeline );
  gfx_destroy_shader( &d->triangle_shader );
  gfx_destroy_buffer( &d->triangle_vertex_buffer );

  free( d );
}

gfx_app_config_t gfx_app_main( int argc, char **argv )
{
  (void)argc;
  (void)argv;
  return (gfx_app_config_t){
    .title  = "Hello Triangle",
    .width  = 800,
    .height = 600,
    .init   = init,
    .frame  = frame,
    .shut   = shut,
  };
}
