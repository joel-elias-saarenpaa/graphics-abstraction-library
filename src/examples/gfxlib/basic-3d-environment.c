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
#include <assimp/mesh.h>
#include <assimp/vector3.h>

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
  mat44_t view;
  mat44_t proj;
  mat44_t model;
} model_vertex_uniforms;

typedef struct {
  size_t index_offset;
  size_t num_indices;
} mesh_range_t;

typedef struct {
  vertex_t *vertices;
  unsigned int num_vertices;

  unsigned int *indices;
  unsigned int num_indices;

  mesh_range_t *mesh_ranges;
  unsigned int num_mesh_ranges;
} model_t;

typedef struct {
  model_t **models;
} example_scene_t;

typedef struct {
  gfx_buffer vbuf;
  gfx_buffer ibuf;
  unsigned int model_idx;
  mat44_t transform;
} model_view_t;

typedef struct {
  size_t vertices;
  size_t indices;
  size_t mesh_ranges;
} model_alloc_size_t;

static model_alloc_size_t get_buffer_sizes_for_model(
  const struct aiNode *node, const struct aiScene *scene) {
  model_alloc_size_t alloc_size = {0};

  for (unsigned int i = 0; i < node->mNumMeshes; i++) {
    const unsigned int ai_mesh_idx = node->mMeshes[i];
    const struct aiMesh *ai_mesh   = scene->mMeshes[ai_mesh_idx];
    alloc_size.vertices += sizeof(vertex_t) * ai_mesh->mNumVertices;

    for (unsigned int j = 0; j < ai_mesh->mNumFaces; j++) {
      alloc_size.indices +=
        sizeof(unsigned int) * ai_mesh->mFaces[j].mNumIndices;
    }
  }

  alloc_size.mesh_ranges += sizeof(mesh_range_t) * node->mNumMeshes;

  for (unsigned int i = 0; i < node->mNumChildren; i++) {
    const model_alloc_size_t child_alloc_size =
      get_buffer_sizes_for_model(node->mChildren[i], scene);
    alloc_size.vertices += child_alloc_size.vertices;
    alloc_size.indices += child_alloc_size.indices;
    alloc_size.mesh_ranges += child_alloc_size.mesh_ranges;
  }

  return alloc_size;
}

static model_t *alloc_model(const struct aiScene *scene) {
  model_alloc_size_t total_alloc_size =
    get_buffer_sizes_for_model(scene->mRootNode, scene);

  model_t *m = (model_t *)malloc(sizeof(model_t));

  m->vertices        = malloc(total_alloc_size.vertices);
  m->num_vertices    = 0;
  m->indices         = malloc(total_alloc_size.indices);
  m->num_indices     = 0;
  m->mesh_ranges     = malloc(total_alloc_size.mesh_ranges);
  m->num_mesh_ranges = 0;

  return m;
}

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
  model_t *model, mat44_t parent_transform) {

  mat44_t node_transform =
    mat44_mul_mat44(parent_transform, ai_to_mat44(&node->mTransformation));

  for (unsigned int i = 0; i < node->mNumMeshes; i++) {
    const unsigned int ai_mesh_idx  = node->mMeshes[i];
    const struct aiMesh *ai_mesh    = scene->mMeshes[ai_mesh_idx];
    unsigned int mesh_vertex_offset = model->num_vertices;

    // Vertices
    for (unsigned int v_i = 0; v_i < ai_mesh->mNumVertices; v_i++) {
      const struct aiVector3D *ai_vertex = &ai_mesh->mVertices[v_i];

      vertex_t *v = &model->vertices[model->num_vertices++];
      vec4_t tpos = mat44_mul_vec4(node_transform,
        (vec4_t){ai_vertex->x, ai_vertex->y, ai_vertex->z, 1.0f});

      v->pos = (vec3_t){.x = tpos.x, .y = tpos.y, .z = tpos.z};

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

      // texcoords0
      if (ai_mesh->mTextureCoords[0]) {
        const struct aiVector3D *ai_texcoord0 =
          &ai_mesh->mTextureCoords[0][v_i];
        v->texcoords0 = (vec2_t){.x = ai_texcoord0->x, .y = ai_texcoord0->y};
      } else {
        v->texcoords0 = (vec2_t){.x = 0, .y = 0};
      }

      // colors0
      if (ai_mesh->mColors[0]) {
        const struct aiColor4D *ai_col0 = &ai_mesh->mColors[0][v_i];

        v->colors0 = (vec4_t){
          .x = ai_col0->r, .y = ai_col0->g, .z = ai_col0->b, .w = ai_col0->a};
      } else {
        v->colors0 = (vec4_t){.x = 1, .y = 1, .z = 1, .w = 1};
      }
    }

    // Indices and Mesh Ranges
    unsigned int mesh_idx_offset = model->num_indices;
    for (unsigned int f = 0; f < ai_mesh->mNumFaces; f++) {
      const struct aiFace *face = &ai_mesh->mFaces[f];
      for (unsigned int j = 0; j < face->mNumIndices; j++) {
        model->indices[model->num_indices++] =
          face->mIndices[j] + mesh_vertex_offset;
      }
    }
    mesh_range_t *mesh_range = &model->mesh_ranges[model->num_mesh_ranges++];
    mesh_range->index_offset = mesh_idx_offset;
    mesh_range->num_indices  = model->num_indices - mesh_idx_offset;
  }

  // Process children
  for (unsigned int i = 0; i < node->mNumChildren; i++) {
    assimp_process_node(node->mChildren[i], scene, model, node_transform);
  }
}

