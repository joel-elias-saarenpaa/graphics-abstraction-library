#ifndef GFX_H_
#define GFX_H_

#ifndef GFX_ASSERT
  #include <assert.h>
  #define GFX_ASSERT(condition) assert(condition)
#endif

#include <stddef.h>  // size_t
#include <stdbool.h> // bool
#include <stdint.h>  // uintXX_t

#include <vecmath.h>

// Resource handles

#define GFX_INVALID_ID 0

typedef struct _gfx_buffer {
  uint32_t id;
} gfx_buffer;

typedef struct _gfx_shader {
  uint32_t id;
} gfx_shader;

// Public Types

typedef enum _gfx_backend {
  GFX_BACKEND_OPENGLCORE,
  GFX_BACKEND_VULKAN,
} gfx_backend;

typedef enum _gfx_pixel_format {
  GFX_PIXELFORMAT_NONE,

  GFX_PIXELFORMAT_R8,
  GFX_PIXELFORMAT_RG8,
  GFX_PIXELFORMAT_RGBA8,
  GFX_PIXELFORMAT_BGRA8,

  GFX_PIXELFORMAT_R16F,
  GFX_PIXELFORMAT_RG16F,
  GFX_PIXELFORMAT_RGBA16F,

  GFX_PIXELFORMAT_R32F,
  GFX_PIXELFORMAT_RG32F,
  GFX_PIXELFORMAT_RGBA32F,

  GFX_PIXELFORMAT_DEPTH,
  GFX_PIXELFORMAT_DEPTH_STENCIL,

  GFX_PIXELFORMAT_SRGB8A8
} gfx_pixel_format;

typedef struct _gfx_env_glcore {
  gfx_pixel_format color_format;
  gfx_pixel_format depth_format;
  uint16_t sample_count;
} gfx_env_glcore;

// typedef struct gfx_env_vulkan {
// } gfx_env_vulkan;

typedef struct _gfx_env {
  gfx_env_glcore glcore;
  // gfx_env_vulkan vulkan;
} gfx_env;

typedef struct _gfx_config {
  uint16_t buffer_pool_size;
  gfx_env env;
} gfx_config;

typedef enum _gfx_buffer_type {
  GFX_TYPE_VERTEX,
  GFX_TYPE_INDEX,
  GFX_TYPE_STORAGE,
} gfx_buffer_type;

typedef enum _gfx_buffer_usage {
  GFX_USAGE_STATIC,
  GFX_USAGE_DYNAMIC,
  GFX_USAGE_STREAM,
} gfx_buffer_usage;

typedef struct _gfx_buffer_desc {
  const void *data;
  size_t size;
  gfx_buffer_type type;
  gfx_buffer_usage usage;
} gfx_buffer_desc;

typedef struct _gfx_shader_desc {

} gfx_shader_desc;

// Public API

gfx_buffer gfx_make_buf(const gfx_buffer_desc *desc);
gfx_shader gfx_make_shader(const gfx_shader_desc *desc);

void gfx_init(const gfx_config *cfg);
void gfx_shut();

// Implementation

#define GFX_IMPL
#define GFX_DEBUG
#define GFX_OPENGL_CORE

#ifdef GFX_IMPL
  #if !(defined(GFX_OPENGL_CORE) || defined(GFX_VULKAN))
    #error "No backend selected. Define GFX_OPENGL_CORE or GFX_VULKAN."
  #endif
  #if (defined(GFX_OPENGL_CORE) && defined(GFX_VULKAN))
    #error "Only one backend can be defined at a time."
  #endif

  #include <stdlib.h> // malloc, free

  #if defined(GFX_OPENGL_CORE)
    #include <glad/glad.h>
    #define GLFW_INCLUDE_NONE
    #include <GLFW/glfw3.h>
  #endif

  // Memory Pooling

  #define GFX_POOL_MAX_CHUNKS 1024

typedef struct {
  uint8_t pool[GFX_POOL_MAX_CHUNKS][64];
  uint32_t free_list[GFX_POOL_MAX_CHUNKS];
  uint8_t alive[GFX_POOL_MAX_CHUNKS]; // allocation state
  uint32_t free_count;
  uint32_t size; // total_chunks
} _gfx_mem_pool_t;

void _gfx_mem_pool_init(_gfx_mem_pool_t *mp, uint32_t total_chunks) {
  if (total_chunks > GFX_POOL_MAX_CHUNKS)
    total_chunks = GFX_POOL_MAX_CHUNKS;

  mp->size       = total_chunks;
  mp->free_count = total_chunks;

  for (uint32_t i = 0; i < total_chunks; i++) {
    mp->free_list[i] = total_chunks - 1 - i;
    mp->alive[i]     = 0;
  }
}

void _gfx_mem_pool_reset(_gfx_mem_pool_t *mp) {
  mp->free_count = mp->size;

  for (uint32_t i = 0; i < mp->size; i++) {
    mp->free_list[i] = mp->size - 1 - i;
    mp->alive[i]     = 0;
  }
}

uint32_t _gfx_pool_alloc(_gfx_mem_pool_t *mp) {
  if (mp->free_count == 0)
    return GFX_INVALID_ID;

  uint32_t id   = mp->free_list[--mp->free_count];
  mp->alive[id] = 1;
  return id;
}

bool _gfx_is_valid_alloc_id(uint32_t id) {
  return id > 0 && id < UINT32_MAX;
}

