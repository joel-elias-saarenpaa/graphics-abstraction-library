#include "rendering/gfx_rendering.h"

#include "gfx_memory.h"

#if defined( GFX_OPENGL )
#include "rendering/gfx_opengl.h"
#elif defined( GFX_VULKAN )
#include "rendering/gfx_vulkan.h"
#endif

_gfx_mem_pool_t *_GFX_POOL_BUFFERS           = NULL;
_gfx_mem_pool_t *_GFX_POOL_IMAGES            = NULL;
_gfx_mem_pool_t *_GFX_POOL_VIEWS             = NULL;
_gfx_mem_pool_t *_GFX_POOL_SAMPLERS          = NULL;
_gfx_mem_pool_t *_GFX_POOL_SHADERS           = NULL;
_gfx_mem_pool_t *_GFX_POOL_RENDER_PIPELINES  = NULL;
_gfx_mem_pool_t *_GFX_POOL_COMPUTE_PIPELINES = NULL;
_gfx_mem_pool_t *_GFX_POOL_SWAPCHAINS        = NULL;

// Resource Creation

gfx_buffer gfx_create_buf( const gfx_buffer_desc *desc )
{
  GFX_UNUSED( desc );
  uint32_t id = _gfx_pool_alloc( _GFX_POOL_BUFFERS );
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );

#if defined( GFX_OPENGL )
  void *buf = (void *)_GFX_POOL_GET( _GFX_POOL_BUFFERS, id, _gfx_gl_buffer_t );
  GFX_ASSERT( buf );
  buf = _gfx_gl_create_buf( buf, desc );
#elif defined( GFX_VULKAN )
#endif

  return (gfx_buffer){ id };
}

gfx_buffer gfx_destroy_buf( const gfx_buffer *buf )
{
  GFX_UNUSED( buf );
  GFX_ASSERT( buf->id != GFX_INVALID_POOL_ID );

#if defined( GFX_OPENGL )
  void *buf = (void *)_GFX_POOL_GET( _GFX_POOL_BUFFERS, id, _gfx_gl_buffer_t );
  GFX_ASSERT( buf );
  _gfx_gl_destroy_buf( _buf );
#elif defined( GFX_VULKAN )
#endif

  _gfx_pool_free( _GFX_POOL_BUFFERS, buf->id );

  return (gfx_buffer){ GFX_INVALID_POOL_ID };
}

gfx_image gfx_create_image( const gfx_image_desc *desc )
{
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  uint32_t id = _gfx_pool_alloc( _GFX_POOL_IMAGES );
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );

#if defined( GFX_OPENGL )
  void *img = (void *)_GFX_POOL_GET( _GFX_POOL_IMAGES, id, _gfx_gl_image_t );
  GFX_ASSERT( img );
  img = _gfx_gl_create_img( img, desc );
#elif defined( GFX_VULKAN )
#endif

  return (gfx_image){ id };
}

gfx_image gfx_destroy_image( const gfx_image *img )
{
  GFX_UNUSED( img );
  GFX_ASSERT( img );
  GFX_ASSERT( img->id != GFX_INVALID_POOL_ID );

#if defined( GFX_OPENGL )
  void *_img =
    (void *)_GFX_POOL_GET( _GFX_POOL_IMAGES, img->id, _gfx_gl_image_t );
  GFX_ASSERT( _img );
  _gfx_gl_destroy_img( _img );
#elif defined( GFX_VULKAN )
#endif

  _gfx_pool_free( _GFX_POOL_IMAGES, img->id );

  return (gfx_image){ GFX_INVALID_POOL_ID };
}

gfx_view gfx_create_view( const gfx_view_desc *desc )
{
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  uint32_t id = _gfx_pool_alloc( _GFX_POOL_VIEWS );
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );

#if defined( GFX_OPENGL )
  void *view = (void *)_GFX_POOL_GET( _GFX_POOL_VIEWS, id, _gfx_gl_view_t );
  GFX_ASSERT( view );
  view = _gfx_gl_create_view( view, desc );
#elif defined( GFX_VULKAN )
  void *view = (void *)_GFX_POOL_GET( _GFX_POOL_VIEWS, id, _gfx_vk_view_t );
  GFX_ASSERT( view );
  view = _gfx_vk_create_view( view, desc );
