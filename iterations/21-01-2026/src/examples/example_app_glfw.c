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

//  r_msaa_level msaa_4 = r_create_msaa_level(&(r_msaa_level_desc_t){
//      .samples = 4,
//  });
//
//  float vertices[] = {0, 0, 0, 0, 0};
//
//  r_mesh mesh = r_create_mesh(&(r_mesh_desc_t){
//      .vertex   = R_VERTEX_POS3_UV2,
//      .vertices = vertices,
//  });
//
//  r_shader shader = r_create_shader(R"(
//    shader "shader_name" {
//
//      state {
//        cull      = back,
//        ztest     = lequal,
//        zwrite    = on,
//        blend_src = src_alpha,
//        blend_dst = one_minus_src_alpha,
//      }
//
//      // Vertex layout using predefined vertex attributes
//      attributes {
//        vec3 vpos = VERTEX_POS,
//      }
//
//      // SSBO at slot 0
//      buffer particles {
//        vec4 positions[1024];
//      }
//
//      // SSBO at slot 1
//      buffer some_other_buf {
//        vec4 data[1024];
//      }
//                                       
//      // User can set these, e.g; r_shader_set_f(shader, "time", 1.0f);
//      properties {
//        float time;  
//      }
//
//      // Vert outputs / frag inputs
//      shared {
//        float some_value;
//      }
//
//      xyzw vert() {
//        some_value = 1.0;
//
//        int i = r_get_instance();
//        vec4 ipos = positions[i];
//
//        return r_get_projection() * r_get_view() * vec4(vpos, 1.0) * ipos; 
//      }
//
//      rgba frag() {
//        return vec4(some_value, 0.0, 0.0, 0.0);
//      }
//
//    } // end of shader
//)");
//
//  r_material mat = r_create_material(&(r_material_desc){
//      .shader = shader,
//  });
//
//  r_transform transform = {
//      .pos = {0, 0, 0},
//      .rot = {0, 0, 0},
//      .scl = {1, 1, 1},
//  };
//
//  // TODO: Sokol style image/texture creation for passes
//  // TODO: Passes?
//  r_pass pass = r_create_pass(&(r_pass_desc){
//
//  });
//
//  r_camera_2d_desc camera_2d = {
//      .pos        = {0, 0, 0},
//      .rot        = {0, 0, 0},
//      .ortho_size = 7.0f,
//  });
//
//  r_apply_msaa(msaa_4);

  while (!glfwWindowShouldClose(window)) {

    //if (is_key_held(...)) {
    //  camera_2d.pos.x += 10.0f * dt;
    //}

    //r_begin_pass(pass);
    //r_use_camera(camera_2d);

    //// TODO: creating and manipulating SSBOs, e.g. for particle positions
    //r_render(mesh, mat, transform, 1024);

    //r_end_pass(pass);

    //r_present();

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  glfwDestroyWindow(window);

  glfwTerminate();
  exit(EXIT_SUCCESS);
} // end of "main"
