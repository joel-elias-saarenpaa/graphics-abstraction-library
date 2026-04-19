#ifndef GFX_PLATFORM_H_
#define GFX_PLATFORM_H_

#include "gfx_common.h"
#include "gfx_memory.h"

#include "gfx_keys.h"
#include "gfx_events.h"

extern _gfx_mem_pool_t *_GFX_POOL_WINDOWS;

typedef struct
{
  uint32_t id;
} gfx_window;

void _gfx_platform_init( const char *title, uint32_t width, uint32_t height );
void _gfx_platform_shut( void );
void _gfx_platform_begin_frame( void );
void _gfx_platform_end_frame( void );
bool _gfx_plaform_should_quit( void );

#endif // GFX_PLATFORM_H_
