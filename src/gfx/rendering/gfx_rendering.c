#include "rendering/gfx_rendering.h"

#include "gfx_common.h"
#include "gfx_memory.h"
#include "platform/gfx_platform.h"

#if defined( GFX_OPENGL )
#include "gfx_opengl.c"
#elif defined( GFX_VULKAN )
#include "gfx_vulkan.c"
#endif

_gfx_mem_pool_t *_GFX_POOL_BUFFERS = NULL;
_gfx_mem_pool_t *_GFX_POOL_IMAGES = NULL;
_gfx_mem_pool_t *_GFX_POOL_VIEWS = NULL;
_gfx_mem_pool_t *_GFX_POOL_SAMPLERS = NULL;
_gfx_mem_pool_t *_GFX_POOL_SHADERS = NULL;
_gfx_mem_pool_t *_GFX_POOL_PIPELINES = NULL;

// Resource Creation
gfx_buffer gfx_create_buffer( const gfx_buffer_desc *desc ) {
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  uint32_t id = _gfx_pool_alloc( _GFX_POOL_BUFFERS );
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );

  _gfx_buffer_t *_buf =
    (void *)_GFX_POOL_GET( _GFX_POOL_BUFFERS, id, _gfx_buffer_t );
  GFX_ASSERT( _buf );

#if defined( GFX_OPENGL )
  _gfx_gl_create_buffer( _buf, desc );
#elif defined( GFX_VULKAN )
  _gfx_vk_create_buffer( _buf, desc );
#endif

  return ( gfx_buffer ){ id };
}

gfx_buffer gfx_destroy_buffer( const gfx_buffer *buf ) {
  GFX_UNUSED( buf );
  GFX_ASSERT( buf );
  GFX_ASSERT( buf->id != GFX_INVALID_POOL_ID );

  _gfx_buffer_t *_buf =
    (void *)_GFX_POOL_GET( _GFX_POOL_BUFFERS, buf->id, _gfx_buffer_t );
  GFX_ASSERT( _buf );

#if defined( GFX_OPENGL )
  _gfx_gl_destroy_buffer( _buf );
#elif defined( GFX_VULKAN )
  _gfx_vk_destroy_buffer( _buf );
#endif

  _gfx_pool_free( _GFX_POOL_BUFFERS, buf->id );

  return ( gfx_buffer ){ GFX_INVALID_POOL_ID };
}

gfx_image gfx_create_image( const gfx_image_desc *desc ) {
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  uint32_t id = _gfx_pool_alloc( _GFX_POOL_IMAGES );
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );

  _gfx_image_t *_img =
    (void *)_GFX_POOL_GET( _GFX_POOL_IMAGES, id, _gfx_image_t );
  GFX_ASSERT( _img );

#if defined( GFX_OPENGL )
  _gfx_gl_create_image( _img, desc );
#elif defined( GFX_VULKAN )
  _gfx_vk_create_image( _img, desc );
#endif

  return ( gfx_image ){ id };
}

gfx_image gfx_destroy_image( const gfx_image *img ) {
  GFX_UNUSED( img );
  GFX_ASSERT( img );
  GFX_ASSERT( img->id != GFX_INVALID_POOL_ID );

  _gfx_image_t *_img =
    (void *)_GFX_POOL_GET( _GFX_POOL_IMAGES, img->id, _gfx_image_t );
  GFX_ASSERT( _img );

#if defined( GFX_OPENGL )
  _gfx_gl_destroy_image( _img );
#elif defined( GFX_VULKAN )
  _gfx_vk_destroy_image( _img );
#endif

  _gfx_pool_free( _GFX_POOL_IMAGES, img->id );

  return ( gfx_image ){ GFX_INVALID_POOL_ID };
}

gfx_view gfx_create_view( const gfx_view_desc *desc ) {
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  uint32_t id = _gfx_pool_alloc( _GFX_POOL_VIEWS );
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );

  _gfx_view_t *view = (void *)_GFX_POOL_GET( _GFX_POOL_VIEWS, id, _gfx_view_t );
  GFX_ASSERT( view );

