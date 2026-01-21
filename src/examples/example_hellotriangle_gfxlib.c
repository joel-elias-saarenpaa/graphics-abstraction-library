#include <stdlib.h> // exit(), EXIT_FAILURE, EXIT_SUCCESS
#include <stdio.h>  // fprint()
#include <stdint.h> // uint16_t

#if defined(GLAD_OPENGL_33_CORE)
  #define GLAD_GL_IMPLEMENTATION
  #include <glad/glad.h>
#else
  #error "Glad is not linked."
#endif

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <vecmath.h>

#define ENGINE_RENDERER_IMPL
#include "renderer.h"

static void error_callback(int error, const char *description) {
  (void)error;
  fprintf(stderr, "Error: %s\n", description);
}

static void key_callback(GLFWwindow *window, int key, int scancode, int action,
                         int mods) {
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

  GLFWwindow *window =
      glfwCreateWindow(640, 480, "Rendering Example GLFW", NULL, NULL);
  if (!window) {
    glfwTerminate();
    exit(EXIT_FAILURE);
  }

  glfwSetKeyCallback(window, key_callback);

  glfwMakeContextCurrent(window);

#if defined(GLAD_GL_IMPLEMENTATION)
  int version = gladLoadGL();
  if (version == 0) {
    printf("Failed to initialize OpenGL context\n");
    return -1;
  }

  // Successfully loaded OpenGL
#else
  exit(EXIT_FAILURE);
#endif

  glfwSwapInterval(1);

  gfx_setup(environment, logger);

  float vertices[] = {
	  // positions            // colors
	  0.0f,  0.5f,  0.5f,     1.0f, 0.0f, 0.0f, 1.0f,
	  0.5f,  -0.5f, 0.5f,     0.0f, 1.0f, 0.0f, 1.0f,
	  -0.5f, -0.5f, 0.5f,     0.0f, 0.0f, 1.0f, 1.0f,
  };
  gfx_buffer vbuf = gfx_make_buffer(vertices);

  gfx_shader shader = gfx_make_shader(.vert .frag);

  gfx_pipeline pipeline = gfx_make_pipeline(shader, layout);

  gfx_bindings bindings = {
      .vertex_buffers[0] = vbuf,
  };

  while (!glfwWindowShouldClose(window)) {

    gfx_begin_pass(glfw_swapchain());
    gfx_apply_pipeline(pipeline);
    gfx_apply_bindings(bindings);
    gfx_draw(0, 3, 1);
    gfx_end_pass();
    gfx_commit();

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  glfwDestroyWindow(window);

  glfwTerminate();
  exit(EXIT_SUCCESS);
} // end of "main"