// "By default, all 3D data is provided in a right-handed coordinate system
// such as OpenGL uses." "The output face winding is counterclockwise."
// -https://the-asset-importer-lib-documentation.readthedocs.io/en/latest/usage/use_the_lib.html
model_t *assimp_import_model(const char *model_file_path) {
  // Start the import on the given file with some example postprocessing
  // Usually - if speed is not the most important aspect for you - you'll t
  // probably to request more postprocessing than we do in this example.

  // This might take a long time in debug builds...
  const struct aiScene *scene = aiImportFile(
    model_file_path, aiProcess_CalcTangentSpace | aiProcess_Triangulate |
                       aiProcess_JoinIdenticalVertices |
                       // aiProcess_MakeLeftHanded |
                       // aiProcess_FlipWindingOrder       |
                       aiProcess_SortByPType);

  if (scene == NULL) {
    printf("ASSIMP MESH IMPORT ERROR: %s", aiGetErrorString());
    return false;
  }

  // Now we can access the file's contents
  model_t *m = alloc_model(scene);
  assimp_process_node(scene->mRootNode, scene, m, mat44_identity());

  // We're done. Release all resources associated with this import
  aiReleaseImport(scene);

  return m;
}

void draw_model(const model_t *m) {
  for (int i = 0; i < m->num_mesh_ranges; i++) {
    uint32_t base_element  = m->mesh_ranges[i].index_offset;
    uint32_t num_elements  = m->mesh_ranges[i].num_indices;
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

  const int window_w = 1600;
  const int window_h = 900;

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
  glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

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

  example_scene_t example_scene      = {0};
  const int num_example_scene_models = 4;
  example_scene.models = malloc(sizeof(model_t *) * num_example_scene_models);
  example_scene.models[0] = assimp_import_model("assets/sponza/sponza.gltf");
  example_scene.models[1] =
    assimp_import_model("assets/stanford_dragon/stanford_dragon.fbx");
  example_scene.models[2] = assimp_import_model("assets/teapot/teapot.fbx");
  example_scene.models[3] = assimp_import_model("assets/suzanne/suzanne.fbx");

  model_view_t example_scene_views[num_example_scene_models];

  for (int i = 0; i < num_example_scene_models; i++) {
    const model_t *m = example_scene.models[i];
    model_view_t *v  = &example_scene_views[i];
    v->model_idx     = i;

    v->vbuf = gfx_make_buf(&(gfx_buffer_desc){
      .data  = m->vertices,
      .size  = sizeof(vertex_t) * m->num_vertices,
      .type  = GFX_TYPE_VERTEX,
      .usage = GFX_USAGE_STATIC,
    });

    v->ibuf = gfx_make_buf(&(gfx_buffer_desc){
      .data  = m->indices,
      .size  = sizeof(unsigned int) * m->num_indices,
      .type  = GFX_TYPE_INDEX,
      .usage = GFX_USAGE_STATIC,
    });

    v->transform = mat44_identity();

    if (!m || m->num_vertices <= 0 || m->num_indices <= 0 ||
        m->num_mesh_ranges <= 0) {
      printf("IMPORT FAILED!\n");
      exit(EXIT_FAILURE);
    }
  }

  example_scene_views[2].transform.w.x += 2.0f; // teapot
  example_scene_views[3].transform.w.x -= 2.0f; // suzanne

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

  const int model_vertex_uniform_block_slot = 0;

  gfx_shader shader = gfx_make_shader(&(gfx_shader_desc){
    .vert = "#version 460 core\n"
            "layout (location = 0) in vec3 v_pos;\n"
            "layout (location = 1) in vec3 v_normal;\n"
            "layout (location = 2) in vec2 v_tex0;\n"
            "layout (location = 3) in vec4 v_col0;\n"
            "uniform mat4 view;\n"
            "uniform mat4 proj;\n"
            "uniform mat4 model;\n"
            "out vec3 normal;\n"
            "out vec2 texcoord;\n"
            "out vec4 color;\n"
            "void main()\n"
            "{\n"
            "   gl_Position = proj * view * model * vec4(v_pos, 1.0);\n"
            // "   normal      = mat3(view) * v_normal;\n"
            "   normal      = v_normal;\n"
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
            [2] = {.glsl_name = "model", .format = GFX_UNIFORM_FORMAT_MAT4},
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

  double t0               = get_time_seconds();
  float angle             = 0;
  int tabPressedLastFrame = GLFW_RELEASE;
  int camera_mode         = 0;
  while (!glfwWindowShouldClose(window)) {
    double t1 = get_time_seconds();
    double dt = t1 - t0;
    t0        = t1;

    glfwGetFramebufferSize(window, &pass.width, &pass.height);

    gfx_begin_pass(&pass);
    gfx_use_pipeline(&pipeline);

    int tabState = glfwGetKey(window, GLFW_KEY_TAB);
    if (tabState == GLFW_PRESS && tabPressedLastFrame == GLFW_RELEASE) {
      camera_mode++;
      if (camera_mode >= 2)
        camera_mode = 0;
    }
    tabPressedLastFrame = tabState;

    mat44_t cam_view = {0};

    float fov       = vecmath_radians(60.0f);
    float aspect    = (float)window_w / (float)window_h;
    float clip_near = 0.01f;
    float clip_far  = 1000.0f;
    mat44_t cam_proj =
      mat44_perspective_fov_rh(fov, aspect, clip_near, clip_far);

    switch (camera_mode) {
    case 0: {
      float radius = 3.0f; // distance from the center
      float height = 1.5f; // fixed Y height
      angle += dt;

      vec3_t cam_pos = {
        .x = cos(angle) * radius, // circular X
        .y = height,              // fixed Y
        .z = sin(angle) * radius  // circular Z
      };

      vec3_t cam_lookat_pos = {.x = 0, .y = 0.5f, .z = 0}; // center
      vec3_t cam_up_rh      = {.x = 0, .y = 1, .z = 0};

      // Using right-handed matrices for OpenGL
      cam_view = mat44_look_at_rh(cam_pos, cam_lookat_pos, cam_up_rh);
      cam_proj = mat44_perspective_fov_rh(fov, aspect, clip_near, clip_far);

      break;
    }
    case 1: {
      static vec3_t cam_pos      = {1.0f, 1.0f, 1.0f}; // initial position
      static float yaw           = -90.0f; // rotation around Y axis (degrees)
      static float pitch         = 0.0f;   // rotation around X axis (degrees)
      static double last_mouse_x = 0.0, last_mouse_y = 0.0;
      static int first_mouse = 1;

      // Mouse sensitivity
      const float sensitivity = 0.1f;

      // Get current mouse position
      double mouse_x, mouse_y;
      glfwGetCursorPos(window, &mouse_x, &mouse_y);

      if (first_mouse) {
        last_mouse_x = mouse_x;
        last_mouse_y = mouse_y;
        first_mouse  = 0;
      }

      float xoffset = (float)(mouse_x - last_mouse_x);
      float yoffset = (float)(last_mouse_y - mouse_y); // reversed Y

      last_mouse_x = mouse_x;
      last_mouse_y = mouse_y;

      xoffset *= sensitivity;
      yoffset *= sensitivity;

      yaw += xoffset;
      pitch += yoffset;

      // Clamp pitch
      if (pitch > 89.0f)
        pitch = 89.0f;
      if (pitch < -89.0f)
        pitch = -89.0f;

      // Calculate forward vector
      vec3_t forward;
      forward.x = cosf(vecmath_radians(yaw)) * cosf(vecmath_radians(pitch));
      forward.y = sinf(vecmath_radians(pitch));
      forward.z = sinf(vecmath_radians(yaw)) * cosf(vecmath_radians(pitch));
      forward   = vec3_normalize(forward);

      // Calculate right and up vectors
      vec3_t world_up = {0.0f, 1.0f, 0.0f};
      vec3_t right    = vec3_normalize(vec3_cross(forward, world_up));
      vec3_t up       = vec3_normalize(vec3_cross(right, forward));

      // Movement speed
      float speed = 7.0f * dt;

      if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) {
        speed *= 3.0f;
      }

      if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cam_pos = vec3_add(cam_pos, vec3_fmul(speed, forward));
      if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cam_pos = vec3_sub(cam_pos, vec3_fmul(speed, forward));
      if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cam_pos = vec3_sub(cam_pos, vec3_fmul(speed, right));
      if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cam_pos = vec3_add(cam_pos, vec3_fmul(speed, right));

      // Build view matrix
      cam_view = mat44_look_at_rh(cam_pos, vec3_add(cam_pos, forward), up);

      // Perspective

      break;
    }
    }

    for (int i = 0; i < num_example_scene_models; i++) {
      model_t *m      = example_scene.models[i];
      model_view_t *v = &example_scene_views[i];

      model_vertex_uniforms model_vertex_uniforms = {
        .view  = cam_view,
        .proj  = cam_proj,
        .model = v->transform,
      };

      gfx_use_uniforms(model_vertex_uniform_block_slot, &model_vertex_uniforms,
        sizeof(model_vertex_uniforms));

      gfx_use_bindings(&(gfx_bindings){
        .vertex_buffer = v->vbuf,
        .index_buffer  = v->ibuf,
      });

      draw_model(m);
    }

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