void _gfx_pool_free(_gfx_mem_pool_t *mp, uint32_t id) {
  if (id >= mp->size || !mp->alive[id])
    return;

  mp->alive[id]                   = 0;
  mp->free_list[mp->free_count++] = id;
}

void *_gfx_pool_ptr(_gfx_mem_pool_t *mp, uint32_t id) {
  return (void *)mp->pool[id];
}

  #if defined(GFX_OPENGL_CORE)

typedef struct _gfx_gl_buffer_t {
  size_t size;
  gfx_buffer_usage usage;

  GLuint gl_buf;
} _gfx_gl_buffer_t;
typedef _gfx_gl_buffer_t _gfx_buffer_t;

  #endif

  #if defined(GFX_VULKAN)

typedef struct _gfx_gl_buffer_t {
  size_t size;
  gfx_buffer_usage usage;

  // TODO: Vulkan specific buffer implementation
} _gfx_gl_buffer_t;
typedef _gfx_gl_buffer_t _gfx_buffer_t;

  #endif

typedef _gfx_gl_buffer_t _gfx_buffer_t;

typedef struct _gfx_state_t {
  _gfx_mem_pool_t pool_buffers;
  _gfx_mem_pool_t shader_buffers;
} _gfx_state_t;
static _gfx_state_t _gfx;

  // Backend Implementation - OpenGL Core 3.3

  #define GL_INVALID_TARGET 0
GLenum _gfx_gl_target(const gfx_buffer_type type) {
  switch (type) {
  case GFX_TYPE_VERTEX:
    return GL_VERTEX_ARRAY;
  case GFX_TYPE_INDEX:
    return GL_ELEMENT_ARRAY_BUFFER;
  case GFX_TYPE_STORAGE:
    return GL_SHADER_STORAGE_BUFFER;
  }
  return GL_INVALID_TARGET;
}

  #define GL_INVALID_USAGE 0
GLenum _gfx_gl_usage(const gfx_buffer_usage usage) {
  switch (usage) {
  case GFX_USAGE_STATIC:
    return GL_STATIC_DRAW;
  case GFX_USAGE_DYNAMIC:
    return GL_DYNAMIC_DRAW;
  case GFX_USAGE_STREAM:
    return GL_STREAM_DRAW;
  }
  return GL_INVALID_USAGE;
}

// GFX Buffers

gfx_buffer gfx_make_buf(const gfx_buffer_desc *desc) {
  uint32_t id = _gfx_pool_alloc(&_gfx.pool_buffers);
  if (_gfx_is_valid_alloc_id(id)) {
    _gfx_buffer_t *handle =
      (_gfx_buffer_t *)_gfx_pool_ptr(&_gfx.pool_buffers, id);

  #if defined(GFX_OPENGL_CORE)
    GLuint gl_buf = 0;
    glGenBuffers(1, &gl_buf);

    const GLenum gl_target = _gfx_gl_target(desc->type);
    const GLenum gl_usage  = _gfx_gl_usage(desc->usage);

    glBindBuffer(gl_target, gl_buf);
    glBufferData(gl_target, desc->size, 0, gl_usage);
    if (desc->data)
      glBufferSubData(gl_target, 0, desc->size, desc->data);
    glBindBuffer(gl_target, 0);

    handle->gl_buf = gl_buf;
    handle->size   = desc->size;
    handle->usage  = desc->usage;

  #elif defined(GFX_VULKAN)
        // TODO
  #endif
  }
  return (gfx_buffer){.id = id};
}

// GFX Shaders
gfx_shader gfx_make_shader(const gfx_shader_desc *desc) {
  uint32_t id = _gfx_pool_alloc(&_gfx.shader_buffers);
  if (_gfx_is_valid_alloc_id(id)) {
    _gfx_buffer_t *handle =
      (_gfx_buffer_t *)_gfx_pool_ptr(&_gfx.shader_buffers, id);

  #if defined(GFX_OPENGL_CORE)

  #elif defined(GFX_VULKAN)
        // TODO
  #endif
  }
  return (gfx_shader){.id = id};
}

// GFX Initialization

void _gfx_init_backend(const gfx_config *cfg) {
  (void)cfg;
  #ifdef GFX_OPENGL_CORE
  #elif GFX_VULKAN
  #endif
}

void _gfx_init_mem_pools(const gfx_config *cfg) {
  size_t pool_size = 128;

  if (cfg->buffer_pool_size > 0)
    pool_size = cfg->buffer_pool_size;

  _gfx_mem_pool_init(&_gfx.pool_buffers, pool_size);
}

void gfx_init(const gfx_config *cfg) {
  _gfx_init_mem_pools(cfg);
  _gfx_init_backend(cfg);
}

// GFX Shutdown
void _gfx_shut_backend() {
  for (uint32_t i = 0; i < _gfx.pool_buffers.size; i++) {
    if (!_gfx.pool_buffers.alive[i])
      continue;

  #if defined(GFX_OPENGL_CORE)

    _gfx_buffer_t *handle = (_gfx_buffer_t *)_gfx.pool_buffers.pool[i];
    glDeleteBuffers(1, &handle->gl_buf);

  #elif defined(GFX_VULKAN)

  #endif
  }
}

void _gfx_shut_mem_pools() {
  _gfx_mem_pool_reset(&_gfx.pool_buffers);
}

void gfx_shut() {
  _gfx_shut_backend();
  _gfx_shut_mem_pools();
}

#endif // GFX_IMPL
#endif // GFX_H_