#if defined( GFX_OPENGL )
  _gfx_gl_create_view( view, desc );
#elif defined( GFX_VULKAN )
  _gfx_vk_create_view( view, desc );
#endif

  return ( gfx_view ){ id };
}

gfx_view gfx_destroy_view( const gfx_view *view ) {
  GFX_UNUSED( view );
  GFX_ASSERT( view );
  GFX_ASSERT( view->id != GFX_INVALID_POOL_ID );

  _gfx_view_t *_view =
    (void *)_GFX_POOL_GET( _GFX_POOL_VIEWS, view->id, _gfx_view_t );
  GFX_ASSERT( _view );

#if defined( GFX_OPENGL )
  _gfx_gl_destroy_view( _view );
#elif defined( GFX_VULKAN )
  _gfx_vk_destroy_view( _view );
#endif

  _gfx_pool_free( _GFX_POOL_VIEWS, view->id );

  return ( gfx_view ){ GFX_INVALID_POOL_ID };
}

gfx_sampler gfx_create_sampler( const gfx_sampler_desc *desc ) {
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  uint32_t id = _gfx_pool_alloc( _GFX_POOL_SAMPLERS );
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );

  _gfx_sampler_t *_sampler =
    (void *)_GFX_POOL_GET( _GFX_POOL_SAMPLERS, id, _gfx_sampler_t );
  GFX_ASSERT( _sampler );

#if defined( GFX_OPENGL )
  // _gfx_gl_create_sampler( _sampler, desc );
#elif defined( GFX_VULKAN )
  _gfx_vk_create_sampler( _sampler, desc );
#endif

  return ( gfx_sampler ){ id };
}

gfx_sampler gfx_destroy_sampler( const gfx_sampler *sampler ) {
  GFX_ASSERT( sampler );
  _gfx_sampler_t *_sampler =
    (void *)_GFX_POOL_GET( _GFX_POOL_SAMPLERS, sampler->id, _gfx_sampler_t );
  GFX_ASSERT( _sampler );

#if defined( GFX_OPENGL )
  // _gfx_gl_destroy_sampler( _sampler );
#elif defined( GFX_VULKAN )
  _gfx_vk_destroy_sampler( _sampler );
#endif

  return ( gfx_sampler ){ GFX_INVALID_POOL_ID };
}

gfx_shader gfx_create_shader( const gfx_shader_desc *desc ) {
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  uint32_t id = _gfx_pool_alloc( _GFX_POOL_SHADERS );
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );

  _gfx_shader_t *_shader =
    (void *)_GFX_POOL_GET( _GFX_POOL_SHADERS, id, _gfx_shader_t );
  GFX_ASSERT( _shader );
  *_shader = ( _gfx_shader_t ){ 0 };

#if defined( GFX_OPENGL )
  _gfx_gl_create_shader( _shader, desc );
#elif defined( GFX_VULKAN )
  _gfx_vk_create_shader( _shader, desc );
#endif

  return ( gfx_shader ){ id };
}

void gfx_destroy_shader( gfx_shader *shader ) {
  GFX_UNUSED( shader );
  GFX_ASSERT( shader );
  GFX_ASSERT( shader->id != GFX_INVALID_POOL_ID );

  _gfx_shader_t *_shader =
    (void *)_GFX_POOL_GET( _GFX_POOL_SHADERS, shader->id, _gfx_shader_t );
  GFX_ASSERT( _shader );

#if defined( GFX_OPENGL )
  _gfx_gl_destroy_shader( _shader );
#elif defined( GFX_VULKAN )
  _gfx_vk_destroy_shader( _shader );
#endif

  _gfx_pool_free( _GFX_POOL_SHADERS, shader->id );

  shader->id = GFX_INVALID_POOL_ID;
}

