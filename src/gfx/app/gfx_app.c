#include "gfx_common.h"
#include "gfx_logging.h"
#include "gfx_time.h"

#include "app/gfx_app.h"
#include "platform/gfx_platform.h"
#include "platform/gfx_events.h"

static bool IS_QUIT_REQUESTED = false;
static bool IS_RUNNING        = false;

// User must implement
extern gfx_app_config_t app_main( int argc, char **argv );

int main( int argc, char **argv )
{
  GFX_ASSERT( !IS_RUNNING );

  gfx_app_config_t cfg = app_main( argc, argv );

  _gfx_event_queue_init();

  _gfx_platform_init( cfg.title, cfg.width, cfg.height );

#if defined( GFX_GLFW )
#if defined( GFX_OPENGL )
  _GFX_LOG_DEBUG( "App initialized with GLFW and OpenGL." );
#elif defined( GFX_VULKAN )
  _GFX_LOG_DEBUG( "App initialized with GLFW and Vulkan." );
#endif
#else
  GFX_ASSERT( 0 );
#endif

  if ( cfg.init )
  {
    cfg.init();
  }

  IS_RUNNING = true;

  double previous_time = time_now();
  while ( true )
  {
    double current_time = time_now();
    float dt            = (float)( current_time - previous_time );
    previous_time       = current_time;

    _gfx_platform_begin_frame();

    if ( cfg.frame )
    {
      cfg.frame( dt );
    }

    _gfx_platform_end_frame();

    if ( _gfx_plaform_should_quit() || IS_QUIT_REQUESTED )
    {
      break;
    }
  }

  if ( cfg.shut )
  {
    cfg.shut();
  }

  _gfx_platform_shut();

  exit( EXIT_SUCCESS );
}

void gfx_request_quit( void )
{
  IS_QUIT_REQUESTED = true;
}
