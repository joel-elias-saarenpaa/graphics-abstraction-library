#include <assert.h>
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
// #include <assimp/material.h>

static float cam_yaw   = 0.0f;
static float cam_pitch = 0.0f;

// static float cam_distance          = 800.0f;
// static float original_cam_distance = 800.0f;
// static float cam_distance_target   = 800.0f;
// static vec3_t original_cam_target  = {278.0f, 273.0f, 279.6f};
// static vec3_t cam_target           = {278.0f, 273.0f, 279.6f};

static float cam_distance          = 2.0f;
static float original_cam_distance = 2.0f;
static float cam_distance_target   = 2.0f;
static vec3_t original_cam_target  = {0, 0.7f, 0};
static vec3_t cam_target           = {0, 0.7f, 0};

static double last_mouse_x = 0, last_mouse_y = 0;
static bool dragging_orbit = false;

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
  // int triangle_idx;
  // int num_triangles;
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
  vec3_t pos;
  vec3_t forward;
  mat44_t view;
  mat44_t proj;
} cam_state_t;

typedef struct {
  mat44_t view;
  mat44_t proj;
} cam_uniforms_t;

typedef struct {
  mat44_t view;
  mat44_t proj;
} bvh_visualization_vert_unforms_t;

typedef struct {
  int depth;
  int max_depth;
  int num_tris;
} bvh_visualization_frag_unforms_t;

// Cornell Box geometry

// clang-format off

// Each triangle is 9 floats: v0(xyz) v1(xyz) v2(xyz)
// Quads are split into 2 triangles (0,1,2) and (0,2,3)
// Material indices: 0=white, 1=green, 2=red, 3=light

// Helper macro: quad (4 vertices) -> 2 triangles
// Layout per row: x0,y0,z0, x1,y1,z1, x2,y2,z2, x3,y3,z3
// Triangle 1: v0,v1,v2  Triangle 2: v0,v2,v3


