#include "platform/gfx_platform.h"
#include "gfx_common.h"

#if defined( GFX_GLFW )
#include "platform/gfx_glfw.h"
#else
#endif

gfx_platform_environment_t
_gfx_platform_init( const char *title, uint32_t width, uint32_t height ) {
  GFX_UNUSED( title );
  GFX_UNUSED( width );
  GFX_UNUSED( height );
  GFX_ASSERT( title );
  GFX_ASSERT( width > 0 );
  GFX_ASSERT( height > 0 );
#if defined( GFX_GLFW )
  return _gfx_glfw_platform_init( title, width, height );
#else
#endif

  return ( gfx_platform_environment_t ){ 0 };
}

void _gfx_platform_shut( void ) {
#if defined( GFX_GLFW )
  _gfx_glfw_platform_shut();
#else
#endif
}

void _gfx_platform_begin_frame( void ) {
#if defined( GFX_GLFW )
  _gfx_glfw_platform_begin_frame();
#else
#endif
}

void _gfx_platform_end_frame( void ) {
#if defined( GFX_GLFW )
  _gfx_glfw_platform_end_frame();
#else
#endif
}

bool _gfx_plaform_should_quit( void ) {
#if defined( GFX_GLFW )
  return _gfx_glfw_plaform_should_quit();
#else
  GFX_ASSERT( 0 );
#endif
}

void gfx_platform_show_window( void ) {
#if defined( GFX_GLFW )
  gfx_glfw_platform_show_window();
#else
  GFX_ASSERT( 0 );
#endif
}
