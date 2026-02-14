#include "assimp/mesh.h"
#include "assimp/vector3.h"
#include <stdlib.h> // exit(), EXIT_FAILURE, EXIT_SUCCESS
#include <stdio.h>  // fprint()
#include <stdint.h> // uint16_t
#include <time.h>   // srand(time), timespec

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

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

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

// typedef struct {
//   vec3_t pos;
//   vec3_t texcoords[AI_MAX_NUMBER_OF_TEXTURECOORDS];
//   vec4_t colors[AI_MAX_NUMBER_OF_COLOR_SETS];
// } vertex_t;

typedef struct {
  vec3_t pos;
  vec3_t normal;
  vec2_t texcoords0;
  vec4_t colors0;
} vertex_t;

typedef struct {
  vertex_t *vertices;
  size_t num_vertices;
  unsigned int *indices;
  size_t num_indices;
} mesh_t;

typedef struct {
  mesh_t *meshes;
  int num_meshes;
  mat44_t transform;
} model_t;

typedef struct {
  size_t index_offset;
  size_t num_indices;
} gfx_model_mesh_range;

typedef struct {
  gfx_bindings bindings;
  int num_vertices;
  int num_indices;
  int num_meshes;
  gfx_model_mesh_range *mesh_ranges;
} gfx_model_view_t;

typedef struct {
  mat44_t view;
  mat44_t proj;
} model_vertex_uniforms;

static mat44_t ai_to_mat44(const struct aiMatrix4x4 *m) {
  mat44_t out;
  out.x.x = m->a1;
  out.x.y = m->b1;
  out.x.z = m->c1;
  out.x.w = m->d1;
  out.y.x = m->a2;
  out.y.y = m->b2;
  out.y.z = m->c2;
  out.y.w = m->d2;
  out.z.x = m->a3;
  out.z.y = m->b3;
  out.z.z = m->c3;
  out.z.w = m->d3;
  out.w.x = m->a4;
  out.w.y = m->b4;
  out.w.z = m->c4;
  out.w.w = m->d4;
  return out;
}

