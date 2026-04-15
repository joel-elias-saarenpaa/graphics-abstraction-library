#include <stdlib.h> // exit(), EXIT_FAILURE, EXIT_SUCCESS
#include <stdio.h>  // fprint()
#include <stdint.h> // uint16_t

#define GFX_DEBUG
#define GFX_OPENGL
// #define GFX_VULKAN

#define GFX_IMPL
#include "gfx.h"

#define GFX_GLFW_IMPL
#include "gfx_glfw.h"

#ifndef GLAD
#define GLAD
#include <glad/glad.h>
#endif

#ifndef GLFW
#define GLFW
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#endif

#include <vecmath.h>

static const char *triangle_vert_shader_str =
  "#version 460 core\n"
  "\n"
  "// In\n"
  "layout (location = 0) in vec3 v_pos;\n"
  "layout (location = 1) in vec4 v_col0;\n"
  "\n"
  "// Out\n"
  "layout(location = 0) out vec4 color;\n"
  "\n"
  "void main() {\n"
  "  gl_Position = vec4(v_pos.x, v_pos.y, v_pos.z, 1.0);\n"
  "  color = v_col0;\n"
  "}\n";

static const char *triangle_frag_shader_str =
  "#version 460 core\n"
  "\n"
  "// In\n"
  "layout(location = 0) in vec4 color;\n"
  "\n"
  "// Out\n"
  "layout(location = 0) out vec4 frag0;\n"
  "\n"
  "void main() {\n"
  "  frag0 = color;\n"
  "}\n";

// .attributes =
//   {
//     [0] = {.glsl_name = "v_pos", .format = GFX_VERTEX_FORMAT_VEC3},
//     [1] = {.glsl_name = "v_col0", .format = GFX_VERTEX_FORMAT_VEC4},
//   },

static void error_callback(int error, const char *description) {
  (void)error;
  fprintf(stderr, "Error: %s\n", description);
}

static void key_callback(
  GLFWwindow *window, int key, int scancode, int action, int mods) {
  (void)scancode;
  (void)mods;
  if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    glfwSetWindowShouldClose(window, GLFW_TRUE);
}

int main(void) {
  glfwSetErrorCallback(error_callback);
  gfx_glfw_init();

  const uint32_t window_w = 640;
  const uint32_t window_h = 480;

  GLFWwindow *window =
    gfx_glfw_create_window(window_w, window_h, "Hello Triangle", NULL, NULL);
  glfwSetKeyCallback(window, key_callback);

  gfx_init(&(gfx_desc){0});

  gfx_swapchain_desc glfw_swapchain_desc =
    gfx_glfw_swapchain(&(gfx_glfw_swapchain_desc){
      .window = window,
      .width  = window_w,
      .height = window_h,
      .format = GFX_PIXELFORMAT_RGBA8,
    });
  gfx_swapchain swapchain = gfx_create_swapchain(&glfw_swapchain_desc);

  // clang-format off
  const float vertices[] = {
      // positions            // colors
       0.0f,  0.5f, 0.5f,     1.0f, 0.0f, 0.0f, 1.0f,
       0.5f, -0.5f, 0.5f,     0.0f, 1.0f, 0.0f, 1.0f,
      -0.5f, -0.5f, 0.5f,     0.0f, 0.0f, 1.0f, 1.0f
  };
  // clang-format on

  gfx_buffer vbuf = gfx_create_buf(&(gfx_buffer_desc){
    .data  = vertices,
    .size  = sizeof(vertices),
    .type  = GFX_TYPE_VERTEX,
    .usage = GFX_USAGE_STATIC,
  });

  gfx_shader vert = gfx_create_vertex_shader(&(gfx_shader_desc){
    .shader_str = triangle_vert_shader_str,
  });
  gfx_shader frag = gfx_create_fragment_shader(&(gfx_shader_desc){
    .shader_str = triangle_frag_shader_str,
  });

  gfx_render_pipeline render_pipeline =
    gfx_create_render_pipeline(&(gfx_render_pipeline_desc){
      .vertex_shader   = vert,
      .fragment_shader = frag,
      .attributes =
        {
          [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
          [1] = {.format = GFX_VERTEX_FORMAT_VEC4},
        },
      .primitive = GFX_PRIMITIVE_TRIANGLES,
    });

  vert = gfx_destroy_shader(vert);
  frag = gfx_destroy_shader(frag);

  int w, h;
  int prev_w = window_w, prev_h = window_h;

  while (!glfwWindowShouldClose(window)) {
    glfwGetFramebufferSize(window, &w, &h);

    if (prev_w != w || prev_h != h) {
      // Recreate window-sized user-created attachment images and views to match
      // w and h...

      // gfx_swapchain_desc glfw_swapchain_desc =
      //   gfx_glfw_swapchain(&(gfx_glfw_swapchain_desc){
      //     .window = window,
      //     .width  = w,
      //     .height = h,
      //     .format = GFX_PIXELFORMAT_RGBA8,
      //   });
      // swapchain = gfx_destroy_swapchain(&swapchain);
      // swapchain = gfx_create_swapchain(&glfw_swapchain_desc);
    }

    prev_w = w;
    prev_h = h;

    // Only 1 swapchain attachment is allowed and must be at [0]
    // When using swapchain attachment, not other attachments can be used
    gfx_pass pass = {
      .vp_x = 0,
      .vp_y = 0,
      .vp_w = w,
      .vp_h = h,
      .color_attachments =
        {
          [0] =
            {
              .view         = gfx_swapchain_acquire(swapchain),
              .load_action  = GFX_LOAD_ACTION_CLEAR,
              .clear_color  = {0, 0, 0.5f, 1.0f},
              .store_action = GFX_STORE_ACTION_STORE,
            },
        },
    };
    gfx_begin_render(&pass);
    gfx_use_render_pipeline(&render_pipeline);
    gfx_use_render_bindings(&(gfx_render_bindings){
      .vertex_buffer = vbuf,
    });
    gfx_draw(0, 3, 1);
    gfx_end_render(&pass);

    gfx_present(&swapchain);

    glfwPollEvents();
  }

  vbuf            = gfx_destroy_buf(&vbuf);
  render_pipeline = gfx_destroy_render_pipeline(&render_pipeline);
  swapchain       = gfx_destroy_swapchain(&swapchain);

  gfx_glfw_destroy_window(window);
  gfx_glfw_shut();
  gfx_shut();

  exit(EXIT_SUCCESS);
} // end of "main"
