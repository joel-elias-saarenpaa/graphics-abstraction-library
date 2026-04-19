#include <assert.h>
#include <limits.h>
#include <stdlib.h> // exit(), EXIT_FAILURE, EXIT_SUCCESS
#include <stdio.h>  // fprint()
#include <stdint.h> // uint16_t
#include <time.h>
#include <float.h> // FLT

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

//  ██████ ██████  ██    ██     ████████ ██    ██ ██████  ███████ ███████ 
// ██      ██   ██ ██    ██        ██     ██  ██  ██   ██ ██      ██      
// ██      ██████  ██    ██        ██      ████   ██████  █████   ███████ 
// ██      ██      ██    ██        ██       ██    ██      ██           ██ 
//  ██████ ██       ██████         ██       ██    ██      ███████ ███████ 

typedef struct {
  float pos[3];
  vec3_t normal;
} vertex_t;

typedef struct {
  vertex_t vertices[3];
} triangle_t;

typedef struct {
  size_t index_offset;
  size_t num_indices;
} mesh_range_t;

typedef struct {
  size_t index_offset;
  size_t num_indices;
} mesh_t;

typedef struct {
  vertex_t *vertices;
  unsigned int num_vertices;
  unsigned int *indices;
  unsigned int num_indices;
  mesh_t *meshes;
  unsigned int num_meshes;
} model_t;

typedef struct {
  size_t index_offset;
  size_t num_indices;
} gfx_mesh_t;

typedef struct {
  mat44_t transform;
  gfx_buffer vbuf;
  gfx_buffer ibuf;
  gfx_mesh_t *gfx_meshes;
  unsigned int num_gfx_meshes;
} gfx_model_t;

typedef struct {
  float min_x, min_y, min_z;
  float max_x, max_y, max_z;
} aabb_t;

typedef struct {
  aabb_t aabb;
  int left;
  int right;
  int vertex_idx;
  int num_vertices;
  int depth;
  bool leaf;
} bvh_node_t;

typedef struct {
  bvh_node_t *nodes;
  int num_nodes;
} bvh_result_t;

typedef struct {
  vertex_t vertices[36];
} aabb_mesh_t;

typedef struct {
  vec3_t origin;
  vec3_t dir;
} ray_t;

typedef struct {
  int hit_node_idx;
  int hit_vertex_idx;
} hit_info_t;

typedef struct {
  vec3_t pos;
  vec3_t forward;
  vec3_t right;
  vec3_t up;
  float fov;
  float aspect;
  float near;
  mat44_t view;
  mat44_t proj;
  bool changed;
} cam_state_t;

typedef struct {
  mat44_t view;
  mat44_t proj;
} cam_uniforms_t;

typedef struct {
  int step_width;
} denoise_uniforms_t;

typedef struct {
  size_t vertices;
  size_t indices;
  size_t meshes;
} model_alloc_size_t;

//  ██████  ██████  ██    ██     ████████ ██    ██ ██████  ███████ ███████ 
// ██       ██   ██ ██    ██        ██     ██  ██  ██   ██ ██      ██      
// ██   ███ ██████  ██    ██        ██      ████   ██████  █████   ███████ 
// ██    ██ ██      ██    ██        ██       ██    ██      ██           ██ 
//  ██████  ██       ██████         ██       ██    ██      ███████ ███████ 

typedef struct {
  vec4_t pos;
  vec4_t normal;
} gpu_vertex_t;

typedef struct {
  gpu_vertex_t vertices[3];
} gpu_triangle_t;

// typedef struct {
//   vec4_t min;
//   vec4_t max;
// } gpu_aabb_t;

typedef struct {
  // min xyz, child nodes (left = bits 0-15, right = bits = 16-31)
  vec4_t packed_0;
  // max xyz, leaf data (tri_idx =  bits 0-27, num_tris = 32-31)
  vec4_t packed_1;
  // gpu_aabb_t aabb;
  // int left;
  // int right;
  // int triange_idx;
  // int num_triangles;
} gpu_bvh_node_t;

typedef struct {
  vec4_t position;
  vec4_t forward;
  vec4_t right;
  vec4_t up;
  float fov;
  float aspect;
  float near;
  float _pad;
} gpu_camera_t;

typedef struct {
  uint32_t frame_index;
  uint32_t samples_per_frame;
  uint32_t max_bounces;
  uint32_t render_mode;
  uint32_t _pad;
} gpu_frame_t;

vec4_t vec3to4(vec3_t vec3) {
  return (vec4_t){
    .x = vec3.x,
    .y = vec3.y,
    .z = vec3.z,
    .w = 0,
  };
}

// ████████ ██ ███    ███ ███████ 
//    ██    ██ ████  ████ ██      
//    ██    ██ ██ ████ ██ █████ 
//    ██    ██ ██  ██  ██ ██    
//    ██    ██ ██      ██ ███████ 

double get_time_seconds() {
  struct timespec ts;
  timespec_get(&ts, TIME_UTC);
  return ts.tv_sec + ts.tv_nsec * 1e-9;
}

//  █████  ███████ ███████ ██ ███    ███ ██████ 
// ██   ██ ██      ██      ██ ████  ████ ██   ██ 
// ███████ ███████ ███████ ██ ██ ████ ██ ██████  
// ██   ██      ██      ██ ██ ██  ██  ██ ██     
// ██   ██ ███████ ███████ ██ ██      ██ ██ 

static model_alloc_size_t get_buffer_sizes_for_model(
  const struct aiNode *node, const struct aiScene *scene) {

  model_alloc_size_t alloc_size = {0};

  alloc_size.meshes += sizeof(mesh_t) * node->mNumMeshes;

  for (unsigned int i = 0; i < node->mNumMeshes; i++) {
    const unsigned int ai_mesh_idx = node->mMeshes[i];
    const struct aiMesh *ai_mesh   = scene->mMeshes[ai_mesh_idx];
    alloc_size.vertices += sizeof(vertex_t) * ai_mesh->mNumVertices;

    for (unsigned int j = 0; j < ai_mesh->mNumFaces; j++) {
      alloc_size.indices +=
        sizeof(unsigned int) * ai_mesh->mFaces[j].mNumIndices;
    }
  }

  for (unsigned int i = 0; i < node->mNumChildren; i++) {
    const model_alloc_size_t child_alloc_size =
      get_buffer_sizes_for_model(node->mChildren[i], scene);
    alloc_size.vertices += child_alloc_size.vertices;
    alloc_size.indices += child_alloc_size.indices;
    alloc_size.meshes += child_alloc_size.meshes;
  }

  return alloc_size;
}

static model_t *alloc_model(const struct aiScene *scene) {
  model_alloc_size_t total_alloc_size =
    get_buffer_sizes_for_model(scene->mRootNode, scene);

  model_t *m = (model_t *)malloc(sizeof(model_t));

  m->vertices     = malloc(total_alloc_size.vertices);
  m->num_vertices = 0;
  m->indices      = malloc(total_alloc_size.indices);
  m->num_indices  = 0;
  m->meshes       = malloc(total_alloc_size.meshes);
  m->num_meshes   = 0;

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

      // v->pos = (vec3_t){.x = tpos.x, .y = tpos.y, .z = tpos.z};
      v->pos[0] = tpos.x;
      v->pos[1] = tpos.y;
      v->pos[2] = tpos.z;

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

    // Indices and Mesh Ranges
    unsigned int mesh_idx_offset = model->num_indices;
    for (unsigned int f = 0; f < ai_mesh->mNumFaces; f++) {
      const struct aiFace *face = &ai_mesh->mFaces[f];
      for (unsigned int j = 0; j < face->mNumIndices; j++) {
        model->indices[model->num_indices++] =
          face->mIndices[j] + mesh_vertex_offset;
      }
    }
    mesh_t *mesh       = &model->meshes[model->num_meshes++];
    mesh->index_offset = mesh_idx_offset;
    mesh->num_indices  = model->num_indices - mesh_idx_offset;
  }

  // Process children
  for (unsigned int i = 0; i < node->mNumChildren; i++) {
    assimp_process_node(node->mChildren[i], scene, model, node_transform);
  }
}

model_t *assimp_import_model(const char *model_file_path) {
  // Start the import on the given file with some example postprocessing
  // Usually - if speed is not the most important aspect for you - you'll t
  // probably to request more postprocessing than we do in this example.
  // -https://the-asset-importer-lib-documentation.readthedocs.io/en/latest/usage/use_the_lib.html
  unsigned int ai_import_flags = 0;
  ai_import_flags |= aiProcess_CalcTangentSpace;
  ai_import_flags |= aiProcess_GenSmoothNormals;
  ai_import_flags |= aiProcess_Triangulate;
  ai_import_flags |= aiProcess_JoinIdenticalVertices;
  ai_import_flags |= aiProcess_FlipUVs; // for OpenGL
  ai_import_flags |= aiProcess_SortByPType;

  // The following could be needed based on backend's coordinate system:
  // aiProcess_MakeLeftHanded
  // aiProcess_FlipWindingOrder
  // "By default, all 3D data is provided in a right-handed coordinate system
  // such as OpenGL uses." "The output face winding is counterclockwise."
  // -https://the-asset-importer-lib-documentation.readthedocs.io/en/latest/usage/use_the_lib.html

  // "aiImportFile" takes longer in debug builds and is potentially really slow
  const struct aiScene *scene = aiImportFile(model_file_path, ai_import_flags);

  if (scene == NULL) {
    printf("ASSIMP MESH IMPORT ERROR: %s", aiGetErrorString());
    return NULL;
  }

  // Now we can access the file's contents
  model_t *m = alloc_model(scene);
  assimp_process_node(scene->mRootNode, scene, m, mat44_identity());

  // We're done. Release all resources associated with this import
  aiReleaseImport(scene);

  return m;
}

void free_model(model_t *m) {
  free(m->vertices);
  free(m->indices);
  free(m->meshes);
  free(m);
}

gfx_model_t make_gfx_model(model_t *model) {
  gfx_model_t gfx_model;

  gfx_model.transform = mat44_identity();

  gfx_model.vbuf = gfx_make_buf(&(gfx_buffer_desc){
    .data  = model->vertices,
    .size  = sizeof(vertex_t) * model->num_vertices,
    .type  = GFX_TYPE_VERTEX,
    .usage = GFX_USAGE_STATIC,
  });

  gfx_model.ibuf = gfx_make_buf(&(gfx_buffer_desc){
    .data  = model->indices,
    .size  = sizeof(unsigned int) * model->num_indices,
    .type  = GFX_TYPE_INDEX,
    .usage = GFX_USAGE_STATIC,
  });

  gfx_model.gfx_meshes     = malloc(sizeof(gfx_mesh_t) * model->num_meshes);
  gfx_model.num_gfx_meshes = model->num_meshes;
  for (unsigned int j = 0; j < model->num_meshes; j++) {
    mesh_t *model_mesh     = &model->meshes[j];
    gfx_mesh_t *gfx_mesh   = &gfx_model.gfx_meshes[j];
    gfx_mesh->num_indices  = model_mesh->num_indices;
    gfx_mesh->index_offset = model_mesh->index_offset;
  }

  return gfx_model;
}

//  ██████  █████  ███    ███ ███████ ██████   █████ 
// ██      ██   ██ ████  ████ ██      ██   ██ ██   ██ 
// ██      ███████ ██ ████ ██ █████   ██████  ███████ 
// ██      ██   ██ ██  ██  ██ ██      ██   ██ ██   ██ 
//  ██████ ██   ██ ██      ██ ███████ ██   ██ ██   ██ 

static float cam_yaw   = 180.0f;
static float cam_pitch = 0.0f;

static float cam_distance        = 2.0f;
static float cam_distance_target = 2.0f;
static vec3_t cam_target         = {0, 0.6f, 0};

static double last_mouse_x = 0, last_mouse_y = 0;
static bool dragging_orbit = false;

