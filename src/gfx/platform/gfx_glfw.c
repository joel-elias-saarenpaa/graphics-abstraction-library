#include "gfx/platform/gfx_glfw.h"

#include "gfx/gfx_logging.h"
#include "gfx/gfx_time.h"
#include "gfx/platform/gfx_events.h"
#include "gfx/platform/gfx_platform.h"

#if defined( GFX_OPENGL )
#define GLFW_INCLUDE_NONE
#include <glad/glad.h>
#elif defined( GFX_VULKAN )
#define GLFW_INCLUDE_VULKAN
#include <vulkan/vulkan.h>
#endif

#include <GLFW/glfw3.h>

static _gfx_glfw_state_t *_GFX_GLFW_STATE;

gfx_key_t _gfx_glfw_key_from_glfw( int glfw_key ) {
  switch ( glfw_key ) {
  // letters
  case GLFW_KEY_A:
    return KEY_A;
  case GLFW_KEY_B:
    return KEY_B;
  case GLFW_KEY_C:
    return KEY_C;
  case GLFW_KEY_D:
    return KEY_D;
  case GLFW_KEY_E:
    return KEY_E;
  case GLFW_KEY_F:
    return KEY_F;
  case GLFW_KEY_G:
    return KEY_G;
  case GLFW_KEY_H:
    return KEY_H;
  case GLFW_KEY_I:
    return KEY_I;
  case GLFW_KEY_J:
    return KEY_J;
  case GLFW_KEY_K:
    return KEY_K;
  case GLFW_KEY_L:
    return KEY_L;
  case GLFW_KEY_M:
    return KEY_M;
  case GLFW_KEY_N:
    return KEY_N;
  case GLFW_KEY_O:
    return KEY_O;
  case GLFW_KEY_P:
    return KEY_P;
  case GLFW_KEY_Q:
    return KEY_Q;
  case GLFW_KEY_R:
    return KEY_R;
  case GLFW_KEY_S:
    return KEY_S;
  case GLFW_KEY_T:
    return KEY_T;
  case GLFW_KEY_U:
    return KEY_U;
  case GLFW_KEY_V:
    return KEY_V;
  case GLFW_KEY_W:
    return KEY_W;
  case GLFW_KEY_X:
    return KEY_X;
  case GLFW_KEY_Y:
    return KEY_Y;
  case GLFW_KEY_Z:
    return KEY_Z;

  // numbers
  case GLFW_KEY_0:
    return KEY_0;
  case GLFW_KEY_1:
    return KEY_1;
  case GLFW_KEY_2:
    return KEY_2;
  case GLFW_KEY_3:
    return KEY_3;
  case GLFW_KEY_4:
    return KEY_4;
  case GLFW_KEY_5:
    return KEY_5;
  case GLFW_KEY_6:
    return KEY_6;
  case GLFW_KEY_7:
    return KEY_7;
  case GLFW_KEY_8:
    return KEY_8;
  case GLFW_KEY_9:
    return KEY_9;

  // function keys
  case GLFW_KEY_F1:
    return KEY_F1;
  case GLFW_KEY_F2:
    return KEY_F2;
  case GLFW_KEY_F3:
    return KEY_F3;
  case GLFW_KEY_F4:
    return KEY_F4;
  case GLFW_KEY_F5:
    return KEY_F5;
  case GLFW_KEY_F6:
    return KEY_F6;
  case GLFW_KEY_F7:
    return KEY_F7;
  case GLFW_KEY_F8:
    return KEY_F8;
  case GLFW_KEY_F9:
    return KEY_F9;
  case GLFW_KEY_F10:
    return KEY_F10;
  case GLFW_KEY_F11:
    return KEY_F11;
  case GLFW_KEY_F12:
    return KEY_F12;

  // arrows
  case GLFW_KEY_LEFT:
    return KEY_LEFT;
  case GLFW_KEY_RIGHT:
    return KEY_RIGHT;
  case GLFW_KEY_UP:
    return KEY_UP;
  case GLFW_KEY_DOWN:
    return KEY_DOWN;

  // control
  case GLFW_KEY_ESCAPE:
    return KEY_ESCAPE;
  case GLFW_KEY_ENTER:
    return KEY_ENTER;
  case GLFW_KEY_TAB:
    return KEY_TAB;
  case GLFW_KEY_BACKSPACE:
    return KEY_BACKSPACE;
  case GLFW_KEY_INSERT:
    return KEY_INSERT;
  case GLFW_KEY_DELETE:
    return KEY_DELETE;
  case GLFW_KEY_HOME:
    return KEY_HOME;
  case GLFW_KEY_END:
    return KEY_END;
  case GLFW_KEY_PAGE_UP:
    return KEY_PAGE_UP;
  case GLFW_KEY_PAGE_DOWN:
    return KEY_PAGE_DOWN;
  case GLFW_KEY_CAPS_LOCK:
    return KEY_CAPS_LOCK;
  case GLFW_KEY_SCROLL_LOCK:
    return KEY_SCROLL_LOCK;
  case GLFW_KEY_NUM_LOCK:
    return KEY_NUM_LOCK;
  case GLFW_KEY_PRINT_SCREEN:
    return KEY_PRINT_SCREEN;
  case GLFW_KEY_PAUSE:
    return KEY_PAUSE;

  // modifiers as keys
  case GLFW_KEY_LEFT_SHIFT:
    return KEY_LEFT_SHIFT;
  case GLFW_KEY_RIGHT_SHIFT:
    return KEY_RIGHT_SHIFT;
  case GLFW_KEY_LEFT_CONTROL:
    return KEY_LEFT_CTRL;
  case GLFW_KEY_RIGHT_CONTROL:
    return KEY_RIGHT_CTRL;
  case GLFW_KEY_LEFT_ALT:
    return KEY_LEFT_ALT;
  case GLFW_KEY_RIGHT_ALT:
    return KEY_RIGHT_ALT;
  case GLFW_KEY_LEFT_SUPER:
    return KEY_LEFT_SUPER;
  case GLFW_KEY_RIGHT_SUPER:
    return KEY_RIGHT_SUPER;
  case GLFW_KEY_MENU:
    return KEY_MENU;

  // symbols
  case GLFW_KEY_SPACE:
    return KEY_SPACE;
  case GLFW_KEY_APOSTROPHE:
    return KEY_APOSTROPHE;
  case GLFW_KEY_COMMA:
    return KEY_COMMA;
  case GLFW_KEY_MINUS:
    return KEY_MINUS;
  case GLFW_KEY_PERIOD:
    return KEY_PERIOD;
  case GLFW_KEY_SLASH:
    return KEY_SLASH;
  case GLFW_KEY_SEMICOLON:
    return KEY_SEMICOLON;
  case GLFW_KEY_EQUAL:
    return KEY_EQUAL;
  case GLFW_KEY_LEFT_BRACKET:
    return KEY_LEFT_BRACKET;
  case GLFW_KEY_BACKSLASH:
    return KEY_BACKSLASH;
  case GLFW_KEY_RIGHT_BRACKET:
    return KEY_RIGHT_BRACKET;
  case GLFW_KEY_GRAVE_ACCENT:
    return KEY_GRAVE;

  // numpad
  case GLFW_KEY_KP_0:
    return KEY_KP_0;
  case GLFW_KEY_KP_1:
    return KEY_KP_1;
  case GLFW_KEY_KP_2:
    return KEY_KP_2;
  case GLFW_KEY_KP_3:
    return KEY_KP_3;
  case GLFW_KEY_KP_4:
    return KEY_KP_4;
  case GLFW_KEY_KP_5:
    return KEY_KP_5;
  case GLFW_KEY_KP_6:
    return KEY_KP_6;
  case GLFW_KEY_KP_7:
    return KEY_KP_7;
  case GLFW_KEY_KP_8:
    return KEY_KP_8;
  case GLFW_KEY_KP_9:
    return KEY_KP_9;
  case GLFW_KEY_KP_DECIMAL:
    return KEY_KP_DECIMAL;
  case GLFW_KEY_KP_DIVIDE:
    return KEY_KP_DIVIDE;
  case GLFW_KEY_KP_MULTIPLY:
    return KEY_KP_MULTIPLY;
  case GLFW_KEY_KP_SUBTRACT:
    return KEY_KP_SUBTRACT;
  case GLFW_KEY_KP_ADD:
    return KEY_KP_ADD;
  case GLFW_KEY_KP_ENTER:
    return KEY_KP_ENTER;
  case GLFW_KEY_KP_EQUAL:
    return KEY_KP_EQUAL;

  default:
    return KEY_UNKNOWN;
  }
}