gfx_pipeline_desc _gfx_pipeline_desc_defaults( const gfx_pipeline_desc *desc ) {
  gfx_pipeline_desc _desc = { 0 };
  _desc = *desc;

  if ( _desc.primitive == GFX_PRIMITIVE_INVALID ) {
    _desc.primitive = GFX_PRIMITIVE_TRIANGLES;
  }

  return _desc;
}

gfx_pipeline gfx_create_pipeline( const gfx_pipeline_desc *desc ) {
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  uint32_t id = _gfx_pool_alloc( _GFX_POOL_PIPELINES );
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );

  _gfx_pipeline_t *_pipeline =
    (void *)_GFX_POOL_GET( _GFX_POOL_PIPELINES, id, _gfx_pipeline_t );
  GFX_ASSERT( _pipeline );

  // gfx_pipeline_desc _desc = _gfx_pipeline_desc_defaults( desc );

#if defined( GFX_OPENGL )
  // _gfx_gl_create_pipeline( _pipeline, desc );
#elif defined( GFX_VULKAN )
  _gfx_vk_create_pipeline( _pipeline, desc );
#endif

  return ( gfx_pipeline ){ id };
}

gfx_pipeline gfx_destroy_pipeline( const gfx_pipeline *pipeline ) {
  GFX_UNUSED( pipeline );
  GFX_ASSERT( pipeline );
  GFX_ASSERT( pipeline->id != GFX_INVALID_POOL_ID );

  _gfx_pipeline_t *_pipeline =
    (void *)_GFX_POOL_GET( _GFX_POOL_PIPELINES, pipeline->id, _gfx_pipeline_t );
  GFX_ASSERT( _pipeline );

#if defined( GFX_OPENGL )
  // _gfx_gl_destroy_pipeline( _pipeline );
#elif defined( GFX_VULKAN )
  _gfx_vk_destroy_pipeline( _pipeline );
#endif

  _gfx_pool_free( _GFX_POOL_PIPELINES, pipeline->id );

  return ( gfx_pipeline ){ GFX_INVALID_POOL_ID };
}

// Render Commands

gfx_render _gfx_pass_defaults( const gfx_render *pass ) {
  GFX_UNUSED( pass );
  GFX_ASSERT( pass );

  gfx_render _pass = { 0 };
  _pass = *pass;

  GFX_ASSERT( _pass.viewport_rect.z > 0 );
  GFX_ASSERT( _pass.viewport_rect.w > 0 );

  return _pass;
}

gfx_swap _gfx_swap_defaults( const gfx_swap *swap ) {
  GFX_UNUSED( swap );
  GFX_ASSERT( swap );

  gfx_swap _swap = { 0 };
  _swap = *swap;

  return _swap;
}

// void gfx_begin_swap( const gfx_swap *swap )
// {
//   GFX_UNUSED( swap );
//   GFX_ASSERT( swap );
//
//   const gfx_swap _swap = _gfx_swap_defaults( swap );
//   (void)_swap;
//
// #if defined( GFX_OPENGL )
// #elif defined( GFX_VULKAN )
//   _gfx_vk_begin_swap( &_swap );
// #endif
// }

// void gfx_end_swap()
// {
// #if defined( GFX_OPENGL )
// #elif defined( GFX_VULKAN )
//   _gfx_vk_end_swap();
// #endif
// }

gfx_view gfx_get_swapchain_view( void ) {
#if defined( GFX_OPENGL )
  // return _gfx_gl_get_swapchain_view();
#elif defined( GFX_VULKAN )
  return _gfx_vk_get_swapchain_view();
#endif
  return ( gfx_view ){ GFX_INVALID_POOL_ID };
}

void gfx_begin_render( const gfx_render *r ) {
  GFX_UNUSED( r );
  GFX_ASSERT( r );
#if defined( GFX_OPENGL )
  // _gfx_gl_begin_render( r );
#elif defined( GFX_VULKAN )
  _gfx_vk_begin_render( r );
#endif
}

void gfx_end_render() {
#if defined( GFX_OPENGL )
  // _gfx_gl_end_render();
#elif defined( GFX_VULKAN )
  _gfx_vk_end_render();
#endif
}