#endif

  return (gfx_view){ id };
}

gfx_view gfx_destroy_view( const gfx_view *view )
{
  GFX_UNUSED( view );
  GFX_ASSERT( view );

#if defined( GFX_OPENGL )
  void *_view =
    (void *)_GFX_POOL_GET( _GFX_POOL_VIEWS, view->id, _gfx_gl_view_t );
  GFX_ASSERT( _view );
  _gfx_gl_destroy_view( _view );
#elif defined( GFX_VULKAN )
#endif

  _gfx_pool_free( _GFX_POOL_VIEWS, view->id );

  return (gfx_view){ GFX_INVALID_POOL_ID };
}

// gfx_sampler gfx_create_sampler(const gfx_sampler_desc *desc) {
//   GFX_UNUSED(desc);
// }

gfx_shader gfx_create_vertex_shader( const gfx_shader_desc *desc )
{
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  uint32_t id = _gfx_pool_alloc( _GFX_POOL_SHADERS );
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );

#if defined( GFX_OPENGL )
  void *shader =
    (void *)_GFX_POOL_GET( _GFX_POOL_SHADERS, id, _gfx_gl_shader_t );
  GFX_ASSERT( shader );
  shader = _gfx_gl_create_vertex_shader( shader, desc );
#elif defined( GFX_VULKAN )
#endif

  return (gfx_shader){ id };
}

gfx_shader gfx_create_fragment_shader( const gfx_shader_desc *desc )
{
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  uint32_t id = _gfx_pool_alloc( _GFX_POOL_SHADERS );
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );

#if defined( GFX_OPENGL )
  void *shader =
    (void *)_GFX_POOL_GET( _GFX_POOL_SHADERS, id, _gfx_gl_shader_t );
  GFX_ASSERT( shader );
  shader = _gfx_gl_create_fragment_shader( shader, desc );
#elif defined( GFX_VULKAN )
#endif

  return (gfx_shader){ id };
}

gfx_shader gfx_create_compute_shader( const gfx_shader_desc *desc )
{
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  uint32_t id = _gfx_pool_alloc( _GFX_POOL_SHADERS );
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );

#if defined( GFX_OPENGL )
  void *shader =
    (void *)_GFX_POOL_GET( _GFX_POOL_SHADERS, id, _gfx_gl_shader_t );
  GFX_ASSERT( shader );
  shader = _gfx_gl_create_compute_shader( shader, desc );
#elif defined( GFX_VULKAN )
#endif

  return (gfx_shader){ id };
}

gfx_shader gfx_destroy_shader( const gfx_shader shader )
{
  GFX_UNUSED( shader );
  GFX_ASSERT( shader.id != GFX_INVALID_POOL_ID );

#if defined( GFX_OPENGL )
  void *shader =
    (void *)_GFX_POOL_GET( _GFX_POOL_SHADERS, id, _gfx_gl_shader_t );
  GFX_ASSERT( shader );
  _gfx_gl_destroy_shader( _shader );
#elif defined( GFX_VULKAN )
#endif

  _gfx_pool_free( _GFX_POOL_SHADERS, shader.id );

  return (gfx_shader){ GFX_INVALID_POOL_ID };
}

gfx_render_pipeline gfx_create_render_pipeline(
  const gfx_render_pipeline_desc *desc )
{
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  uint32_t id = _gfx_pool_alloc( _GFX_POOL_RENDER_PIPELINES );
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );

#if defined( GFX_OPENGL )
  void *pipeline = (void *)_GFX_POOL_GET(
    _GFX_POOL_RENDER_PIPELINES, id, _gfx_gl_render_pipeline_t );
  GFX_ASSERT( pipeline );
  pipeline = _gfx_gl_create_render_pipeline( pipeline, desc );
#elif defined( GFX_VULKAN )
#endif

  return (gfx_render_pipeline){ id };
}