int _gfx_glfw_key_to_glfw( gfx_key_t key ) {
  switch ( key ) {
  case KEY_A:
    return GLFW_KEY_A;
  case KEY_B:
    return GLFW_KEY_B;
  case KEY_C:
    return GLFW_KEY_C;
  case KEY_D:
    return GLFW_KEY_D;
  case KEY_E:
    return GLFW_KEY_E;
  case KEY_F:
    return GLFW_KEY_F;
  case KEY_G:
    return GLFW_KEY_G;
  case KEY_H:
    return GLFW_KEY_H;
  case KEY_I:
    return GLFW_KEY_I;
  case KEY_J:
    return GLFW_KEY_J;
  case KEY_K:
    return GLFW_KEY_K;
  case KEY_L:
    return GLFW_KEY_L;
  case KEY_M:
    return GLFW_KEY_M;
  case KEY_N:
    return GLFW_KEY_N;
  case KEY_O:
    return GLFW_KEY_O;
  case KEY_P:
    return GLFW_KEY_P;
  case KEY_Q:
    return GLFW_KEY_Q;
  case KEY_R:
    return GLFW_KEY_R;
  case KEY_S:
    return GLFW_KEY_S;
  case KEY_T:
    return GLFW_KEY_T;
  case KEY_U:
    return GLFW_KEY_U;
  case KEY_V:
    return GLFW_KEY_V;
  case KEY_W:
    return GLFW_KEY_W;
  case KEY_X:
    return GLFW_KEY_X;
  case KEY_Y:
    return GLFW_KEY_Y;
  case KEY_Z:
    return GLFW_KEY_Z;

  case KEY_0:
    return GLFW_KEY_0;
  case KEY_1:
    return GLFW_KEY_1;
  case KEY_2:
    return GLFW_KEY_2;
  case KEY_3:
    return GLFW_KEY_3;
  case KEY_4:
    return GLFW_KEY_4;
  case KEY_5:
    return GLFW_KEY_5;
  case KEY_6:
    return GLFW_KEY_6;
  case KEY_7:
    return GLFW_KEY_7;
  case KEY_8:
    return GLFW_KEY_8;
  case KEY_9:
    return GLFW_KEY_9;

  case KEY_F1:
    return GLFW_KEY_F1;
  case KEY_F2:
    return GLFW_KEY_F2;
  case KEY_F3:
    return GLFW_KEY_F3;
  case KEY_F4:
    return GLFW_KEY_F4;
  case KEY_F5:
    return GLFW_KEY_F5;
  case KEY_F6:
    return GLFW_KEY_F6;
  case KEY_F7:
    return GLFW_KEY_F7;
  case KEY_F8:
    return GLFW_KEY_F8;
  case KEY_F9:
    return GLFW_KEY_F9;
  case KEY_F10:
    return GLFW_KEY_F10;
  case KEY_F11:
    return GLFW_KEY_F11;
  case KEY_F12:
    return GLFW_KEY_F12;

  case KEY_LEFT:
    return GLFW_KEY_LEFT;
  case KEY_RIGHT:
    return GLFW_KEY_RIGHT;
  case KEY_UP:
    return GLFW_KEY_UP;
  case KEY_DOWN:
    return GLFW_KEY_DOWN;

  case KEY_ESCAPE:
    return GLFW_KEY_ESCAPE;
  case KEY_ENTER:
    return GLFW_KEY_ENTER;
  case KEY_TAB:
    return GLFW_KEY_TAB;
  case KEY_BACKSPACE:
    return GLFW_KEY_BACKSPACE;
  case KEY_INSERT:
    return GLFW_KEY_INSERT;
  case KEY_DELETE:
    return GLFW_KEY_DELETE;
  case KEY_HOME:
    return GLFW_KEY_HOME;
  case KEY_END:
    return GLFW_KEY_END;
  case KEY_PAGE_UP:
    return GLFW_KEY_PAGE_UP;
  case KEY_PAGE_DOWN:
    return GLFW_KEY_PAGE_DOWN;
  case KEY_CAPS_LOCK:
    return GLFW_KEY_CAPS_LOCK;
  case KEY_SCROLL_LOCK:
    return GLFW_KEY_SCROLL_LOCK;
  case KEY_NUM_LOCK:
    return GLFW_KEY_NUM_LOCK;
  case KEY_PRINT_SCREEN:
    return GLFW_KEY_PRINT_SCREEN;
  case KEY_PAUSE:
    return GLFW_KEY_PAUSE;

  case KEY_LEFT_SHIFT:
    return GLFW_KEY_LEFT_SHIFT;
  case KEY_RIGHT_SHIFT:
    return GLFW_KEY_RIGHT_SHIFT;
  case KEY_LEFT_CTRL:
    return GLFW_KEY_LEFT_CONTROL;
  case KEY_RIGHT_CTRL:
    return GLFW_KEY_RIGHT_CONTROL;
  case KEY_LEFT_ALT:
    return GLFW_KEY_LEFT_ALT;
  case KEY_RIGHT_ALT:
    return GLFW_KEY_RIGHT_ALT;
  case KEY_LEFT_SUPER:
    return GLFW_KEY_LEFT_SUPER;
  case KEY_RIGHT_SUPER:
    return GLFW_KEY_RIGHT_SUPER;
  case KEY_MENU:
    return GLFW_KEY_MENU;

  case KEY_SPACE:
    return GLFW_KEY_SPACE;
  case KEY_APOSTROPHE:
    return GLFW_KEY_APOSTROPHE;
  case KEY_COMMA:
    return GLFW_KEY_COMMA;
  case KEY_MINUS:
    return GLFW_KEY_MINUS;
  case KEY_PERIOD:
    return GLFW_KEY_PERIOD;
  case KEY_SLASH:
    return GLFW_KEY_SLASH;
  case KEY_SEMICOLON:
    return GLFW_KEY_SEMICOLON;
  case KEY_EQUAL:
    return GLFW_KEY_EQUAL;
  case KEY_LEFT_BRACKET:
    return GLFW_KEY_LEFT_BRACKET;
  case KEY_BACKSLASH:
    return GLFW_KEY_BACKSLASH;
  case KEY_RIGHT_BRACKET:
    return GLFW_KEY_RIGHT_BRACKET;
  case KEY_GRAVE:
    return GLFW_KEY_GRAVE_ACCENT;

  case KEY_KP_0:
    return GLFW_KEY_KP_0;
  case KEY_KP_1:
    return GLFW_KEY_KP_1;
  case KEY_KP_2:
    return GLFW_KEY_KP_2;
  case KEY_KP_3:
    return GLFW_KEY_KP_3;
  case KEY_KP_4:
    return GLFW_KEY_KP_4;
  case KEY_KP_5:
    return GLFW_KEY_KP_5;
  case KEY_KP_6:
    return GLFW_KEY_KP_6;
  case KEY_KP_7:
    return GLFW_KEY_KP_7;
  case KEY_KP_8:
    return GLFW_KEY_KP_8;
  case KEY_KP_9:
    return GLFW_KEY_KP_9;
  case KEY_KP_DECIMAL:
    return GLFW_KEY_KP_DECIMAL;
  case KEY_KP_DIVIDE:
    return GLFW_KEY_KP_DIVIDE;
  case KEY_KP_MULTIPLY:
    return GLFW_KEY_KP_MULTIPLY;
  case KEY_KP_SUBTRACT:
    return GLFW_KEY_KP_SUBTRACT;
  case KEY_KP_ADD:
    return GLFW_KEY_KP_ADD;
  case KEY_KP_ENTER:
    return GLFW_KEY_KP_ENTER;
  case KEY_KP_EQUAL:
    return GLFW_KEY_KP_EQUAL;

  default:
    return GLFW_KEY_UNKNOWN;
  }
}