// Total vertices: 96 (32 triangles x 3 vertices)
// Normals are precalculated face normals
static const vertex_t cornell_box_vertices[] = {
  // // FLOOR (mat=0)
  // {.pos={552.8f,0.0f,  0.0f}, .normal={0.000000f, 1.000000f,  0.000000f}}, // tri1
  // {.pos={  0.0f,0.0f,  0.0f}, .normal={0.000000f, 1.000000f,  0.000000f}},
  // {.pos={  0.0f,0.0f,559.2f}, .normal={0.000000f, 1.000000f,  0.000000f}},
  // {.pos={  0.0f,0.0f,559.2f}, .normal={0.000000f, 1.000000f,  0.000000f}}, // tri2
  // {.pos={549.6f,0.0f,559.2f}, .normal={0.000000f, 1.000000f,  0.000000f}},
  // {.pos={552.8f,0.0f,  0.0f}, .normal={0.000000f, 1.000000f,  0.000000f}},
  //
  // // LIGHT (mat=3)
  // {.pos={343.0f,548.8f,227.0f}, .normal={0.000000f,-1.000000f, 0.000000f}}, // tri1
  // {.pos={343.0f,548.8f,332.0f}, .normal={0.000000f,-1.000000f, 0.000000f}},
  // {.pos={213.0f,548.8f,332.0f}, .normal={0.000000f,-1.000000f, 0.000000f}},
  // {.pos={213.0f,548.8f,332.0f}, .normal={0.000000f,-1.000000f, 0.000000f}}, // tri2
  // {.pos={213.0f,548.8f,227.0f}, .normal={0.000000f,-1.000000f, 0.000000f}},
  // {.pos={343.0f,548.8f,227.0f}, .normal={0.000000f,-1.000000f, 0.000000f}},
  //
  // // CEILING (mat=0)
  // {.pos={556.0f,548.8f,  0.0f}, .normal={0.000000f,-1.000000f, 0.000000f}}, // tri1
  // {.pos={556.0f,548.8f,559.2f}, .normal={0.000000f,-1.000000f, 0.000000f}},
  // {.pos={  0.0f,548.8f,559.2f}, .normal={0.000000f,-1.000000f, 0.000000f}},
  // {.pos={  0.0f,548.8f,559.2f}, .normal={0.000000f,-1.000000f, 0.000000f}}, // tri2
  // {.pos={  0.0f,548.8f,  0.0f}, .normal={0.000000f,-1.000000f, 0.000000f}},
  // {.pos={556.0f,548.8f,  0.0f}, .normal={0.000000f,-1.000000f, 0.000000f}},
  //
  // // BACK WALL (mat=0)
  // {.pos={549.6f,  0.0f,559.2f}, .normal={0.000000f, 0.000000f,-1.000000f}}, // tri1
  // {.pos={  0.0f,  0.0f,559.2f}, .normal={0.000000f, 0.000000f,-1.000000f}},
  // {.pos={  0.0f,548.8f,559.2f}, .normal={0.000000f, 0.000000f,-1.000000f}},
  // {.pos={  0.0f,548.8f,559.2f}, .normal={0.000000f, 0.000000f,-1.000000f}}, // tri2
  // {.pos={556.0f,548.8f,559.2f}, .normal={0.000000f, 0.000000f,-1.000000f}},
  // {.pos={549.6f,  0.0f,559.2f}, .normal={0.000000f, 0.000000f,-1.000000f}},
  //
  // // RIGHT WALL (green, mat=1)
  // {.pos={0.0f,  0.0f,559.2f}, .normal={1.000000f, 0.000000f, 0.000000f}}, // tri1
  // {.pos={0.0f,  0.0f,  0.0f}, .normal={1.000000f, 0.000000f, 0.000000f}},
  // {.pos={0.0f,548.8f,  0.0f}, .normal={1.000000f, 0.000000f, 0.000000f}},
  // {.pos={0.0f,548.8f,  0.0f}, .normal={1.000000f, 0.000000f, 0.000000f}}, // tri2
  // {.pos={0.0f,548.8f,559.2f}, .normal={1.000000f, 0.000000f, 0.000000f}},
  // {.pos={0.0f,  0.0f,559.2f}, .normal={1.000000f, 0.000000f, 0.000000f}},
  //
  // // LEFT WALL (red, mat=2)
  // {.pos={552.8f,  0.0f,  0.0f}, .normal={-0.999916f, 0.011661f,-0.005722f}}, // tri1
  // {.pos={549.6f,  0.0f,559.2f}, .normal={-0.999916f, 0.011661f,-0.005722f}},
  // {.pos={556.0f,548.8f,559.2f}, .normal={-0.999916f, 0.011661f,-0.005722f}},
  // {.pos={556.0f,548.8f,559.2f}, .normal={-0.999983f, 0.005831f, 0.000000f}}, // tri2
  // {.pos={556.0f,548.8f,  0.0f}, .normal={-0.999983f, 0.005831f, 0.000000f}},
  // {.pos={552.8f,  0.0f,  0.0f}, .normal={-0.999983f, 0.005831f, 0.000000f}},

  // SHORT BLOCK top (mat=0)
  {.pos={130.0f,165.0f, 65.0f}, .normal={0.000000f, 1.000000f, 0.000000f}}, // tri1
  {.pos={ 82.0f,165.0f,225.0f}, .normal={0.000000f, 1.000000f, 0.000000f}},
  {.pos={240.0f,165.0f,272.0f}, .normal={0.000000f, 1.000000f, 0.000000f}},
  {.pos={240.0f,165.0f,272.0f}, .normal={0.000000f, 1.000000f, 0.000000f}}, // tri2
  {.pos={290.0f,165.0f,114.0f}, .normal={0.000000f, 1.000000f, 0.000000f}},
  {.pos={130.0f,165.0f, 65.0f}, .normal={0.000000f, 1.000000f, 0.000000f}},

  // SHORT BLOCK right (mat=0)
  {.pos={290.0f,  0.0f,114.0f}, .normal={0.953400f, 0.000000f, 0.301709f}}, // tri1
  {.pos={290.0f,165.0f,114.0f}, .normal={0.953400f, 0.000000f, 0.301709f}},
  {.pos={240.0f,165.0f,272.0f}, .normal={0.953400f, 0.000000f, 0.301709f}},
  {.pos={240.0f,165.0f,272.0f}, .normal={0.953400f, 0.000000f, 0.301709f}}, // tri2
  {.pos={240.0f,  0.0f,272.0f}, .normal={0.953400f, 0.000000f, 0.301709f}},
  {.pos={290.0f,  0.0f,114.0f}, .normal={0.953400f, 0.000000f, 0.301709f}},

  // SHORT BLOCK front (mat=0)
  {.pos={130.0f,  0.0f, 65.0f}, .normal={0.292826f, 0.000000f,-0.956166f}}, // tri1
  {.pos={130.0f,165.0f, 65.0f}, .normal={0.292826f, 0.000000f,-0.956166f}},
  {.pos={290.0f,165.0f,114.0f}, .normal={0.292826f, 0.000000f,-0.956166f}},
  {.pos={290.0f,165.0f,114.0f}, .normal={0.292826f, 0.000000f,-0.956166f}}, // tri2
  {.pos={290.0f,  0.0f,114.0f}, .normal={0.292826f, 0.000000f,-0.956166f}},
  {.pos={130.0f,  0.0f, 65.0f}, .normal={0.292826f, 0.000000f,-0.956166f}},

  // SHORT BLOCK left (mat=0)
  {.pos={ 82.0f,  0.0f,225.0f}, .normal={-0.957826f, 0.000000f,-0.287348f}}, // tri1
  {.pos={ 82.0f,165.0f,225.0f}, .normal={-0.957826f, 0.000000f,-0.287348f}},
  {.pos={130.0f,165.0f, 65.0f}, .normal={-0.957826f, 0.000000f,-0.287348f}},
  {.pos={130.0f,165.0f, 65.0f}, .normal={-0.957826f, 0.000000f,-0.287348f}}, // tri2
  {.pos={130.0f,  0.0f, 65.0f}, .normal={-0.957826f, 0.000000f,-0.287348f}},
  {.pos={ 82.0f,  0.0f,225.0f}, .normal={-0.957826f, 0.000000f,-0.287348f}},

  // SHORT BLOCK back (mat=0)
  {.pos={240.0f,  0.0f,272.0f}, .normal={-0.285121f, 0.000000f, 0.958492f}}, // tri1
  {.pos={240.0f,165.0f,272.0f}, .normal={-0.285121f, 0.000000f, 0.958492f}},
  {.pos={ 82.0f,165.0f,225.0f}, .normal={-0.285121f, 0.000000f, 0.958492f}},
  {.pos={ 82.0f,165.0f,225.0f}, .normal={-0.285121f, 0.000000f, 0.958492f}}, // tri2
  {.pos={ 82.0f,  0.0f,225.0f}, .normal={-0.285121f, 0.000000f, 0.958492f}},
  {.pos={240.0f,  0.0f,272.0f}, .normal={-0.285121f, 0.000000f, 0.958492f}},

  // TALL BLOCK top (mat=0)
  {.pos={423.0f,330.0f,247.0f}, .normal={0.000000f, 1.000000f, 0.000000f}}, // tri1
  {.pos={265.0f,330.0f,296.0f}, .normal={0.000000f, 1.000000f, 0.000000f}},
  {.pos={314.0f,330.0f,456.0f}, .normal={0.000000f, 1.000000f, 0.000000f}},
  {.pos={314.0f,330.0f,456.0f}, .normal={0.000000f, 1.000000f, 0.000000f}}, // tri2
  {.pos={472.0f,330.0f,406.0f}, .normal={0.000000f, 1.000000f, 0.000000f}},
  {.pos={423.0f,330.0f,247.0f}, .normal={0.000000f, 1.000000f, 0.000000f}},

  // TALL BLOCK right (mat=0)
  {.pos={423.0f,  0.0f,247.0f}, .normal={0.955649f, 0.000000f,-0.294508f}}, // tri1
  {.pos={423.0f,330.0f,247.0f}, .normal={0.955649f, 0.000000f,-0.294508f}},
  {.pos={472.0f,330.0f,406.0f}, .normal={0.955649f, 0.000000f,-0.294508f}},
  {.pos={472.0f,330.0f,406.0f}, .normal={0.955649f, 0.000000f,-0.294508f}}, // tri2
  {.pos={472.0f,  0.0f,406.0f}, .normal={0.955649f, 0.000000f,-0.294508f}},
  {.pos={423.0f,  0.0f,247.0f}, .normal={0.955649f, 0.000000f,-0.294508f}},

  // TALL BLOCK back (mat=0)
  {.pos={472.0f,  0.0f,406.0f}, .normal={0.301709f, 0.000000f, 0.953400f}}, // tri1
  {.pos={472.0f,330.0f,406.0f}, .normal={0.301709f, 0.000000f, 0.953400f}},
  {.pos={314.0f,330.0f,456.0f}, .normal={0.301709f, 0.000000f, 0.953400f}},
  {.pos={314.0f,330.0f,456.0f}, .normal={0.301709f, 0.000000f, 0.953400f}}, // tri2
  {.pos={314.0f,  0.0f,456.0f}, .normal={0.301709f, 0.000000f, 0.953400f}},
  {.pos={472.0f,  0.0f,406.0f}, .normal={0.301709f, 0.000000f, 0.953400f}},

  // TALL BLOCK left (mat=0)
  {.pos={314.0f,  0.0f,456.0f}, .normal={-0.956166f, 0.000000f, 0.292826f}}, // tri1
  {.pos={314.0f,330.0f,456.0f}, .normal={-0.956166f, 0.000000f, 0.292826f}},
  {.pos={265.0f,330.0f,296.0f}, .normal={-0.956166f, 0.000000f, 0.292826f}},
  {.pos={265.0f,330.0f,296.0f}, .normal={-0.956166f, 0.000000f, 0.292826f}}, // tri2
  {.pos={265.0f,  0.0f,296.0f}, .normal={-0.956166f, 0.000000f, 0.292826f}},
  {.pos={314.0f,  0.0f,456.0f}, .normal={-0.956166f, 0.000000f, 0.292826f}},

  // TALL BLOCK front (mat=0)
  {.pos={265.0f,  0.0f,296.0f}, .normal={-0.296209f, 0.000000f,-0.955123f}}, // tri1
  {.pos={265.0f,330.0f,296.0f}, .normal={-0.296209f, 0.000000f,-0.955123f}},
  {.pos={423.0f,330.0f,247.0f}, .normal={-0.296209f, 0.000000f,-0.955123f}},
  {.pos={423.0f,330.0f,247.0f}, .normal={-0.296209f, 0.000000f,-0.955123f}}, // tri2
  {.pos={423.0f,  0.0f,247.0f}, .normal={-0.296209f, 0.000000f,-0.955123f}},
  {.pos={265.0f,  0.0f,296.0f}, .normal={-0.296209f, 0.000000f,-0.955123f}},
};