void gfx_begin_compute( const gfx_compute *compute ) {
  GFX_UNUSED( compute );
  GFX_ASSERT( compute );

#if defined( GFX_OPENGL )
#elif defined( GFX_VULKAN )
#endif
}

void gfx_end_compute( const gfx_compute *compute ) {
  GFX_UNUSED( compute );
  GFX_ASSERT( compute );

#if defined( GFX_OPENGL )
#elif defined( GFX_VULKAN )
#endif
}

void gfx_use_pipeline( const gfx_pipeline *pipeline ) {
  GFX_UNUSED( pipeline );
  GFX_ASSERT( pipeline );
  GFX_ASSERT( pipeline->id != GFX_INVALID_POOL_ID );

  _gfx_pipeline_t *_pipeline =
    (void *)_GFX_POOL_GET( _GFX_POOL_PIPELINES, pipeline->id, _gfx_pipeline_t );
  GFX_ASSERT( _pipeline );

#if defined( GFX_OPENGL )
  // _gfx_gl_use_pipeline( _pipeline );
#elif defined( GFX_VULKAN )
  _gfx_vk_use_pipeline( _pipeline );
#endif
}

void gfx_bind_geometry_buffers( const gfx_geometry_buffer_binds *binds ) {
  GFX_UNUSED( binds );
  GFX_ASSERT( binds );

#if defined( GFX_OPENGL )
  // _gfx_gl_bind_geometry_buffers( binds );
#elif defined( GFX_VULKAN )
  _gfx_vk_bind_geometry_buffers( binds );
#endif
}

void gfx_use_image_sampler( const gfx_image_binding *bind ) {
  GFX_UNUSED( bind );
  GFX_ASSERT( bind );
#if defined( GFX_OPENGL )
  // _gfx_gl_use_image_sampler( bind );
#elif defined( GFX_VULKAN )
  _gfx_vk_use_image_sampler( bind );
#endif
}

void gfx_use_uniforms( const gfx_uniforms *uniforms ) {
  GFX_UNUSED( uniforms );
  GFX_ASSERT( uniforms );

#if defined( GFX_OPENGL )
  // _gfx_gl_use_uniforms( uniforms );
#elif defined( GFX_VULKAN )
  _gfx_vk_use_uniforms( uniforms );
#endif
}

void gfx_dispatch( int num_groups_x, int num_groups_y, int num_groups_z ) {
  GFX_UNUSED( num_groups_x );
  GFX_UNUSED( num_groups_y );
  GFX_UNUSED( num_groups_z );

#if defined( GFX_OPENGL )
#elif defined( GFX_VULKAN )
#endif
}

void gfx_draw( const gfx_draw_desc *desc ) {
  GFX_ASSERT( desc );

#if defined( GFX_OPENGL )
  // _gfx_gl_draw( base_element, num_elements, num_instances );
#elif defined( GFX_VULKAN )
  // Using 0 for base instance and vertex always for consistent API
  uint32_t base_instance = 0;
  uint32_t base_vertex = 0;
  _gfx_vk_draw( desc->base_element, desc->num_elements, desc->num_instances,
                base_instance, base_vertex );
#endif
}

