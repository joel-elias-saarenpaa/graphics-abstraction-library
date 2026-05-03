#ifndef GFX_PLATFORM_H_
#define GFX_PLATFORM_H_

#include "gfx_common.h"
#include "gfx_events.h"
#include "gfx_keys.h"

#if defined( GFX_VULKAN )
#include <vulkan/vulkan.h>
#endif

typedef struct {
#if defined( GFX_VULKAN )
  uint32_t width;
  uint32_t height;

  VkSurfaceKHR ( *get_vk_surface )( VkInstance );
#endif
} gfx_platform_environment_t;

gfx_platform_environment_t
_gfx_platform_init( const char *title, uint32_t width, uint32_t height );
void _gfx_platform_shut( void );
void _gfx_platform_begin_frame( void );
void _gfx_platform_end_frame( void );
bool _gfx_plaform_should_quit( void );

void gfx_platform_show_window( void );

#endif // GFX_PLATFORM_H_
