#include <assert.h>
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
#include <assimp/material.h>

bool is_str_equal(const char *a, const char *b) {
  return strcmp(a, b) == 0;
}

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

typedef struct {
  vec3_t pos;
  vec3_t normal;
  vec3_t tangent;
  vec3_t bitangent;
  vec2_t texcoords0;
  vec4_t colors0;
} vertex_t;

typedef struct {
  mat44_t view;
  mat44_t proj;
  mat44_t model;
} model_vertex_uniforms;

typedef struct {
  mat44_t mvp;
} skybox_vertex_uniforms;

typedef struct {
  size_t index_offset;
  size_t num_indices;
} mesh_range_t;

typedef enum texture_type_t {
  TEXTURE_TYPE_INVALID,
  TEXTURE_TYPE_DIFFUSE,
  TEXTURE_TYPE_NORMALS,
} texture_type_t;

typedef struct {
  unsigned char *pixels;
  unsigned int width;
  unsigned int height;
  texture_type_t type;
} texture_t;

#define INVALID_TEXTURE_ID -1
typedef struct {
  int diffuse_idx;
  int normals_idx;
} material_t;

typedef struct {
  size_t index_offset;
  size_t num_indices;
  unsigned int material_idx;
} mesh_t;

typedef struct {
  vertex_t *vertices;
  unsigned int num_vertices;
  unsigned int *indices;
  unsigned int num_indices;

  texture_t *textures;
  unsigned int num_textures;
  material_t *materials;
  unsigned int num_materials;

  mesh_t *meshes;
  unsigned int num_meshes;
} model_t;

typedef struct {
  int diffuse_idx;
  int normal_idx;
} gfx_material_t;

#define INVALID_MATERIAL_ID -1 // default material
typedef struct {
  size_t index_offset;
  size_t num_indices;
  int gfx_material_idx;
} gfx_mesh_t;

typedef struct {
  mat44_t transform;
  gfx_buffer vbuf;
  gfx_buffer ibuf;

  gfx_image *gfx_images;
  unsigned int num_images;
  gfx_view *gfx_views;
  unsigned int num_views;

  gfx_material_t *gfx_materials;
  unsigned int num_gfx_materials;

  gfx_mesh_t *gfx_meshes;
  unsigned int num_gfx_meshes;
} gfx_model_t;

typedef struct {
  size_t vertices;
  size_t indices;
  size_t textures;
  size_t meshes;
} model_alloc_size_t;