void assimp_process_node(const struct aiNode *node, const struct aiScene *scene,
  mesh_t **meshes, int *curr_num_meshes, mat44_t parent_transform) {
  mat44_t node_transform =
    mat44_mul_mat44(parent_transform, ai_to_mat44(&node->mTransformation));

  int start_idx = *curr_num_meshes;

  *meshes =
    realloc(*meshes, (*curr_num_meshes + node->mNumMeshes) * sizeof(mesh_t));
  if (!*meshes) {
    printf("OUT OF MEMORY!\n");
    return;
  }

  for (unsigned int i = 0; i < node->mNumMeshes; i++) {
    const unsigned int ai_mesh_idx          = node->mMeshes[i];
    const struct aiMesh *ai_mesh            = scene->mMeshes[ai_mesh_idx];
    const unsigned int ai_mesh_num_vertices = ai_mesh->mNumVertices;

    mesh_t *mesh       = &(*meshes)[start_idx + i];
    mesh->num_vertices = ai_mesh_num_vertices;
    mesh->vertices     = malloc(sizeof(vertex_t) * ai_mesh_num_vertices);

    // Positions and Normals
    for (unsigned int v_i = 0; v_i < ai_mesh_num_vertices; v_i++) {
      const struct aiVector3D *ai_vertex = &ai_mesh->mVertices[v_i];
      vertex_t *v                        = &mesh->vertices[v_i];

      // Apply node transform to position
      vec4_t p = mat44_mul_vec4(node_transform,
        (vec4_t){ai_vertex->x, ai_vertex->y, ai_vertex->z, 1.0f});
      v->pos.x = p.x;
      v->pos.y = p.y;
      v->pos.z = p.z;

      // Transform normal with rotation part only (upper-left 3x3)
      if (ai_mesh->mNormals) {
        const struct aiVector3D *n = &ai_mesh->mNormals[v_i];
        // w = 0 for rotation, 1 for direction
        vec4_t tnormal = mat44_mul_vec4(node_transform,
          (vec4_t){n->x, n->y, n->z, 0}); // implement only rotation
        v->normal = vec3_normalize((vec3_t){tnormal.x, tnormal.y, tnormal.z});
      } else {
        v->normal = (vec3_t){1, 0, 0};
      }
    }

    // Indices

    unsigned int idx_count = 0;
    for (unsigned int f = 0; f < ai_mesh->mNumFaces; f++) {
      const struct aiFace *face = &ai_mesh->mFaces[f];
      if (face->mNumIndices != 3)
        continue;
      idx_count += 3;
    }
    mesh->num_indices = idx_count;
    mesh->indices     = malloc(sizeof(unsigned int) * mesh->num_indices);

    unsigned int idx = 0;
    for (unsigned int f = 0; f < ai_mesh->mNumFaces; f++) {
      const struct aiFace *face = &ai_mesh->mFaces[f];
      if (face->mNumIndices != 3)
        continue;
      mesh->indices[idx++] = face->mIndices[0];
      mesh->indices[idx++] = face->mIndices[1];
      mesh->indices[idx++] = face->mIndices[2];
    }

    // texcoords0
    if (ai_mesh->mTextureCoords[0]) {
      for (unsigned int v_i = 0; v_i < ai_mesh_num_vertices; v_i++) {
        vertex_t *v                          = &mesh->vertices[v_i];
        const struct aiVector3D *ai_texcoord = &ai_mesh->mTextureCoords[0][v_i];
        v->texcoords0.x                      = ai_texcoord->x;
        v->texcoords0.y                      = ai_texcoord->y;
      }
    } else {
      for (unsigned int v_i = 0; v_i < ai_mesh_num_vertices; v_i++) {
        vertex_t *v     = &mesh->vertices[v_i];
        v->texcoords0.x = 0;
        v->texcoords0.y = 0;
      }
    }

    // // Texcoords
    // for (unsigned int v_i = 0; v_i < ai_mesh_num_vertices; v_i++) {
    //   vertex_t *v = &mesh->vertices[v_i];
    //   for (unsigned int tc_i = 0; tc_i < AI_MAX_NUMBER_OF_TEXTURECOORDS;
    //     tc_i++) {
    //     if (ai_mesh->mTextureCoords[tc_i]) {
    //       const struct aiVector3D *ai_texcoord =
    //         &ai_mesh->mTextureCoords[tc_i][v_i];
    //       v->texcoords[tc_i].x = ai_texcoord->x;
    //       v->texcoords[tc_i].y = ai_texcoord->y;
    //       v->texcoords[tc_i].z = ai_texcoord->z;
    //     } else {
    //       v->texcoords[tc_i].x = 0;
    //       v->texcoords[tc_i].y = 0;
    //       v->texcoords[tc_i].z = 0;
    //     }
    //   }
    // }

    // colors0
    if (ai_mesh->mColors[0]) {
      for (unsigned int v_i = 0; v_i < ai_mesh_num_vertices; v_i++) {
        vertex_t *v                      = &mesh->vertices[v_i];
        const struct aiColor4D *ai_color = &ai_mesh->mColors[0][v_i];
        v->colors0.x                     = ai_color->r;
        v->colors0.y                     = ai_color->g;
        v->colors0.z                     = ai_color->b;
        v->colors0.w                     = ai_color->a;
      }
    } else {
      for (unsigned int v_i = 0; v_i < ai_mesh_num_vertices; v_i++) {
        vertex_t *v  = &mesh->vertices[v_i];
        v->colors0.x = 1.0f;
        v->colors0.y = 1.0f;
        v->colors0.z = 1.0f;
        v->colors0.w = 1.0f;
      }
    }

    //   // Colors
    //   for (unsigned int v_i = 0; v_i < ai_mesh_num_vertices; v_i++) {
    //     vertex_t *v = &mesh->vertices[v_i];
    //     for (unsigned int cs_i = 0; cs_i < AI_MAX_NUMBER_OF_COLOR_SETS;
    //     cs_i++) {
    //       if (ai_mesh->mColors[cs_i]) {
    //         const struct aiColor4D *ai_color = &ai_mesh->mColors[cs_i][v_i];
    //         v->colors[cs_i].x                = ai_color->r;
    //         v->colors[cs_i].y                = ai_color->g;
    //         v->colors[cs_i].z                = ai_color->b;
    //         v->colors[cs_i].w                = ai_color->a;
    //       } else {
    //         v->colors[cs_i].x = 1.0f;
    //         v->colors[cs_i].y = 1.0f;
    //         v->colors[cs_i].z = 1.0f;
    //         v->colors[cs_i].w = 1.0f;
    //       }
    //     }
    //   }
  }

  *curr_num_meshes += node->mNumMeshes;

  // Process children
  for (unsigned int i = 0; i < node->mNumChildren; i++) {
    assimp_process_node(
      node->mChildren[i], scene, meshes, curr_num_meshes, node_transform);
  }
}