cam_state_t get_fps_camera_state(GLFWwindow *window, int w, int h, float dt) {
  static vec3_t cam_pos      = {1.0f, 1.0f, 1.0f}; // initial position
  static float yaw           = -90.0f; // rotation around Y axis (degrees)
  static float pitch         = 0.0f;   // rotation around X axis (degrees)
  static double last_mouse_x = 0.0, last_mouse_y = 0.0;
  static int first_mouse = 1;

  vec3_t old_pos = cam_pos;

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
  float speed = 2.0f * dt;

  if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) {
    speed *= 5.0f;
  }

  if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    cam_pos = vec3_add(cam_pos, vec3_fmul(speed, forward));
  if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    cam_pos = vec3_sub(cam_pos, vec3_fmul(speed, forward));
  if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    cam_pos = vec3_sub(cam_pos, vec3_fmul(speed, right));
  if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    cam_pos = vec3_add(cam_pos, vec3_fmul(speed, right));

  if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
    cam_pos = vec3_add(cam_pos, vec3_fmul(speed, world_up));
  if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
    cam_pos = vec3_sub(cam_pos, vec3_fmul(speed, world_up));

  // Build view matrix
  mat44_t cam_view = mat44_look_at_rh(cam_pos, vec3_add(cam_pos, forward), up);

  float fov        = vecmath_radians(60.0f);
  float aspect     = (float)w / (float)h;
  float clip_near  = 0.01f;
  float clip_far   = 1000.0f;
  mat44_t cam_proj = mat44_perspective_fov_rh(fov, aspect, clip_near, clip_far);

  bool changed = fabs(xoffset) >= 0.0001f || fabs(yoffset) >= 0.0001f ||
                 fabs(vec3_distance(old_pos, cam_pos)) >= 0.0001f;

  return (cam_state_t){
    .pos     = cam_pos,
    .forward = forward,
    .right   = right,
    .up      = up,
    .fov     = 60.0f,
    .aspect  = aspect,
    .near    = clip_near,
    .proj    = cam_proj,
    .view    = cam_view,
    .changed = changed,
  };
}

cam_state_t get_orbit_camera_state(GLFWwindow *window, int w, int h, float dt) {
  double mouse_x, mouse_y;

  glfwGetCursorPos(window, &mouse_x, &mouse_y);

  bool changed = false;

  // Orbital drag
  if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS ||
      glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS ||
      glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) {
    if (dragging_orbit) {
      float dx = (float)(mouse_x - last_mouse_x) * 0.3f;
      float dy = (float)(mouse_y - last_mouse_y) * 0.3f;
      cam_yaw += dx;
      cam_pitch += dy;
      cam_pitch = fmaxf(-89.0f, fminf(89.0f, cam_pitch));
    }
    changed        = true;
    dragging_orbit = true;
  } else {
    dragging_orbit = false;
  }
  last_mouse_x = mouse_x;
  last_mouse_y = mouse_y;

  float fov        = vecmath_radians(60.0f);
  float aspect     = (float)w / (float)h;
  float near       = 0.1f;
  mat44_t cam_proj = mat44_perspective_fov_rh(fov, aspect, near, 10000.0f);

  float yaw_r   = vecmath_radians(cam_yaw);
  float pitch_r = vecmath_radians(cam_pitch);

  // Lerp zoom
  float lerp_speed = 1.0f - powf(0.0001f, (float)dt);
  cam_distance =
    cam_distance + (cam_distance_target - cam_distance) * lerp_speed;

  if (fabs(cam_distance_target - cam_distance) >= 0.1f) {
    changed = true;
  }

  const vec3_t world_up = {0.0f, 1.0f, 0.0f};

  vec3_t cam_pos = {
    .x = cam_target.x + cam_distance * cosf(pitch_r) * sinf(yaw_r),
    .y = cam_target.y + cam_distance * sinf(pitch_r),
    .z = cam_target.z - cam_distance * cosf(pitch_r) * cosf(yaw_r),
  };

  mat44_t cam_view = mat44_look_at_rh(cam_pos, cam_target, world_up);

  vec3_t forward = vec3_normalize(vec3_sub(cam_target, cam_pos));
  vec3_t right   = vec3_normalize(vec3_cross(forward, world_up));
  vec3_t up      = vec3_normalize(vec3_cross(right, forward));

  cam_state_t cam_uniforms = {
    .pos     = cam_pos,
    .forward = forward,
    .right   = right,
    .up      = up,
    .fov     = 60.0f,
    .aspect  = aspect,
    .near    = near,
    .proj    = cam_proj,
    .view    = cam_view,
    .changed = changed,
  };

  return cam_uniforms;
}

gpu_camera_t get_gpu_camera(cam_state_t state) {
  gpu_camera_t gpu_cam = {
    .position = vec3to4(state.pos),
    .forward  = vec3to4(state.forward),
    .right    = vec3to4(state.right),
    .up       = vec3to4(state.up),
    .fov      = state.fov,
    .aspect   = state.aspect,
    .near     = state.near,
    ._pad     = 0,
  };

  return gpu_cam;
}

//  ██████  ██      ███████ ██     ██ 
// ██       ██      ██      ██     ██ 
// ██   ███ ██      █████   ██  █  ██ 
// ██    ██ ██      ██      ██ ███ ██ 
//  ██████  ███████ ██       ███ ███  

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

static void scroll_callback(
  GLFWwindow *window, double xoffset, double yoffset) {
  (void)xoffset;
  float *dist_target = (float *)glfwGetWindowUserPointer(window);
  float step         = 0.2f;
  *dist_target -= (float)yoffset * step;
  *dist_target = fmaxf(0.2f, *dist_target); // don't go negative
}

GLFWwindow *make_glfw_window(const char *title, int window_w, int window_h) {
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWmonitor *monitor = glfwGetPrimaryMonitor();

  glfwWindowHint(GLFW_RED_BITS, 10);
  glfwWindowHint(GLFW_GREEN_BITS, 10);
  glfwWindowHint(GLFW_BLUE_BITS, 10);

  GLFWwindow *window = NULL;

  const int window_mode = 1;
  switch (window_mode) {
  case 0: {
    // Windowed fullscreen
    const GLFWvidmode *mode = glfwGetVideoMode(monitor);
    glfwWindowHint(GLFW_RED_BITS, mode->redBits);
    glfwWindowHint(GLFW_GREEN_BITS, mode->greenBits);
    glfwWindowHint(GLFW_BLUE_BITS, mode->blueBits);
    glfwWindowHint(GLFW_REFRESH_RATE, mode->refreshRate);

    window_w = mode->width;
    window_h = mode->height;
    break;
  }
  case 1: {
    // Exclusive fullscreen
    int xpos, ypos, width, height;
    glfwGetMonitorWorkarea(monitor, &xpos, &ypos, &width, &height);
    // window_w = width;
    // window_h = height;
    window_w = width;
    window_h = height;

    break;
  }
  case 2: {
    // Windowed
    monitor = NULL;
    break;
  }
  }
  window = glfwCreateWindow(window_w, window_h, title, monitor, NULL);

  if (window) {
    glfwMakeContextCurrent(window);

    int version = gladLoadGL();
    if (version == 0) {
      printf("Failed to initialize OpenGL context\n");
      glfwDestroyWindow(window);
      return NULL;
    }
    glfwSetKeyCallback(window, key_callback);

    glfwSetWindowUserPointer(window, &cam_distance_target);
    glfwSetScrollCallback(window, scroll_callback);

    // glfwSwapInterval(1); // vsync
    glfwSwapInterval(0);
  }

  return window;
}

// ██████  ██    ██ ██   ██ 
// ██   ██ ██    ██ ██   ██ 
// ██████  ██    ██ ███████ 
// ██   ██  ██  ██  ██   ██ 
// ██████    ████   ██   ██ 

aabb_t compute_aabb(
  const vertex_t *vertices, int base_vertex_idx, int num_vertices) {
  // Infinitely large box
  aabb_t box =
    (aabb_t){FLT_MAX, FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX, -FLT_MAX};

  for (int i = base_vertex_idx; i < base_vertex_idx + num_vertices; i++) {
    const float *p = vertices[i].pos;
    const float x  = p[0];
    const float y  = p[1];
    const float z  = p[2];

    box.min_x = fminf(box.min_x, x);
    box.min_y = fminf(box.min_y, y);
    box.min_z = fminf(box.min_z, z);
    box.max_x = fmaxf(box.max_x, x);
    box.max_y = fmaxf(box.max_y, y);
    box.max_z = fmaxf(box.max_z, z);
  }

  return box;
}

float centroid_on_axis(
  const vertex_t *vertices, int base_vertex_idx, int num_vertices, int axis) {
  float result = 0;
  for (int i = 0; i < num_vertices; i++)
    result += vertices[base_vertex_idx + i].pos[axis];
  result /= num_vertices;
  return result;
}