static void add_texture_size_if_present(const struct aiMaterial *ai_mat,
  enum aiTextureType type, model_alloc_size_t *alloc_size) {
  struct aiString tex_file_name_with_ext;
  unsigned int texture_idx = 0;

  if (AI_SUCCESS == aiGetMaterialTexture(ai_mat, type, texture_idx,
                      &tex_file_name_with_ext, NULL, NULL, NULL, NULL, NULL,
                      NULL)) {
    alloc_size->textures += sizeof(texture_t);
  }
}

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

    const struct aiMaterial *ai_mat =
      scene->mMaterials[ai_mesh->mMaterialIndex];
    add_texture_size_if_present(ai_mat, aiTextureType_DIFFUSE, &alloc_size);
    add_texture_size_if_present(ai_mat, aiTextureType_NORMALS, &alloc_size);
  }

  for (unsigned int i = 0; i < node->mNumChildren; i++) {
    const model_alloc_size_t child_alloc_size =
      get_buffer_sizes_for_model(node->mChildren[i], scene);
    alloc_size.vertices += child_alloc_size.vertices;
    alloc_size.indices += child_alloc_size.indices;
    alloc_size.textures += child_alloc_size.textures;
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

  m->textures      = malloc(total_alloc_size.textures);
  m->num_textures  = 0;
  m->materials     = malloc(sizeof(material_t) * scene->mNumMaterials);
  m->num_materials = scene->mNumMaterials;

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

void get_directory_path(
  const char *file_path, char *directory, size_t max_len) {
  strncpy(directory, file_path, max_len);
  directory[max_len - 1] = '\0'; // Ensure null termination

  // Find the last slash (works for '/' and '\\')
  char *last_slash     = strrchr(directory, '/');
  char *last_backslash = strrchr(directory, '\\');
  if (last_backslash > last_slash) {
    last_slash = last_backslash;
  }

  if (last_slash) {
    *last_slash = '\0'; // Cut off the filename
  } else {
    // No slash found: assume current directory
    directory[0] = '.';
    directory[1] = '\0';
  }
}

void get_texture_path(const char *directory_path, const char *file_name,
  char *out_path, size_t max_len) {
  // Start with the directory
  snprintf(out_path, max_len, "%s", directory_path);

  // Add a slash if it’s missing
  size_t dir_len = strlen(out_path);
  if (dir_len > 0 && out_path[dir_len - 1] != '/' &&
      out_path[dir_len - 1] != '\\') {
    strncat(out_path, "/", max_len - strlen(out_path) - 1);
  }

  // Append the file name
  strncat(out_path, file_name, max_len - strlen(out_path) - 1);
}

int process_texture(model_t *model, const struct aiMaterial *ai_mat,
  const char *directory_path, const enum aiTextureType type) {

  // Using only the first texture from assimp, for now
  const unsigned int idx = 0;

  struct aiString tex_file_name_with_ext;
  if (AI_SUCCESS == aiGetMaterialTexture(ai_mat, type, idx,
                      &tex_file_name_with_ext, NULL, NULL, NULL, NULL, NULL,
                      NULL)) {

    char tex_path[512];
    get_texture_path(
      directory_path, tex_file_name_with_ext.data, tex_path, sizeof(tex_path));

    int width, height, channels;
    unsigned char *pixels = stbi_load(tex_path, &width, &height, &channels, 4);

    if (!pixels) {
      return INVALID_TEXTURE_ID;
    }

    unsigned int tex_idx = model->num_textures;
    texture_t *texture   = &model->textures[tex_idx];
    size_t size          = width * height * 4;
    texture->pixels      = (unsigned char *)malloc(size);
    texture->width       = width;
    texture->height      = height;

    switch (type) {
    case aiTextureType_DIFFUSE:
      texture->type = TEXTURE_TYPE_DIFFUSE;
      break;
    case aiTextureType_NORMALS:
      texture->type = TEXTURE_TYPE_NORMALS;
      break;
    default:
      texture->type = TEXTURE_TYPE_INVALID;
      break;
    }

    if (texture->pixels) {
      memcpy(texture->pixels, pixels, size);
      model->num_textures++;
      stbi_image_free(pixels);
      return tex_idx;
    } else {
      printf("Failed to alloc space for texture->pixels:\n");
      stbi_image_free(pixels);
      return INVALID_TEXTURE_ID;
    }

  } else {
    return INVALID_TEXTURE_ID;
  }
}

void assimp_process_materials(
  model_t *model, const char *directory_path, const struct aiScene *scene) {
  for (unsigned int i = 0; i < scene->mNumMaterials; i++) {
    const struct aiMaterial *ai_mat = scene->mMaterials[i];
    material_t *material            = &model->materials[i];

    material->diffuse_idx =
      process_texture(model, ai_mat, directory_path, aiTextureType_DIFFUSE);
    material->normals_idx =
      process_texture(model, ai_mat, directory_path, aiTextureType_NORMALS);
  }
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

      if (ai_mesh->mTangents) {
        const struct aiVector3D *t = &ai_mesh->mTangents[v_i];
        // w = 0 for rotation
        vec4_t ttangent =
          mat44_mul_vec4(node_transform, (vec4_t){t->x, t->y, t->z, 0});
        v->tangent =
          vec3_normalize((vec3_t){ttangent.x, ttangent.y, ttangent.z});
      } else {
        v->tangent = (vec3_t){1, 0, 0};
      }

      if (ai_mesh->mBitangents) {
        const struct aiVector3D *bt = &ai_mesh->mBitangents[v_i];
        // w = 0 for rotation
        vec4_t tbitangent =
          mat44_mul_vec4(node_transform, (vec4_t){bt->x, bt->y, bt->z, 0});
        v->bitangent =
          vec3_normalize((vec3_t){tbitangent.x, tbitangent.y, tbitangent.z});
      } else {
        v->bitangent = vec3_normalize(vec3_cross(v->normal, v->tangent));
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
    mesh_t *mesh       = &model->meshes[model->num_meshes++];
    mesh->index_offset = mesh_idx_offset;
    mesh->num_indices  = model->num_indices - mesh_idx_offset;

    // Material
    const struct aiMaterial *ai_mat =
      scene->mMaterials[ai_mesh->mMaterialIndex];

    struct aiString ai_mat_name;
    aiGetMaterialString(ai_mat, AI_MATKEY_NAME, &ai_mat_name);

    if (!is_str_equal(ai_mat_name.data, "DefaultMaterial"))
      mesh->material_idx = ai_mesh->mMaterialIndex;
    else
      mesh->material_idx = INVALID_MATERIAL_ID;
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

  char directory_path[256];
  get_directory_path(model_file_path, directory_path, sizeof(directory_path));

  // Now we can access the file's contents
  model_t *m = alloc_model(scene);
  assimp_process_node(scene->mRootNode, scene, m, mat44_identity());
  assimp_process_materials(m, directory_path, scene);

  // We're done. Release all resources associated with this import
  aiReleaseImport(scene);

  return m;
}

#define NUM_CUBE_FACES 6
unsigned char *load_skybox_cubemap(
  const char *skybox_paths[6], int *out_width, int *out_height, size_t *size) {
  int face_width = 0, face_height = 0, channels;
  size_t face_size  = 0;
  size_t total_size = 0;
  unsigned char *faces[NUM_CUBE_FACES];

  // Load all faces first
  for (int i = 0; i < NUM_CUBE_FACES; i++) {
    faces[i] =
      stbi_load(skybox_paths[i], &face_width, &face_height, &channels, 4);
    if (!faces[i]) {
      fprintf(stderr, "Failed to load skybox face: %s\n", skybox_paths[i]);
      for (int j = 0; j < i; j++)
        stbi_image_free(faces[j]);
      return NULL;
    }
  }

  face_size  = (size_t)face_width * face_height * 4; // RGBA8
  total_size = face_size * NUM_CUBE_FACES;

  unsigned char *cubemap_data = (unsigned char *)malloc(total_size);
  if (!cubemap_data) {
    fprintf(stderr, "Failed to allocate cubemap buffer\n");
    for (int i = 0; i < NUM_CUBE_FACES; i++)
      stbi_image_free(faces[i]);
    return NULL;
  }

  // Copy faces into contiguous buffer
  for (int i = 0; i < NUM_CUBE_FACES; i++) {
    unsigned char *src = faces[i];
    memcpy(cubemap_data + i * face_size, src, face_size);
    stbi_image_free(src);
  }

  if (out_width)
    *out_width = face_width;
  if (out_height)
    *out_height = face_height;

  *size = total_size;

  return cubemap_data;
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

  GLFWmonitor *monitor    = glfwGetPrimaryMonitor();
  const GLFWvidmode *mode = glfwGetVideoMode(monitor);
  glfwWindowHint(GLFW_RED_BITS, mode->redBits);
  glfwWindowHint(GLFW_GREEN_BITS, mode->greenBits);
  glfwWindowHint(GLFW_BLUE_BITS, mode->blueBits);
  glfwWindowHint(GLFW_REFRESH_RATE, mode->refreshRate);

  GLFWwindow *window = NULL;

  int window_w = 0;
  int window_h = 0;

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
    window_w = 1600;
    window_h = 900;
    monitor  = NULL;
    break;
  }
  }
  window =
    glfwCreateWindow(window_w, window_h, "Basic 3D-environment", monitor, NULL);

  if (!window) {
    glfwTerminate();
    exit(EXIT_FAILURE);
  }
  glfwSetKeyCallback(window, key_callback);

  glfwMakeContextCurrent(window);
  glfwSwapInterval(1);
  glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
  int version = gladLoadGL();
  if (version == 0) {
    printf("Failed to initialize OpenGL context\n");
    exit(EXIT_FAILURE);
  }

  gfx_init(&(gfx_config){.env = {.opengl = {0}}});

  const int num_example_scene_models = 2;
  model_t *example_scene_models[]    = {
    assimp_import_model("assets/sponza/sponza.gltf"),
    assimp_import_model("assets/stanford_dragon/stanford_dragon.fbx"),
    // assimp_import_model("assets/teapot/teapot.fbx"),
    // assimp_import_model("assets/suzanne/suzanne.fbx"),
  };

  gfx_sampler pbr_sampler = gfx_make_sampler(&(gfx_sampler_desc){
    .min_filter    = GFX_FILTER_LINEAR,
    .mag_filter    = GFX_FILTER_LINEAR,
    .mipmap_filter = GFX_FILTER_LINEAR,
    .wrap_u        = GFX_WRAP_REPEAT,
    .wrap_v        = GFX_WRAP_REPEAT,
    .max_anistropy = 16,
  });

  gfx_model_t example_scene_gfx_models[num_example_scene_models];
  for (int i = 0; i < num_example_scene_models; i++) {
    const model_t *model = example_scene_models[i];

    if (!model || model->num_vertices <= 0 || model->num_indices <= 0 ||
        model->num_meshes <= 0) {
      printf("IMPORT FAILED!\n");
      exit(EXIT_FAILURE);
    }

    gfx_model_t *gfx_model = &example_scene_gfx_models[i];

    gfx_model->transform = mat44_identity();

    gfx_model->vbuf = gfx_make_buf(&(gfx_buffer_desc){
      .data  = model->vertices,
      .size  = sizeof(vertex_t) * model->num_vertices,
      .type  = GFX_TYPE_VERTEX,
      .usage = GFX_USAGE_STATIC,
    });

    gfx_model->ibuf = gfx_make_buf(&(gfx_buffer_desc){
      .data  = model->indices,
      .size  = sizeof(unsigned int) * model->num_indices,
      .type  = GFX_TYPE_INDEX,
      .usage = GFX_USAGE_STATIC,
    });

    const size_t num_textures = model->num_textures;
    gfx_model->gfx_images     = malloc(sizeof(gfx_image) * num_textures);
    gfx_model->gfx_views      = malloc(sizeof(gfx_view) * num_textures);
    gfx_model->num_images     = num_textures;
    gfx_model->num_views      = num_textures;

    for (unsigned int j = 0; j < num_textures; j++) {
      const texture_t *tex = &model->textures[j];

      const unsigned int w = tex->width;
      const unsigned int h = tex->height;
      const void *data     = (void *)tex->pixels;
      const size_t size    = w * h * 4;

      gfx_pixel_format pixel_format;

      switch (tex->type) {
      case TEXTURE_TYPE_INVALID:
        pixel_format = GFX_PIXELFORMAT_RGBA8; // Default
        break;
      case TEXTURE_TYPE_DIFFUSE:
        pixel_format = GFX_PIXELFORMAT_SRGB8A8; // Linearize
        break;
      case TEXTURE_TYPE_NORMALS:
        pixel_format = GFX_PIXELFORMAT_RGBA8; // Already linear
        break;
      }

      gfx_image image = gfx_make_image(&(gfx_image_desc){
        .data         = data,
        .size         = size,
        .width        = w,
        .height       = h,
        .image_type   = GFX_IMAGETYPE_2D,
        .pixel_format = pixel_format,
      });

      gfx_view view = gfx_make_view(&(gfx_view_desc){
        .image     = image,
        .view_type = GFX_VIEWTYPE_TEXTURE,
      });

      gfx_model->gfx_images[j] = image;
      gfx_model->gfx_views[j]  = view;
    }

    gfx_model->gfx_meshes     = malloc(sizeof(gfx_mesh_t) * model->num_meshes);
    gfx_model->num_gfx_meshes = model->num_meshes;
    for (unsigned int j = 0; j < model->num_meshes; j++) {
      mesh_t *model_mesh         = &model->meshes[j];
      gfx_mesh_t *gfx_mesh       = &gfx_model->gfx_meshes[j];
      gfx_mesh->num_indices      = model_mesh->num_indices;
      gfx_mesh->index_offset     = model_mesh->index_offset;
      gfx_mesh->gfx_material_idx = model_mesh->material_idx;
    }

    gfx_model->gfx_materials =
      malloc(sizeof(gfx_material_t) * model->num_materials);
    gfx_model->num_gfx_materials = model->num_materials;

    for (unsigned int j = 0; j < model->num_materials; j++) {
      gfx_material_t *gfx_material     = &gfx_model->gfx_materials[j];
      const material_t *model_material = &model->materials[j];

      gfx_material->diffuse_idx = model_material->diffuse_idx;
      gfx_material->normal_idx  = model_material->normals_idx;
    }
  }

  const int model_vertex_uniform_block_slot = 0;
  gfx_shader pbr_shader = gfx_make_shader(&(gfx_shader_desc){
    .vert = "#version 460 core\n"
            "layout (location = 0) in vec3 v_pos;\n"
            "layout (location = 1) in vec3 v_normal;\n"
            "layout (location = 2) in vec3 v_tangent;\n"
            "layout (location = 3) in vec3 v_bitangent;\n"
            "layout (location = 4) in vec2 v_tex0;\n"
            "layout (location = 5) in vec4 v_col0;\n"
            "uniform mat4 view;\n"
            "uniform mat4 proj;\n"
            "uniform mat4 model;\n"
            "out mat3 tbn;\n"
            "out vec2 texcoord;\n"
            "out vec4 color;\n"
            "void main()\n"
            "{\n"
            "   vec3 n = normalize(mat3(model) * v_normal);\n"
            "   vec3 t = normalize(mat3(model) * v_tangent);\n"
            "   t = normalize(t - dot(t, n) * n);\n"
            "   vec3 b = cross(n, t); // make tangent perpendicular to normal\n"
            "   tbn = mat3(t, b, n); // columns: tangent, bitangent, normal\n"
            "   texcoord = v_tex0;\n"
            "   color = v_col0;\n"
            "   gl_Position = proj * view * model * vec4(v_pos, 1.0);\n"
            "}\0",

    .frag = "#version 460 core\n"
            "uniform sampler2D diffuse;\n"
            "uniform sampler2D normal;\n"
            "in mat3 tbn;\n"
            "in vec2 texcoord;\n"
            "in vec4 color;\n"
            "out vec4 FragColor;\n"
            "void main()\n"
            "{\n"
            "   vec3 n = texture(normal, texcoord).rgb;\n"
            "   n = normalize(n * 2.0 - 1.0);\n"
            "\n"
            "   vec3 worldNormal = normalize(tbn * n);\n"
            "   vec3 lightColor = vec3(2.0, 1.9, 1.7);\n"
            "   vec3 lightDir = normalize(vec3(1.0, 1.0, 1.0));\n"
            "   float ndotl = max(dot(worldNormal, lightDir), 0.0);\n"
            "\n"
            "   vec4 diffuseColor = texture(diffuse, texcoord) * color;\n"
            "   if (diffuseColor.a < 0.5) discard;\n"
            "\n"
            "   vec3 ambient = diffuseColor.rgb * vec3(0.1, 0.14, 0.2);\n"
            "   vec3 diffuse = diffuseColor.rgb * lightColor * ndotl;\n"
            "   FragColor = vec4(ambient + diffuse, 1.0);\n"
            "}\n\0",
    .attributes =
      {
        [0] = {.glsl_name = "v_pos", .format = GFX_VERTEX_FORMAT_VEC3},
        [1] = {.glsl_name = "v_normal", .format = GFX_VERTEX_FORMAT_VEC3},
        [2] = {.glsl_name = "v_tangent", .format = GFX_VERTEX_FORMAT_VEC3},
        [3] = {.glsl_name = "v_bitangent", .format = GFX_VERTEX_FORMAT_VEC3},
        [4] = {.glsl_name = "v_tex0", .format = GFX_VERTEX_FORMAT_VEC2},
        [5] = {.glsl_name = "v_col0", .format = GFX_VERTEX_FORMAT_VEC4},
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
            .glsl_name    = "diffuse",
            .stage        = GFX_SHADERSTAGE_FRAGMENT,
            .view_slot    = 0,
            .sampler_slot = 0,
          },
        [1] =
          {
            .glsl_name    = "normal",
            .stage        = GFX_SHADERSTAGE_FRAGMENT,
            .view_slot    = 1,
            .sampler_slot = 0,
          },
      },
  });

  gfx_shader default_shader = gfx_make_shader(&(gfx_shader_desc){
    .vert = "#version 460 core\n"
            "layout (location = 0) in vec3 v_pos;\n"
            "layout (location = 1) in vec3 v_normal;\n"
            "layout (location = 2) in vec3 v_tangent;\n"
            "layout (location = 3) in vec3 v_bitangent;\n"
            "layout (location = 4) in vec2 v_tex0;\n"
            "layout (location = 5) in vec4 v_col0;\n"
            "uniform mat4 view;\n"
            "uniform mat4 proj;\n"
            "uniform mat4 model;\n"
            "out vec2 texcoord;\n"
            "out vec4 color;\n"
            "out vec3 normal;\n"
            "void main()\n"
            "{\n"
            "   normal      = normalize(mat3(model) * v_normal);\n"
            "   texcoord    = v_tex0;\n"
            "   color       = v_col0;\n"
            "   gl_Position = proj * view * model * vec4(v_pos, 1.0);\n"
            "}\0",
    .frag = "#version 460 core\n"
            "in vec3 normal;\n"
            "in vec2 texcoord;\n"
            "in vec4 color;\n"
            "out vec4 FragColor;\n"
            "void main()\n"
            "{\n"
            "\n"
            "   vec3 worldNormal = normalize(normal);\n"
            "   vec3 lightColor = vec3(2.0, 1.9, 1.7);\n"
            "   vec3 lightDir = normalize(vec3(1.0, 1.0, 1.0));\n"
            "   float ndotl = max(dot(worldNormal, lightDir), 0.0);\n"
            "\n"
            "   vec3 ambient = color.rgb * vec3(0.1, 0.14, 0.2);\n"
            "   vec3 diffuse = color.rgb * lightColor * ndotl;\n"
            "   FragColor = vec4(ambient + diffuse, 1.0);\n"
            "}\n\0",
    .attributes =
      {
        [0] = {.glsl_name = "v_pos", .format = GFX_VERTEX_FORMAT_VEC3},
        [1] = {.glsl_name = "v_normal", .format = GFX_VERTEX_FORMAT_VEC3},
        [2] = {.glsl_name = "v_tangent", .format = GFX_VERTEX_FORMAT_VEC3},
        [3] = {.glsl_name = "v_bitangent", .format = GFX_VERTEX_FORMAT_VEC3},
        [4] = {.glsl_name = "v_tex0", .format = GFX_VERTEX_FORMAT_VEC2},
        [5] = {.glsl_name = "v_col0", .format = GFX_VERTEX_FORMAT_VEC4},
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
  });

  gfx_pipeline pbr_pipeline = gfx_make_pipeline(&(gfx_pipeline_desc){
    .shader = pbr_shader,
    .attributes =
      {
        [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
        [1] = {.format = GFX_VERTEX_FORMAT_VEC3},
        [2] = {.format = GFX_VERTEX_FORMAT_VEC3},
        [3] = {.format = GFX_VERTEX_FORMAT_VEC3},
        [4] = {.format = GFX_VERTEX_FORMAT_VEC2},
        [5] = {.format = GFX_VERTEX_FORMAT_VEC4},
      },
    .primitive = GFX_PRIMITIVE_TRIANGLES,
    .index     = GFX_INDEX_FORMAT_UINT32,
    .depth =
      {
        .is_test      = true,
        .is_write     = true,
        .pixel_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
        .compare_func = GFX_COMPARE_LEQUAL,
      },
    .cull               = GFX_CULL_BACK,
    .alpa_to_coverage   = true,
    .sample_shading     = true,
    .min_sample_shading = 1.0f,
  });

  gfx_pipeline default_pipeline = gfx_make_pipeline(&(gfx_pipeline_desc){
    .shader = default_shader,
    .attributes =
      {
        [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
        [1] = {.format = GFX_VERTEX_FORMAT_VEC3},
        [2] = {.format = GFX_VERTEX_FORMAT_VEC3},
        [3] = {.format = GFX_VERTEX_FORMAT_VEC3},
        [4] = {.format = GFX_VERTEX_FORMAT_VEC2},
        [5] = {.format = GFX_VERTEX_FORMAT_VEC4},
      },
    .primitive = GFX_PRIMITIVE_TRIANGLES,
    .index     = GFX_INDEX_FORMAT_UINT32,
    .depth =
      {
        .is_test      = true,
        .is_write     = true,
        .pixel_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
        .compare_func = GFX_COMPARE_LEQUAL,
      },
    .cull               = GFX_CULL_BACK,
    .alpa_to_coverage   = true,
    .sample_shading     = true,
    .min_sample_shading = 1.0f,
  });

  // clang-format off
  const float skybox_vertices[] = {
    -1.0f, -1.0f, -1.0f,
     1.0f, -1.0f, -1.0f,
     1.0f,  1.0f, -1.0f,
    -1.0f,  1.0f, -1.0f,

    -1.0f, -1.0f,  1.0f,
     1.0f, -1.0f,  1.0f,
     1.0f,  1.0f,  1.0f,
    -1.0f,  1.0f,  1.0f,

    -1.0f, -1.0f, -1.0f,
    -1.0f,  1.0f, -1.0f,
    -1.0f,  1.0f,  1.0f,
    -1.0f, -1.0f,  1.0f,

     1.0f, -1.0f, -1.0f,
     1.0f,  1.0f, -1.0f,
     1.0f,  1.0f,  1.0f,
     1.0f, -1.0f,  1.0f,

    -1.0f, -1.0f, -1.0f,
    -1.0f, -1.0f,  1.0f,
     1.0f, -1.0f,  1.0f,
     1.0f, -1.0f, -1.0f,

    -1.0f,  1.0f, -1.0f,
    -1.0f,  1.0f,  1.0f,
     1.0f,  1.0f,  1.0f,
     1.0f,  1.0f, -1.0f,
  };
  // clang-format on

  gfx_buffer skybox_vbuf = gfx_make_buf(&(gfx_buffer_desc){
    .data  = skybox_vertices,
    .size  = sizeof(skybox_vertices),
    .type  = GFX_TYPE_VERTEX,
    .usage = GFX_USAGE_STATIC,
  });

  // clang-format off
 const uint16_t skybox_indices[] = {
    0, 1, 2,  0, 2, 3,
    6, 5, 4,  7, 6, 4,
    8, 9, 10,  8, 10, 11,
    14, 13, 12,  15, 14, 12,
    16, 17, 18,  16, 18, 19,
    22, 21, 20,  23, 22, 20
  };
  // clang-format on
  gfx_buffer skybox_ibuf = gfx_make_buf(&(gfx_buffer_desc){
    .data  = skybox_indices,
    .size  = sizeof(skybox_indices),
    .type  = GFX_TYPE_INDEX,
    .usage = GFX_USAGE_STATIC,
  });

  const int skybox_vertex_uniform_block_slot = 0;
  gfx_shader skybox_shader = gfx_make_shader(&(gfx_shader_desc){
    .vert = "#version 460 core\n"
            "layout (location = 0) in vec3 v_pos;\n"
            "uniform mat4 mvp;\n"
            "out vec3 tex_coords;\n"
            "void main()\n"
            "{\n"
            "   tex_coords = normalize(v_pos);\n"
            "   gl_Position = mvp * vec4(v_pos, 1.0);\n"
            "}\0",
    .frag = "#version 460 core\n"
            "uniform samplerCube skybox;\n"
            "in vec3 tex_coords;\n"
            "out vec4 FragColor;\n"
            "void main()\n"
            "{\n"
            "   FragColor = texture(skybox, tex_coords);\n"
            "}\n\0",
    .attributes =
      {
        [0] = {.glsl_name = "v_pos", .format = GFX_VERTEX_FORMAT_VEC3},
      },
    .uniform_blocks[skybox_vertex_uniform_block_slot] =
      {
        .stage = GFX_SHADERSTAGE_VERTEX,
        .size  = sizeof(skybox_vertex_uniforms),
        .glsl_uniforms =
          {
            [0] = {.glsl_name = "mvp", .format = GFX_UNIFORM_FORMAT_MAT4},
          },
      },
    .texture_samplers =
      {
        [0] =
          {
            .glsl_name    = "skybox",
            .stage        = GFX_SHADERSTAGE_FRAGMENT,
            .view_slot    = 0,
            .sampler_slot = 0,
          },
      },

  });

  const char *skybox_paths[NUM_CUBE_FACES] = {
    "assets/skyboxes/nissibeach2/nb2_posx.jpg",
    "assets/skyboxes/nissibeach2/nb2_negx.jpg",
    "assets/skyboxes/nissibeach2/nb2_posy.jpg",
    "assets/skyboxes/nissibeach2/nb2_negy.jpg",
    "assets/skyboxes/nissibeach2/nb2_posz.jpg",
    "assets/skyboxes/nissibeach2/nb2_negz.jpg",
  };

  int skybox_w, skybox_h;
  size_t skybox_pixels_size        = 0;
  unsigned char *skybox_pixels_ptr = load_skybox_cubemap(
    skybox_paths, &skybox_w, &skybox_h, &skybox_pixels_size);
  assert(skybox_pixels_size > 0);
  gfx_image skybox_image = gfx_make_image(&(gfx_image_desc){
    .data       = skybox_pixels_ptr,
    .size       = skybox_pixels_size,
    .width      = skybox_w,
    .height     = skybox_h,
    .image_type = GFX_IMAGETYPE_CUBE,
    .pixel_format =
      GFX_PIXELFORMAT_SRGB8A8, // Linearize diffuse skybox textures
  });
  free(skybox_pixels_ptr);

  gfx_view skybox_view = gfx_make_view(&(gfx_view_desc){
    .image     = skybox_image,
    .view_type = GFX_VIEWTYPE_TEXTURE,
  });

  gfx_sampler skybox_sampler = gfx_make_sampler(&(gfx_sampler_desc){
    .min_filter    = GFX_FILTER_LINEAR,
    .mag_filter    = GFX_FILTER_LINEAR,
    .mipmap_filter = GFX_FILTER_LINEAR,
    .wrap_u        = GFX_WRAP_CLAMP_TO_EDGE,
    .wrap_v        = GFX_WRAP_CLAMP_TO_EDGE,
    .wrap_w        = GFX_WRAP_CLAMP_TO_EDGE,
  });

  gfx_pipeline skybox_pipeline = gfx_make_pipeline(&(gfx_pipeline_desc){
    .shader = skybox_shader,
    .attributes =
      {
        [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
      },
    .primitive = GFX_PRIMITIVE_TRIANGLES,
    .index     = GFX_INDEX_FORMAT_UINT16,
    .depth =
      {
        .is_test  = false,
        .is_write = false,
      },
    .cull = GFX_CULL_NONE,
  });

  const int num_msaa_samples = 4;
  gfx_image msaa_color_image = gfx_make_image(&(gfx_image_desc){
    .width        = window_w,
    .height       = window_h,
    .image_type   = GFX_IMAGETYPE_2D,
    .pixel_format = GFX_PIXELFORMAT_RGBA16F, // HDR, stores > 1.0
    .sample_count = num_msaa_samples,
  });

  gfx_view msaa_color_attachment_view = gfx_make_view(&(gfx_view_desc){
    .image     = msaa_color_image,
    .view_type = GFX_VIEWTYPE_COLOR_ATTACHMENT,
  });

  gfx_image resolve_image = gfx_make_image(&(gfx_image_desc){
    .width        = window_w,
    .height       = window_h,
    .image_type   = GFX_IMAGETYPE_2D,
    .pixel_format = GFX_PIXELFORMAT_RGBA16F, // keep HDR until AGX pass
    .sample_count = 1,
  });

  gfx_view msaa_resolve_attachment_view = gfx_make_view(&(gfx_view_desc){
    .image     = resolve_image,
    .view_type = GFX_VIEWTYPE_RESOLVE_ATTACHMENT,
  });

  gfx_view msaa_resolve_texture_view = gfx_make_view(&(gfx_view_desc){
    .image     = resolve_image,
    .view_type = GFX_VIEWTYPE_TEXTURE,
  });

  gfx_sampler msaa_resolve_texture_sampler =
    gfx_make_sampler(&(gfx_sampler_desc){
      .min_filter    = GFX_FILTER_LINEAR,
      .mag_filter    = GFX_FILTER_LINEAR,
      .mipmap_filter = GFX_FILTER_LINEAR,
      .wrap_u        = GFX_WRAP_CLAMP_TO_EDGE,
      .wrap_v        = GFX_WRAP_CLAMP_TO_EDGE,
    });

  gfx_image msaa_depthstencil_image = gfx_make_image(&(gfx_image_desc){
    .width        = window_w,
    .height       = window_h,
    .image_type   = GFX_IMAGETYPE_2D,
    .pixel_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
    .sample_count = num_msaa_samples,
  });

  gfx_view msaa_depthstencil_attachment_view = gfx_make_view(&(gfx_view_desc){
    .image     = msaa_depthstencil_image,
    .view_type = GFX_VIEWTYPE_DEPTHSTENCIL_ATTACHMENT,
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
    .vert = "#version 460 core\n"
            "layout (location = 0) in vec3 v_pos;\n"
            "layout (location = 1) in vec2 v_texcoord0;\n"
            "out vec2 uv;\n"
            "void main()\n"
            "{\n"
            "   gl_Position = vec4(v_pos.x, v_pos.y, v_pos.z, 1.0);\n"
            "   uv          = v_texcoord0;\n"
            "}\0",
    .frag =
      "#version 460 core\n"
      "uniform sampler2D color_tex;\n"
      "in  vec2 uv;\n"
      "out vec4 frag_color;\n"
      "\n"
      "vec3 agxDefaultContrastApprox(vec3 x) {\n"
      "   vec3 x2 = x * x;\n"
      "   vec3 x4 = x2 * x2;\n"
      "   return 15.5      * x4 * x2\n"
      "        - 40.14    * x4 * x\n"
      "        + 31.96    * x4\n"
      "        - 6.868    * x2 * x\n"
      "        + 0.4298   * x2\n"
      "        + 0.1191   * x\n"
      "        - 0.00232;\n"
      "}\n"
      "\n"
      "vec3 agx(vec3 val) {\n"
      "   const mat3 agx_mat = mat3(\n"
      "       0.842479062253094,  0.0423282422610123, 0.0423756549057051,\n"
      "       0.0784335999999992, 0.878468636469772,  0.0784336,\n"
      "       0.0792237451477643, 0.0791661274605434, 0.879142973793104);\n"
      "   val = agx_mat * val;\n"
      "   val = clamp(log2(max(val, 1e-10)), -12.47393, 4.026069);\n"
      "   val = (val + 12.47393) / (4.026069 + 12.47393);\n"
      "   return agxDefaultContrastApprox(val);\n"
      "}\n"
      "\n"
      "vec3 agxEotf(vec3 val) {\n"
      "   const mat3 agx_mat_inv = mat3(\n"
      "        1.19687900512017,   -0.0528968517574562, -0.0529716355144438,\n"
      "       -0.0980208811401368,  1.15190312990417,   -0.0980434501171241,\n"
      "       -0.0990297440797205, -0.0989611768448433,  1.15107367264116);\n"
      "   val = agx_mat_inv * val;\n"
      "   return max(val, 0.0);\n"
      "}\n"
      "\n"
      "void main() {\n"
      "   float exposure  = 1.0;\n"
      "   vec3 hdr        = texture(color_tex, uv).rgb * exposure;\n"
      "   vec3 mapped     = agxEotf(agx(hdr));\n"
      "   frag_color      = vec4(mapped, 1.0);\n"
      "}\n\0",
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
            .stage        = GFX_SHADERSTAGE_FRAGMENT,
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
      .depth =
        {
          .is_test  = false,
          .is_write = false,
        },
    });

  double t0                  = get_time_seconds();
  float angle                = 0;
  int tab_pressed_last_frame = GLFW_RELEASE;
  int camera_mode            = 0;
  while (!glfwWindowShouldClose(window)) {
    double t1 = get_time_seconds();
    double dt = t1 - t0;
    t0        = t1;

    int w, h;
    glfwGetFramebufferSize(window, &w, &h);

    int tabState = glfwGetKey(window, GLFW_KEY_TAB);
    if (tabState == GLFW_PRESS && tab_pressed_last_frame == GLFW_RELEASE) {
      camera_mode++;
      if (camera_mode >= 2)
        camera_mode = 0;
    }
    tab_pressed_last_frame = tabState;

    mat44_t cam_view = {0};

    float fov       = vecmath_radians(60.0f);
    float aspect    = (float)w / (float)h;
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
      cam_view = mat44_look_at_rh(cam_pos, vec3_add(cam_pos, forward), up);

      break;
    }
    }

    gfx_swapchain swapchain = {
      .opengl = {.framebuffer = 0},
    };

    gfx_pass geomerty_pass = {
      .width        = w,
      .height       = h,
      .color_format = GFX_PIXELFORMAT_RGBA16F,
      .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
      .swapchain    = swapchain,
      .attachments =
        {
          .colors[0]     = msaa_color_attachment_view,
          .resolves[0]   = msaa_resolve_attachment_view,
          .depth_stencil = msaa_depthstencil_attachment_view,
        },
    };
    gfx_begin_pass(&geomerty_pass);

    // Draw skybox
    gfx_use_pipeline(&skybox_pipeline);

    mat44_t cam_view_no_translation = cam_view;
    cam_view_no_translation.w.x     = 0;
    cam_view_no_translation.w.y     = 0;
    cam_view_no_translation.w.z     = 0;

    skybox_vertex_uniforms skybox_vertex_uniforms = {
      .mvp = mat44_mul_mat44(cam_view_no_translation, cam_proj),
    };
    gfx_use_uniforms(skybox_vertex_uniform_block_slot, &skybox_vertex_uniforms,
      sizeof(skybox_vertex_uniforms));

    gfx_use_bindings(&(gfx_bindings){
      .vertex_buffer = skybox_vbuf,
      .index_buffer  = skybox_ibuf,
      .views[0]      = skybox_view,
      .samplers[0]   = skybox_sampler,
    });
    gfx_draw(0, 36, 1);

    // Draw scene models
    for (int i = 0; i < num_example_scene_models; i++) {
      const model_t *model   = example_scene_models[i];
      gfx_model_t *gfx_model = &example_scene_gfx_models[i];

      model_vertex_uniforms model_vertex_uniforms = {
        .view  = cam_view,
        .proj  = cam_proj,
        .model = gfx_model->transform,
      };

      for (unsigned int mesh_i = 0; mesh_i < model->num_meshes; mesh_i++) {
        const gfx_mesh_t *gfx_mesh = &gfx_model->gfx_meshes[mesh_i];

        uint32_t base_element  = gfx_mesh->index_offset;
        uint32_t num_elements  = gfx_mesh->num_indices;
        uint32_t num_instances = 1;

        bool is_default_mat = gfx_mesh->gfx_material_idx == INVALID_MATERIAL_ID;

        if (!is_default_mat) {
          gfx_use_pipeline(&pbr_pipeline);
        } else {
          gfx_use_pipeline(&default_pipeline);
        }

        gfx_use_uniforms(model_vertex_uniform_block_slot,
          &model_vertex_uniforms, sizeof(model_vertex_uniforms));

        gfx_bindings bindings = (gfx_bindings){
          .vertex_buffer = gfx_model->vbuf,
          .index_buffer  = gfx_model->ibuf,
        };
        if (!is_default_mat) {
          const gfx_material_t *gfx_mat =
            &gfx_model->gfx_materials[gfx_mesh->gfx_material_idx];

          if (gfx_mat->diffuse_idx != INVALID_TEXTURE_ID)
            bindings.views[0] = gfx_model->gfx_views[gfx_mat->diffuse_idx];
          if (gfx_mat->normal_idx != INVALID_TEXTURE_ID)
            bindings.views[1] = gfx_model->gfx_views[gfx_mat->normal_idx];

          bindings.samplers[0] = pbr_sampler;
        }
        gfx_use_bindings(&bindings);

        gfx_draw(base_element, num_elements, num_instances);
      }
    }

    gfx_end_pass(&geomerty_pass);

    gfx_pass post_processing_pass = {
      .width        = w,
      .height       = h,
      .color_format = GFX_PIXELFORMAT_RGBA8,
      .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
      .swapchain    = swapchain,
    };
    gfx_begin_pass(&post_processing_pass);
    gfx_use_pipeline(&post_processing_pipeline);
    gfx_use_bindings(&(gfx_bindings){
      .vertex_buffer = fullscreen_vertex_buffer,
      .views[0]      = msaa_resolve_texture_view,
      .samplers[0]   = msaa_resolve_texture_sampler,
    });
    gfx_draw(0, 6, 1);
    gfx_end_pass(&post_processing_pass);

    gfx_flush();

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  gfx_shut();

  glfwDestroyWindow(window);

  glfwTerminate();
  exit(EXIT_SUCCESS);
} // end of "main"