// "By default, all 3D data is provided in a right-handed coordinate system
// such as OpenGL uses." "The output face winding is counterclockwise."
// -https://the-asset-importer-lib-documentation.readthedocs.io/en/latest/usage/use_the_lib.html
bool assimp_import_model(const char *obj_file_path, model_t *model) {
  // Start the import on the given file with some example postprocessing
  // Usually - if speed is not the most important aspect for you - you'll t
  // probably to request more postprocessing than we do in this example.

  const struct aiScene *scene = aiImportFile(obj_file_path,
    aiProcess_CalcTangentSpace | aiProcess_Triangulate |
      aiProcess_GenSmoothNormals | aiProcess_JoinIdenticalVertices |
      // aiProcess_MakeLeftHanded         |
      // aiProcess_FlipWindingOrder       |
      aiProcess_SortByPType);

  if (scene == NULL) {
    printf("ASSIMP MESH IMPORT ERROR: %s", aiGetErrorString());
    return false;
  }

  // A model consists of multiple meshes

  // Now we can access the file's contents
  model->meshes     = NULL;
  model->num_meshes = 0;

  mat44_t identity = mat44_identity();
  assimp_process_node(
    scene->mRootNode, scene, &model->meshes, &model->num_meshes, identity);

  // We're done. Release all resources associated with this import
  aiReleaseImport(scene);

  if (model->meshes == NULL) {
    printf("ASSIMP MESH IMPORT ERROR: model->meshes == NULL\n");
    return false;
  } else if (model->meshes != NULL && model->num_meshes <= 0) {
    for (int i = 0; i < model->num_meshes; i++) {
      if (model->meshes[i].vertices) {
        free(model->meshes[i].vertices);
      }
    }

    free(model->meshes);
    printf("ASSIMP MESH IMPORT ERROR: model->meshes != NULL && "
           "model->num_meshes <= 0\n");
  }

  return true;
}

gfx_model_view_t gfx_make_model_view(model_t m, gfx_buffer_usage usage) {
  gfx_model_view_t view = {0};

  // Compute total sizes
  int total_vertices = 0;
  int total_indices  = 0;
  for (int i = 0; i < m.num_meshes; i++) {
    total_vertices += m.meshes[i].num_vertices;
    total_indices += m.meshes[i].num_indices;
  }

  view.num_vertices = total_vertices;
  view.num_indices  = total_indices;
  view.num_meshes   = m.num_meshes;
  view.mesh_ranges  = malloc(sizeof(gfx_model_mesh_range) * m.num_meshes);

  // Allocate CPU-side buffers
  vertex_t *vertices    = malloc(sizeof(vertex_t) * total_vertices);
  unsigned int *indices = malloc(sizeof(unsigned int) * total_indices);

  // Copy vertex and index data
  size_t vertex_offset = 0;
  size_t index_offset  = 0;

  for (int m_i = 0; m_i < m.num_meshes; m_i++) {
    mesh_t *mesh = &m.meshes[m_i];

    // Copy vertices
    memcpy(&vertices[vertex_offset], mesh->vertices,
      sizeof(vertex_t) * mesh->num_vertices);

    // Copy indices with offset
    for (size_t i = 0; i < mesh->num_indices; i++) {
      indices[index_offset + i] = mesh->indices[i] + vertex_offset;
    }

    // Record draw range for this mesh
    view.mesh_ranges[m_i].index_offset = index_offset;
    view.mesh_ranges[m_i].num_indices  = mesh->num_indices;

    vertex_offset += mesh->num_vertices;
    index_offset += mesh->num_indices;
  }

  // Create GPU buffers
  gfx_buffer vbuf = gfx_make_buf(&(gfx_buffer_desc){
    .data  = vertices,
    .size  = sizeof(vertex_t) * total_vertices,
    .type  = GFX_TYPE_VERTEX,
    .usage = usage,
  });

  gfx_buffer ibuf = gfx_make_buf(&(gfx_buffer_desc){
    .data  = indices,
    .size  = sizeof(unsigned int) * total_indices,
    .type  = GFX_TYPE_INDEX,
    .usage = usage,
  });

  // Fill view
  view.bindings.vertex_buffer = vbuf;
  view.bindings.index_buffer  = ibuf;

  // Free CPU-side copies
  free(vertices);
  free(indices);

  return view;
}

