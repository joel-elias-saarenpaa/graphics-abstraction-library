#include "gfx/rendering/gfx_rendering.h"
#include "gfx/gfx_memory.h"

#if defined( GFX_OPENGL )
#include "gfx_opengl.c"
#elif defined( GFX_VULKAN )
#include "gfx_vulkan.c"
#endif

static size_t _pool_block_sizes[NUM_POOLS] = {
  [IMAGE_POOL] = sizeof( _gfx_image_t ),
  [VIEW_POOL] = sizeof( _gfx_view_t ),
  [SAMPLER_POOL] = sizeof( _gfx_sampler_t ),
  [BUFFER_POOL] = sizeof( _gfx_buffer_t ),
  [SHADER_POOL] = sizeof( _gfx_shader_t ),
  [PIPELINE_POOL] = sizeof( _gfx_pipeline_t ),
};

static uint32_t _pool_total_chunks[NUM_POOLS] = {
  [IMAGE_POOL] = MAX_BINDLESS_TEX,
  [VIEW_POOL] = MAX_BINDLESS_TEX,
  [SAMPLER_POOL] = MAX_BINDLESS_SAMP,
  [BUFFER_POOL] = 4096,
  [SHADER_POOL] = 64,
  [PIPELINE_POOL] = 64,
};

_gfx_mem_pool_t **_pools = NULL;

#define GFX_DEFINE_POOL_HELPER_IMPL( name, type, pool_index )                  \
                                                                               \
  uint32_t _gfx_alloc_##name( void ) {                                         \
    uint32_t id = _gfx_pool_alloc( _pools[pool_index] );                       \
    GFX_ASSERT( id != GFX_INVALID_POOL_ID );                                   \
    return id;                                                                 \
  }                                                                            \
                                                                               \
  void _gfx_free_##name( uint32_t id ) {                                       \
    _gfx_pool_free( _pools[pool_index], id );                                  \
  }                                                                            \
                                                                               \
  _gfx_##type##_t *_gfx_get_##name##_ptr( uint32_t id ) {                      \
    _gfx_##type##_t *obj =                                                     \
      (void *)_GFX_POOL_GET( _pools[pool_index], id, struct _gfx_##type##_t ); \
    GFX_ASSERT( obj );                                                         \
    return obj;                                                                \
  }

GFX_DEFINE_POOL_HELPER_IMPL( image, image, IMAGE_POOL )
GFX_DEFINE_POOL_HELPER_IMPL( view, view, VIEW_POOL )
GFX_DEFINE_POOL_HELPER_IMPL( sampler, sampler, SAMPLER_POOL )
GFX_DEFINE_POOL_HELPER_IMPL( buffer, buffer, BUFFER_POOL )
GFX_DEFINE_POOL_HELPER_IMPL( shader, shader, SHADER_POOL )
GFX_DEFINE_POOL_HELPER_IMPL( pipeline, pipeline, PIPELINE_POOL )

void _gfx_init_resource_pools( void ) {
  _pools = GFX_ALLOC( sizeof( _gfx_mem_pool_t * ) * NUM_POOLS );
  GFX_ASSERT( _pools );
  for ( uint32_t i = 0; i < NUM_POOLS; i++ ) {
    _pools[i] = GFX_ALLOC( sizeof( _gfx_mem_pool_t ) );
    GFX_ASSERT( _pools[i] );
    _gfx_mem_pool_init( _pools[i], _pool_block_sizes[i],
                        _pool_total_chunks[i] );
  }
}
void _gfx_destroy_memory_pools( void ) {
  GFX_ASSERT( _pools );
  for ( uint32_t i = 0; i < NUM_POOLS; i++ ) {
    GFX_ASSERT( _pools[i] );
    _gfx_mem_pool_destroy( _pools[i] );
    GFX_FREE( _pools[i] );
  }
  GFX_FREE( _pools );
}

gfx_bump_alloc_t gfx_bump_alloc( uint32_t size, uint32_t align ) {
#if defined( GFX_OPENGL )
#elif defined( GFX_VULKAN )
  return _gfx_vk_bump_alloc( size, align );
#endif
  GFX_ASSERT( 0 );

  return ( gfx_bump_alloc_t ){ 0 };
}
void gfx_bump_reset( void ) {
#if defined( GFX_OPENGL )
  GFX_ASSERT( 0 );
#elif defined( GFX_VULKAN )
  _gfx_vk_bump_reset();
#endif
}

