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

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  const int window_w = 640;
  const int window_h = 480;

  GLFWwindow *window =
    glfwCreateWindow(window_w, window_h, "Post-processing Example", NULL, NULL);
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

  gfx_init(&(gfx_config){
    .env = {.opengl = {}},
  });

  gfx_swapchain swapchain = {
    .opengl = {.framebuffer = 0},
  };

  gfx_image color_image = gfx_make_image(&(gfx_image_desc){
    .width        = window_w,
    .height       = window_h,
    .image_type   = GFX_IMAGETYPE_2D,
    .pixel_format = GFX_PIXELFORMAT_RGBA8,
  });

  gfx_view color_texture_view = gfx_make_view(&(gfx_view_desc){
    .image     = color_image,
    .view_type = GFX_VIEWTYPE_TEXTURE,
  });

  gfx_view color_attachment_view = gfx_make_view(&(gfx_view_desc){
    .image     = color_image,
    .view_type = GFX_VIEWTYPE_COLOR_ATTACHMENT,
  });

  gfx_sampler color_texture_sampler = gfx_make_sampler(&(gfx_sampler_desc){
    .min_filter    = GFX_FILTER_LINEAR,
    .mag_filter    = GFX_FILTER_LINEAR,
    .mipmap_filter = GFX_FILTER_LINEAR,
    .wrap_u        = GFX_WRAP_CLAMP_TO_EDGE,
    .wrap_v        = GFX_WRAP_CLAMP_TO_EDGE,
  });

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
  });

  gfx_view grid_texture_view = gfx_make_view(&(gfx_view_desc){
    .image     = grid_image,
    .view_type = GFX_VIEWTYPE_TEXTURE,
  });

  gfx_sampler grid_texture_sampler = gfx_make_sampler(&(gfx_sampler_desc){
    .min_filter    = GFX_FILTER_NEAREST,
    .mag_filter    = GFX_FILTER_NEAREST,
    .mipmap_filter = GFX_FILTER_NEAREST,
    .wrap_u        = GFX_WRAP_REPEAT,
    .wrap_v        = GFX_WRAP_REPEAT,
  });

  // clang-format off
  const float quad_vertices[] = {
    // positions          // colors (rgba)          // uvs
    -0.5f, -0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   0.0f, 0.0f, // bottom-left
     0.5f, -0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   1.0f, 0.0f, // bottom-right
     0.5f,  0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   1.0f, 1.0f, // top-right

    -0.5f, -0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   0.0f, 0.0f, // bottom-left
     0.5f,  0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   1.0f, 1.0f, // top-right
    -0.5f,  0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   0.0f, 1.0f,  // top-left
  };
  // clang-format on

  gfx_buffer quad_vertex_buffer = gfx_make_buf(&(gfx_buffer_desc){
    .data  = quad_vertices,
    .size  = sizeof(quad_vertices),
    .type  = GFX_TYPE_VERTEX,
    .usage = GFX_USAGE_STATIC,
  });

  gfx_shader geometry_shader = gfx_make_shader(&(gfx_shader_desc){
    .vert = "#version 460 core\n"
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
    .frag = "#version 460 core\n"
            "uniform sampler2D grid_tex;\n"
            "in  vec2 uv;\n"
            "in  vec4 color;\n"
            "out vec4 frag_color;\n"
            "void main()\n"
            "{\n"
            "  frag_color = texture(grid_tex, uv) * color;\n"
            "}\n\0",
    .attributes =
      {
        [0] = {.glsl_name = "v_pos", .format = GFX_VERTEX_FORMAT_VEC3},
        [1] = {.glsl_name = "v_col0", .format = GFX_VERTEX_FORMAT_VEC4},
        [2] = {.glsl_name = "v_texcoord0", .format = GFX_VERTEX_FORMAT_VEC2},
      },
    .texture_samplers =
      {
        [0] =
          {
            .glsl_name    = "grid_tex",
            .stage        = GFX_STAGE_FRAGMENT,
            .view_slot    = 0,
            .sampler_slot = 0,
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

  // clang-format off
  const float fullscreen_vertices[] = {
      // positions          // uvs
      -1.0f, -1.0f, 0.0f,   0.0f, 0.0f, // bottom-left
       1.0f, -1.0f, 0.0f,   1.0f, 0.0f, // bottom-right
       1.0f,  1.0f, 0.0f,   1.0f, 1.0f, // top-right
      -1.0f, -1.0f, 0.0f,   0.0f, 0.0f, // bottom-left
       1.0f,  1.0f, 0.0f,   1.0f, 1.0f, // top-right
      -1.0f,  1.0f, 0.0f,   0.0f, 1.0f  // top-left
  };
  // clang-format on

  gfx_buffer fullscreen_vertex_buffer = gfx_make_buf(&(gfx_buffer_desc){
    .data  = fullscreen_vertices,
    .size  = sizeof(fullscreen_vertices),
    .type  = GFX_TYPE_VERTEX,
    .usage = GFX_USAGE_STATIC,
  });

  gfx_shader post_processing_shader = gfx_make_shader(&(gfx_shader_desc){
    .vert = "#version 460 core\n"
            "layout (location = 0) in vec3 v_pos;\n"
            "layout (location = 1) in vec2 v_texcoord0;\n"
            "out vec2 uv;"
            "void main()\n"
            "{\n"
            "   gl_Position = vec4(v_pos.x, v_pos.y, v_pos.z, 1.0);\n"
            "   uv          = v_texcoord0;\n"
            "}\0",
    .frag = "#version 460 core\n"
            "uniform sampler2D color_tex;\n"
            "in  vec2 uv;\n"
            "out vec4 frag_color;\n"
            "\n"
            "// CRT parameters\n"
            "const float scanline_intensity = 0.3;\n"
            "const float barrel_distortion = 0.1;\n"
            "const float rgb_offset = 0.005;\n"
            "\n"
            "vec2 barrel(vec2 coord) {\n"
            "    vec2 cc = coord - 0.5;\n"
            "    float r = length(cc);\n"
            "    cc *= mix(1.0, 1.0 + barrel_distortion * r * r, r);\n"
            "    return cc + 0.5;\n"
            "}\n"
            "\n"
            "void main() {\n"
            "    vec2 distorted_uv = barrel(uv);\n"
            "    \n"
            "    // RGB offset for chromatic aberration\n"
            "    float r = texture(color_tex, distorted_uv + vec2(rgb_offset, "
            "0.0)).r;\n"
            "    float g = texture(color_tex, distorted_uv).g;\n"
            "    float b = texture(color_tex, distorted_uv - vec2(rgb_offset, "
            "0.0)).b;\n"
            "    vec3 color = vec3(r, g, b);\n"
            "    \n"
            "    // Scanline effect\n"
            "    color *= 1.0 - scanline_intensity * sin(uv.y * 800.0);\n"
            "    \n"
            "    frag_color = vec4(color, 1.0);\n"
            "}\n\0",

    .attributes =
      {
        [0] = {.glsl_name = "v_pos", .format = GFX_VERTEX_FORMAT_VEC3},
        [1] = {.glsl_name = "v_texcoord0", .format = GFX_VERTEX_FORMAT_VEC2},
      },
    .texture_samplers =
      {
        [0] =
          {
            .glsl_name    = "color_tex",
            .stage        = GFX_STAGE_FRAGMENT,
            .view_slot    = 0,
            .sampler_slot = 0,
          },
      },
  });

  gfx_pipeline post_processing_pipeline =
    gfx_make_pipeline(&(gfx_pipeline_desc){
      .shader = post_processing_shader,
      .attributes =
        {
          [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
          [1] = {.format = GFX_VERTEX_FORMAT_VEC2},
        },
      .primitive = GFX_PRIMITIVE_TRIANGLES,
    });

  while (!glfwWindowShouldClose(window)) {
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);

    gfx_pass geometry_pass = {
      .width        = w,
      .height       = h,
      .color_format = GFX_PIXELFORMAT_RGBA8,
      .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
      .attachments  = {.colors[0] = color_attachment_view},
      .swapchain    = swapchain,
    };
    gfx_begin_pass(&geometry_pass);
    gfx_use_pipeline(&geometry_pipeline);
    gfx_use_render_bindings(&(gfx_bindings){
      .vertex_buffer = quad_vertex_buffer,
      .views[0]      = grid_texture_view,
      .samplers[0]   = grid_texture_sampler,
    });
    gfx_draw(0, 6, 1); // textured quad geometry
    gfx_end_pass(&geometry_pass);

    gfx_pass post_processing_pass = {
      .width        = w,
      .height       = h,
      .color_format = GFX_PIXELFORMAT_RGBA8,
      .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
      .swapchain    = swapchain,
    };
    gfx_begin_pass(&post_processing_pass);
    gfx_use_pipeline(&post_processing_pipeline);
    gfx_use_render_bindings(&(gfx_bindings){
      .vertex_buffer = fullscreen_vertex_buffer,
      .views[0]      = color_texture_view,
      .samplers[0]   = color_texture_sampler,
    });
    gfx_draw(0, 6, 1); // fullscreen quad with CRT effect
    gfx_end_pass(&post_processing_pass);

    gfx_flush();

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  gfx_shut();

  glfwDestroyWindow(window);

  glfwTerminate();
  exit(EXIT_SUCCESS);
} // end of "main"