// Per triangle
static const int cornell_box_material_indices[] = {
  0, 0,       // floor
  3, 3,       // light
  0, 0,       // ceiling
  0, 0,       // back wall
  1, 1,       // right wall (green)
  2, 2,       // left wall (red)
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // short block (5 faces x 2 tris)
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // tall block  (5 faces x 2 tris)
};

// Total triangles
static const int cornell_box_triangle_count = sizeof(cornell_box_material_indices) / sizeof(int);

// Total vertices
static const int cornell_box_vertex_count = sizeof(cornell_box_vertices) / sizeof(vertex_t);

// Materials: albedo RGB + emission RGB
// Index: 0=white, 1=green, 2=red, 3=light
static const float cornell_box_materials[][6] = {
  { 0.73f, 0.73f, 0.73f,   0.0f,  0.0f,  0.0f },  // 0: white
  { 0.12f, 0.45f, 0.15f,   0.0f,  0.0f,  0.0f },  // 1: green
  { 0.65f, 0.05f, 0.05f,   0.0f,  0.0f,  0.0f },  // 2: red
  { 0.73f, 0.73f, 0.73f,  15.0f, 15.0f, 15.0f },  // 3: light
};



typedef struct {
  size_t vertices;
  size_t indices;
  size_t meshes;
} model_alloc_size_t;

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
  m->meshes     = malloc(total_alloc_size.meshes);
  m->num_meshes = 0;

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
  // ai_import_flags |= aiProcess_GenSmoothNormals;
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

gfx_model_t make_gfx_model(model_t *model){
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

cam_state_t get_fps_camera_state(GLFWwindow* window, int w, int h, float dt){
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

  // Build view matrix
  mat44_t cam_view = mat44_look_at_rh(cam_pos, vec3_add(cam_pos, forward), up);


    float fov       = vecmath_radians(60.0f);
    float aspect    = (float)w / (float)h;
    float clip_near = 0.01f;
    float clip_far  = 1000.0f;
    mat44_t cam_proj =
      mat44_perspective_fov_rh(fov, aspect, clip_near, clip_far);

  return (cam_state_t){
    .pos = cam_pos,
    .forward = forward,
    .proj = cam_proj,
    .view = cam_view,
  };
}

cam_state_t get_orbit_camera_state(GLFWwindow* window, int w, int h, float dt){
  double mouse_x, mouse_y;

  glfwGetCursorPos(window, &mouse_x, &mouse_y);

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
    dragging_orbit = true;
  } else {
    dragging_orbit = false;
  }
  last_mouse_x = mouse_x;
  last_mouse_y = mouse_y;

  float fov        = vecmath_radians(60.0f);
  float aspect     = (float)w / (float)h;
  mat44_t cam_proj = mat44_perspective_fov_rh(fov, aspect, 0.1f, 10000.0f);

  float yaw_r   = vecmath_radians(cam_yaw);
  float pitch_r = vecmath_radians(cam_pitch);

  // Lerp zoom
  float lerp_speed = 1.0f - powf(0.0001f, (float)dt);
  cam_distance =
    cam_distance + (cam_distance_target - cam_distance) * lerp_speed;

  // // Reset
  // if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
  //   cam_distance        = original_cam_distance;
  //   cam_distance_target = original_cam_distance;
  //   cam_target          = original_cam_target;
  //   cam_pitch           = 0;
  //   cam_yaw             = 0;
  //   pitch_r             = 0;
  //   yaw_r               = 0;
  // }

  const vec3_t world_up = {0.0f, 1.0f, 0.0f};

  vec3_t cam_pos = {
    .x = cam_target.x + cam_distance * cosf(pitch_r) * sinf(yaw_r),
    .y = cam_target.y + cam_distance * sinf(pitch_r),
    .z = cam_target.z - cam_distance * cosf(pitch_r) * cosf(yaw_r),
  };

  mat44_t cam_view = mat44_look_at_rh(cam_pos, cam_target, world_up);

  cam_state_t cam_uniforms = {
    .pos = cam_pos,
    .forward = vec3_sub(cam_target, cam_pos),
    .proj = cam_proj,
    .view = cam_view,
  };

  return cam_uniforms;
}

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

  GLFWmonitor *monitor    = glfwGetPrimaryMonitor();
  const GLFWvidmode *mode = glfwGetVideoMode(monitor);
  glfwWindowHint(GLFW_RED_BITS, mode->redBits);
  glfwWindowHint(GLFW_GREEN_BITS, mode->greenBits);
  glfwWindowHint(GLFW_BLUE_BITS, mode->blueBits);
  glfwWindowHint(GLFW_REFRESH_RATE, mode->refreshRate);

  GLFWwindow *window = NULL;

  const int window_mode = 0;
  switch (window_mode) {
  case 0: {
    // Windowed fullscreen
    window_w = mode->width;
    window_h = mode->height;
    break;
  }
  case 1: {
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

    glfwSwapInterval(1); // vsync
  }

  return window;
}

