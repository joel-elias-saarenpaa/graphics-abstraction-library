#ifndef GFX_GLFW_H_
#define GFX_GLFW_H_

#include "gfx/platform/gfx_keys.h"
#include "gfx/platform/gfx_platform.h"

struct GLFWwindow;

typedef struct {
  int last_w;
  int last_h;
  struct GLFWwindow *window;
} _gfx_glfw_state_t;

gfx_key_t _gfx_glfw_key_from_glfw( int glfw_key );
int _gfx_glfw_key_to_glfw( gfx_key_t key );
int _gfx_glfw_mods_to_glfw( int mods );
int _gfx_glfw_mods_from_glfw( int glfw_mods );

_gfx_platform_environment_t
_gfx_glfw_platform_init( const char *title, uint32_t width, uint32_t height );
void _gfx_glfw_platform_shut( void );

void _gfx_glfw_platform_begin_frame( void );
void _gfx_glfw_platform_end_frame( void );
bool _gfx_glfw_plaform_should_quit( void );

void gfx_glfw_platform_show_window( void );

#endif // GFX_GLFW_H_