gfx_render_pipeline gfx_destroy_render_pipeline(
  const gfx_render_pipeline *pipeline )
{
  GFX_UNUSED( pipeline );
  GFX_ASSERT( pipeline->id != GFX_INVALID_POOL_ID );

#if defined( GFX_OPENGL )
  void *pipeline = (void *)_GFX_POOL_GET(
    _GFX_POOL_RENDER_PIPELINES, id, _gfx_gl_render_pipeline_t );
  GFX_ASSERT( pipeline );
  _gfx_gl_destroy_render_pipeline( _pipeline );
#elif defined( GFX_VULKAN )
#endif

  _gfx_pool_free( _GFX_POOL_RENDER_PIPELINES, pipeline->id );

  return (gfx_render_pipeline){ GFX_INVALID_POOL_ID };
}

gfx_compute_pipeline gfx_create_compute_pipeline(
  const gfx_compute_pipeline_desc *desc )
{
}

gfx_swapchain gfx_create_swapchain( const gfx_swapchain_desc *desc )
{
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  uint32_t id = _gfx_pool_alloc( _GFX_POOL_SWAPCHAINS );
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );

#if defined( GFX_OPENGL )
  void *sc =
    (void *)_GFX_POOL_GET( _GFX_POOL_SWAPCHAINS, id, _gfx_gl_swapchain_t );
  GFX_ASSERT( sc );
  sc = _gfx_gl_create_swapchain( sc );
#elif defined( GFX_VULKAN )
  void *sc =
    (void *)_GFX_POOL_GET( _GFX_POOL_SWAPCHAINS, id, _gfx_vk_swapchain_t );
  GFX_ASSERT( sc );
  sc = _gfx_vk_create_swapchain( sc, desc );
#endif

  return (gfx_swapchain){ id };
}

gfx_swapchain gfx_destroy_swapchain( const gfx_swapchain *sc )
{
  GFX_UNUSED( sc );
  GFX_ASSERT( sc->id != GFX_INVALID_POOL_ID );

#if defined( GFX_OPENGL )
  void *_sc =
    (void *)_GFX_POOL_GET( _GFX_POOL_SWAPCHAINS, sc->id, _gfx_gl_swapchain_t );
  GFX_ASSERT( _sc );
  _gfx_gl_destroy_swapchain( _sc );
#elif defined( GFX_VULKAN )
  void *_sc =
    (void *)_GFX_POOL_GET( _GFX_POOL_SWAPCHAINS, sc->id, _gfx_vk_swapchain_t );
  GFX_ASSERT( _sc );
  _gfx_vk_destroy_swapchain( _sc );
#endif

  _gfx_pool_free( _GFX_POOL_SWAPCHAINS, sc->id );

  return (gfx_swapchain){ GFX_INVALID_POOL_ID };
}

gfx_view gfx_swapchain_acquire( const gfx_swapchain *sc )
{
  GFX_UNUSED( sc );

#if defined( GFX_OPENGL )
  void *sc =
    (void *)_GFX_POOL_GET( _GFX_POOL_SWAPCHAINS, id, _gfx_gl_swapchain_t );
  GFX_ASSERT( sc );
  return _gfx_gl_swapchain_acquire( _sc );
#elif defined( GFX_VULKAN )
  void *_sc =
    (void *)_GFX_POOL_GET( _GFX_POOL_SWAPCHAINS, sc->id, _gfx_vk_swapchain_t );
  GFX_ASSERT( _sc );
  return _gfx_vk_swapchain_acquire( _sc );
#endif
}

// Render Commands

// Swapchain image must be at colors[0], because  OpenGL enforces this via
// framebuffer 0 and it keeps the API consistent across backends
void gfx_begin_render( const gfx_pass *pass )
{
  GFX_UNUSED( pass );
  GFX_ASSERT( pass );

#if defined( GFX_OPENGL )
  _gfx_gl_begin_render( &_pass );
#elif defined( GFX_VULKAN )
#endif
}

gfx_pass _gfx_pass_defaults( const gfx_pass *pass )
{
  GFX_UNUSED( pass );
  GFX_ASSERT( pass );

  GFX_ASSERT( pass->vp_w > 0 );
  GFX_ASSERT( pass->vp_h > 0 );

  return *pass;
}

void gfx_end_render( const gfx_pass *pass )
{
  GFX_UNUSED( pass );
  GFX_ASSERT( pass );

  const gfx_pass _pass = _gfx_pass_defaults( pass );
  (void)_pass;

#if defined( GFX_OPENGL )
  _gfx_gl_end_render( &_pass );
#elif defined( GFX_VULKAN )
#endif
}

