#include <stdlib.h> // exit(), EXIT_FAILURE, EXIT_SUCCESS
#include <stdio.h>  // fprint()
#include <stdint.h> // uint16_t

#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <vecmath.h>

#define GFX_IMPL
#define GFX_OPENGL_CORE
#include "gfx.h"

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

  GLFWwindow *window = glfwCreateWindow(640, 480, "Hello Triangle", NULL, NULL);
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
    .env =
      {
        .glcore =
          {
            .color_format = GFX_PIXELFORMAT_RGBA8,
            .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
            .sample_count = 4,
          },
      },
  });

  // clang-format off
  const float vertices[] = {
      // positions            // colors
       0.0f,  0.5f, 0.5f,     1.0f, 0.0f, 0.0f, 1.0f,
       0.5f, -0.5f, 0.5f,     0.0f, 1.0f, 0.0f, 1.0f,
      -0.5f, -0.5f, 0.5f,     0.0f, 0.0f, 1.0f, 1.0f
  };
  // clang-format on

  gfx_buffer vbuf = gfx_make_buf(&(gfx_buffer_desc){
    .data  = vertices,
    .size  = sizeof(vertices),
    .type  = GFX_TYPE_VERTEX,
    .usage = GFX_USAGE_DYNAMIC,
  });
  (void)vbuf;

  gfx_shader shader = gfx_make_shader(&(gfx_shader_desc){
      .vert = 
    "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "layout (location = 1) in vec4 aCol;\n"
    "out vec4 color;\n"
    "void main()\n"
    "{\n"
    "   gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
    "   color = aCol;\n"
    "}\0", 
      .frag = 
    "#version 330 core\n"
    "in vec4 color;\n"
    "out vec4 FragColor;\n"
    "void main()\n"
    "{\n"
    "   FragColor = color;\n"
    "}\n\0",
  });

    // gfx_bindings bindings = {
    //   .vertex_buffers[0] = vbuf,
    // };

  gfx_pipeline pipeline = gfx_make_pipeline(&(gfx_pipeline_desc) { 
      .shader = shader,
  });
  (void)pipeline;

  while (!glfwWindowShouldClose(window)) {

    // gfx_begin_pass(glfw_swapchain());
    // gfx_apply_pipeline(pipeline);
    // gfx_apply_bindings(bindings);
    // gfx_draw(0, 3, 1);
    // gfx_end_pass();
    // gfx_commit();

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  gfx_shut();

  glfwDestroyWindow(window);

  glfwTerminate();
  exit(EXIT_SUCCESS);
} // end of "main"