void split_bvh_sah(bvh_node_t *nodes, int node_idx, vertex_t *vertices,
  int depth, int max_depth, int *out_num_nodes, int *out_tree_depth) {

#define SAH_BINS 16
#define SAH_LEAF_COST 1.0f

  if (depth > *out_tree_depth) {
    *out_tree_depth = depth;
  }

  // if (depth >= max_depth) {
  //   nodes[node_idx].leaf = true;
  //   return;
  // }

  bvh_node_t *node = &nodes[node_idx];
  int num_tris     = node->num_vertices / 3;

  // Note: GPU nodes can only have up to 4 bits to represent the num of
  // triangles
  if (num_tris < 16) {
    nodes[node_idx].leaf = true;
    return;
  }

  // SAH: find best axis + split plane

  float axis_min[3] = {node->aabb.min_x, node->aabb.min_y, node->aabb.min_z};
  float axis_max[3] = {node->aabb.max_x, node->aabb.max_y, node->aabb.max_z};

  float parent_sa =
    2.0f * ((axis_max[0] - axis_min[0]) * (axis_max[1] - axis_min[1]) +
             (axis_max[1] - axis_min[1]) * (axis_max[2] - axis_min[2]) +
             (axis_max[0] - axis_min[0]) * (axis_max[2] - axis_min[2]));

  float best_cost      = FLT_MAX;
  int best_axis        = -1;
  float best_split_pos = 0.0f;

  for (int axis = 0; axis < 3; axis++) {
    float lo = axis_min[axis];
    float hi = axis_max[axis];
    if (hi - lo < 1e-6f)
      continue;

    for (int b = 1; b < SAH_BINS; b++) {
      float split = lo + (hi - lo) * ((float)b / SAH_BINS);

      aabb_t la = {FLT_MAX, FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX, -FLT_MAX};
      aabb_t ra = {FLT_MAX, FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX, -FLT_MAX};
      int lc = 0, rc = 0;

      for (int i = 0; i < num_tris; i++) {
        int base = node->vertex_idx + i * 3;
        float c  = (vertices[base].pos[axis] + vertices[base + 1].pos[axis] +
                    vertices[base + 2].pos[axis]) /
                  3.0f;

        aabb_t ta = compute_aabb(vertices, base, 3);

        if (c < split) {
          lc++;
          la.min_x = fminf(la.min_x, ta.min_x);
          la.min_y = fminf(la.min_y, ta.min_y);
          la.min_z = fminf(la.min_z, ta.min_z);
          la.max_x = fmaxf(la.max_x, ta.max_x);
          la.max_y = fmaxf(la.max_y, ta.max_y);
          la.max_z = fmaxf(la.max_z, ta.max_z);
        } else {
          rc++;
          ra.min_x = fminf(ra.min_x, ta.min_x);
          ra.min_y = fminf(ra.min_y, ta.min_y);
          ra.min_z = fminf(ra.min_z, ta.min_z);
          ra.max_x = fmaxf(ra.max_x, ta.max_x);
          ra.max_y = fmaxf(ra.max_y, ta.max_y);
          ra.max_z = fmaxf(ra.max_z, ta.max_z);
        }
      }

      if (lc == 0 || rc == 0)
        continue;

      float sa_l = 2.0f * ((la.max_x - la.min_x) * (la.max_y - la.min_y) +
                            (la.max_y - la.min_y) * (la.max_z - la.min_z) +
                            (la.max_x - la.min_x) * (la.max_z - la.min_z));
      float sa_r = 2.0f * ((ra.max_x - ra.min_x) * (ra.max_y - ra.min_y) +
                            (ra.max_y - ra.min_y) * (ra.max_z - ra.min_z) +
                            (ra.max_x - ra.min_x) * (ra.max_z - ra.min_z));

      float cost = (lc * sa_l + rc * sa_r) / parent_sa;

      if (cost < best_cost) {
        best_cost      = cost;
        best_axis      = axis;
        best_split_pos = split;
      }
    }
  }

  // If SAH found no beneficial split, or it's cheaper to just be a leaf, stop
  if (best_axis == -1 || best_cost >= SAH_LEAF_COST * num_tris) {
    nodes[node_idx].leaf = true;
    return;
  }

  // Partition triangles around best split

  vertex_t *tmp_verts = malloc(sizeof(vertex_t) * node->num_vertices);
  int left_count = 0, right_count = 0;

  // Count
  for (int i = 0; i < num_tris; i++) {
    int base = node->vertex_idx + i * 3;
    float c =
      (vertices[base].pos[best_axis] + vertices[base + 1].pos[best_axis] +
        vertices[base + 2].pos[best_axis]) /
      3.0f;
    if (c < best_split_pos)
      left_count++;
    else
      right_count++;
  }

  // Shouldn't happen given the checks above, but guard anyway
  if (left_count == 0 || right_count == 0) {
    left_count  = num_tris / 2;
    right_count = num_tris - left_count;

    // Fall back to centroid sort on longest axis
    float dx  = axis_max[0] - axis_min[0];
    float dy  = axis_max[1] - axis_min[1];
    float dz  = axis_max[2] - axis_min[2];
    best_axis = (dx >= dy && dx >= dz) ? 0 : (dy >= dz) ? 1 : 2;

    // Simple insertion sort on centroids (small n, good enough as fallback)
    int *order  = malloc(num_tris * sizeof(int));
    float *keys = malloc(num_tris * sizeof(float));
    for (int i = 0; i < num_tris; i++) {
      order[i] = i;
      int base = node->vertex_idx + i * 3;
      keys[i] =
        (vertices[base].pos[best_axis] + vertices[base + 1].pos[best_axis] +
          vertices[base + 2].pos[best_axis]) /
        3.0f;
    }
    for (int i = 1; i < num_tris; i++) {
      float k = keys[i];
      int o = order[i], j = i - 1;
      while (j >= 0 && keys[j] > k) {
        keys[j + 1]  = keys[j];
        order[j + 1] = order[j];
        j--;
      }
      keys[j + 1]  = k;
      order[j + 1] = o;
    }
    for (int i = 0; i < num_tris; i++) {
      int src = node->vertex_idx + order[i] * 3;
      for (int v = 0; v < 3; v++)
        tmp_verts[i * 3 + v] = vertices[src + v];
    }
    free(order);
    free(keys);
    memcpy(&vertices[node->vertex_idx], tmp_verts,
      sizeof(vertex_t) * node->num_vertices);
    free(tmp_verts);

  } else {
    // Stable partition into tmp then copy back
    int li = 0, ri = left_count;
    for (int i = 0; i < num_tris; i++) {
      int base = node->vertex_idx + i * 3;
      float c =
        (vertices[base].pos[best_axis] + vertices[base + 1].pos[best_axis] +
          vertices[base + 2].pos[best_axis]) /
        3.0f;
      int dst = (c < best_split_pos) ? li++ : ri++;
      for (int v = 0; v < 3; v++)
        tmp_verts[dst * 3 + v] = vertices[base + v];
    }
    memcpy(&vertices[node->vertex_idx], tmp_verts,
      sizeof(vertex_t) * node->num_vertices);
    free(tmp_verts);
  }

  //  Allocate and fill child nodes

  const int new_depth = depth + 1;

  int left_idx  = (*out_num_nodes)++;
  int right_idx = (*out_num_nodes)++;

  int left_vertex_idx    = node->vertex_idx;
  int left_num_vertices  = left_count * 3;
  int right_vertex_idx   = node->vertex_idx + left_num_vertices;
  int right_num_vertices = right_count * 3;

  nodes[left_idx] = (bvh_node_t){
    .aabb         = compute_aabb(vertices, left_vertex_idx, left_num_vertices),
    .left         = -1,
    .right        = -1,
    .vertex_idx   = left_vertex_idx,
    .num_vertices = left_num_vertices,
    .depth        = new_depth,
    .leaf         = false,
  };
  nodes[right_idx] = (bvh_node_t){
    .aabb       = compute_aabb(vertices, right_vertex_idx, right_num_vertices),
    .left       = -1,
    .right      = -1,
    .vertex_idx = right_vertex_idx,
    .num_vertices = right_num_vertices,
    .depth        = new_depth,
    .leaf         = false,
  };

  // Re-fetch node pointer — realloc-style growth would invalidate it, but
  // since you pre-alloc the full node array this is safe.
  nodes[node_idx].left  = left_idx;
  nodes[node_idx].right = right_idx;
  nodes[node_idx].leaf  = false;

  split_bvh_sah(nodes, left_idx, vertices, new_depth, max_depth, out_num_nodes,
    out_tree_depth);
  split_bvh_sah(nodes, right_idx, vertices, new_depth, max_depth, out_num_nodes,
    out_tree_depth);

#undef SAH_BINS
#undef SAH_LEAF_COST
}

void split_bvh(bvh_node_t *nodes, int node_idx, vertex_t *vertices, int depth,
  int max_depth, int *out_num_nodes) {

  if (depth >= max_depth) {
    nodes[node_idx].leaf = true;
    return;
  }

  bvh_node_t *node = &nodes[node_idx];

  int num_tris = node->num_vertices / 3;

  if (num_tris <= 1) {
    nodes[node_idx].leaf = true;
    return;
  }

  // Find longest axis
  float dx      = node->aabb.max_x - node->aabb.min_x;
  float dy      = node->aabb.max_y - node->aabb.min_y;
  float dz      = node->aabb.max_z - node->aabb.min_z;
  int sort_axis = 0;
  if (dx > dy && dx > dz)
    sort_axis = 0;
  else if (dy > dx && dy > dz)
    sort_axis = 1;
  else if (dz > dx && dz > dy)
    sort_axis = 2;

  // Precompute per-triangle centroid keys
  float *keys          = malloc(num_tris * sizeof(float));
  int *sorted_tri_idxs = malloc(num_tris * sizeof(int));
  int *tmp             = malloc(num_tris * sizeof(int));

  for (int i = 0; i < num_tris; i++) {
    sorted_tri_idxs[i] = i;
    int global_base    = node->vertex_idx + i * 3;
    keys[i]            = centroid_on_axis(vertices, global_base, 3, sort_axis);
  }

  // Radix sort triangles by centroid key (4 passes over bytes of float)
  for (int pass = 0; pass < 4; pass++) {
    int buckets[256] = {0};
    int shift        = pass * 8;

    for (int i = 0; i < num_tris; i++) {
      uint32_t k;
      memcpy(&k, &keys[sorted_tri_idxs[i]], sizeof(k));
      if (k & 0x80000000)
        k = ~k;
      else
        k ^= 0x80000000;
      buckets[(k >> shift) & 0xFF]++;
    }

    int total = 0;
    for (int i = 0; i < 256; i++) {
      int cnt    = buckets[i];
      buckets[i] = total;
      total += cnt;
    }

    for (int i = 0; i < num_tris; i++) {
      uint32_t k;
      memcpy(&k, &keys[sorted_tri_idxs[i]], sizeof(k));
      if (k & 0x80000000)
        k = ~k;
      else
        k ^= 0x80000000;
      int bucket             = (k >> shift) & 0xFF;
      tmp[buckets[bucket]++] = sorted_tri_idxs[i];
    }

    int *t          = sorted_tri_idxs;
    sorted_tri_idxs = tmp;
    tmp             = t;
  }

  // After 4 passes (even), result is in sorted_tri_idxs already
  // Write sorted triangles back to vertex array
  vertex_t *sorted_vertices = malloc(sizeof(vertex_t) * node->num_vertices);
  for (int i = 0; i < num_tris; i++) {
    int src_base = node->vertex_idx + sorted_tri_idxs[i] * 3;
    for (int v = 0; v < 3; v++) {
      sorted_vertices[i * 3 + v] = vertices[src_base + v];
    }
  }
  for (int i = 0; i < node->num_vertices; i++) {
    vertices[node->vertex_idx + i] = sorted_vertices[i];
  }

  const int new_depth = depth + 1;
  int left_idx        = (*out_num_nodes)++;
  int right_idx       = (*out_num_nodes)++;

  // Split on triangle boundary at midpoint
  int left_num_tris  = num_tris / 2;
  int right_num_tris = num_tris - left_num_tris;

  int left_vertex_idx    = node->vertex_idx;
  int left_num_vertices  = left_num_tris * 3;
  int right_vertex_idx   = node->vertex_idx + left_num_vertices;
  int right_num_vertices = right_num_tris * 3;

  nodes[left_idx] = (bvh_node_t){
    .aabb         = compute_aabb(vertices, left_vertex_idx, left_num_vertices),
    .left         = -1,
    .right        = -1,
    .vertex_idx   = left_vertex_idx,
    .num_vertices = left_num_vertices,
    .depth        = new_depth,
    .leaf         = false,
  };

  nodes[right_idx] = (bvh_node_t){
    .aabb       = compute_aabb(vertices, right_vertex_idx, right_num_vertices),
    .left       = -1,
    .right      = -1,
    .vertex_idx = right_vertex_idx,
    .num_vertices = right_num_vertices,
    .depth        = new_depth,
    .leaf         = false,
  };

  nodes[node_idx].left  = left_idx;
  nodes[node_idx].right = right_idx;

  free(keys);
  free(sorted_tri_idxs);
  free(tmp);
  free(sorted_vertices);

  split_bvh(nodes, left_idx, vertices, new_depth, max_depth, out_num_nodes);
  split_bvh(nodes, right_idx, vertices, new_depth, max_depth, out_num_nodes);
}

bvh_result_t build_bvh(vertex_t *vertices, int num_vertices, int max_depth) {
  bvh_result_t result = {0};

  assert(vertices != NULL);
  assert(num_vertices > 0);

  size_t size       = sizeof(bvh_node_t) * num_vertices;
  bvh_node_t *nodes = malloc(size);

  bvh_node_t *root   = &nodes[0];
  root->aabb         = compute_aabb(vertices, 0, num_vertices);
  root->num_vertices = num_vertices;
  root->vertex_idx   = 0;
  root->left         = -1;
  root->right        = -1;
  root->depth        = 0;
  root->leaf         = false;

  int num_nodes = 1;
  int root_idx  = 0;
  int depth     = 0;

  int tree_depth = 0;

  if (max_depth > 1) {
    split_bvh_sah(
      nodes, root_idx, vertices, depth, max_depth, &num_nodes, &tree_depth);
    // split_bvh(nodes, root_idx, vertices, depth, max_depth, &num_nodes);
  }

  printf("tree_depth: %i\n", tree_depth);

  result.nodes     = nodes;
  result.num_nodes = num_nodes;
  return result;
}