int _gfx_glfw_mods_to_glfw( int mods ) {
  int out = 0;
  if ( mods & MOD_SHIFT )
    out |= GLFW_MOD_SHIFT;
  if ( mods & MOD_CTRL )
    out |= GLFW_MOD_CONTROL;
  if ( mods & MOD_ALT )
    out |= GLFW_MOD_ALT;
  if ( mods & MOD_SUPER )
    out |= GLFW_MOD_SUPER;
  if ( mods & MOD_CAPS_LOCK )
    out |= GLFW_MOD_CAPS_LOCK;
  if ( mods & MOD_NUM_LOCK )
    out |= GLFW_MOD_NUM_LOCK;
  return out;
}

int _gfx_glfw_mods_from_glfw( int glfw_mods ) {
  int out = 0;
  if ( glfw_mods & GLFW_MOD_SHIFT )
    out |= MOD_SHIFT;
  if ( glfw_mods & GLFW_MOD_CONTROL )
    out |= MOD_CTRL;
  if ( glfw_mods & GLFW_MOD_ALT )
    out |= MOD_ALT;
  if ( glfw_mods & GLFW_MOD_SUPER )
    out |= MOD_SUPER;
  if ( glfw_mods & GLFW_MOD_CAPS_LOCK )
    out |= MOD_CAPS_LOCK;
  if ( glfw_mods & GLFW_MOD_NUM_LOCK )
    out |= MOD_NUM_LOCK;
  return out;
}

