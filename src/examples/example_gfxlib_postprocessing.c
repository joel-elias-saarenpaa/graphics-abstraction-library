#include <stdlib.h> // exit(), EXIT_FAILURE, EXIT_SUCCESS
#include <stdio.h>  // fprint()
#include <stdint.h> // uint16_t

#define GFX_IMPL
#define GFX_DEBUG
#define GFX_OPENGL_CORE
// #define GFX_VULKAN
#include "gfx.h"

#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <vecmath.h>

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

  if (!glfwInit())
    exit(EXIT_FAILURE);

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  const int window_w = 640;
  const int window_h = 480;

  GLFWwindow *window =
    glfwCreateWindow(window_w, window_h, "Hello Triangle", NULL, NULL);
  if (!window) {
    glfwTerminate();
    exit(EXIT_FAILURE);
  }

  glfwSetKeyCallback(window, key_callback);

  glfwMakeContextCurrent(window);

  int version = gladLoadGL();
  if (version == 0) {
    printf("Failed to initialize OpenGL context\n");
    exit(EXIT_FAILURE);
  }

  glfwSwapInterval(1);

  const int sample_count = 1;

  gfx_init(&(gfx_config){
    .env =
      {
        .opengl =
          {
            .color_format = GFX_PIXELFORMAT_RGBA8,
            .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
            .sample_count = sample_count,
          },
      },
  });

  gfx_swapchain swapchain = {
    .opengl = {.framebuffer = 0},
  };

  gfx_sampler grid_texture_sampler = gfx_make_sampler(&(gfx_sampler_desc){
    .min_filter    = GFX_FILTER_NEAREST,
    .mag_filter    = GFX_FILTER_NEAREST,
    .mipmap_filter = GFX_FILTER_NEAREST,
    .wrap_u        = GFX_WRAP_CLAMP_TO_EDGE,
    .wrap_v        = GFX_WRAP_CLAMP_TO_EDGE,
  });

  // gfx_image color_image = gfx_make_image(&(gfx_image_desc){
  //   .width        = window_w,
  //   .height       = window_h,
  //   .image_type   = GFX_IMAGETYPE_2D,
  //   .pixel_format = GFX_PIXELFORMAT_RGBA8,
  //   .sample_count = sample_count,
  // });
  // gfx_view color_view   = gfx_make_color_view(&(gfx_image_view_desc){
  //     .image = color_image,
  // });
  // gfx_image depth_image = gfx_make_image(&(gfx_image_desc){
  //   // depth usage
  //   .width  = window_w,
  //   .height = window_h,
  //   // .image_type   = GFX_IMAGETYPE_2D,        ??
  //   .pixel_format = GFX_PIXELFORMAT_DEPTH,
  //   .sample_count = sample_count,
  // });
  // (void)depth_image;

  // clang-format off
  uint32_t pixels[4*4] = {
    0xFFFFFFFF, 0xFF808080, 0xFFFFFFFF, 0xFF808080,
    0xFF808080, 0xFFFFFFFF, 0xFF808080, 0xFFFFFFFF,
    0xFFFFFFFF, 0xFF808080, 0xFFFFFFFF, 0xFF808080,
    0xFF808080, 0xFFFFFFFF, 0xFF808080, 0xFFFFFFFF,
  };
  // clang-format on

  gfx_image grid_image = gfx_make_image(&(gfx_image_desc){
    .data         = &pixels,
    .size         = sizeof(pixels),
    .width        = 4,
    .height       = 4,
    .image_type   = GFX_IMAGETYPE_2D,
    .pixel_format = GFX_PIXELFORMAT_RGBA8,
    .sample_count = sample_count,
  });

  gfx_view grid_texture_view = gfx_make_texture_view(&(gfx_image_view_desc){
    .image = grid_image,
  });

  // clang-format off
  const float vertices[] = {
    // positions          // colors (rgba)        // uvs
    -0.5f, -0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   0.0f, 0.0f, // bottom-left
     0.5f, -0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   1.0f, 0.0f, // bottom-right
     0.5f,  0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   1.0f, 1.0f, // top-right

    -0.5f, -0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   0.0f, 0.0f, // bottom-left
     0.5f,  0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   1.0f, 1.0f, // top-right
    -0.5f,  0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   0.0f, 1.0f,  // top-left
  };
  // clang-format on

  gfx_buffer quad_vbuf = gfx_make_buf(&(gfx_buffer_desc){
    .data  = vertices,
    .size  = sizeof(vertices),
    .type  = GFX_TYPE_VERTEX,
    .usage = GFX_USAGE_STATIC,
  });

  gfx_bindings quad_bindings = {
    .vertex_buffer = quad_vbuf,
    // .views[0]      = grid_texture_view,
    // .samplers[0]   = grid_texture_sampler,
  };

  gfx_shader geometry_shader = gfx_make_shader(&(gfx_shader_desc){
    .vert = "#version 330 core\n"
            "layout (location = 0) in vec3 v_pos;\n"
            "layout (location = 1) in vec4 v_col0;\n"
            "layout (location = 2) in vec2 v_texcoord0;\n"
            "out vec2 uv;"
            "out vec4 color;\n"
            "void main()\n"
            "{\n"
            "   gl_Position = vec4(v_pos.x, v_pos.y, v_pos.z, 1.0);\n"
            "   uv          = v_texcoord0;\n"
            "   color       = v_col0;\n"
            "}\0",
    .frag = "#version 330 core\n"
            "uniform sampler2D tex;\n"
            "in  vec2 uv;\n"
            "in  vec4 color;\n"
            "out vec4 frag_color;\n"
            "void main()\n"
            "{\n"
            "  frag_color = texture(tex, uv) * color;\n"
            "}\n\0",
    .attributes =
      {
        [0] = {.name = "v_pos", .format = GFX_VERTEX_FORMAT_VEC3},
        [1] = {.name = "v_col0", .format = GFX_VERTEX_FORMAT_VEC4},
        [2] = {.name = "v_texcoord0", .format = GFX_VERTEX_FORMAT_VEC2},
      },
    .texture_samplers =
      {
        [0] =
          {
            .glsl_name    = "tex",
            .stage        = GFX_SHADERSTAGE_FRAGMENT,
            .texture_view = grid_texture_view,
            .sampler      = grid_texture_sampler,
          },
      },
  });

  gfx_pipeline geometry_pipeline = gfx_make_pipeline(&(gfx_pipeline_desc){
    .shader = geometry_shader,
    .attributes =
      {
        [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
        [1] = {.format = GFX_VERTEX_FORMAT_VEC4},
        [2] = {.format = GFX_VERTEX_FORMAT_VEC2},
      },
    .primitive = GFX_PRIMITIVE_TRIANGLES,
  });

  gfx_pass geometry_pass = {
    .width        = window_w,
    .height       = window_h,
    .color_format = GFX_PIXELFORMAT_RGBA8,
    .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
    .sample_count = sample_count,
    .attachments =
      {
        // .colors[0] = color_view,
      },
    .swapchain = swapchain,
  };

  // // clang-format off
  // const float fullscreen_vertices[] = {
  //   // positions          // uvs
  //   -0.5f, -0.5f, 0.0f,   0.0f, 0.0f, // bottom-left
  //    0.5f, -0.5f, 0.0f,   1.0f, 0.0f, // bottom-right
  //    0.5f,  0.5f, 0.0f,   1.0f, 1.0f, // top-right
  //   -0.5f, -0.5f, 0.0f,   0.0f, 0.0f, // bottom-left
  //    0.5f,  0.5f, 0.0f,   1.0f, 1.0f, // top-right
  //   -0.5f,  0.5f, 0.0f,   0.0f, 1.0f,  // top-left
  // };
  // // clang-format on

  // gfx_buffer fullscreen_vbuf = gfx_make_buf(&(gfx_buffer_desc){
  //   .data  = fullscreen_vertices,
  //   .size  = sizeof(fullscreen_vertices),
  //   .type  = GFX_TYPE_VERTEX,
  //   .usage = GFX_USAGE_STATIC,
  // });

  // gfx_bindings fullscreen_bindings = {
  //   .vertex_buffer = fullscreen_vbuf,
  //   .views[0]      = color_view,
  //   .samplers[0]   = sampler,
  // };

  // gfx_shader post_processing_shader = gfx_make_shader(&(gfx_shader_desc){
  //   .vert = "#version 330 core\n"
  //           "layout (location = 0) in vec3 v_pos;\n"
  //           "layout (location = 1) in vec4 v_texcoord0;\n"
  //           "void main()\n"
  //           "{\n"
  //           "   gl_Position = vec4(v_pos.x, v_pos.y, v_pos.z, 1.0);\n"
  //           "}\0",
  //   .frag = "#version 330 core\n"
  //           "out vec4 frag_color;\n"
  //           "void main()\n"
  //           "{\n"
  //           "   frag_color = vec4(1,1,1,1);\n"
  //           "}\n\0",
  //   .attributes =
  //     {
  //       [0] = {.name = "v_pos", .format = GFX_VERTEX_FORMAT_VEC3},
  //       [1] = {.name = "v_texcoord0", .format = GFX_VERTEX_FORMAT_VEC2},
  //     },
  // });

  // gfx_pipeline post_processing_pipeline =
  //   gfx_make_pipeline(&(gfx_pipeline_desc){
  //     .shader = post_processing_shader,
  //     .attributes =
  //       {
  //         [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
  //         [1] = {.format = GFX_VERTEX_FORMAT_VEC2},
  //       },
  //     .primitive = GFX_PRIMITIVE_TRIANGLES,
  //   });

  // gfx_pass post_processing_pass = {
  //   .width        = window_w,
  //   .height       = window_h,
  //   .color_format = GFX_PIXELFORMAT_RGBA8,
  //   .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
  //   .sample_count = sample_count,
  //   .swapchain    = swapchain,
  // };

  while (!glfwWindowShouldClose(window)) {
    // glfwGetFramebufferSize(window, &pass.width, &pass.height);

    gfx_begin_pass(&geometry_pass);
    gfx_use_pipeline(&geometry_pipeline);
    gfx_use_bindings(&quad_bindings);
    gfx_draw(0, 6, 1); // geometry
    gfx_end_pass(&geometry_pass);

    // gfx_begin_pass(&post_processing_pass);
    // gfx_use_pipeline(&post_processing_pipeline);
    // gfx_use_bindings(&fullscreen_bindings);
    // gfx_draw(0, 6, 1); // draw fullscreen quad
    // gfx_end_pass(&post_processing_pass);

    gfx_flush();

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  gfx_shut();

  glfwDestroyWindow(window);

  glfwTerminate();
  exit(EXIT_SUCCESS);
} // end of "main"