aabb_mesh_t get_aabb_mesh(aabb_t aabb) {
  aabb_mesh_t mesh = {0};

  float x0 = aabb.min_x, y0 = aabb.min_y, z0 = aabb.min_z;
  float x1 = aabb.max_x, y1 = aabb.max_y, z1 = aabb.max_z;

#define V(i, px, py, pz, nx, ny, nz)                                           \
  mesh.vertices[i].pos[0] = px;                                                \
  mesh.vertices[i].pos[1] = py;                                                \
  mesh.vertices[i].pos[2] = pz;                                                \
  mesh.vertices[i].normal = (vec3_t){nx, ny, nz};

  // clang-format off

    // -Z face (front)
    V( 0, x0,y0,z0,  0, 0,-1) V( 1, x1,y0,z0,  0, 0,-1) V( 2, x1,y1,z0,  0, 0,-1)
    V( 3, x0,y0,z0,  0, 0,-1) V( 4, x1,y1,z0,  0, 0,-1) V( 5, x0,y1,z0,  0, 0,-1)

    // +Z face (back)
    V( 6, x1,y0,z1,  0, 0, 1) V( 7, x0,y0,z1,  0, 0, 1) V( 8, x0,y1,z1,  0, 0, 1)
    V( 9, x1,y0,z1,  0, 0, 1) V(10, x0,y1,z1,  0, 0, 1) V(11, x1,y1,z1,  0, 0, 1)

    // -X face (left)
    V(12, x0,y0,z1, -1, 0, 0) V(13, x0,y0,z0, -1, 0, 0) V(14, x0,y1,z0, -1, 0, 0)
    V(15, x0,y0,z1, -1, 0, 0) V(16, x0,y1,z0, -1, 0, 0) V(17, x0,y1,z1, -1, 0, 0)

    // +X face (right)
    V(18, x1,y0,z0,  1, 0, 0) V(19, x1,y0,z1,  1, 0, 0) V(20, x1,y1,z1,  1, 0, 0)
    V(21, x1,y0,z0,  1, 0, 0) V(22, x1,y1,z1,  1, 0, 0) V(23, x1,y1,z0,  1, 0, 0)

    // -Y face (bottom)
    V(24, x0,y0,z1,  0,-1, 0) V(25, x1,y0,z1,  0,-1, 0) V(26, x1,y0,z0,  0,-1, 0)
    V(27, x0,y0,z1,  0,-1, 0) V(28, x1,y0,z0,  0,-1, 0) V(29, x0,y0,z0,  0,-1, 0)

    // +Y face (top)
    V(30, x0,y1,z0,  0, 1, 0) V(31, x1,y1,z0,  0, 1, 0) V(32, x1,y1,z1,  0, 1, 0)
    V(33, x0,y1,z0,  0, 1, 0) V(34, x1,y1,z1,  0, 1, 0) V(35, x0,y1,z1,  0, 1, 0)

  // clang-format on

#undef V

        return mesh;
}

bool intersect_aabb(const ray_t *ray, vec3_t bmin, vec3_t bmax) {
  vec3_t inv_dir = {
    .x = 1.0f / ray->dir.x, .y = 1.0f / ray->dir.y, .z = 1.0f / ray->dir.z};
  vec3_t t0   = vec3_mul(vec3_sub(bmin, ray->origin), inv_dir);
  vec3_t t1   = vec3_mul(vec3_sub(bmax, ray->origin), inv_dir);
  vec3_t tmin = vec3_min(t0, t1);
  vec3_t tmax = vec3_max(t0, t1);
  float tnear = fmax(fmax(tmin.x, tmin.y), tmin.z);
  float tfar  = fmin(fmin(tmax.x, tmax.y), tmax.z);

  // tfar > 0 means box is not entirely behind the ray
  // tnear can be negative (inside box) which is a valid hit
  return tfar >= tnear && tfar > 0.0f;
  // return (tfar >= tnear && tfar > 0.0) ? tnear : -1.0;
}

float intersect_triangle(const ray_t *ray, vec3_t v0, vec3_t v1, vec3_t v2) {
  vec3_t e1 = vec3_sub(v1, v0);
  vec3_t e2 = vec3_sub(v2, v0);
  vec3_t h  = vec3_cross(ray->dir, e2);
  float det = vec3_dot(e1, h);

  if (fabsf(det) < 1e-8f)
    return -1.0f; // ray parallel to triangle

  float inv_det = 1.0f / det;
  vec3_t s      = vec3_sub(ray->origin, v0);
  float u       = vec3_dot(s, h) * inv_det;
  if (u < 0.0f || u > 1.0f)
    return -1.0f;

  vec3_t q = vec3_cross(s, e1);
  float v  = vec3_dot(ray->dir, q) * inv_det;
  if (v < 0.0f || u + v > 1.0f)
    return -1.0f;

  float t = vec3_dot(e2, q) * inv_det;
  return t > 0.0f ? t : -1.0f;
}

vec3_t float3_to_vec3(const float xyz[3]) {
  return (vec3_t){.x = xyz[0], .y = xyz[1], .z = xyz[2]};
}

// Returns the distance to the nearest intersection so far
// P(t) = origin + t * direction
// where t = distance traveled
float traverse_bvh(const ray_t *ray, vertex_t *vertices, bvh_node_t *nodes,
  int node_idx, float closest_t, float bvh_depth, hit_info_t *out_hit_info) {
  bvh_node_t *node = &nodes[node_idx];

  vec3_t aabb_min = {
    .x = node->aabb.min_x, .y = node->aabb.min_y, .z = node->aabb.min_z};
  vec3_t aabb_max = {
    .x = node->aabb.max_x, .y = node->aabb.max_y, .z = node->aabb.max_z};

  if (!intersect_aabb(ray, aabb_min, aabb_max)) {
    // No hit
    return closest_t;
  }

  if (!node->leaf) {
    // Traverse BVH
    closest_t = traverse_bvh(
      ray, vertices, nodes, node->left, closest_t, bvh_depth, out_hit_info);
    closest_t = traverse_bvh(
      ray, vertices, nodes, node->right, closest_t, bvh_depth, out_hit_info);

  } else {
    // Test triangles
    for (int i = node->vertex_idx; i < node->vertex_idx + node->num_vertices;
      i += 3) {
      vec3_t v0 = float3_to_vec3(vertices[i + 0].pos);
      vec3_t v1 = float3_to_vec3(vertices[i + 1].pos);
      vec3_t v2 = float3_to_vec3(vertices[i + 2].pos);

      float t = intersect_triangle(ray, v0, v1, v2);
      if (t > 0.0f && t < closest_t) {
        closest_t                    = t;
        out_hit_info->hit_vertex_idx = i;
        out_hit_info->hit_node_idx   = node_idx;
      }
    }
  }

  return closest_t;
}

// ██████  ██████   ██████   ██████  ██████   █████  ███    ███ 
// ██   ██ ██   ██ ██    ██ ██       ██   ██ ██   ██ ████  ████ 
// ██████  ██████  ██    ██ ██   ███ ██████  ███████ ██ ████ ██ 
// ██      ██   ██ ██    ██ ██    ██ ██   ██ ██   ██ ██  ██  ██ 
// ██      ██   ██  ██████   ██████  ██   ██ ██   ██ ██      ██ 