static void _gfx_glfw_error_callback( int error, const char *description ) {
  _GFX_LOG_ERR( "GLFW error: %i, %s\n", error, description );
}

static void _gfx_glfw_key_callback( GLFWwindow *w, int glfw_key, int sc,
                                    int action, int glfw_mods ) {
  GFX_UNUSED( w );
  GFX_UNUSED( sc );
  GFX_UNUSED( action );
  GFX_UNUSED( glfw_mods );
  GFX_ASSERT( w );

  gfx_event_t e = { .type =
                      ( action == GLFW_PRESS ) ? EVENT_KEY_DOWN : EVENT_KEY_UP,
                    .timestamp = time_now(),
                    .key = {
                      .type = _gfx_glfw_key_from_glfw( glfw_key ),
                      .mods = _gfx_glfw_mods_from_glfw( glfw_mods ),
                      .repeat = ( action == GLFW_REPEAT ),
                    } };

  if ( !_gfx_event_queue_push( &e ) ) {
    _GFX_LOG_WARN( "PLATFORM EVENT QUEUE IS FULL" );
  }
}

static void _gfx_glfw_cursor_pos_callback( GLFWwindow *w, double xpos,
                                           double ypos ) {
  GFX_UNUSED( w );
  GFX_ASSERT( w );

  gfx_event_t e = {
    .type = EVENT_MOUSE_MOVE,
    .timestamp = time_now(),
    .mouse =
      {
        .x = (float)xpos,
        .y = (float)ypos,
        // float dx, dy;
        // int button; // for down/up
        // int modifiers;
      },
  };

  if ( !_gfx_event_queue_push( &e ) ) {
    _GFX_LOG_WARN( "PLATFORM EVENT QUEUE IS FULL" );
  }
}

