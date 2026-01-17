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

#include <vecmath/vecmath.h>

#define GFX_IMPL
#include "gfx_lib/gfx.h"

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

static mat44_t compute_mvp() {
  return (mat44_t){};
}

int main(void) {
  glfwSetErrorCallback(error_callback);

  if (!glfwInit())
    exit(EXIT_FAILURE);

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow *window =
      glfwCreateWindow(640, 480, "GLFW Graphics Library Example", NULL, NULL);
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

  vattrib attrib_vpos = gfx_create_vattrib(&(vattrib_desc_t){
      .name   = "VERTEX_POS",
      .format = GFX_VFORMAT_VEC3,
  });

  vattrib attrib_vuv = gfx_create_vattrib(&(vattrib_desc_t){
      .name   = "VERTEX_UV",
      .format = GFX_VFORMAT_VEC2,
  });

  vlayout vlayout = gfx_create_vlayout(&(vlayout_desc_t){
      .attributes[0] = attrib_vpos,
      .attributes[1] = attrib_vuv,
  });

  // At this point, user is responsible for knowing the vertex layout
  float vertices[] = {0, 0, 0, 0, 0};
  buffer vbuf      = gfx_create_buffer(&(buffer_desc_t){
           .data  = vertices,
           .size  = sizeof(vertices),
           .usage = GFX_USAGE_DYNAMIC,
  });

  uint16_t indices[] = {0, 2, 1};
  buffer ibuf        = gfx_create_buffer(&(buffer_desc_t){
             .data = indices,
             .size = sizeof(indices),
  });

  // Shaders will contain data about cull, depth, blend etc.
  shader shader = gfx_create_shader(&(shader_desc_t){
      .source = "source can be loaded from file or written here",
  });

  bindings_t bindings = {
      .vertex_buffers[0] = vbuf,
      .index_buffer      = ibuf,
  };

  pipeline pipeline = gfx_create_pipeline(&(pipeline_desct_t){
      .shader       = shader,
      .vlayout      = vlayout,
      .index_type   = GFX_INDEXTYPE_UINT16,
      .face_winding = GFX_FACEWIND_CCW,
      .sample_count = 4,
  });

  while (!glfwWindowShouldClose(window)) {
    gfx_begin_pass();

    gfx_apply_uniform_mat44(&shader, "mvp", compute_mvp());

    gfx_apply_pipeline(&pipeline);
    gfx_apply_bindings(&bindings);

    gfx_draw(0, 3, 1);
    gfx_end_pass();

    gfx_execute();

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  glfwDestroyWindow(window);

  glfwTerminate();
  exit(EXIT_SUCCESS);
} // end of "main"
