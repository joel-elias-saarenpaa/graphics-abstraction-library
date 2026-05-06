#ifndef GFX_PLATFORM_H_
#define GFX_PLATFORM_H_

#include <stdbool.h>
#include <stdint.h>

typedef struct {
  uint32_t frame_bump_alloc_size;
#if defined( GFX_VULKAN )
  uint32_t width;
  uint32_t height;
  void *( *get_vk_surface )( void *vk_instance );
  const char **( *get_vk_required_instance_extensions )( uint32_t *count );
  void ( *suspend_while_minimized )();
#endif
} _gfx_platform_environment_t;

_gfx_platform_environment_t
_gfx_platform_init( const char *title, uint32_t width, uint32_t height );
void _gfx_platform_shut( void );

void _gfx_platform_begin_frame( void );
void _gfx_platform_end_frame( void );

bool _gfx_plaform_should_quit( void );

void gfx_platform_show_window( void );

#endif // GFX_PLATFORM_H_