void _gfx_create_mem_pools( void ) {
  _GFX_POOL_BUFFERS = GFX_ALLOC( sizeof( _gfx_mem_pool_t ) );
  _GFX_POOL_IMAGES = GFX_ALLOC( sizeof( _gfx_mem_pool_t ) );
  _GFX_POOL_VIEWS = GFX_ALLOC( sizeof( _gfx_mem_pool_t ) );
  _GFX_POOL_SAMPLERS = GFX_ALLOC( sizeof( _gfx_mem_pool_t ) );
  _GFX_POOL_SHADERS = GFX_ALLOC( sizeof( _gfx_mem_pool_t ) );
  _GFX_POOL_PIPELINES = GFX_ALLOC( sizeof( _gfx_mem_pool_t ) );

  GFX_ASSERT( _GFX_POOL_BUFFERS );
  GFX_ASSERT( _GFX_POOL_IMAGES );
  GFX_ASSERT( _GFX_POOL_VIEWS );
  GFX_ASSERT( _GFX_POOL_SAMPLERS );
  GFX_ASSERT( _GFX_POOL_SHADERS );
  GFX_ASSERT( _GFX_POOL_PIPELINES );

  const uint32_t initial_mem_pool_size = 64;

  _gfx_mem_pool_init( _GFX_POOL_BUFFERS, sizeof( _gfx_buffer_t ),
                      initial_mem_pool_size );
  _gfx_mem_pool_init( _GFX_POOL_IMAGES, sizeof( _gfx_image_t ),
                      initial_mem_pool_size );
  _gfx_mem_pool_init( _GFX_POOL_VIEWS, sizeof( _gfx_view_t ),
                      initial_mem_pool_size );
  _gfx_mem_pool_init( _GFX_POOL_SAMPLERS, sizeof( _gfx_sampler_t ),
                      initial_mem_pool_size );
  _gfx_mem_pool_init( _GFX_POOL_SHADERS, sizeof( _gfx_shader_t ),
                      initial_mem_pool_size );
  _gfx_mem_pool_init( _GFX_POOL_PIPELINES, sizeof( _gfx_pipeline_t ),
                      initial_mem_pool_size );
}

void _gfx_destroy_buffer_callback( uint32_t id ) {
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );
  gfx_destroy_buffer( &( gfx_buffer ){ id } );
}

void _gfx_destroy_image_callback( uint32_t id ) {
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );
  gfx_destroy_image( &( gfx_image ){ id } );
}

void _gfx_destroy_view_callback( uint32_t id ) {
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );
  gfx_destroy_view( &( gfx_view ){ id } );
}

void _gfx_destroy_sampler_callback( uint32_t id ) {
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );
  gfx_destroy_sampler( &( gfx_sampler ){ id } );
}

void _gfx_destroy_shader_callback( uint32_t id ) {
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );
  gfx_destroy_shader( &( gfx_shader ){ id } );
}

void _gfx_destroy_pipeline_callback( uint32_t id ) {
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );
  gfx_destroy_pipeline( &( gfx_pipeline ){ id } );
}

void _gfx_destroy_resources( void ) {
  GFX_ASSERT( _GFX_POOL_BUFFERS );
  GFX_ASSERT( _GFX_POOL_IMAGES );
  GFX_ASSERT( _GFX_POOL_VIEWS );
  GFX_ASSERT( _GFX_POOL_SAMPLERS );
  GFX_ASSERT( _GFX_POOL_SHADERS );
  GFX_ASSERT( _GFX_POOL_PIPELINES );

  _gfx_mem_pool_reset( _GFX_POOL_BUFFERS, _gfx_destroy_buffer_callback );
  _gfx_mem_pool_reset( _GFX_POOL_IMAGES, _gfx_destroy_image_callback );
  _gfx_mem_pool_reset( _GFX_POOL_VIEWS, _gfx_destroy_view_callback );
  _gfx_mem_pool_reset( _GFX_POOL_SAMPLERS, _gfx_destroy_sampler_callback );
  _gfx_mem_pool_reset( _GFX_POOL_SHADERS, _gfx_destroy_shader_callback );
  _gfx_mem_pool_reset( _GFX_POOL_PIPELINES, _gfx_destroy_pipeline_callback );
}