#if defined( GFX_VULKAN )

void *_gfx_glfw_get_vk_surface( void *i ) {
  VkSurfaceKHR surface;
  VkResult result =
    glfwCreateWindowSurface( i, _GFX_GLFW_STATE->window, NULL, &surface );
  GFX_ASSERT( result == VK_SUCCESS );
  return surface;
}

const char **_gfx_glfw_get_vk_required_instance_ext( uint32_t *count ) {
  return glfwGetRequiredInstanceExtensions( count );
}

void _gfx_glfw_suspend_while_minimized() {
  int width = 0, height = 0;
  glfwGetFramebufferSize( _GFX_GLFW_STATE->window, &width, &height );
  while ( width == 0 || height == 0 ) {
    glfwGetFramebufferSize( _GFX_GLFW_STATE->window, &width, &height );
    glfwWaitEvents();
  }
}

#endif

_gfx_platform_environment_t
_gfx_glfw_platform_init( const char *title, uint32_t width, uint32_t height ) {
  GFX_ASSERT( !_GFX_GLFW_STATE );
  GFX_ASSERT( title );
  GFX_ASSERT( width > 0 );
  GFX_ASSERT( height > 0 );

  _gfx_platform_environment_t e = { 0 };

  _GFX_GLFW_STATE = GFX_ALLOC( sizeof( _gfx_glfw_state_t ) );
  GFX_ASSERT( _GFX_GLFW_STATE );

  *_GFX_GLFW_STATE = ( _gfx_glfw_state_t ){ 0 };
  _GFX_GLFW_STATE->last_w = width;
  _GFX_GLFW_STATE->last_h = height;

  glfwSetErrorCallback( _gfx_glfw_error_callback );
  glfwInit();

#if defined( GFX_OPENGL )
  glfwWindowHint( GLFW_CONTEXT_VERSION_MAJOR, 4 );
  glfwWindowHint( GLFW_CONTEXT_VERSION_MINOR, 6 );
  glfwWindowHint( GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE );
  glfwWindowHint( GLFW_CLIENT_API, GLFW_OPENGL_API );
#elif defined( GFX_VULKAN )
  glfwWindowHint( GLFW_CLIENT_API, GLFW_NO_API );
  glfwWindowHint( GLFW_VISIBLE, GLFW_FALSE );

  // Because handling resized windows takes special care that we'll look into
  // later, disable it for now with another window hint call:
  // glfwWindowHint( GLFW_RESIZABLE, GLFW_FALSE );
#endif

  _GFX_GLFW_STATE->window =
    glfwCreateWindow( width, height, title, NULL, NULL );
  GFX_ASSERT( _GFX_GLFW_STATE->window );

  glfwSetKeyCallback( _GFX_GLFW_STATE->window, _gfx_glfw_key_callback );
  glfwSetCursorPosCallback( _GFX_GLFW_STATE->window,
                            _gfx_glfw_cursor_pos_callback );

#if defined( GFX_OPENGL )
  glfwMakeContextCurrent( _GFX_GLFW_STATE->window );

  const int version = gladLoadGL();
  GFX_ASSERT( version != 0 );

  glfwSwapInterval( 1 );
#elif defined( GFX_VULKAN )
  e.get_vk_surface = _gfx_glfw_get_vk_surface;
  e.get_vk_required_instance_extensions = glfwGetRequiredInstanceExtensions;
  e.suspend_while_minimized = _gfx_glfw_suspend_while_minimized;
#endif

  return e;
}

