#ifndef GFX_APP_H_
#define GFX_APP_H_

#include "gfx_common.h"

typedef void ( *init_fn )();
typedef void ( *frame_fn )( const float dt );
typedef void ( *shut_fn )();

typedef struct
{
  const char *title;
  uint32_t width;
  uint32_t height;
  init_fn init;
  frame_fn frame;
  shut_fn shut;
  void *app_data_ptr;
} gfx_app_config_t;

gfx_app_config_t app_main( int argc, char **argv );

void gfx_request_quit( void );

#endif