void _gfx_destroy_mem_pools( void ) {
  GFX_ASSERT( _GFX_POOL_BUFFERS );
  GFX_ASSERT( _GFX_POOL_IMAGES );
  GFX_ASSERT( _GFX_POOL_VIEWS );
  GFX_ASSERT( _GFX_POOL_SAMPLERS );
  GFX_ASSERT( _GFX_POOL_SHADERS );
  GFX_ASSERT( _GFX_POOL_PIPELINES );

  _gfx_mem_pool_destroy( _GFX_POOL_BUFFERS );
  _gfx_mem_pool_destroy( _GFX_POOL_IMAGES );
  _gfx_mem_pool_destroy( _GFX_POOL_VIEWS );
  _gfx_mem_pool_destroy( _GFX_POOL_SAMPLERS );
  _gfx_mem_pool_destroy( _GFX_POOL_SHADERS );
  _gfx_mem_pool_destroy( _GFX_POOL_PIPELINES );

  GFX_FREE( _GFX_POOL_BUFFERS );
  GFX_FREE( _GFX_POOL_IMAGES );
  GFX_FREE( _GFX_POOL_VIEWS );
  GFX_FREE( _GFX_POOL_SAMPLERS );
  GFX_FREE( _GFX_POOL_SHADERS );
  GFX_FREE( _GFX_POOL_PIPELINES );
}

void _gfx_debug_alive_resources( void ) {
  _GFX_LOG_DEBUG( "Alive Resources Summary" );

  uint32_t num_buffers = _gfx_mem_pool_get_num_alive( _GFX_POOL_BUFFERS );
  _GFX_LOG_DEBUG( "_GFX_POOL_BUFFERS NUM ALIVE: %u", num_buffers );

  uint32_t num_images = _gfx_mem_pool_get_num_alive( _GFX_POOL_IMAGES );
  _GFX_LOG_DEBUG( "_GFX_POOL_IMAGES NUM ALIVE: %u", num_images );

  uint32_t num_views = _gfx_mem_pool_get_num_alive( _GFX_POOL_VIEWS );
  _GFX_LOG_DEBUG( "_GFX_POOL_VIEWS NUM ALIVE: %u", num_views );

  uint32_t num_samplers = _gfx_mem_pool_get_num_alive( _GFX_POOL_SAMPLERS );
  _GFX_LOG_DEBUG( "_GFX_POOL_SAMPLERS NUM ALIVE: %u", num_samplers );

  uint32_t num_shaders = _gfx_mem_pool_get_num_alive( _GFX_POOL_SHADERS );
  _GFX_LOG_DEBUG( "_GFX_POOL_SHADERS NUM ALIVE: %u", num_shaders );

  uint32_t num_pipelines = _gfx_mem_pool_get_num_alive( _GFX_POOL_PIPELINES );
  _GFX_LOG_DEBUG( "_GFX_POOL_PIPELINES NUM ALIVE: %u", num_pipelines );

  uint32_t total = num_buffers + num_images + num_views + num_samplers +
                   num_shaders + num_pipelines;
  _GFX_LOG_DEBUG( "TOTAL RESOURCES ALIVE: %u", total );

  if ( total > 0 ) {
    _GFX_LOG_WARN( "WARNING: %u resources still alive before shutdown! Call "
                   "_gfx_destroy_resources() to clean them up.",
                   total );
  }
}

void _gfx_rendering_begin_frame( void ) {
#if defined( GFX_OPENGL )
  _gfx_gl_rendering_begin_frame();
#elif defined( GFX_VULKAN )
  _gfx_vk_rendering_begin_frame();
#endif
}

void _gfx_rendering_end_frame( void ) {
#if defined( GFX_OPENGL )
  _gfx_gl_rendering_end_frame();
#elif defined( GFX_VULKAN )
  _gfx_vk_rendering_end_frame();
#endif
}

void _gfx_init_rendering( const gfx_platform_environment_t *e ) {
  _gfx_create_mem_pools();

#if defined( GFX_OPENGL )
  _gfx_gl_init_backend( e );
#elif defined( GFX_VULKAN )
  _gfx_vk_init_backend( e );
#endif
}

void _gfx_shut_rendering( void ) {
  _gfx_destroy_resources();
  _gfx_debug_alive_resources();

#if defined( GFX_OPENGL )
  _gfx_gl_shut_backend();
#elif defined( GFX_VULKAN )
  _gfx_vk_shut_backend();
#endif

  _gfx_destroy_mem_pools();
}
