#include <assert.h>
#include <stdint.h> // uint16_t
#include <stdio.h>  // fprint()
#include <stdlib.h> // exit(), EXIT_FAILURE, EXIT_SUCCESS

#include "gfx.h"

// #include "generated/shaders/hello-triangle/triangle.glsl.h"

typedef struct
{
  float todo;
} app_data_t;
static app_data_t *app_data = NULL;

static void init()
{
  app_data = malloc( sizeof( app_data_t ) );
  assert( app_data );
}

static void frame( const float dt )
{
  gfx_event_t e = { 0 };
  while ( gfx_poll_event( &e ) )
  {
    if ( e.type == EVENT_KEY_DOWN && e.key.type == KEY_ESCAPE )
    {
      gfx_request_quit();
    }
  }
}

static void shut()
{
  assert( app_data );
  free( app_data );
}

gfx_app_config_t app_main( int argc, char **argv )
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

// static void error_callback( int error, const char *description )
// {
//   (void)error;
//   fprintf( stderr, "Error: %s\n", description );
// }
//
// static void key_callback(
//   GLFWwindow *window, int key, int scancode, int action, int mods )
// {
//   (void)scancode;
//   (void)mods;
//   if ( key == GLFW_KEY_ESCAPE && action == GLFW_PRESS )
//     glfwSetWindowShouldClose( window, GLFW_TRUE );
// }

// int main( void )
// {
//   glfwSetErrorCallback( error_callback );
//   gfx_glfw_init( &(gfx_environment_desc){ 0 } );
//
//   const uint32_t window_w = 640;
//   const uint32_t window_h = 480;
//
//   GLFWwindow *window =
//     gfx_glfw_create_window( window_w, window_h, "Hello Triangle", NULL, NULL
//     );
//   glfwSetKeyCallback( window, key_callback );
//
//   gfx_swapchain_desc glfw_swapchain_desc =
//     gfx_glfw_swapchain( &(gfx_glfw_swapchain_desc){
//       .window = window,
//       .width  = window_w,
//       .height = window_h,
//       .format = GFX_PIXELFORMAT_RGBA8,
//     } );
//   gfx_swapchain swapchain = gfx_create_swapchain( &glfw_swapchain_desc );
//
//   // clang-format off
//   const float vertices[] = {
//       // positions            // colors
//        0.0f,  0.5f, 0.5f,     1.0f, 0.0f, 0.0f, 1.0f,
//        0.5f, -0.5f, 0.5f,     0.0f, 1.0f, 0.0f, 1.0f,
//       -0.5f, -0.5f, 0.5f,     0.0f, 0.0f, 1.0f, 1.0f
//   };
//   // clang-format on
//
//   gfx_buffer vbuf = gfx_create_buf( &(gfx_buffer_desc){
//     .data  = vertices,
//     .size  = sizeof( vertices ),
//     .type  = GFX_TYPE_VERTEX,
//     .usage = GFX_USAGE_STATIC,
//   } );
//
//   // gfx_shader vert = gfx_create_vertex_shader( &(gfx_shader_desc){
//   //   .shader_str = triangle_vert_shader_str,
//   // } );
//   // gfx_shader frag = gfx_create_fragment_shader( &(gfx_shader_desc){
//   //   .shader_str = triangle_frag_shader_str,
//   // } );
//
//   // gfx_render_pipeline render_pipeline =
//   //   gfx_create_render_pipeline(&(gfx_render_pipeline_desc){
//   //     .vertex_shader   = vert,
//   //     .fragment_shader = frag,
//   //     .attributes =
//   //       {
//   //         [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
//   //         [1] = {.format = GFX_VERTEX_FORMAT_VEC4},
//   //       },
//   //     .primitive = GFX_PRIMITIVE_TRIANGLES,
//   //   });
//
//   // vert = gfx_destroy_shader( vert );
//   // frag = gfx_destroy_shader( frag );
//
//   int w, h;
//   int prev_w = window_w, prev_h = window_h;
//
//   while ( !glfwWindowShouldClose( window ) )
//   {
//     gfx_glfw_begin_frame( window );
//
//     glfwGetFramebufferSize( window, &w, &h );
//
//     if ( prev_w != w || prev_h != h )
//     {
//       // Recreate window-sized user-created attachment images and views to
//       match
//       // w and h...
//
//       // gfx_swapchain_desc glfw_swapchain_desc =
//       //   gfx_glfw_swapchain(&(gfx_glfw_swapchain_desc){
//       //     .window = window,
//       //     .width  = w,
//       //     .height = h,
//       //     .format = GFX_PIXELFORMAT_RGBA8,
//       //   });
//       // swapchain = gfx_destroy_swapchain(&swapchain);
//       // swapchain = gfx_create_swapchain(&glfw_swapchain_desc);
//     }
//
//     prev_w = w;
//     prev_h = h;
//
//     // Only 1 swapchain attachment is allowed and must be at [0]
//     // When using swapchain attachment, no other attachments can be used
//     gfx_pass pass = {
//       .vp_x = 0,
//       .vp_y = 0,
//       .vp_w = w,
//       .vp_h = h,
//       .color_attachments = {
//         [0] = {
//           .view         = gfx_swapchain_acquire(swapchain),
//           .load_action  = GFX_LOAD_ACTION_CLEAR,
//           .clear_color  = {0, 0, 0.66f, 1.0f},
//           .store_action = GFX_STORE_ACTION_STORE,
//         },
//       },
//     };
//     gfx_begin_render( &pass );
//     // gfx_use_render_pipeline( &render_pipeline );
//     gfx_render_bindings bindings = {
//       .vertex_buffer = vbuf,
//     };
//     gfx_use_render_bindings( &bindings );
//     gfx_draw( 0, 3, 1 );
//     gfx_end_render( &pass );
//
//     gfx_present( &swapchain );
//
//     gfx_glfw_end_frame();
//   }
//
//   vbuf = gfx_destroy_buf( &vbuf );
//   // render_pipeline = gfx_destroy_render_pipeline( &render_pipeline );
//   swapchain = gfx_destroy_swapchain( &swapchain );
//
//   gfx_glfw_destroy_window( window );
//   gfx_glfw_shut();
//
//   exit( EXIT_SUCCESS );
// } // end of "main"