int main(void) {
  glfwSetErrorCallback(error_callback);

  if (!glfwInit())
    exit(EXIT_FAILURE);

  const int window_w = 1600;
  const int window_h = 900;
  GLFWwindow *window =
    make_glfw_window("Path Tracing Example", window_w, window_h);
  if (!window) {
    glfwTerminate();
    exit(EXIT_FAILURE);
  }

  gfx_init(&(gfx_config){.env = {.opengl = {0}}});

  // model_t *model = assimp_import_model("assets/teapot/teapot.fbx");

  // model_t *model = assimp_import_model("assets/cornell_box/cornell_box.fbx");

  model_t *model =
    assimp_import_model("assets/stanford_dragon/stanford_dragon.fbx");
  // model_t *model = assimp_import_model("assets/sponza/sponza.gltf");

  // gfx_model_t gfx_model = make_gfx_model(model);

  // BVH
  int max_depth      = INT_MAX;
  int num_tris       = model->num_indices / 3;
  vertex_t *tri_soup = malloc(sizeof(vertex_t) * num_tris * 3);
  for (int i = 0; i < (int)model->num_indices; i++) {
    tri_soup[i] = model->vertices[model->indices[i]];
  }
  bvh_result_t bvh_result = build_bvh(tri_soup, num_tris * 3, max_depth);

  // Upload to GPU

  size_t gpu_triangles_size     = sizeof(gpu_triangle_t) * num_tris;
  gpu_triangle_t *gpu_triangles = malloc(gpu_triangles_size);

  for (int i = 0; i < num_tris; i++) {
    for (int j = 0; j < 3; j++) {
      gpu_vertex_t *gpu_v = &gpu_triangles[i].vertices[j];
      vertex_t *cpu_v     = &tri_soup[i * 3 + j];

      gpu_v->pos.x = cpu_v->pos[0];
      gpu_v->pos.y = cpu_v->pos[1];
      gpu_v->pos.z = cpu_v->pos[2];
      gpu_v->pos.w = 0;

      gpu_v->normal.x = cpu_v->normal.x;
      gpu_v->normal.y = cpu_v->normal.y;
      gpu_v->normal.z = cpu_v->normal.z;
      gpu_v->normal.w = 0;
    }
  }
  gfx_buffer gpu_triangles_ssbo = gfx_make_buf(&(gfx_buffer_desc){
    .data  = gpu_triangles,
    .size  = gpu_triangles_size,
    .type  = GFX_TYPE_STORAGE,
    .usage = GFX_USAGE_STATIC,
  });

  size_t gpu_bvh_nodes_size     = sizeof(gpu_bvh_node_t) * bvh_result.num_nodes;
  gpu_bvh_node_t *gpu_bvh_nodes = malloc(gpu_bvh_nodes_size);
  for (int i = 0; i < bvh_result.num_nodes; i++) {
    gpu_bvh_node_t *gpu_node = &gpu_bvh_nodes[i];
    bvh_node_t *cpu_node     = &bvh_result.nodes[i];

    // min xyz, child nodes (left = bits 0-15, right = bits = 16-31)
    // vec4_t packed_0;
    // max xyz, leaf data (tri_idx =  bits 0-27, num_tris = 32-31)
    // vec4_t packed_1;

    uint32_t children =
      ((uint32_t)cpu_node->left & 0xFFFF) | ((uint32_t)cpu_node->right << 16);
    uint32_t leaf_data =
      ((uint32_t)(cpu_node->vertex_idx / 3) & 0x0FFFFFFF) |
      ((uint32_t)(cpu_node->leaf ? (cpu_node->num_vertices / 3) : 0) << 28);

    float packed_0_w, packed_1_w;
    memcpy(&packed_0_w, &children, sizeof(float));
    memcpy(&packed_1_w, &leaf_data, sizeof(float));

    gpu_node->packed_0 = (vec4_t){
      .x = cpu_node->aabb.min_x,
      .y = cpu_node->aabb.min_y,
      .z = cpu_node->aabb.min_z,
      .w = packed_0_w,
    };
    gpu_node->packed_1 = (vec4_t){
      .x = cpu_node->aabb.max_x,
      .y = cpu_node->aabb.max_y,
      .z = cpu_node->aabb.max_z,
      .w = packed_1_w,
    };

    // gpu_node->aabb = (gpu_aabb_t){
    //   .min =
    //     (vec4_t){
    //       .x = cpu_node->aabb.min_x,
    //       .y = cpu_node->aabb.min_y,
    //       .z = cpu_node->aabb.min_z,
    //       .w = 0.0,
    //     },
    //   .max =
    //     (vec4_t){
    //       .x = cpu_node->aabb.max_x,
    //       .y = cpu_node->aabb.max_y,
    //       .z = cpu_node->aabb.max_z,
    //       .w = 0.0,
    //     },
    // };
    //
    // gpu_node->left          = cpu_node->left;
    // gpu_node->right         = cpu_node->right;
    // gpu_node->triange_idx   = cpu_node->vertex_idx / 3;
    // gpu_node->num_triangles = cpu_node->leaf ? (cpu_node->num_vertices / 3) :
    // 0;
  }
  gfx_buffer gpu_bvh_nodes_ssbo = gfx_make_buf(&(gfx_buffer_desc){
    .data  = gpu_bvh_nodes,
    .size  = gpu_bvh_nodes_size,
    .type  = GFX_TYPE_STORAGE,
    .usage = GFX_USAGE_STATIC,
  });

  gfx_image accumulation_image = gfx_make_image(&(gfx_image_desc){
    .width        = window_w,
    .height       = window_h,
    .image_type   = GFX_IMAGETYPE_2D,
    .pixel_format = GFX_PIXELFORMAT_RGBA32F,
  });

  gfx_view accumulation_image_readwrite_view = gfx_make_view(&(gfx_view_desc){
    .image     = accumulation_image,
    .view_type = GFX_VIEWTYPE_STORAGEIMAGE,
    .rw_usage  = GFX_READ_WRITE,
  });

  gfx_image gbuffer_image = gfx_make_image(&(gfx_image_desc){
    .width        = window_w,
    .height       = window_h,
    .image_type   = GFX_IMAGETYPE_2D,
    .pixel_format = GFX_PIXELFORMAT_RGBA32F, // xyz = normal, w = depth
  });

  gfx_view gbuffer_image_write_view = gfx_make_view(&(gfx_view_desc){
    .image     = gbuffer_image,
    .view_type = GFX_VIEWTYPE_STORAGEIMAGE,
    .rw_usage  = GFX_WRITE_ONLY,
  });

  gfx_view gbuffer_texture_view = gfx_make_view(&(gfx_view_desc){
    .image     = gbuffer_image,
    .view_type = GFX_VIEWTYPE_TEXTURE,
  });

  gfx_sampler gbuffer_texture_sampler = gfx_make_sampler(&(gfx_sampler_desc){
    .min_filter    = GFX_FILTER_NEAREST,
    .mag_filter    = GFX_FILTER_NEAREST,
    .mipmap_filter = GFX_FILTER_NEAREST,
    .wrap_u        = GFX_WRAP_CLAMP_TO_EDGE,
    .wrap_v        = GFX_WRAP_CLAMP_TO_EDGE,
  });

  gfx_image denoised_image_a = gfx_make_image(&(gfx_image_desc){
    .width        = window_w,
    .height       = window_h,
    .image_type   = GFX_IMAGETYPE_2D,
    .pixel_format = GFX_PIXELFORMAT_RGBA32F,
  });

  gfx_view denoised_texture_view_a = gfx_make_view(&(gfx_view_desc){
    .image     = denoised_image_a,
    .view_type = GFX_VIEWTYPE_TEXTURE,
  });

  gfx_view denoised_color_attachment_a = gfx_make_view(&(gfx_view_desc){
    .image     = denoised_image_a,
    .view_type = GFX_VIEWTYPE_COLOR_ATTACHMENT,
  });

  gfx_image denoised_image_b = gfx_make_image(&(gfx_image_desc){
    .width        = window_w,
    .height       = window_h,
    .image_type   = GFX_IMAGETYPE_2D,
    .pixel_format = GFX_PIXELFORMAT_RGBA32F,
  });

  gfx_view denoised_texture_view_b = gfx_make_view(&(gfx_view_desc){
    .image     = denoised_image_b,
    .view_type = GFX_VIEWTYPE_TEXTURE,
  });

  gfx_view denoised_color_attachment_b = gfx_make_view(&(gfx_view_desc){
    .image     = denoised_image_b,
    .view_type = GFX_VIEWTYPE_COLOR_ATTACHMENT,
  });

  gfx_image color_image = gfx_make_image(&(gfx_image_desc){
    .width        = window_w,
    .height       = window_h,
    .image_type   = GFX_IMAGETYPE_2D,
    .pixel_format = GFX_PIXELFORMAT_RGBA32F,
  });

  gfx_view color_image_write_view = gfx_make_view(&(gfx_view_desc){
    .image     = color_image,
    .view_type = GFX_VIEWTYPE_STORAGEIMAGE,
    .rw_usage  = GFX_WRITE_ONLY,
  });

  gfx_view color_texture_view = gfx_make_view(&(gfx_view_desc){
    .image     = color_image,
    .view_type = GFX_VIEWTYPE_TEXTURE,
  });

  gfx_sampler color_texture_sampler = gfx_make_sampler(&(gfx_sampler_desc){
    .min_filter    = GFX_FILTER_LINEAR,
    .mag_filter    = GFX_FILTER_LINEAR,
    .mipmap_filter = GFX_FILTER_LINEAR,
    .wrap_u        = GFX_WRAP_CLAMP_TO_EDGE,
    .wrap_v        = GFX_WRAP_CLAMP_TO_EDGE,
  });

  gfx_shader compute_shader = gfx_make_shader(&(gfx_shader_desc){
    .compute = R"(
  #version 460 core

  layout(local_size_x = 16, local_size_y = 16, local_size_z = 1) in;

  #define T_MIN        1e-4  // Min ray travel distance
  #define T_MAX        1e+30 // Max ray travel distance
  #define PI           3.14159265358979323846
  #define TWO_PI       6.28318530717958647692
  #define INV_PI       0.31830988618379067154
  #define STACK_SIZE   128 
  // #define STACK_SIZE   64
  // #define STACK_SIZE   512

  struct aabb_t {
    vec4 min;
    vec4 max;
  };

  struct bvh_node_t {
    // Assumes 65k nodes max
    vec4 packed_0; // min xyz, child nodes (left = bits 0-15, right = bits = 16-31)
    vec4 packed_1; // max xyz, leaf data (tri_idx =  bits 0-27, num_tris = 32-31)
    // aabb_t aabb;
    // int left;
    // int right;
    // int triangle_idx;
    // int num_triangles; // <= 0 == leaf node
  };

  struct ray_t {
    vec4 origin;
    vec4 direction;
  };

  struct vertex_t {
    vec4 pos;
    vec4 normal;
  };

  struct triangle_t {
    vertex_t vertices[3];
  };

  struct hit_t {
    float t;
    float u;
    float v;
    int triangle_idx;
    bool hit;
  };

  struct camera_t {
    vec4 position;
    vec4 forward;
    vec4 right;
    vec4 up;
    float fov;
    float aspect;
    float near;
    float _pad;
  };

  struct path_result_t {
    vec3 radiance;
    vec3 normal;   // first hit geometric normal
    float depth;   // first hit t value, -1 if missed
  };

  layout(rgba32f, binding = 0) uniform image2D accumulation_tex;
  layout(rgba32f, binding = 1) uniform writeonly image2D gbuffer_tex; // normal + depth
  layout(rgba32f, binding = 2) uniform writeonly image2D out_tex;

  layout(std430, binding = 0) readonly buffer triangle_render_buffer {
    triangle_t triangles[];
  };

  layout(std430, binding = 1) readonly buffer bvh_node_buffer {
    bvh_node_t bvh_nodes[];
  };

  layout(std140, binding = 0) uniform camera_uniforms {
    camera_t camera;
  };

  layout(std140, binding = 1) uniform frame_uniforms {
    uint frame_index;
    uint samples_per_frame;
    uint max_bounces;
    uint render_mode;
    uint _pad;
  };

  // ██████  ███    ██  ██████  
  // ██   ██ ████   ██ ██       
  // ██████  ██ ██  ██ ██   ███ 
  // ██   ██ ██  ██ ██ ██    ██ 
  // ██   ██ ██   ████  ██████  
                           
  // RNG state is set per pixel and frame
  uint rng_state;

  uint pcg_hash(uint v) {
    uint state = v * 747796405u + 2891336453u;
    uint word  = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
  }

  void rng_init(uvec2 pixel, uint frame) {
    rng_state = pcg_hash(pixel.x ^ pcg_hash(pixel.y ^ pcg_hash(frame)));
  }

  float rand_float() {
    rng_state = rng_state * 747796405u + 2891336453u;
    uint word  = ((rng_state >> ((rng_state >> 28u) + 4u)) ^ rng_state) * 277803737u;
    word       = (word >> 22u) ^ word;
    return float(word) / float(0xFFFFFFFFu);
  }

  vec2 rand2() { return vec2(rand_float(), rand_float()); }
  vec3 rand3() { return vec3(rand_float(), rand_float(), rand_float()); }

  // ██████  ██    ██ ██   ██ 
  // ██   ██ ██    ██ ██   ██ 
  // ██████  ██    ██ ███████ 
  // ██   ██  ██  ██  ██   ██ 
  // ██████    ████   ██   ██ 
                         
  // Möller–Trumbore intersection
  bool ray_triangle_intersect(ray_t ray, triangle_t tri, out float t, out float u, out float v) {
    vec3 o  = ray.origin.xyz;
    vec3 d  = ray.direction.xyz;
    vec3 v0 = tri.vertices[0].pos.xyz;
    vec3 v1 = tri.vertices[1].pos.xyz;
    vec3 v2 = tri.vertices[2].pos.xyz;

    vec3 e1 = v1 - v0;
    vec3 e2 = v2 - v0;
    vec3 h  = cross(d, e2);
    float a = dot(e1, h);

    if (abs(a) < 1e-8) return false; // parallel

    float f  = 1.0 / a;
    vec3  s  = o - v0;
    u        = f * dot(s, h);
    if (u < 0.0 || u > 1.0) return false;

    vec3 q = cross(s, e1);
    v      = f * dot(d, q);
    if (v < 0.0 || u + v > 1.0) return false;

    t = f * dot(e2, q);
    return t > T_MIN;
  }


  // // Slab method AABB intersection, returns tmin
  // bool ray_aabb_intersect(ray_t ray, aabb_t aabb, float t_max, out float tmin) {
  //   vec3 inv_d = 1.0 / ray.direction.xyz;
  //   vec3 t0s   = (aabb.min.xyz - ray.origin.xyz) * inv_d;
  //   vec3 t1s   = (aabb.max.xyz - ray.origin.xyz) * inv_d;
  //   vec3 tsmall = min(t0s, t1s);
  //   vec3 tbig   = max(t0s, t1s);
  //   tmin        = max(max(tsmall.x, tsmall.y), tsmall.z);
  //   float tmax2 = min(min(tbig.x,   tbig.y),   tbig.z);
  //   return tmax2 >= max(tmin, T_MIN) && tmin < t_max;
  // }

  // Slab method AABB intersection, returns tmin
  bool ray_aabb_intersect(vec3 origin, vec3 inv_d, vec3 aabb_min, vec3 aabb_max, float t_max, out float tmin) {
    // vec3 inv_d = 1.0 / ray.direction.xyz;
    vec3 t0s   = (aabb_min - origin) * inv_d;
    vec3 t1s   = (aabb_max - origin) * inv_d;
    vec3 tsmall = min(t0s, t1s);
    vec3 tbig   = max(t0s, t1s);
    tmin        = max(max(tsmall.x, tsmall.y), tsmall.z);
    float tmax2 = min(min(tbig.x,   tbig.y),   tbig.z);
    return tmax2 >= max(tmin, T_MIN) && tmin < t_max;
  }

  // Interpolate normal at hit point
  vec3 triangle_normal(triangle_t tri, float u, float v) {
    vec3 n0 = tri.vertices[0].normal.xyz;
    vec3 n1 = tri.vertices[1].normal.xyz;
    vec3 n2 = tri.vertices[2].normal.xyz;
    return normalize((1.0 - u - v) * n0 + u * n1 + v * n2);
  }

  vec3 triangle_position(triangle_t tri, float u, float v) {
    vec3 p0 = tri.vertices[0].pos.xyz;
    vec3 p1 = tri.vertices[1].pos.xyz;
    vec3 p2 = tri.vertices[2].pos.xyz;
    return (1.0 - u - v) * p0 + u * p1 + v * p2;
  }                        
                         
  hit_t bvh_traverse(ray_t ray) {
    hit_t closest;
    closest.hit          = false;
    closest.t            = T_MAX;
    closest.triangle_idx = -1;

    vec3 origin  = ray.origin.xyz;  
    vec3 inv_dir = 1.0 / ray.direction.xyz;  

    int stack[STACK_SIZE];
    int stack_ptr = 0;
    stack[stack_ptr++] = 0; // push root

    while (stack_ptr > 0) {
      int node_idx = stack[--stack_ptr]; // pop
      bvh_node_t node = bvh_nodes[node_idx];

      vec4 packed_0 = node.packed_0;
      vec4 packed_1 = node.packed_1;

      // unpack min/max
      vec3 aabb_min = packed_0.xyz;
      vec3 aabb_max = packed_1.xyz;

      // unpack children
      uint children = floatBitsToUint(packed_0.w);
      int left_idx  = int(children & 0xFFFFu);
      int right_idx = int(children >> 16);

      // unpack leaf data
      uint leaf_data = floatBitsToUint(packed_1.w);
      int node_tri_idx  = int(leaf_data & 0x0FFFFFFFu);
      int num_tris = int(leaf_data >> 28);

      // is it a leaf?
      bool is_leaf = num_tris > 0;

      // AABB test — early-out if farther than current best hit
      float tmin;
      if (!ray_aabb_intersect(origin, inv_dir, aabb_min, aabb_max, closest.t, tmin))
        continue;

      if (is_leaf) {
        // Leaf node
        for (int i = 0; i < num_tris; ++i) {
          int tri_idx = node_tri_idx + i;
          float t, u, v;

          // if (ray_triangle_intersect(ray, triangles[tri_idx], t, u, v)) {
          //   if (t < closest.t) {
          //     closest.t            = t;
          //     closest.u            = u;
          //     closest.v            = v;
          //     closest.triangle_idx = tri_idx;
          //     closest.hit          = true;
          //   }
          // }

          if (ray_triangle_intersect(ray, triangles[tri_idx], t, u, v)) {
            if (t < closest.t) {
              closest.t            = t;
              closest.u            = u;
              closest.v            = v;
              closest.triangle_idx = tri_idx;
              closest.hit          = true;
            }
          }

        }
    } else {
        // Interior node — push children
        // Push the farther child first so the nearer child is
        // processed first (better early-out performance).
        float tmin_l, tmin_r;

        // bool hit_l = (node.left  >= 0) 
        //   && ray_aabb_intersect(ray, bvh_nodes[node.left].aabb,  closest.t, tmin_l);
        // bool hit_r = (node.right >= 0) 
        //   && ray_aabb_intersect(ray, bvh_nodes[node.right].aabb, closest.t, tmin_r);

        bool hit_l = false;
        if(left_idx >= 0){
          bvh_node_t left_node = bvh_nodes[left_idx];
          vec4 l_packed_0 = left_node.packed_0;
          vec4 l_packed_1 = left_node.packed_1;
          vec3 l_aabb_min = l_packed_0.xyz;
          vec3 l_aabb_max = l_packed_1.xyz;
          hit_l = ray_aabb_intersect(origin, inv_dir, l_aabb_min, l_aabb_max, closest.t, tmin_l);
        }

        bool hit_r = false;
        if(right_idx >= 0){
          bvh_node_t right_node = bvh_nodes[right_idx];
          vec4 r_packed_0 = right_node.packed_0;
          vec4 r_packed_1 = right_node.packed_1;
          vec3 r_aabb_min = r_packed_0.xyz;
          vec3 r_aabb_max = r_packed_1.xyz;
          hit_r = ray_aabb_intersect(origin, inv_dir, r_aabb_min, r_aabb_max, closest.t, tmin_r);
        }


        if (hit_l && hit_r) {
          // push farther first
          if (tmin_l < tmin_r) {
            if (stack_ptr < STACK_SIZE - 2) stack[stack_ptr++] = right_idx;
            if (stack_ptr < STACK_SIZE - 1) stack[stack_ptr++] = left_idx;
          } else {
            if (stack_ptr < STACK_SIZE - 2) stack[stack_ptr++] = left_idx;
            if (stack_ptr < STACK_SIZE - 1) stack[stack_ptr++] = right_idx;
          }
        } else if (hit_l) {
          if (stack_ptr < STACK_SIZE - 1) stack[stack_ptr++] = left_idx;
        } else if (hit_r) {
          if (stack_ptr < STACK_SIZE - 1) stack[stack_ptr++] = right_idx;
        }
      }
    }

    return closest;
  }                        

  int bvh_traverse_count(ray_t ray) {
    int visits = 0;
    int stack[STACK_SIZE];
    int stack_ptr = 0;
    stack[stack_ptr++] = 0;

    vec3 origin  = ray.origin.xyz;  
    vec3 inv_dir = 1.0 / ray.direction.xyz;  

    while (stack_ptr > 0) {
      int node_idx = stack[--stack_ptr];
      bvh_node_t node = bvh_nodes[node_idx];

      vec4 packed_0 = node.packed_0;
      vec4 packed_1 = node.packed_1;

      // unpack min/max
      vec3 aabb_min = packed_0.xyz;
      vec3 aabb_max = packed_1.xyz;

      // unpack children
      uint children = floatBitsToUint(packed_0.w);
      int left_idx  = int(children & 0xFFFFu);
      int right_idx = int(children >> 16);

      // unpack leaf data
      uint leaf_data = floatBitsToUint(packed_1.w);
      int node_tri_idx  = int(leaf_data & 0x0FFFFFFFu);
      int num_tris = int(leaf_data >> 28);

      // is it a leaf?
      bool is_leaf = num_tris > 0;

      float tmin;
      if (!ray_aabb_intersect(origin, inv_dir, aabb_min, aabb_max, T_MAX, tmin))
          continue;

      visits++; // only count nodes the ray actually enters

      if (num_tris > 0) {
        // leaf
      } else {
        if (left_idx >= 0) stack[stack_ptr++] = left_idx;
        if (right_idx >= 0) stack[stack_ptr++] = right_idx;
      }
    }
    return visits;
  }
                       
                         
  // ███████  █████  ███    ███ ██████  ██      ██ ███    ██  ██████  
  // ██      ██   ██ ████  ████ ██   ██ ██      ██ ████   ██ ██       
  // ███████ ███████ ██ ████ ██ ██████  ██      ██ ██ ██  ██ ██   ███ 
  //      ██ ██   ██ ██  ██  ██ ██      ██      ██ ██  ██ ██ ██    ██ 
  // ███████ ██   ██ ██      ██ ██      ███████ ██ ██   ████  ██████  

  // Cosine-weighted hemisphere sample (around +Z)
  vec3 cosine_hemisphere(vec2 xi) {
    float phi      = TWO_PI * xi.x;
    float cos_theta = sqrt(1.0 - xi.y);
    float sin_theta = sqrt(xi.y);
    return vec3(cos(phi) * sin_theta, sin(phi) * sin_theta, cos_theta);
  }

  // Build orthonormal basis from a normal
  void build_onb(vec3 n, out vec3 tangent, out vec3 bitangent) {
    vec3 up    = abs(n.y) < 0.999 ? vec3(0, 1, 0) : vec3(1, 0, 0);
    tangent    = normalize(cross(up, n));
    bitangent  = cross(n, tangent);
  }

  // Transform local sample to world space
  vec3 to_world(vec3 local_dir, vec3 n, vec3 t, vec3 b) {
    return normalize(local_dir.x * t + local_dir.y * b + local_dir.z * n);
  }

  // GGX / Trowbridge-Reitz NDF
  float ggx_ndf(float n_dot_h, float roughness) {
    float a  = roughness * roughness;
    float a2 = a * a;
    float d  = n_dot_h * n_dot_h * (a2 - 1.0) + 1.0;
    return a2 / (PI * d * d);
  }

  // Smith GGX geometry term (one side)
  float smith_g1(float n_dot_v, float roughness) {
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    return n_dot_v / (n_dot_v * (1.0 - k) + k);
  }

  // Fresnel-Schlick
  vec3 fresnel_schlick(float cos_theta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cos_theta, 0.0, 1.0), 5.0);
  }

  // Sample GGX microfacet normal (importance sampled)
  vec3 sample_ggx_half_vector(vec2 xi, float roughness) {
    float a       = roughness * roughness;
    float phi     = TWO_PI * xi.x;
    float cos_theta = sqrt((1.0 - xi.y) / (1.0 + (a * a - 1.0) * xi.y));
    float sin_theta = sqrt(max(0.0, 1.0 - cos_theta * cos_theta));
    return vec3(cos(phi) * sin_theta, sin(phi) * sin_theta, cos_theta);
  }

  float tent(float x) {
    x = x * 2.0;
    return x < 1.0 ? sqrt(x) - 1.0 : 1.0 - sqrt(2.0 - x);
  }

  // ██████   █████  ██    ██     ████████ ██████   █████   ██████ ██ ███    ██  ██████  
  // ██   ██ ██   ██  ██  ██         ██    ██   ██ ██   ██ ██      ██ ████   ██ ██       
  // ██████  ███████   ████          ██    ██████  ███████ ██      ██ ██ ██  ██ ██   ███ 
  // ██   ██ ██   ██    ██           ██    ██   ██ ██   ██ ██      ██ ██  ██ ██ ██    ██ 
  // ██   ██ ██   ██    ██           ██    ██   ██ ██   ██  ██████ ██ ██   ████  ██████  

  ray_t get_camera_ray(ivec2 pixel, ivec2 image_size) {
    // vec2 jitter = vec2(0.0); 
    // vec2 jitter = rand2() - 0.5; // box filter
    vec2 jitter = vec2(tent(rand_float()), tent(rand_float()));

    // Normalized screen pixel coordinate
    vec2 uv = (vec2(pixel) + jitter) / vec2(image_size);   
    uv = uv * 2.0 - 1.0; // Remapped -1 to 1
    uv.x *= camera.aspect; // Correct aspect for square pixels

    // Virtual plane that fits in front of the camera
    // The half height is tan(fov/2)
    // Larger fov = rays spread out more
    float scale = tan(radians(camera.fov) * 0.5);
    uv *= scale;

    // Offset the camera forward vector by our screen pixel uv coordinate
    vec3 direction = normalize(
      camera.forward.xyz + uv.x * camera.right.xyz + uv.y * camera.up.xyz
    );

    ray_t ray;
    ray.origin = camera.position;
    ray.direction = vec4(direction, 0.0);

    return ray;
  }

  ray_t get_camera_ray(ivec2 pixel, ivec2 image_size, uint sample_idx, uint total_samples) {
    // vec2 jitter = vec2(0.0); 
    // vec2 jitter = rand2() - 0.5; // box filter
    // vec2 jitter = vec2(tent(rand_float()), tent(rand_float()));
    vec2 jitter = vec2(0);

    // Stratified: divide pixel into grid cells
    uint N = uint(sqrt(float(total_samples))); // e.g. 4 samples -> 2x2 grid
    uint sx = sample_idx % N;
    uint sy = sample_idx / N;
    jitter = (vec2(sx, sy) + rand2()) / float(N) - 0.5;

    // Normalized screen pixel coordinate
    vec2 uv = (vec2(pixel) + jitter) / vec2(image_size);   
    uv = uv * 2.0 - 1.0; // Remapped -1 to 1
    uv.x *= camera.aspect; // Correct aspect for square pixels

    // Virtual plane that fits in front of the camera
    // The half height is tan(fov/2)
    // Larger fov = rays spread out more
    float scale = tan(radians(camera.fov) * 0.5);
    uv *= scale;

    // Offset the camera forward vector by our screen pixel uv coordinate
    vec3 direction = normalize(
      camera.forward.xyz + uv.x * camera.right.xyz + uv.y * camera.up.xyz
    );

    ray_t ray;
    ray.origin = camera.position;
    ray.direction = vec4(direction, 0.0);

    return ray;
  }

  path_result_t path_trace(ray_t ray){
    path_result_t result;
    result.radiance = vec3(0.0);
    result.normal   = vec3(0.0);
    result.depth    = -1.0;

    // The final color/light that reaches the camera
    vec3 radiance = vec3(0.0);

    // How mutch the path contributes to the color
    // As energy gets absorbed by surfaces, the throughput decreases
    vec3 throughput = vec3(1.0); 

    for(uint i = 0; i < max_bounces; ++i){
      // Traverse ray by checking BVH intersections
      hit_t hit = bvh_traverse(ray);

      if (!hit.hit) {
        // Sun disc
        vec3  sun_dir       = normalize(vec3(0.5, 1.0, 0.3));
        float sun_dot       = max(dot(ray.direction.xyz, sun_dir), 0.0);
        float sun           = pow(sun_dot, 128.0); // sharp disc
        vec3  sun_color     = vec3(10.0, 9.0, 7.0) * sun;

        // The ray has hit the skybox
        // The skybox is a simple gradient for now
        float t_sky  = clamp(normalize(ray.direction.xyz).y * 0.5 + 0.5, 0.0, 1.0);
        // vec3 sky    = mix(vec3(1.0, 1.0, 1.0), vec3(0.4, 0.6, 1.0), t_sky);
        // radiance   += throughput * sky * 1.5;

        float y       = normalize(ray.direction.xyz).y;
        vec3 ground  = vec3(0.05, 0.15, 0.3); 
        vec3 horizon = vec3(0.1, 0.4, 0.7);
        vec3 zenith  = vec3(0.7,  0.9,  1.0);

        float t_upper = smoothstep(0.0, 1.0, clamp(y, 0.0, 1.0));
        float t_lower = smoothstep(0.0, 1.0, clamp(-y, 0.0, 1.0));

        vec3 sky = y > 0.0
            ? mix(horizon, zenith, t_upper)
            : mix(horizon, ground, t_lower);

        // radiance += throughput * sky;
        radiance += throughput * (sky + sun_color);

        break; // Stop checking for extra bounces

      } else {
        triangle_t tri = triangles[hit.triangle_idx];

        // Capture gbuffer data on first hit only
        if (i == 0) {
          triangle_t tri = triangles[hit.triangle_idx];
          vec3 geom_n = normalize(cross(
              tri.vertices[1].pos.xyz - tri.vertices[0].pos.xyz,
              tri.vertices[2].pos.xyz - tri.vertices[0].pos.xyz
          ));
          vec3 wo = -normalize(ray.direction.xyz);
          if (dot(geom_n, wo) < 0.0) geom_n = -geom_n;

          result.normal = geom_n;
          result.depth  = hit.t;
        }

        // int mat_idx    = triangle_materials[hit.triangle_idx];
        // material_t mat = materials[mat_idx];

        vec3 hit_pos = triangle_position(tri, hit.u, hit.v);
        // vec3 n       = triangle_normal(tri, hit.u, hit.v);
        vec3 wo      = -normalize(ray.direction.xyz);
        // if (dot(n, wo) < 0.0) n = -n;

        vec3 geom_n = normalize(cross(
          tri.vertices[1].pos.xyz - tri.vertices[0].pos.xyz,
          tri.vertices[2].pos.xyz - tri.vertices[0].pos.xyz
        ));

        // Ensure geometric normal faces the ray
        if (dot(geom_n, wo) < 0.0) geom_n = -geom_n;

        vec3 tangent, bitangent;
        build_onb(geom_n, tangent, bitangent);

        vec3 local_wi = cosine_hemisphere(rand2());
        vec3 wi       = to_world(local_wi, geom_n, tangent, bitangent);

        // vec3 albedo = mat.albedo.rgb;

        float cos_theta = dot(geom_n, wi);
        if (cos_theta < 1e-4) break;

        vec3 albedo = vec3(0.5);
        // throughput *= albedo * cos_theta; 
        throughput *= albedo; 

        if (i > 0) {
          float p_survive = min(max(throughput.r, max(throughput.g, throughput.b)), 0.95);
          if (rand_float() > p_survive) break;
          throughput /= p_survive;
        }

        // Advance the ray

        // ray.origin    = vec4(hit_pos + n * 1e-3, 0.0);
        // ray.direction = vec4(wi, 0.0);

        // Offset origin along GEOMETRIC normal
        // ray.origin = vec4(hit_pos + geom_n * 1e-3, 1.0);
        // But use SHADING normal for the BRDF/bounce direction
        ray.direction = vec4(wi, 0.0);

        float offset = max(hit.t * 1e-4, 1e-4);
        ray.origin = vec4(hit_pos + geom_n * offset, 1.0);
      }
    }

    result.radiance = radiance;
    return result;
  }

  // ███    ███  █████  ██ ███    ██ 
  // ████  ████ ██   ██ ██ ████   ██ 
  // ██ ████ ██ ███████ ██ ██ ██  ██ 
  // ██  ██  ██ ██   ██ ██ ██  ██ ██ 
  // ██      ██ ██   ██ ██ ██   ████ 
  
  void main() {
    uint gid_x = gl_GlobalInvocationID.x;
    uint gid_y = gl_GlobalInvocationID.y;

    ivec2 image_size = imageSize(out_tex);
    if (gid_x >= uint(image_size.x) || gid_y >= uint(image_size.y)) return;

    ivec2 pixel = ivec2(gid_x, gid_y);

    rng_init(uvec2(pixel), frame_index);

    vec3 hdr = vec3(0.0);

    switch(render_mode){
      case 0:
        vec3 radiance = vec3(0.0);
        // vec3 first_normal = vec3(0.0);
        // float first_depth = -1.0;

        for (uint i = 0; i < samples_per_frame; ++i){
          ray_t ray = get_camera_ray(pixel, image_size, i, samples_per_frame);
          path_result_t result = path_trace(ray);
          radiance += result.radiance;

          // if (i == 0) {
          //   first_normal = result.normal;
          //   first_depth  = result.depth;
          // }
        }
        radiance /= float(samples_per_frame);

        vec4 prev     = imageLoad(accumulation_tex, pixel);
        float weight  = 1.0 / float(frame_index + 1);
        vec4 accum    = vec4(mix(prev.rgb, radiance, weight), 1.0);
        imageStore(accumulation_tex, pixel, accum);
        hdr = accum.rgb;

        // float store_depth = (first_depth > 0.0) ? first_depth : 1e10;
        // imageStore(gbuffer_tex, pixel, vec4(first_normal, store_depth));

        imageStore(out_tex, pixel, vec4(hdr, 1.0));

        break;
      case 1:
        ray_t ray = get_camera_ray(pixel, image_size);
        float heat = float(bvh_traverse_count(ray)) / 64.0; // normalize to expected max
        hdr = mix(vec3(0,0,1), vec3(1,0,0), clamp(heat, 0.0, 1.0));

        imageStore(out_tex, pixel, vec4(hdr, 1.0));
        break;
    }

    // sphere at (0, 0, -5), radius 1
    // ray_t ray = get_camera_ray(pixel, image_size);
    // vec3  oc = ray.origin.xyz - vec3(0, 0, -5);
    // vec3  d  = ray.direction.xyz;
    // float a  = dot(d, d);
    // float b  = 2.0 * dot(oc, d);
    // float c  = dot(oc, oc) - 1.0;
    // float disc = b*b - 4.0*a*c;
    //
    // vec4 col = vec4(0.1, 0.1, 0.1, 1.0); // background
    // if (disc >= 0.0) {
    //     float t = (-b - sqrt(disc)) / (2.0*a);
    //     if (t > 0.0) {
    //         vec3 hit_pos = ray.origin.xyz + t * d;
    //         vec3 normal  = normalize(hit_pos - vec3(0, 0, -5));
    //         col = vec4(normal * 0.5 + 0.5, 1.0); // normal as color
    //     }
    // }
    // vec3 hdr = vec3(col.rgb);

    // Normalized screen pixel coordinate
    // vec2 jitter = vec2(0.0); 
    // vec2 uv = (vec2(pixel) + jitter) / vec2(image_size);   
    // uv = uv * 2.0 - 1.0; // Remapped -1 to 1
    // uv.x *= camera.aspect; // Correct aspect for square pixels
    // vec3 hdr = vec3(uv, 0);

    // vec3 radiance = vec3(0.0);
    // for (uint i = 0; i < samples_per_frame; ++i){
    //   ray_t ray = get_camera_ray(pixel, image_size);
    //   vec3 dir  = normalize(ray.direction.xyz);
    //   // remap [-1,1] to [0,1] so negatives don't go black
    //   radiance = dir * 0.5 + 0.5;
    //   // radiance += path_trace(ray);
    // }
    // radiance /= float(samples_per_frame);
    // vec3 hdr = radiance;
  }
  )",
    .images =
      {
        [0] =
          {
            .stage     = GFX_STAGE_COMPUTE,
            .glsl_name = "accumulation_tex",
          },
        [1] =
          {
            .stage     = GFX_STAGE_COMPUTE,
            .glsl_name = "gbuffer_tex",
          },
        [2] =
          {
            .stage     = GFX_STAGE_COMPUTE,
            .glsl_name = "out_tex",
          },
      },
    .storage_buffers =
      {
        [0] = {.stage = GFX_STAGE_COMPUTE, .access = GFX_READ_ONLY},
        [1] = {.stage = GFX_STAGE_COMPUTE, .access = GFX_READ_ONLY},
      },
    .uniform_blocks =
      {
        [0] = {.stage = GFX_STAGE_COMPUTE, .size = sizeof(gpu_camera_t)},
        [1] = {.stage = GFX_STAGE_COMPUTE, .size = sizeof(gpu_frame_t)},
      },
  });

  gfx_pipeline compute_pipeline = gfx_make_pipeline(&(gfx_pipeline_desc){
    .is_compute = true,
    .shader     = compute_shader,
  });

  gfx_shader denoise_shader = gfx_make_shader(&(gfx_shader_desc){
    .vert = R"(#version 460 core
layout (location = 0) in vec3 v_pos;
layout (location = 1) in vec2 v_texcoord0;
out vec2 uv;
void main()
{
   gl_Position = vec4(v_pos.x, v_pos.y, v_pos.z, 1.0);
   uv          = v_texcoord0;
})",

    .frag = R"(#version 460 core
uniform sampler2D color;
uniform sampler2D gbuffer;
in  vec2 uv;
out vec4 frag_color;

layout(std140, binding = 0) uniform denoiser_uniforms {
  int step_width;
};

// float c_phi = 0.1;  // color weight
// float n_phi = 0.01; // normal weight  
// float p_phi = 0.5;  // position weight

float c_phi = 0.3;   // tighter color — preserve more detail
float n_phi = 0.1;    // looser normal — dragon has smooth curved surfaces
float p_phi = 0.5;    // tighter depth — sharper silhouettes

vec3 atrous_filter(sampler2D color_tex, sampler2D normal_tex, vec2 uv, vec2 texel) {
  vec3  center_color  = texture(color_tex,  uv).rgb;
  vec4  center_normal = texture(normal_tex, uv);     // w = depth
  
  // Reconstruct center world position from depth + ray direction
  // (or store position directly in gbuffer)

  vec3  sum    = vec3(0.0);
  float weight = 0.0;

  // 5x5 kernel with À-Trous offsets
  int kernel[5] = int[](-2, -1, 0, 1, 2);
  float h[5]    = float[](1.0/16.0, 4.0/16.0, 6.0/16.0, 4.0/16.0, 1.0/16.0);

  for (int i = 0; i < 5; i++) {
    for (int j = 0; j < 5; j++) {
      vec2 offset    = vec2(kernel[i], kernel[j]) * float(step_width) * texel;
      vec2 sample_uv = uv + offset;
      
      vec3 sample_color  = texture(color_tex,  sample_uv).rgb;
      vec4 sample_normal = texture(normal_tex, sample_uv);
      
      // Color weight
      vec3  c_diff  = center_color - sample_color;
      // float c_dist2 = dot(c_diff, c_diff);
      // float c_w     = exp(-c_dist2 / c_phi);
      
      // Use variance-aware weight:
      float c_luma    = dot(center_color, vec3(0.2126, 0.7152, 0.0722));
      float c_dist2   = dot(c_diff, c_diff);
      // float c_w       = exp(-c_dist2 / (c_phi * max(c_luma * c_luma, 0.01)));      
      float c_w = exp(-c_dist2 / (c_phi * max(c_luma, 0.1)));  // not squared, higher floor

      // Normal weight (decoded from [0,1])
      vec3  n_diff  = center_normal.xyz - sample_normal.xyz;
      float n_dist2 = dot(n_diff, n_diff);
      float n_w     = exp(-n_dist2 / n_phi);
      
      // Depth weight
      // float d_diff  = center_normal.w - sample_normal.w;
      // float d_w     = exp(-(d_diff * d_diff) / p_phi);

      float d_diff = (center_normal.w - sample_normal.w) / (center_normal.w + 1e-2);
      float d_w    = exp(-(d_diff * d_diff) / p_phi);
      
      float w = c_w * n_w * d_w * h[i] * h[j];
      sum    += sample_color * w;
      weight += w;
    }
  }

  return sum / max(weight, 1e-6);
}

void main() {
    vec2 texel = 1.0 / vec2(textureSize(color, 0));
    vec3 denoised = atrous_filter(color, gbuffer, uv, texel);
    frag_color = vec4(denoised, 1.0);
})",

    .attributes =
      {
        [0] = {.glsl_name = "v_pos", .format = GFX_VERTEX_FORMAT_VEC3},
        [1] = {.glsl_name = "v_texcoord0", .format = GFX_VERTEX_FORMAT_VEC2},
      },
    .texture_samplers =
      {
        [0] =
          {
            .glsl_name    = "color",
            .stage        = GFX_STAGE_FRAGMENT,
            .view_slot    = 0,
            .sampler_slot = 0,
          },
        [1] =
          {
            .glsl_name    = "gbuffer",
            .stage        = GFX_STAGE_FRAGMENT,
            .view_slot    = 1,
            .sampler_slot = 1,
          },
      },
    .uniform_blocks[0] =
      {
        .stage = GFX_STAGE_FRAGMENT,
        .size  = sizeof(denoise_uniforms_t),
      },
  });

  gfx_pipeline denoise_pipeline = gfx_make_pipeline(&(gfx_pipeline_desc){
    .shader = denoise_shader,
    .attributes =
      {
        [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
        [1] = {.format = GFX_VERTEX_FORMAT_VEC2},
      },
    .primitive = GFX_PRIMITIVE_TRIANGLES,
    .colors[0] =
      {
        .pixel_format = GFX_PIXELFORMAT_RGBA32F,
        .blend        = {.enabled = false},
      },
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
    .vert = R"(#version 460 core
layout (location = 0) in vec3 v_pos;
layout (location = 1) in vec2 v_texcoord0;
out vec2 uv;
void main()
{
   gl_Position = vec4(v_pos.x, v_pos.y, v_pos.z, 1.0);
   uv          = v_texcoord0;
})",
    .frag = R"(#version 460 core
uniform sampler2D color_tex;
in  vec2 uv;
out vec4 frag_color;

vec3 agxDefaultContrastApprox(vec3 x) {
   vec3 x2 = x * x;
   vec3 x4 = x2 * x2;
   return 15.5      * x4 * x2
        - 40.14    * x4 * x
        + 31.96    * x4
        - 6.868    * x2 * x
        + 0.4298   * x2
        + 0.1191   * x
        - 0.00232;
}

vec3 agx(vec3 val) {
   const mat3 agx_mat = mat3(
       0.842479062253094,  0.0423282422610123, 0.0423756549057051,
       0.0784335999999992, 0.878468636469772,  0.0784336,
       0.0792237451477643, 0.0791661274605434, 0.879142973793104);
   val = agx_mat * val;
   val = clamp(log2(max(val, 1e-10)), -12.47393, 4.026069);
   val = (val + 12.47393) / (4.026069 + 12.47393);
   return agxDefaultContrastApprox(val);
}

vec3 agxLook(vec3 val) {
   return val;

   const vec3  slope      = vec3(1.1, 1.05, 0.95);
   const vec3  power      = vec3(1.1);
   const float saturation = 1.3;
   val                    = val * slope;
   val                    = pow(max(val, 0.0), power);
   float luma             = dot(val, vec3(0.2126, 0.7152, 0.0722));
   val                    = mix(vec3(luma), val, saturation);
   return val;
}

vec3 agxEotf(vec3 val) {
   const mat3 agx_mat_inv = mat3(
        1.19687900512017,   -0.0528968517574562, -0.0529716355144438,
       -0.0980208811401368,  1.15190312990417,   -0.0980434501171241,
       -0.0990297440797205, -0.0989611768448433,  1.15107367264116);
   val = agx_mat_inv * val;
   return max(val, 0.0);
}

vec3 pq_encode(vec3 linear) {
    const float m1 = 0.1593017578125;
    const float m2 = 78.84375;
    const float c1 = 0.8359375;
    const float c2 = 18.8515625;
    const float c3 = 18.6875;
    vec3 Lp = pow(linear / 10000.0, vec3(m1));
    return pow((c1 + c2 * Lp) / (1.0 + c3 * Lp), vec3(m2));
}

void main() {
   float exposure  = 1.0;
   vec3 hdr        = texture(color_tex, uv).rgb * exposure;

   // True HDR
   // Scale to nits (assuming 1.0 = 100 nits)
   // float peak_nits = 1000.0;
   // hdr *= 100.0;
   // hdr = clamp(hdr, 0.0, peak_nits);
   // vec3 encoded = pq_encode(hdr);
   // frag_color = vec4(encoded, 1.0);

   // sRGB
   vec3 tonemapped = agxEotf(agxLook(agx(hdr)));
   vec3 srgb       = pow(tonemapped, vec3(1.0/2.2));
   frag_color      = vec4(srgb, 1.0);
})",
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

  gfx_swapchain swapchain = {
    .opengl = {.framebuffer = 0},
  };

  double t0 = get_time_seconds();

  int tab_pressed_last_frame   = GLFW_RELEASE;
  int space_pressed_last_frame = GLFW_RELEASE;
  int camera_mode              = 0;
  int num_camera_modes         = 2;
  int render_mode              = 0;
  int num_render_modes         = 2;
  int frame_index              = 0;

  srand(time(NULL));

  while (!glfwWindowShouldClose(window)) {
    double t1 = get_time_seconds();
    double dt = t1 - t0;
    t0        = t1;

    int w, h;
    glfwGetFramebufferSize(window, &w, &h);

    int tab_state = glfwGetKey(window, GLFW_KEY_TAB);
    if (tab_state == GLFW_PRESS && tab_pressed_last_frame == GLFW_RELEASE) {
      camera_mode++;
      if (camera_mode >= num_camera_modes)
        camera_mode = 0;

      frame_index = 0;
    }
    tab_pressed_last_frame = tab_state;

    int enter_state = glfwGetKey(window, GLFW_KEY_SPACE);
    if (enter_state == GLFW_PRESS && space_pressed_last_frame == GLFW_RELEASE) {
      render_mode++;
      if (render_mode >= num_render_modes) {
        render_mode = 0;
      }
      frame_index = 0;
    }
    space_pressed_last_frame = enter_state;

    cam_state_t cam_state = {0};

    switch (camera_mode) {
    case 0:
      cam_state = get_orbit_camera_state(window, w, h, dt);
      glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
      break;
    case 1:
      cam_state = get_fps_camera_state(window, w, h, dt);
      glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
      break;
    }

    if (cam_state.changed) {
      frame_index = 0;
    }

    // Global illumination path trace pass
    gfx_pass compute_pass = {.is_compute = true};
    gfx_begin_pass(&compute_pass);
    gfx_use_pipeline(&compute_pipeline);
    gfx_use_render_bindings(&(gfx_bindings){
      .views[0]           = accumulation_image_readwrite_view,
      .views[1]           = gbuffer_image_write_view,
      .views[2]           = color_image_write_view,
      .storage_buffers[0] = gpu_triangles_ssbo,
      .storage_buffers[1] = gpu_bvh_nodes_ssbo,
    });
    gpu_camera_t gpu_cam = get_gpu_camera(cam_state);
    gfx_use_uniforms(0, &gpu_cam, sizeof(gpu_camera_t));
    gpu_frame_t gpu_frame = {
      .frame_index       = frame_index,
      .samples_per_frame = 8,
      .max_bounces       = 8,
      .render_mode       = render_mode,
      ._pad              = 0,
    };
    gfx_use_uniforms(1, &gpu_frame, sizeof(gpu_frame_t));
    gfx_dispatch((w + 15) / 16, (h + 15) / 16, 1);
    gfx_end_pass(&compute_pass);

    // // À-Trous denoise pass
    // int step_width = 1;
    // for (int i = 0; i < 5; i++) {
    //   bool even = (i % 2 == 0);
    //   // Read from: pass 0 reads color_image, then alternate a/b
    //   gfx_view read_view =
    //     (i == 0) ? color_texture_view
    //              : (even ? denoised_texture_view_b :
    //              denoised_texture_view_a);
    //
    //   // Write to: alternate a/b
    //   gfx_view write_attachment =
    //     even ? denoised_color_attachment_a : denoised_color_attachment_b;
    //
    //   gfx_pass denoise_pass = {
    //     .width        = w,
    //     .height       = h,
    //     .color_format = GFX_PIXELFORMAT_RGBA32F,
    //     .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
    //     .swapchain    = swapchain,
    //     .attachments =
    //       {
    //         .colors[0] = write_attachment,
    //       },
    //   };
    //   gfx_begin_pass(&denoise_pass);
    //   gfx_use_pipeline(&denoise_pipeline);
    //   gfx_use_bindings(&(gfx_bindings){
    //     .vertex_buffer = fullscreen_vertex_buffer,
    //
    //     .views[0]    = read_view,
    //     .samplers[0] = color_texture_sampler,
    //     .views[1]    = gbuffer_texture_view,
    //     .samplers[1] = gbuffer_texture_sampler,
    //   });
    //   denoise_uniforms_t denoise_uniforms = {
    //     .step_width = step_width,
    //   };
    //   gfx_use_uniforms(0, &denoise_uniforms, sizeof(denoise_uniforms_t));
    //   gfx_draw(0, 6, 1);
    //   gfx_end_pass(&denoise_pass);
    //
    //   step_width *= 2;
    // }

    // // Post-processing pass
    gfx_pass render_pass = {
      .width        = w,
      .height       = h,
      .color_format = GFX_PIXELFORMAT_RGBA32F,
      .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
      .swapchain    = swapchain,
    };
    gfx_begin_pass(&render_pass);
    gfx_use_pipeline(&post_processing_pipeline);
    gfx_use_render_bindings(&(gfx_bindings){
      .vertex_buffer = fullscreen_vertex_buffer,
      .views[0]      = color_texture_view,
      .samplers[0]   = color_texture_sampler,
    });
    gfx_draw(0, 6, 1);
    gfx_end_pass(&render_pass);

    gfx_flush();

    glfwSwapBuffers(window);
    glfwPollEvents();

    frame_index++;
  }

  gfx_shut();

  glfwDestroyWindow(window);
  glfwTerminate();
  exit(EXIT_SUCCESS);
} // end of "main"
