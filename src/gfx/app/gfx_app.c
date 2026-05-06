#include "gfx/app/gfx_app.h"
#include "gfx/gfx_logging.h"
#include "gfx/gfx_time.h"

#include "gfx/platform/gfx_events.h"
#include "gfx/platform/gfx_platform.h"
#include "gfx/rendering/gfx_rendering.h"

static bool IS_QUIT_REQUESTED = false;
static bool IS_INITIAL_FRAME = true;

// User must implement
extern gfx_app_config_t gfx_app_main( int argc, char **argv );

int main( int argc, char **argv ) {
  gfx_app_config_t cfg = gfx_app_main( argc, argv );

  _gfx_event_queue_init();

  _gfx_platform_environment_t e =
    _gfx_platform_init( cfg.title, cfg.width, cfg.height );
  _gfx_init_rendering( &e );

#if defined( GFX_GLFW )
#if defined( GFX_OPENGL )
  _GFX_LOG_DEBUG( "App initialized with GLFW and OpenGL." );
#elif defined( GFX_VULKAN )
  _GFX_LOG_DEBUG( "App initialized with GLFW and Vulkan." );
#endif
#else
  GFX_ASSERT( 0 );
#endif

  if ( cfg.init ) {
    cfg.init();
  }

  double previous_time = time_now();
  while ( true ) {
    double current_time = time_now();
    float dt = (float)( current_time - previous_time );
    previous_time = current_time;

    _gfx_platform_begin_frame();
    _gfx_rendering_begin_frame();

    if ( cfg.frame ) {
      cfg.frame( dt );
    }

    _gfx_rendering_end_frame();
    _gfx_platform_end_frame();

    if ( _gfx_plaform_should_quit() || IS_QUIT_REQUESTED ) {
      break;
    }

    if ( IS_INITIAL_FRAME ) {
      gfx_platform_show_window();
      IS_INITIAL_FRAME = false;
    }
  }

  if ( cfg.shut ) {
    cfg.shut();
  }

  _gfx_shut_rendering();
  _gfx_platform_shut();

  exit( EXIT_SUCCESS );
}

void gfx_app_request_quit( void ) { IS_QUIT_REQUESTED = true; }