void gfx_draw_model_view(const gfx_model_view_t *model_view) {
  for (int i = 0; i < model_view->num_meshes; i++) {
    uint32_t base_element  = model_view->mesh_ranges[i].index_offset;
    uint32_t num_elements  = model_view->mesh_ranges[i].num_indices;
    uint32_t num_instances = 1;
    gfx_draw(base_element, num_elements, num_instances);
  }
}

double get_time_seconds() {
  struct timespec ts;
  timespec_get(&ts, TIME_UTC);
  return ts.tv_sec + ts.tv_nsec * 1e-9;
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
    glfwCreateWindow(window_w, window_h, "Basic 3D-environment", NULL, NULL);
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

  int width, height, channels;
  unsigned char *pixels =
    stbi_load("assets/grid_texture.png", &width, &height, &channels, 4);
  if (!pixels) {
    printf("Failed to load texture\n");
    exit(EXIT_FAILURE);
  }

  gfx_image grid_image = gfx_make_image(&(gfx_image_desc){
    .data         = pixels,
    .size         = sizeof(pixels),
    .width        = width,
    .height       = height,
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

  // assets/sponza/models/newsponza_main_yup_003.fbx
  // assets/teapot/teapot.obj

  // model_t model;
  // if (!assimp_import_model("assets/cube/cube.fbx", &model)) {
  //   printf("IMPORT FAILED!\n");
  //   exit(EXIT_FAILURE);
  // }

  // model_t model;
  // if (!assimp_import_model("assets/torus/torus.fbx", &model)) {
  //   printf("IMPORT FAILED!\n");
  //   exit(EXIT_FAILURE);
  // }

  model_t teapot;
  if (!assimp_import_model("assets/teapot/teapot.obj", &teapot)) {
    printf("IMPORT FAILED!\n");
    exit(EXIT_FAILURE);
  }

  const gfx_model_view_t teapot_view =
    gfx_make_model_view(teapot, GFX_USAGE_STATIC);

  const int model_vertex_uniform_block_slot = 0;

  gfx_shader shader = gfx_make_shader(&(gfx_shader_desc){
    .vert = "#version 460 core\n"
            "layout (location = 0) in vec3 v_pos;\n"
            "layout (location = 1) in vec3 v_normal;\n"
            "layout (location = 2) in vec2 v_tex0;\n"
            "layout (location = 3) in vec4 v_col0;\n"
            "uniform mat4 view;\n"
            "uniform mat4 proj;\n"
            "out vec3 normal;\n"
            "out vec2 texcoord;\n"
            "out vec4 color;\n"
            "void main()\n"
            "{\n"
            "   gl_Position = proj * view * vec4(v_pos, 1.0);\n"
            "   normal      = mat3(view) * v_normal;\n"
            "   texcoord    = v_tex0;\n"
            "   color       = v_col0;\n"
            "}\0",
    .frag =
      "#version 460 core\n"
      "uniform sampler2D tex;\n"
      "in vec3 normal;\n"
      "in vec2 texcoord;\n"
      "in vec4 color;\n"
      "out vec4 FragColor;\n"
      "void main()\n"
      "{\n"
      "   FragColor = texture(tex, texcoord) * color * vec4(normal.rgb, 1);\n"
      "}\n\0",
    .attributes =
      {
        [0] = {.glsl_name = "v_pos", .format = GFX_VERTEX_FORMAT_VEC3},
        [1] = {.glsl_name = "v_normal", .format = GFX_VERTEX_FORMAT_VEC3},
        [2] = {.glsl_name = "v_tex0", .format = GFX_VERTEX_FORMAT_VEC2},
        [3] = {.glsl_name = "v_col0", .format = GFX_VERTEX_FORMAT_VEC4},
      },
    .uniform_blocks[model_vertex_uniform_block_slot] =
      {
        .stage = GFX_SHADERSTAGE_VERTEX,
        .size  = sizeof(model_vertex_uniforms),
        .glsl_uniforms =
          {
            [0] = {.glsl_name = "view", .format = GFX_UNIFORM_FORMAT_MAT4},
            [1] = {.glsl_name = "proj", .format = GFX_UNIFORM_FORMAT_MAT4},
          },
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

  glEnable(GL_DEPTH_TEST);
  gfx_pipeline pipeline = gfx_make_pipeline(&(gfx_pipeline_desc){
    .shader = shader,
    .attributes =
      {
        [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
        [1] = {.format = GFX_VERTEX_FORMAT_VEC3},
        [2] = {.format = GFX_VERTEX_FORMAT_VEC2},
        [3] = {.format = GFX_VERTEX_FORMAT_VEC4},
      },
    .primitive_format = GFX_PRIMITIVE_TRIANGLES,
    .index_format     = GFX_INDEX_FORMAT_UINT32,
    .depth =
      {
        .pixel_format = GFX_PIXELFORMAT_DEPTH,
        .compare_func = GFX_COMPARE_LEQUAL,
        .is_write     = true,
      },
  });

  gfx_pass pass = {
    .width        = window_w,
    .height       = window_h,
    .color_format = GFX_PIXELFORMAT_RGBA8,
    .depth_format = GFX_PIXELFORMAT_DEPTH,
    .sample_count = sample_count,
    .swapchain    = {.opengl = {.framebuffer = 0}},
  };

  double t0   = get_time_seconds();
  float angle = 0;
  while (!glfwWindowShouldClose(window)) {
    double t1 = get_time_seconds();
    double dt = t1 - t0;
    t0        = t1;

    glfwGetFramebufferSize(window, &pass.width, &pass.height);

    gfx_begin_pass(&pass);
    gfx_use_pipeline(&pipeline);
    gfx_use_bindings(&teapot_view.bindings);

    float radius = 200.0f; // distance from the center
    float height = 100.0f; // fixed Y height
    angle += dt;

    vec3_t cam_pos = {
      .x = cos(angle) * radius, // circular X
      .y = height,              // fixed Y
      .z = sin(angle) * radius  // circular Z
    };

    vec3_t cam_lookat_pos = {.x = 0, .y = 33, .z = 0}; // center
    vec3_t cam_up_rh      = {.x = 0, .y = 1, .z = 0};

    float fov       = vecmath_radians(45.0f);
    float aspect    = (float)window_w / (float)window_h;
    float clip_near = 0.01f;
    float clip_far  = 1000.0f;

    // Using right-handed matrices for OpenGL
    mat44_t cam_view = mat44_look_at_rh(cam_pos, cam_lookat_pos, cam_up_rh);
    mat44_t cam_proj =
      mat44_perspective_fov_rh(fov, aspect, clip_near, clip_far);

    model_vertex_uniforms model_vertex_uniforms = {
      .view = cam_view,
      .proj = cam_proj,
    };

    gfx_use_uniforms(model_vertex_uniform_block_slot, &model_vertex_uniforms,
      sizeof(model_vertex_uniforms));
    gfx_draw_model_view(&teapot_view);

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