void gfx_begin_compute( const gfx_compute *compute )
{
  GFX_UNUSED( compute );
  GFX_ASSERT( compute );

#if defined( GFX_OPENGL )
#elif defined( GFX_VULKAN )
#endif
}

void gfx_end_compute( const gfx_compute *compute )
{
  GFX_UNUSED( compute );
  GFX_ASSERT( compute );

#if defined( GFX_OPENGL )
#elif defined( GFX_VULKAN )
#endif
}

void gfx_use_render_pipeline( const gfx_render_pipeline *pipeline )
{
  GFX_UNUSED( pipeline );
  GFX_ASSERT( pipeline );

#if defined( GFX_OPENGL )
  void *_pipeline = (void *)_GFX_POOL_GET(
    _GFX_POOL_RENDER_PIPELINES, pipeline->id, _gfx_gl_render_pipeline_t );
  GFX_ASSERT( _pipeline );

  _gfx_gl_use_render_pipeline( _pipeline );
#elif defined( GFX_VULKAN )
#endif
}

void gfx_use_render_bindings( const gfx_render_bindings *binds )
{
  GFX_UNUSED( binds );
  GFX_ASSERT( binds );

#if defined( GFX_OPENGL )
  _gfx_gl_use_render_bindings( binds );
#elif defined( GFX_VULKAN )
#endif
}

void gfx_use_uniforms(
  const int uniform_block_slot, const void *data, size_t size )
{
  GFX_UNUSED( uniform_block_slot );
  GFX_UNUSED( data );
  GFX_UNUSED( size );
  GFX_ASSERT( uniform_block_slot >= 0 ||
              uniform_block_slot < GFX_MAX_UNIFORMBLOCK_BINDSLOTS );
  GFX_ASSERT( data );

#if defined( GFX_OPENGL )
#elif defined( GFX_VULKAN )
#endif
}

void gfx_dispatch( int num_groups_x, int num_groups_y, int num_groups_z )
{
  GFX_UNUSED( num_groups_x );
  GFX_UNUSED( num_groups_y );
  GFX_UNUSED( num_groups_z );

#if defined( GFX_OPENGL )
#elif defined( GFX_VULKAN )
#endif
}

void gfx_draw(
  uint32_t base_element, uint32_t num_elements, uint32_t num_instances )
{
  GFX_UNUSED( base_element );
  GFX_UNUSED( num_elements );
  GFX_UNUSED( num_instances );

#if defined( GFX_OPENGL )
  _gfx_gl_draw( base_element, num_elements, num_instances );
#elif defined( GFX_VULKAN )
#endif
}

void gfx_present( const gfx_swapchain *sc )
{
  GFX_UNUSED( sc );

#if defined( GFX_OPENGL )
  _gfx_gl_present( sc );
#elif defined( GFX_VULKAN )
#endif
}

gfx_render_environment_desc _gfx_desc_defaults(
  const gfx_render_environment_desc *desc )
{
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  gfx_render_environment_desc _desc = { 0 };

  _desc.buffer_pool_size          = max( desc->buffer_pool_size, 64 );
  _desc.image_pool_size           = max( desc->image_pool_size, 64 );
  _desc.view_pool_size            = max( desc->view_pool_size, 64 );
  _desc.sampler_pool_size         = max( desc->sampler_pool_size, 64 );
  _desc.shader_pool_size          = max( desc->shader_pool_size, 64 );
  _desc.render_pipeline_pool_size = max( desc->render_pipeline_pool_size, 64 );
  _desc.compute_pipeline_pool_size =
    max( desc->compute_pipeline_pool_size, 64 );
  _desc.swapchain_pool_size = max( desc->swapchain_pool_size, 64 );

  _desc.backend = desc->backend;

  return _desc;
}

void _gfx_init_rendering( const gfx_render_environment_desc *desc )
{
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );
#if defined( GFX_OPENGL )
  _gfx_gl_init_backend( desc );
#elif defined( GFX_VULKAN )
  _gfx_vk_init_backend( desc );
#endif
}

void _gfx_shut_rendering( void )
{
#if defined( GFX_OPENGL )
  _gfx_gl_shut_backend();
#elif defined( GFX_VULKAN )
  _gfx_vk_shut_backend();
#endif
}