// clang-format on

double get_time_seconds() {
  struct timespec ts;
  timespec_get(&ts, TIME_UTC);
  return ts.tv_sec + ts.tv_nsec * 1e-9;
}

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

  printf("num_vertices: %i\n", num_vertices);

  size_t size = sizeof(bvh_node_t) * num_vertices;

  printf("size: %zu\n", size);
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

  if (max_depth > 1) {
    split_bvh(nodes, root_idx, vertices, depth, max_depth, &num_nodes);
  }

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

typedef struct {
  int hit_node_idx;
  int hit_vertex_idx;
} hit_info_t;

// Returns the distance to the nearest intersection so far
// P(t) = origin + t * direction
// where t = distance traveled
float traverse_bvh(const ray_t *ray, vertex_t *vertices, bvh_node_t *nodes,
  int node_idx, float closest_t, hit_info_t *out_hit_info) {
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
    closest_t =
      traverse_bvh(ray, vertices, nodes, node->left, closest_t, out_hit_info);
    closest_t =
      traverse_bvh(ray, vertices, nodes, node->right, closest_t, out_hit_info);
  } else {
    // Test triangles
    for (int i = node->vertex_idx;
      i < node->vertex_idx + node->num_vertices / 3; i++) {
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

float traverse_bvh_visual(const ray_t *ray, vertex_t *vertices,
  bvh_node_t *nodes, int node_idx, float closest_t, float bvh_depth,
  hit_info_t *out_hit_info) {
  bvh_node_t *node = &nodes[node_idx];

  vec3_t aabb_min = {
    .x = node->aabb.min_x, .y = node->aabb.min_y, .z = node->aabb.min_z};
  vec3_t aabb_max = {
    .x = node->aabb.max_x, .y = node->aabb.max_y, .z = node->aabb.max_z};

  if (!intersect_aabb(ray, aabb_min, aabb_max)) {
    // No hit
    return closest_t;
  }

  if (node->depth >= 4) {
    bvh_visualization_frag_unforms_t bvh_frag_uniforms = {
      .depth     = node->depth,
      .max_depth = bvh_depth,
      .num_tris  = node->num_vertices / 3,
    };
    gfx_use_uniforms(1, &bvh_frag_uniforms, sizeof(bvh_frag_uniforms));
    gfx_draw(node_idx * 36, 36, 0);
  }

  if (!node->leaf) {
    // Traverse BVH
    closest_t = traverse_bvh_visual(
      ray, vertices, nodes, node->left, closest_t, bvh_depth, out_hit_info);
    closest_t = traverse_bvh_visual(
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

  model_t *model =
    assimp_import_model("assets/stanford_dragon/stanford_dragon.fbx");
  // model_t *model = assimp_import_model("assets/sponza/sponza.gltf");
  // model_t *model        = assimp_import_model("assets/teapot/teapot.fbx");
  gfx_model_t gfx_model = make_gfx_model(model);

  // BVH
  int max_depth      = 100;
  int num_tris       = model->num_indices / 3;
  vertex_t *tri_soup = malloc(sizeof(vertex_t) * num_tris * 3);
  for (int i = 0; i < (int)model->num_indices; i++) {
    tri_soup[i] = model->vertices[model->indices[i]];
  }

  bvh_result_t bvh_result = build_bvh(tri_soup, num_tris * 3, max_depth);
  printf("bvh_result.num_nodes: %i\n", bvh_result.num_nodes);

  vertex_t *bvh_aabb_verts =
    malloc(sizeof(vertex_t) * bvh_result.num_nodes * 36);

  int bvh_depth = 0;
  for (int i = 0; i < bvh_result.num_nodes; i++) {
    const bvh_node_t *node     = &bvh_result.nodes[i];
    aabb_mesh_t node_aabb_mesh = get_aabb_mesh(node->aabb);
    if (node->depth > bvh_depth) {
      bvh_depth = node->depth;
    }
    for (int v = 0; v < 36; v++) {
      bvh_aabb_verts[i * 36 + v] = node_aabb_mesh.vertices[v];
    }
  }

  printf("bvh_depth: %i\n", bvh_depth);
  printf("sizeof(vertex_t) * bvh_result.num_nodes * 36: %llu\n",
    sizeof(vertex_t) * bvh_result.num_nodes * 36);

  gfx_buffer bvh_aabb_vbuf = gfx_make_buf(&(gfx_buffer_desc){
    .data  = bvh_aabb_verts,
    .size  = sizeof(vertex_t) * bvh_result.num_nodes * 36,
    .type  = GFX_TYPE_VERTEX,
    .usage = GFX_USAGE_STATIC,
  });

  gfx_buffer bvh_sorted_vbuf = gfx_make_buf(&(gfx_buffer_desc){
    .data  = tri_soup,
    .size  = sizeof(vertex_t) * num_tris * 3,
    .type  = GFX_TYPE_VERTEX,
    .usage = GFX_USAGE_STATIC,
  });

  // gfx_image color_image = gfx_make_image(&(gfx_image_desc){
  //   .width        = window_w,
  //   .height       = window_h,
  //   .image_type   = GFX_IMAGETYPE_2D,
  //   .pixel_format = GFX_PIXELFORMAT_RGBA8,
  // });

  // gfx_view color_image_write_view = gfx_make_view(&(gfx_view_desc){
  //   .image     = color_image,
  //   .view_type = GFX_VIEWTYPE_STORAGEIMAGE,
  //   .rw_usage  = GFX_WRITE_ONLY,
  // });

  // gfx_view color_texture_view = gfx_make_view(&(gfx_view_desc){
  //   .image     = color_image,
  //   .view_type = GFX_VIEWTYPE_TEXTURE,
  // });

  // gfx_sampler color_texture_sampler = gfx_make_sampler(&(gfx_sampler_desc){
  //   .min_filter    = GFX_FILTER_LINEAR,
  //   .mag_filter    = GFX_FILTER_LINEAR,
  //   .mipmap_filter = GFX_FILTER_LINEAR,
  //   .wrap_u        = GFX_WRAP_CLAMP_TO_EDGE,
  //   .wrap_v        = GFX_WRAP_CLAMP_TO_EDGE,
  // });

  // for (int i = 0; i < cornell_box_triangle_count; i++) {
  //   scene_triangles[num_scene_triangles++] = (triangle_t){
  //     .vertices[0] = cornell_box_vertices[i * 3],
  //     .vertices[1] = cornell_box_vertices[i * 3 + 1],
  //     .vertices[2] = cornell_box_vertices[i * 3 + 2],
  //   };
  // }

  // gfx_buffer scene_triangle_buf = gfx_make_buf(&(gfx_buffer_desc){
  //   .data  = scene_triangles,
  //   .size  = scene_triangles_size,
  //   .type  = GFX_TYPE_STORAGE,
  //   .usage = GFX_USAGE_STATIC,
  // });

  // gfx_buffer cornell_box_vbuf = gfx_make_buf(&(gfx_buffer_desc){
  //   .data  = cornell_box_vertices,
  //   .size  = sizeof(cornell_box_vertices),
  //   .type  = GFX_TYPE_VERTEX,
  //   .usage = GFX_USAGE_STATIC,
  // });

  gfx_shader scene_directlight_shader = gfx_make_shader(&(gfx_shader_desc){
    .vert = "#version 460 core\n"
            "layout (location = 0) in vec3 v_pos;\n"
            "layout (location = 1) in vec3 v_normal;\n"
            "uniform mat4 view;\n"
            "uniform mat4 proj;\n"
            "out vec3 pos;\n"
            "out vec3 normal;\n"
            "void main()\n"
            "{\n"
            "   vec4 mvp_pos = proj * view * vec4(v_pos.x, v_pos.y, v_pos.z, "
            "1.0);\n"
            "   gl_Position = mvp_pos;\n"
            "   pos    = v_pos;\n"
            "   normal = v_normal;\n"
            "}\0",
    .frag = "#version 460 core\n"
            "in vec3 pos;\n"
            "in vec3 normal;\n"
            "out vec4 FragColor;\n"
            "void main()\n"
            "{\n"
            "   vec3 lightCol = vec3(1.0, 0.9, 0.7);\n"
            "   vec3 lightPos = vec3(278.0, 548.8, 279.5);\n"
            "   vec3 toLight  = lightPos - pos;\n"
            "   float dist    = length(toLight);\n"
            "   vec3 lightDir = toLight / dist;\n"
            "   float ndotl   = max(dot(normal, lightDir), 0.0);\n"
            "   ndotl         = mix(0.1, 1.0, ndotl);\n"
            "\n"
            "   float falloff = 1.0 / (1.0 + dist * 0.0001);\n"
            "\n"
            "   vec3 baseCol  = vec3(1.0, 1.0, 1.0);\n"
            "   vec3 ambient  = vec3(0.05, 0.07, 0.1);\n"
            "   vec3 diffuse  = baseCol * lightCol * ndotl * falloff;\n"
            "\n"
            "   FragColor     = vec4(ambient + diffuse, 1);\n"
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
            .glsl_name = "v_normal",
            .format    = GFX_VERTEX_FORMAT_VEC3,
          },
      },
    .uniform_blocks[0] =
      {
        .stage = GFX_SHADERSTAGE_VERTEX,
        .size  = sizeof(cam_uniforms_t),
        .glsl_uniforms =
          {
            [0] = {.glsl_name = "view", .format = GFX_UNIFORM_FORMAT_MAT4},
            [1] = {.glsl_name = "proj", .format = GFX_UNIFORM_FORMAT_MAT4},
          },
      },
  });

  gfx_pipeline scene_directlight_pipeline =
    gfx_make_pipeline(&(gfx_pipeline_desc){
      .shader = scene_directlight_shader,
      .attributes =
        {
          [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
          [1] = {.format = GFX_VERTEX_FORMAT_VEC3},
        },
      .primitive = GFX_PRIMITIVE_TRIANGLES,
      .depth =
        {
          .is_test      = true,
          .is_write     = true,
          .pixel_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
          .compare_func = GFX_COMPARE_LEQUAL,
        },
      .index                 = GFX_INDEX_FORMAT_UINT32,
      .cull                  = GFX_CULL_BACK,
      .polygon_offset        = true,
      .polygon_offset_factor = 1.0f,
      .polygon_offset_units  = 1.0f,
    });

  gfx_shader bvh_visualization_shader = gfx_make_shader(&(gfx_shader_desc){
    .vert =
      "#version 460 core\n"
      "layout (location = 0) in vec3 v_pos;\n"
      "layout (location = 1) in vec3 v_normal;\n"
      "uniform mat4 view;\n"
      "uniform mat4 proj;\n"
      "void main()\n"
      "{\n"
      "   gl_Position = proj * view * vec4(v_pos.x, v_pos.y,v_pos.z, 1.0);\n"
      "}\0",
    .frag = "#version 460 core\n"
            "uniform int depth;\n"
            "uniform int max_depth;\n"
            "uniform int num_tris;\n"
            "out vec4 FragColor;\n"
            "void main()\n"
            "{\n"
            "   float t = 1-float(depth) /  float(max_depth);\n"
            "   float alpha = 0.01 + t * 0.1;\n"
            "   FragColor = vec4(1,1,1,alpha);\n"
            // "   FragColor   = vec4(1.0, 1.0, 1.0, 0.1);\n"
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
            .glsl_name = "v_normal",
            .format    = GFX_VERTEX_FORMAT_VEC3,
          },
      },
    .uniform_blocks[0] =
      {
        .stage = GFX_SHADERSTAGE_VERTEX,
        .size  = sizeof(bvh_visualization_vert_unforms_t),
        .glsl_uniforms =
          {
            [0] = {.glsl_name = "view", .format = GFX_UNIFORM_FORMAT_MAT4},
            [1] = {.glsl_name = "proj", .format = GFX_UNIFORM_FORMAT_MAT4},
          },
      },
    .uniform_blocks[1] =
      {
        .stage = GFX_SHADERSTAGE_FRAGMENT,
        .size  = sizeof(bvh_visualization_frag_unforms_t),
        .glsl_uniforms =
          {
            [0] = {.glsl_name = "depth", .format = GFX_UNIFORM_FORMAT_INT},
            [1] = {.glsl_name = "max_depth", .format = GFX_UNIFORM_FORMAT_INT},
            [2] = {.glsl_name = "num_tris", .format = GFX_UNIFORM_FORMAT_INT},
          },
      },
  });
  gfx_pipeline bvh_visualization_pipeline =
    gfx_make_pipeline(&(gfx_pipeline_desc){
      .shader = bvh_visualization_shader,
      .attributes =
        {
          [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
          [1] = {.format = GFX_VERTEX_FORMAT_VEC3},
        },
      .primitive = GFX_PRIMITIVE_TRIANGLES,
      .depth =
        {
          .is_test      = true,
          .is_write     = false,
          .pixel_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
          .compare_func = GFX_COMPARE_ALWAYS,
        },
      .cull = GFX_CULL_BACK,
      .colors[0] =
        {

          .pixel_format = GFX_PIXELFORMAT_RGBA8,
          .blend =
            {
              .enabled          = true,
              .src_factor_rgb   = GFX_BLEND_SRC_ALPHA,
              .dst_factor_rgb   = GFX_BLEND_ONE_MINUS_SRC_ALPHA,
              .op_rgb           = GFX_BLEND_ADD,
              .src_factor_alpha = GFX_BLEND_ONE,
              .dst_factor_alpha = GFX_BLEND_ONE_MINUS_SRC_ALPHA,
              .op_alpha         = GFX_BLEND_ADD,
            },
        },
    });

  gfx_shader bvh_tris_visualization_shader = gfx_make_shader(&(gfx_shader_desc){
    .vert =
      "#version 460 core\n"
      "layout (location = 0) in vec3 v_pos;\n"
      "layout (location = 1) in vec3 v_normal;\n"
      "uniform mat4 view;\n"
      "uniform mat4 proj;\n"
      "void main()\n"
      "{\n"
      "   gl_Position = proj * view * vec4(v_pos.x, v_pos.y, v_pos.z, 1.0);\n"
      "}\0",
    .frag = "#version 460 core\n"
            "out vec4 FragColor;\n"
            "void main()\n"
            "{\n"
            "   FragColor  = vec4(1.0, 0.0, 0.0, 0.5);\n"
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
            .glsl_name = "v_normal",
            .format    = GFX_VERTEX_FORMAT_VEC3,
          },
      },
    .uniform_blocks[0] =
      {
        .stage = GFX_SHADERSTAGE_VERTEX,
        .size  = sizeof(cam_uniforms_t),
        .glsl_uniforms =
          {
            [0] = {.glsl_name = "view", .format = GFX_UNIFORM_FORMAT_MAT4},
            [1] = {.glsl_name = "proj", .format = GFX_UNIFORM_FORMAT_MAT4},
          },
      },
  });

  gfx_pipeline bvh_tris_visualization_pipeline =
    gfx_make_pipeline(&(gfx_pipeline_desc){
      .shader = bvh_tris_visualization_shader,
      .attributes =
        {
          [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
          [1] = {.format = GFX_VERTEX_FORMAT_VEC3},
        },
      .primitive = GFX_PRIMITIVE_TRIANGLES,
      .depth =
        {
          .is_test      = true,
          .is_write     = true,
          .pixel_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
          .compare_func = GFX_COMPARE_LEQUAL,
        },
      .cull = GFX_CULL_NONE,
      .colors[0] =
        {

          .pixel_format = GFX_PIXELFORMAT_RGBA8,
          .blend =
            {
              .enabled = false,
              // .src_factor_rgb   = GFX_BLEND_SRC_ALPHA,
              // .dst_factor_rgb   = GFX_BLEND_ONE_MINUS_SRC_ALPHA,
              // .op_rgb           = GFX_BLEND_ADD,
              // .src_factor_alpha = GFX_BLEND_ONE,
              // .dst_factor_alpha = GFX_BLEND_ONE_MINUS_SRC_ALPHA,
              // .op_alpha         = GFX_BLEND_ADD,
            },
        },
    });

  //   gfx_shader compute_shader = gfx_make_shader(&(gfx_shader_desc){
  //     .compute = R"(
  // #version 460 core
  //
  // layout (local_size_x = 16, local_size_y = 16, local_size_z = 1) in;
  //
  // layout(rgba8, binding = 0) uniform writeonly image2D out_tex;
  //
  // void main() {
  //   uint gid_x = gl_GlobalInvocationID.x;
  //   uint gid_y = gl_GlobalInvocationID.y;
  //
  //   ivec2 size = imageSize(out_tex);
  //   if (gid_x >= uint(size.x) || gid_y >= uint(size.y)) return;
  //
  //   ivec2 texel_coord = ivec2(gid_x, gid_y);
  //   imageStore(out_tex, texel_coord, vec4(1.0, 1.0, 1.0, 1.0));
  // }
  // )",
  //     .shader_images[0] =
  //       {
  //         .stage     = GFX_SHADERSTAGE_COMPUTE,
  //         .glsl_name = "out_tex",
  //         .view_slot = 0,
  //       },
  //   });

  // gfx_pipeline compute_pipeline = gfx_make_pipeline(&(gfx_pipeline_desc){
  //   .is_compute = true,
  //   .shader     = compute_shader,
  // });

  // // clang-format off
  // const float fullscreen_vertices[] = {
  //     // positions          // uvs
  //     -1.0f, -1.0f, 0.0f,   0.0f, 0.0f, // bottom-left
  //      1.0f, -1.0f, 0.0f,   1.0f, 0.0f, // bottom-right
  //      1.0f,  1.0f, 0.0f,   1.0f, 1.0f, // top-right
  //     -1.0f, -1.0f, 0.0f,   0.0f, 0.0f, // bottom-left
  //      1.0f,  1.0f, 0.0f,   1.0f, 1.0f, // top-right
  //     -1.0f,  1.0f, 0.0f,   0.0f, 1.0f  // top-left
  // };
  // // clang-format on

  // gfx_buffer fullscreen_vertex_buffer = gfx_make_buf(&(gfx_buffer_desc){
  //   .data  = fullscreen_vertices,
  //   .size  = sizeof(fullscreen_vertices),
  //   .type  = GFX_TYPE_VERTEX,
  //   .usage = GFX_USAGE_STATIC,
  // });

  // gfx_shader post_processing_shader = gfx_make_shader(&(gfx_shader_desc){
  //   .vert = "#version 460 core\n"
  //           "layout (location = 0) in vec3 v_pos;\n"
  //           "layout (location = 1) in vec2 v_texcoord0;\n"
  //           "out vec2 uv;"
  //           "void main()\n"
  //           "{\n"
  //           "   gl_Position = vec4(v_pos.x, v_pos.y, v_pos.z, 1.0);\n"
  //           "   uv          = v_texcoord0;\n"
  //           "}\0",
  //   .frag = "#version 460 core\n"
  //           "uniform sampler2D color_tex;\n"
  //           "in  vec2 uv;\n"
  //           "out vec4 frag_color;\n"
  //           "void main() {\n"
  //           "    frag_color = texture(color_tex, uv);\n"
  //           "}\n\0",
  //   .attributes =
  //     {
  //       [0] = {.glsl_name = "v_pos", .format = GFX_VERTEX_FORMAT_VEC3},
  //       [1] = {.glsl_name = "v_texcoord0", .format =
  //       GFX_VERTEX_FORMAT_VEC2},
  //     },
  //   .texture_samplers =
  //     {
  //       [0] =
  //         {
  //           .glsl_name    = "color_tex",
  //           .stage        = GFX_SHADERSTAGE_FRAGMENT,
  //           .view_slot    = 0,
  //           .sampler_slot = 0,
  //         },
  //     },
  // });
  //
  // gfx_pipeline post_processing_pipeline =
  //   gfx_make_pipeline(&(gfx_pipeline_desc){
  //     .shader = post_processing_shader,
  //     .attributes =
  //       {
  //         [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
  //         [1] = {.format = GFX_VERTEX_FORMAT_VEC2},
  //       },
  //     .primitive = GFX_PRIMITIVE_TRIANGLES,
  //   });

  gfx_swapchain swapchain = {
    .opengl = {.framebuffer = 0},
  };

  double t0 = get_time_seconds();

  int tab_pressed_last_frame   = GLFW_RELEASE;
  int space_pressed_last_frame = GLFW_RELEASE;

  // int render_mode_idx  = 0;
  int num_camera_modes = 2;

  int current_depth       = 0;
  double last_change_time = get_time_seconds();

  // bvh_node_t *root                  = &bvh_result.nodes[0];
  // bvh_node_t *current_triangle_node = root;

  int current_vertex_idx = 0;

  int camera_mode = 0;

  srand(time(NULL));
  while (!glfwWindowShouldClose(window)) {
    // clang-format on
    double t1 = get_time_seconds();
    double dt = t1 - t0;
    t0        = t1;

    int w, h;
    glfwGetFramebufferSize(window, &w, &h);

    int enter_state = glfwGetKey(window, GLFW_KEY_SPACE);
    if (enter_state == GLFW_PRESS && space_pressed_last_frame == GLFW_RELEASE) {
      camera_mode++;
      if (camera_mode >= num_camera_modes)
        camera_mode = 0;
    }
    space_pressed_last_frame = enter_state;

    int tab_state = glfwGetKey(window, GLFW_KEY_TAB);
    if (tab_state == GLFW_PRESS && tab_pressed_last_frame == GLFW_RELEASE) {
      current_depth++;
      if (current_depth >= bvh_depth) {
        current_depth = 0;
      }

      // bool changed = false;
      //
      // while (!changed || current_vertex_idx < 0 ||
      //        current_vertex_idx > num_tris - 1) {
      //   current_vertex_idx = rand() % num_tris;
      //   changed            = true;
      // }
    }
    tab_pressed_last_frame = tab_state;

    cam_state_t cam_state;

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

    // Draw the base scene
    // gfx_use_pipeline(&cornell_box_directlight_pipeline);
    // cam_uniforms_t cam_uniforms = {
    //   .proj = cam_state.proj,
    //   .view = cam_state.view,
    // };
    // gfx_use_uniforms(0, &cam_uniforms, sizeof(cam_uniforms));
    // gfx_use_bindings(&(gfx_bindings){
    //   .vertex_buffer = cornell_box_vbuf,
    // });
    // gfx_draw(0, cornell_box_vertex_count, 1);

    // Draw triangles of a selected node
    if (get_time_seconds() > last_change_time + 0.5f) {
      last_change_time = get_time_seconds();
      // current_triangle_node = &bvh_result.nodes[current_triangle_idx++];
      // current_depth++;
      // if (current_depth >= bvh_depth) {
      //   current_depth = 0;
      // }
    }

    // gfx_use_pipeline(&bvh_tris_visualization_pipeline);
    // gfx_use_uniforms(0, &cam_uniforms, sizeof(cam_uniforms));
    // gfx_use_bindings(&(gfx_bindings){
    //   .vertex_buffer = cornell_box_vbuf,
    // });
    // for (int i = 0; i < bvh_result.num_nodes; i++) {
    //   if (i == current_node) {
    //     const bvh_node_t *node = &bvh_result.nodes[i];
    //     gfx_draw(node->triangle_idx * 3, node->num_triangles * 3, 1);
    //   }
    // }

    gfx_pass pass = {
      .width        = w,
      .height       = h,
      .color_format = GFX_PIXELFORMAT_RGBA8,
      .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
      .swapchain    = swapchain,
    };
    gfx_begin_pass(&pass);

    // Draw scene geometry
    gfx_use_pipeline(&scene_directlight_pipeline);
    cam_uniforms_t cam_uniforms = {
      .proj = cam_state.proj,
      .view = cam_state.view,
    };
    gfx_use_uniforms(0, &cam_uniforms, sizeof(cam_uniforms));
    gfx_use_bindings(&(gfx_bindings){
      .vertex_buffer = gfx_model.vbuf,
      .index_buffer  = gfx_model.ibuf,
    });
    for (unsigned int i = 0; i < gfx_model.num_gfx_meshes; i++) {
      const gfx_mesh_t *gfx_m = &gfx_model.gfx_meshes[i];
      gfx_draw(gfx_m->index_offset, gfx_m->num_indices, 1);
    }

    // for (int i = 0; i < bvh_result.num_nodes; i++) {
    //   if (bvh_result.nodes[i].depth != current_depth) {
    //     continue;
    //   }
    //
    //   bvh_node_t *current_node = &bvh_result.nodes[i];
    //
    //   // Draw current BVH aabb
    //   gfx_use_pipeline(&bvh_visualization_pipeline);
    //   gfx_use_bindings(&(gfx_bindings){
    //     .vertex_buffer = bvh_aabb_vbuf,
    //   });
    //
    //   bvh_visualization_vert_unforms_t bvh_vert_uniforms = {
    //     .proj = cam_state.proj,
    //     .view = cam_state.view,
    //   };
    //   bvh_visualization_frag_unforms_t bvh_frag_uniforms = {
    //     .depth     = current_node->depth,
    //     .max_depth = bvh_depth,
    //     .num_tris  = current_node->num_vertices / 3,
    //   };
    //
    //   gfx_use_uniforms(0, &bvh_vert_uniforms, sizeof(bvh_vert_uniforms));
    //   gfx_use_uniforms(1, &bvh_frag_uniforms, sizeof(bvh_frag_uniforms));
    //   gfx_draw(i * 36, 36, 1);
    // }

    // vec3_t cam_to_target = vec3_normalize(vec3_sub(cam_target, cam_pos));

    // gfx_draw(current_triangle_node->vertex_idx,
    //   current_triangle_node->num_vertices, 1);

    gfx_use_pipeline(&bvh_visualization_pipeline);
    gfx_use_bindings(&(gfx_bindings){
      .vertex_buffer = bvh_aabb_vbuf,
    });
    bvh_visualization_vert_unforms_t bvh_vert_uniforms = {
      .proj = cam_state.proj,
      .view = cam_state.view,
    };
    gfx_use_uniforms(0, &bvh_vert_uniforms, sizeof(bvh_vert_uniforms));
    vec3_t cam_forward = cam_state.forward;
    const ray_t ray    = {.origin = cam_state.pos, .dir = cam_forward};

    hit_info_t hit_info;
    float t = traverse_bvh_visual(
      &ray, tri_soup, bvh_result.nodes, 0, 1e30f, bvh_depth, &hit_info);
    // float t =
    //   traverse_bvh(&ray, tri_soup, bvh_result.nodes, 0, 1e30f, &hit_info);

    if (t > 0 && hit_info.hit_vertex_idx != -1 && hit_info.hit_node_idx != -1) {
      // printf("t: %f\n", t);

      // Draw current BVH triangles
      gfx_use_pipeline(&bvh_tris_visualization_pipeline);
      gfx_use_uniforms(0, &cam_uniforms, sizeof(cam_uniforms));
      gfx_use_bindings(&(gfx_bindings){
        .vertex_buffer = bvh_sorted_vbuf,
      });

      bvh_node_t *node = &bvh_result.nodes[hit_info.hit_node_idx];
      gfx_draw(node->vertex_idx, node->num_vertices, 1);
      // gfx_draw(hit_info.hit_vertex_idx, 3, 1);
    }

    gfx_end_pass(&pass);

    // switch (render_mode_idx) {
    // case 0: {
    //   gfx_pass pass = {
    //     .width        = w,
    //     .height       = h,
    //     .color_format = GFX_PIXELFORMAT_RGBA8,
    //     .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
    //     .swapchain    = swapchain,
    //   };
    //   gfx_begin_pass(&pass);
    //   gfx_use_pipeline(&cornell_box_directlight_pipeline);
    //
    //   cam_uniforms_t cam_uniforms = {
    //     .proj = cam_state.proj,
    //     .view = cam_state.view,
    //   };
    //   gfx_use_uniforms(0, &cam_uniforms, sizeof(cam_uniforms));
    //   gfx_use_bindings(&(gfx_bindings){
    //     .vertex_buffer = cornell_box_vbuf,
    //   });
    //   gfx_draw(0, cornell_box_vertex_count, 1);
    //   gfx_end_pass(&pass);
    //
    //   break;
    // }
    // case 1: {
    //   gfx_pass bvh_visualization_pass = {
    //     .width        = w,
    //     .height       = h,
    //     .color_format = GFX_PIXELFORMAT_RGBA8,
    //     .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
    //     .swapchain    = swapchain,
    //   };
    //
    //   gfx_begin_pass(&bvh_visualization_pass);
    //
    //   // Draw the base scene
    //   // gfx_use_pipeline(&cornell_box_directlight_pipeline);
    //   cam_uniforms_t cam_uniforms = {
    //     .proj = cam_state.proj,
    //     .view = cam_state.view,
    //   };
    //   // gfx_use_uniforms(0, &cam_uniforms, sizeof(cam_uniforms));
    //   // gfx_use_bindings(&(gfx_bindings){
    //   //   .vertex_buffer = cornell_box_vbuf,
    //   // });
    //   // gfx_draw(0, cornell_box_vertex_count, 1);
    //
    //   // Draw triangles of a selected node
    //   if (get_time_seconds() > last_change_time + 1.0f) {
    //     node_index++;
    //     if (node_index >= bvh_result.num_nodes - 1) {
    //       node_index = 0;
    //     }
    //     last_change_time = get_time_seconds();
    //   }
    //
    //   gfx_use_pipeline(&bvh_tris_visualization_pipeline);
    //   gfx_use_uniforms(0, &cam_uniforms, sizeof(cam_uniforms));
    //   gfx_use_bindings(&(gfx_bindings){
    //     .vertex_buffer = cornell_box_vbuf,
    //   });
    //   const bvh_node_t *node = &bvh_result.nodes[node_index];
    //   // triangle_t *t          = &scene_triangles[node->num_triangles];
    //
    //   gfx_draw(node->triangle_idx / 3, node->num_triangles * 3, 1);
    //
    //   // Draw the BVH aabb boxes
    //   gfx_use_pipeline(&bvh_visualization_pipeline);
    //   gfx_use_bindings(&(gfx_bindings){
    //     .vertex_buffer = bvh_aabb_vbuf,
    //   });
    //
    //   for (int i = 0; i < bvh_result.num_nodes; i++) {
    //     bvh_visualization_vert_unforms_t bvh_vert_uniforms = {
    //       .proj = cam_state.proj,
    //       .view = cam_state.view,
    //     };
    //     bvh_visualization_frag_unforms_t bvh_frag_uniforms = {
    //       .depth     = bvh_result.nodes[i].depth,
    //       .max_depth = max_depth,
    //       .num_tris  = bvh_result.nodes[i].num_triangles,
    //     };
    //     gfx_use_uniforms(0, &bvh_vert_uniforms, sizeof(bvh_vert_uniforms));
    //     gfx_use_uniforms(1, &bvh_frag_uniforms, sizeof(bvh_frag_uniforms));
    //     gfx_draw(i * 36, 36, 1);
    //   }
    //
    //   gfx_end_pass(&bvh_visualization_pass);
    //   break;
    // }
    // case 2: {
    //   gfx_pass compute_pass = {.is_compute = true};
    //   gfx_begin_pass(&compute_pass);
    //   gfx_use_pipeline(&compute_pipeline);
    //   gfx_use_bindings(&(gfx_bindings){
    //     .storage_buffers[0] = scene_triangle_buf,
    //     .views[0]           = color_image_write_view,
    //   });
    //   gfx_dispatch((w + 15) / 16, (h + 15) / 16, 1);
    //   gfx_end_pass(&compute_pass);
    //
    //   gfx_pass render_pass = {
    //     .width        = w,
    //     .height       = h,
    //     .color_format = GFX_PIXELFORMAT_RGBA8,
    //     .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
    //     .swapchain    = swapchain,
    //   };
    //   gfx_begin_pass(&render_pass);
    //   gfx_use_pipeline(&post_processing_pipeline);
    //   gfx_use_bindings(&(gfx_bindings){
    //     .vertex_buffer = fullscreen_vertex_buffer,
    //     .views[0]      = color_texture_view,
    //     .samplers[0]   = color_texture_sampler,
    //   });
    //   gfx_draw(0, 6, 1); // fullscreen quad
    //   gfx_end_pass(&render_pass);
    //   break;
    // }
    //
    //   // num_render_modes
    // }

    gfx_flush();

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  gfx_shut();

  glfwDestroyWindow(window);
  glfwTerminate();
  exit(EXIT_SUCCESS);
} // end of "main"
