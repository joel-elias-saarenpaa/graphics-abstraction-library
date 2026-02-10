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

typedef struct Particle {
  float pos[4];
  float color[4];
} Particle;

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

  const int sample_count = 1;

  gfx_init(&(gfx_config){
    .env = {.opengl = {}},
  });

  gfx_swapchain swapchain = {
    .opengl = {.framebuffer = 0},
  };

  const int num_particles = 100;
  Particle particle_data[num_particles];
  for (int i = 0; i < num_particles; i++) {
    particle_data[i].pos[0]   = rand() % 20;
    particle_data[i].pos[1]   = rand() % 20;
    particle_data[i].pos[2]   = rand() % 20;
    particle_data[i].pos[3]   = 0;
    const float color         = (double)rand() / RAND_MAX;
    particle_data[i].color[0] = color;
    particle_data[i].color[1] = color;
    particle_data[i].color[2] = color;
    particle_data[i].color[3] = 1;
  }

  gfx_buffer particle_ssbo = gfx_make_buf(&(gfx_buffer_desc){
    .data  = particle_data,
    .size  = sizeof(particle_data),
    .type  = GFX_TYPE_STORAGE,
    .usage = GFX_USAGE_DYNAMIC,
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
    .sample_count = sample_count,
  });

  gfx_view grid_texture_view = gfx_make_texture_view(&(gfx_image_view_desc){
    .image = grid_image,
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

  gfx_bindings quad_bindings = {
    .vertex_buffer = quad_vertex_buffer,
  };

  gfx_shader geometry_shader = gfx_make_shader(&(gfx_shader_desc){
    .vert = R"(
#version 460 core

layout (location = 0) in vec3 v_pos;
layout (location = 1) in vec4 v_col0;
layout (location = 2) in vec2 v_texcoord0;

layout (std430, binding = 0) buffer Camera {
    mat4 projection;
    mat4 view;
};

struct Particle {
    vec4 pos;
    vec4 color;
};
layout (std430, binding = 1) buffer Particles {
    Particle particles[];
};

out vec2 uv;
out vec4 color;

void main() {
  Particle p  = particles[gl_InstanceID];
   
  gl_Position = vec4(v_pos.x, v_pos.y, v_pos.z, 1.0) * p.pos; 
  uv          = v_texcoord0;
  color       = v_col0;
}
)",
    .frag = R"(
#version 460 core

uniform sampler2D tex;

in  vec2 uv;
in  vec4 color;

out vec4 frag_color;

void main() {
  frag_color = texture(tex, uv) * color;
}
)",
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
    .swapchain    = swapchain,
  };

  while (!glfwWindowShouldClose(window)) {
    gfx_begin_pass(&geometry_pass);
    gfx_use_pipeline(&geometry_pipeline);
    gfx_use_bindings(&quad_bindings);
    const int instance_count = num_particles;
    gfx_draw(0, 6, instance_count); // instanced draw
    gfx_end_pass(&geometry_pass);

    gfx_flush();

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  gfx_shut();

  glfwDestroyWindow(window);

  glfwTerminate();
  exit(EXIT_SUCCESS);
} // end of "main"