void _gfx_glfw_platform_shut( void ) {
  GFX_ASSERT( _GFX_GLFW_STATE );
  glfwTerminate();
  GFX_FREE( _GFX_GLFW_STATE );
}

void _gfx_glfw_platform_begin_frame() {
  GFX_ASSERT( _GFX_GLFW_STATE );
  glfwPollEvents();
#if defined( GFX_OPENGL )
  glfwMakeContextCurrent( _GFX_GLFW_STATE->window );
#elif defined( GFX_VULKAN )
#endif

  int w, h;
  glfwGetFramebufferSize( _GFX_GLFW_STATE->window, &w, &h );
  if ( w != _GFX_GLFW_STATE->last_w || h != _GFX_GLFW_STATE->last_h ) {
    _GFX_GLFW_STATE->last_w = w;
    _GFX_GLFW_STATE->last_h = h;
    gfx_event_t e = {
      .type = EVENT_RESIZE,
      .resize = { (uint32_t)w, (uint32_t)h },
    };
    if ( !_gfx_event_queue_push( &e ) ) {
      _GFX_LOG_WARN( "PLATFORM EVENT QUEUE IS FULL" );
    }
  }
}

void _gfx_glfw_platform_end_frame() {
  GFX_ASSERT( _GFX_GLFW_STATE );
#if defined( GFX_OPENGL )
  glfwSwapBuffers( _GFX_GLFW_STATE->window );
#elif defined( GFX_VULKAN )
#endif
}

bool _gfx_glfw_plaform_should_quit( void ) {
  GFX_ASSERT( _GFX_GLFW_STATE );
  return glfwWindowShouldClose( _GFX_GLFW_STATE->window );
}

void gfx_glfw_platform_show_window( void ) {
  GFX_ASSERT( _GFX_GLFW_STATE );
  glfwShowWindow( _GFX_GLFW_STATE->window );
}
