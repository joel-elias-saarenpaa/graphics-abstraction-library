#include <stddef.h>  // size_t
#include <stdbool.h> // bool
#include <stdint.h>  // uint32_t

#include <vecmath/vecmath.h>

// Header declarations

// Compile-time constants
enum {
  GFX_MAX_VLAYOUT_ATTRIBS   = 8,
  GFX_MAX_VBUFFER_BINDSLOTS = 8,
  GFX_MAX_MESH_SUBMESHES    = 8,
};

typedef struct vattrib {
  uint32_t id;
} vattrib;

typedef struct vlayout {
  uint32_t id;
} vlayout;

typedef struct shader {
  uint32_t id;
} shader;

typedef struct buffer {
  uint32_t id;
} buffer;

typedef struct bindings {
  uint32_t id;
} bindings;

typedef struct pipeline {
  uint32_t id;
} pipeline;

typedef enum vformat {
  GFX_VFORMAT_INVALID,
  GFX_VFORMAT_FLOAT,
  GFX_VFORMAT_VEC2,
  GFX_VFORMAT_VEC3,
  GFX_VFORMAT_VEC4,
  GFX_VFORMAT_INT,
} vformat;

typedef enum index_type {
  GFX_INDEXTYPE_NONE,
  GFX_INDEXTYPE_UINT16,
  GFX_INDEXTYPE_UINT32,
} index_type;

typedef struct vattrib_desc_t {
  const char *name;
  vformat format;
} vattrib_desc_t;

typedef struct vlayout_desc_t {
  vattrib attributes[GFX_MAX_VLAYOUT_ATTRIBS];
} vlayout_desc_t;

typedef struct shader_desc_t {
  const char *source; // Source for high-level lab
} shader_desc_t;

typedef struct shader_t {

} shader_t;

typedef enum buffer_type {
  GFX_VERTEX_BUFFER,
  GFX_INDEX_BUFFER,
  GFX_STORAGE_BUFFER,
} buffer_type;

typedef enum buffer_usage {
  GFX_USAGE_STATIC,
  GFX_USAGE_DYNAMIC,
  GFX_USAGE_STREAM,
} buffer_usage;

typedef struct buffer_desc_t {
  void *data;
  size_t size;
  buffer_usage usage;
} buffer_desc_t;

typedef struct bindings_t {
  buffer vertex_buffers[GFX_MAX_VBUFFER_BINDSLOTS];
  buffer index_buffer;
} bindings_t;

typedef enum face_winding {
  GFX_FACEWIND_CW,
  GFX_FACEWIND_CCW,
} face_winding;

typedef enum primitive_type {
  GFX_PRIMITIVE_TRIANGLES,
  GFX_PRIMITIVE_TRIANGLE_STRIP,
  GFX_PRIMITIVE_LINES,
  GFX_PRIMITIVE_LINE_STRIP,
  GFX_PRIMITIVE_POINTS,
} primitive_type;

typedef struct pipeline_desct_t {
  shader shader;
  // - Cull mode
  // - Depth comparison
  // - Depth write
  // - Stencil test
  // - Blend mode
  vlayout vlayout;
  primitive_type primitive_type;
  index_type index_type;
  face_winding face_winding;
  uint8_t sample_count;
  bool alpha_to_coverage;
} pipeline_desct_t;

vattrib gfx_create_vattrib(const vattrib_desc_t *va);
vlayout gfx_create_vlayout(const vlayout_desc_t *vl);
shader gfx_create_shader(const shader_desc_t *s);
buffer gfx_create_buffer(const buffer_desc_t *b);
pipeline gfx_create_pipeline(const pipeline_desct_t *p);

void gfx_apply_shader(const shader *s);
void gfx_apply_uniform_mat44(const shader *s, const char *name, mat44_t m);

void gfx_apply_pipeline(const pipeline *r);
void gfx_apply_bindings(const bindings_t *b);

void gfx_draw(int base_element, int num_elements, int num_instances);

void gfx_begin_pass(void);
void gfx_end_pass(void);
void gfx_execute(void);

// #define vbuffer_begin(name) float name##_vertices[] = {
// #define MESH_VERTEX(...) VERTEX(__VA_ARGS__)
// #define vbuffer_end };

// Implementation
#ifdef GFX_IMPL

#endif