gfx_image gfx_create_image( const gfx_image_desc *desc ) {
  uint32_t id = _gfx_alloc_image();
  _gfx_image_t *image = _gfx_get_image_ptr( id );
  *image = ( _gfx_image_t ){ 0 };

#if defined( GFX_OPENGL )
  _gfx_gl_create_image( image, desc );
#elif defined( GFX_VULKAN )
  _gfx_vk_create_image( image, desc );
#endif

  return ( gfx_image ){ id };
}
void gfx_destroy_image( gfx_image *image ) {
  _gfx_image_t *_image = _gfx_get_image_ptr( image->id );
#if defined( GFX_OPENGL )
  _gfx_gl_destroy_image( _image );
#elif defined( GFX_VULKAN )
  _gfx_vk_destroy_image( _image );
#endif
  _gfx_free_image( image->id );
  image->id = GFX_INVALID_POOL_ID;
}

gfx_view gfx_create_view( const gfx_view_desc *desc ) {
  uint32_t id = _gfx_alloc_view();
  _gfx_view_t *view = _gfx_get_view_ptr( id );
  *view = ( _gfx_view_t ){ 0 };
#if defined( GFX_OPENGL )
  _gfx_gl_create_view( view, desc );
#elif defined( GFX_VULKAN )
  _gfx_vk_create_view( view, desc );
#endif
  return ( gfx_view ){ id };
}
void gfx_destroy_view( gfx_view *view ) {
  _gfx_view_t *_view = _gfx_get_view_ptr( view->id );

#if defined( GFX_OPENGL )
  _gfx_gl_destroy_view( _view );
#elif defined( GFX_VULKAN )
  _gfx_vk_destroy_view( _view );
#endif

  _gfx_free_view( view->id );
  view->id = GFX_INVALID_POOL_ID;
}
uint32_t gfx_get_texture_heap_idx( const gfx_view *view ) {
  _gfx_view_t *_view = _gfx_get_view_ptr( view->id );
#if defined( GFX_OPENGL )
  GFX_ASSERT( 0 );
#elif defined( GFX_VULKAN )
  return _gfx_vk_get_texture_heap_idx( _view );
#endif
}

gfx_sampler gfx_create_sampler( const gfx_sampler_desc *desc ) {
  uint32_t id = _gfx_alloc_sampler();
  _gfx_sampler_t *sampler = _gfx_get_sampler_ptr( id );
  *sampler = ( _gfx_sampler_t ){ 0 };

#if defined( GFX_OPENGL )
  _gfx_gl_create_sampler( sampler, desc );
#elif defined( GFX_VULKAN )
  _gfx_vk_create_sampler( sampler, desc );
#endif

  return ( gfx_sampler ){ id };
}
void gfx_destroy_sampler( gfx_sampler *sampler ) {
  if ( sampler->id == GFX_INVALID_POOL_ID )
    return;

  _gfx_sampler_t *_sampler = _gfx_get_sampler_ptr( sampler->id );

#if defined( GFX_OPENGL )
  _gfx_gl_destroy_sampler( _sampler );
#elif defined( GFX_VULKAN )
  _gfx_vk_destroy_sampler( _sampler );
#endif

  _gfx_free_sampler( sampler->id );
  sampler->id = GFX_INVALID_POOL_ID;
}
uint32_t gfx_get_sampler_heap_idx( const gfx_sampler *sampler ) {
  _gfx_sampler_t *_sampler = _gfx_get_sampler_ptr( sampler->id );
#if defined( GFX_OPENGL )
  GFX_ASSERT( 0 );
#elif defined( GFX_VULKAN )
  return _gfx_vk_get_sampler_heap_idx( _sampler );
#endif
}

gfx_buffer gfx_create_buffer( const gfx_buffer_desc *desc ) {
  uint32_t id = _gfx_alloc_buffer();
  _gfx_buffer_t *buffer = _gfx_get_buffer_ptr( id );
  *buffer = ( _gfx_buffer_t ){ 0 };
#if defined( GFX_OPENGL )
  GFX_ASSERT( 0 );
#elif defined( GFX_VULKAN )
  _gfx_vk_create_buffer( buffer, desc );
#endif
  return ( gfx_buffer ){ id };
}
void gfx_destroy_buffer( gfx_buffer *buffer ) {
  _gfx_buffer_t *_buffer = _gfx_get_buffer_ptr( buffer->id );
#if defined( GFX_OPENGL )
  GFX_ASSERT( 0 );
#elif defined( GFX_VULKAN )
  _gfx_vk_destroy_buffer( _buffer );
#endif
  _gfx_free_buffer( buffer->id );
  buffer->id = GFX_INVALID_POOL_ID;
}
uint64_t gfx_get_buffer_gpu_address( const gfx_buffer *buffer ) {
  const _gfx_buffer_t *_buffer = _gfx_get_buffer_ptr( buffer->id );
#if defined( GFX_OPENGL )
  GFX_ASSERT( 0 );
#elif defined( GFX_VULKAN )
  return _gfx_vk_get_buffer_gpu_address( _buffer );
#endif
  GFX_ASSERT( 0 );
}

