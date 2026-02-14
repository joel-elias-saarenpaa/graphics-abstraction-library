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

#include <assimp/cimport.h>     // Plain-C interface
#include <assimp/scene.h>       // Output data structure
#include <assimp/postprocess.h> // Post processing flags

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

// "By default, all 3D data is provided in a right-handed coordinate system such
// as OpenGL uses."
// "The output face winding is counterclockwise."
// -https://the-asset-importer-lib-documentation.readthedocs.io/en/latest/usage/use_the_lib.html
bool assimp_import_obj(const char *obj_file_path) {
  // Start the import on the given file with some example postprocessing
  // Usually - if speed is not the most important aspect for you - you'll t
  // probably to request more postprocessing than we do in this example.

  // clang-format off
  const struct aiScene* assimp_scene = aiImportFile(obj_file_path,
    aiProcess_CalcTangentSpace       |
    aiProcess_Triangulate            |
    aiProcess_JoinIdenticalVertices  |
    // aiProcess_MakeLeftHanded         |
    // aiProcess_FlipWindingOrder       | 
    aiProcess_SortByPType);
  // clang-format on 

  // If the import failed, report it
  if(assimp_scene == NULL) {
    // DoTheErrorLogging(aiGetErrorString());
    return false;
  }


  // Now we can access the file's contents
  // DoTheSceneProcessing(scene);

  // We're done. Release all resources associated with this import
  aiReleaseImport(assimp_scene);
  return true;
}

int main(void) {
  glfwSetErrorCallback(error_callback);

  if (!glfwInit())
    exit(EXIT_FAILURE);

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow *window =
    glfwCreateWindow(640, 480, "Basic 3D-Environment", NULL, NULL);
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

  const int sample_count = 4;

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
    .usage = GFX_USAGE_STATIC,
  });

  gfx_shader shader = gfx_make_shader(&(gfx_shader_desc){
    .vert = "#version 460 core\n"
            "layout (location = 0) in vec3 v_pos;\n"
            "layout (location = 1) in vec4 v_col0;\n"
            "out vec4 color;\n"
            "void main()\n"
            "{\n"
            "   gl_Position = vec4(v_pos.x, v_pos.y, v_pos.z, 1.0);\n"
            "   color = v_col0;\n"
            "}\0",
    .frag = "#version 460 core\n"
            "in vec4 color;\n"
            "out vec4 FragColor;\n"
            "void main()\n"
            "{\n"
            "   FragColor = color;\n"
            "}\n\0",
    .attributes =
      {
        [0] =
          {
            .glsl_name = "v_pos",
            .format    = GFX_VERTEX_FORMAT_VEC3,
          },
        [1] =
          {
            .glsl_name = "v_col0",
            .format    = GFX_VERTEX_FORMAT_VEC4,
          },
      },
  });

  gfx_bindings bindings = {
    .vertex_buffer = vbuf,
  };

  gfx_pipeline pipeline = gfx_make_pipeline(&(gfx_pipeline_desc){
    .shader = shader,
    .attributes =
      {
        [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
        [1] = {.format = GFX_VERTEX_FORMAT_VEC4},
      },
    .primitive = GFX_PRIMITIVE_TRIANGLES,
  });

  gfx_pass pass = {
    .width        = 0,
    .height       = 0,
    .color_format = GFX_PIXELFORMAT_RGBA8,
    .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
    .sample_count = sample_count,
    .swapchain    = {.opengl = {.framebuffer = 0}},
  };

  while (!glfwWindowShouldClose(window)) {
    glfwGetFramebufferSize(window, &pass.width, &pass.height);

    gfx_begin_pass(&pass);
    gfx_use_pipeline(&pipeline);
    gfx_use_bindings(&bindings);
    gfx_draw(0, 3, 1);
    gfx_end_pass(&pass);

    gfx_flush();

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  gfx_shut();

  glfwDestroyWindow(window);

  glfwTerminate();
  exit(EXIT_SUCCESS);
} // end of "main"