gfx_shader gfx_create_shader( const gfx_shader_desc *desc ) {
  uint32_t id = _gfx_alloc_shader();
  _gfx_shader_t *shader = _gfx_get_shader_ptr( id );
  *shader = ( _gfx_shader_t ){ 0 };
#if defined( GFX_OPENGL )
  _gfx_gl_create_shader( shader, desc );
#elif defined( GFX_VULKAN )
  _gfx_vk_create_shader( shader, desc );
#endif
  return ( gfx_shader ){ id };
}
void gfx_destroy_shader( gfx_shader *shader ) {
  _gfx_shader_t *_shader = _gfx_get_shader_ptr( shader->id );
#if defined( GFX_OPENGL )
  _gfx_gl_destroy_shader( _shader );
#elif defined( GFX_VULKAN )
  _gfx_vk_destroy_shader( _shader );
#endif
  _gfx_free_shader( shader->id );
  shader->id = GFX_INVALID_POOL_ID;
}

gfx_pipeline gfx_create_pipeline( const gfx_pipeline_desc *desc ) {
  uint32_t id = _gfx_alloc_pipeline();
  _gfx_pipeline_t *pipeline = _gfx_get_pipeline_ptr( id );
  *pipeline = ( _gfx_pipeline_t ){ 0 };
  pipeline->shader = _gfx_get_shader_ptr( desc->shader.id );
#if defined( GFX_OPENGL )
  // _gfx_gl_create_pipeline( pipeline, desc );
#elif defined( GFX_VULKAN )
  _gfx_vk_create_pipeline( pipeline, desc );
#endif
  return ( gfx_pipeline ){ id };
}
void gfx_destroy_pipeline( gfx_pipeline *pipeline ) {
  _gfx_pipeline_t *_pipeline = _gfx_get_pipeline_ptr( pipeline->id );
#if defined( GFX_OPENGL )
  // _gfx_gl_destroy_pipeline( _pipeline );
#elif defined( GFX_VULKAN )
  _gfx_vk_destroy_pipeline( _pipeline );
#endif
  _gfx_free_pipeline( pipeline->id );
  pipeline->id = GFX_INVALID_POOL_ID;
}

void gfx_begin_offscreen_render( const gfx_offscreen_render *render ) {
#if defined( GFX_OPENGL )
  GFX_ASSERT( 0 );
#elif defined( GFX_VULKAN )
  _gfx_vk_begin_offscreen_render( render );
#endif
}
void gfx_end_offscreen_render( void ) {
#if defined( GFX_OPENGL )
  GFX_ASSERT( 0 );
#elif defined( GFX_VULKAN )
  _gfx_vk_end_offscreen_render();
#endif
}

void gfx_begin_swapchain_render( const gfx_swapchain_render *render ) {
#if defined( GFX_OPENGL )
  GFX_ASSERT( 0 );
#elif defined( GFX_VULKAN )
  _gfx_vk_begin_swapchain_render( render );
#endif
}
void gfx_end_swapchain_render( void ) {
#if defined( GFX_OPENGL )
  // _gfx_gl_end_render();
#elif defined( GFX_VULKAN )
  _gfx_vk_end_swapchain_render();
#endif
}

void gfx_begin_compute( void ) {
#if defined( GFX_OPENGL )
  GFX_ASSERT( 0 );
#elif defined( GFX_VULKAN )
  _gfx_vk_begin_compute();
#endif
}
void gfx_end_compute( void ) {
#if defined( GFX_OPENGL )
  GFX_ASSERT( 0 );
#elif defined( GFX_VULKAN )
  _gfx_vk_end_compute();
#endif
}
void gfx_dispatch( const gfx_dispatch_desc *desc ) {
#if defined( GFX_OPENGL )
  GFX_ASSERT( 0 );
#elif defined( GFX_VULKAN )
  _gfx_vk_dispatch( desc );
#endif
}

void gfx_draw( const gfx_draw_desc *desc ) {
#if defined( GFX_OPENGL )
  _gfx_gl_draw( desc );
#elif defined( GFX_VULKAN )
  _gfx_vk_draw( desc );
#endif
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

void _gfx_init_rendering( const _gfx_platform_environment_t *e ) {
  _gfx_init_resource_pools();
#if defined( GFX_OPENGL )
  _gfx_gl_init_backend( e );
#elif defined( GFX_VULKAN )
  _gfx_vk_init_backend( e );
#endif
}

void _gfx_shut_rendering( void ) {
#if defined( GFX_OPENGL )
  _gfx_gl_shut_backend();
#elif defined( GFX_VULKAN )
  _gfx_vk_shut_backend();
#endif
  _gfx_destroy_memory_pools();
}
