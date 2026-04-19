#ifndef GFX_KEYS_H_
#define GFX_KEYS_H_

typedef enum
{
  KEY_UNKNOWN = 0,

  // letters
  KEY_A,
  KEY_B,
  KEY_C,
  KEY_D,
  KEY_E,
  KEY_F,
  KEY_G,
  KEY_H,
  KEY_I,
  KEY_J,
  KEY_K,
  KEY_L,
  KEY_M,
  KEY_N,
  KEY_O,
  KEY_P,
  KEY_Q,
  KEY_R,
  KEY_S,
  KEY_T,
  KEY_U,
  KEY_V,
  KEY_W,
  KEY_X,
  KEY_Y,
  KEY_Z,

  // number row
  KEY_0,
  KEY_1,
  KEY_2,
  KEY_3,
  KEY_4,
  KEY_5,
  KEY_6,
  KEY_7,
  KEY_8,
  KEY_9,

  // function keys
  KEY_F1,
  KEY_F2,
  KEY_F3,
  KEY_F4,
  KEY_F5,
  KEY_F6,
  KEY_F7,
  KEY_F8,
  KEY_F9,
  KEY_F10,
  KEY_F11,
  KEY_F12,

  // arrows
  KEY_LEFT,
  KEY_RIGHT,
  KEY_UP,
  KEY_DOWN,

  // control
  KEY_ESCAPE,
  KEY_ENTER,
  KEY_TAB,
  KEY_BACKSPACE,
  KEY_INSERT,
  KEY_DELETE,
  KEY_HOME,
  KEY_END,
  KEY_PAGE_UP,
  KEY_PAGE_DOWN,
  KEY_CAPS_LOCK,
  KEY_SCROLL_LOCK,
  KEY_NUM_LOCK,
  KEY_PRINT_SCREEN,
  KEY_PAUSE,

  // modifiers (as keys — distinct from the modifier bitmask)
  KEY_LEFT_SHIFT,
  KEY_RIGHT_SHIFT,
  KEY_LEFT_CTRL,
  KEY_RIGHT_CTRL,
  KEY_LEFT_ALT,
  KEY_RIGHT_ALT,
  KEY_LEFT_SUPER,
  KEY_RIGHT_SUPER, // Windows / Command key
  KEY_MENU,

  // whitespace / symbols
  KEY_SPACE,
  KEY_APOSTROPHE,    // '
  KEY_COMMA,         // ,
  KEY_MINUS,         // -
  KEY_PERIOD,        // .
  KEY_SLASH,         // /
  KEY_SEMICOLON,     // ;
  KEY_EQUAL,         // =
  KEY_LEFT_BRACKET,  // [
  KEY_BACKSLASH,     /* \ */
  KEY_RIGHT_BRACKET, // ]
  KEY_GRAVE,         // `

  // numpad
  KEY_KP_0,
  KEY_KP_1,
  KEY_KP_2,
  KEY_KP_3,
  KEY_KP_4,
  KEY_KP_5,
  KEY_KP_6,
  KEY_KP_7,
  KEY_KP_8,
  KEY_KP_9,
  KEY_KP_DECIMAL,
  KEY_KP_DIVIDE,
  KEY_KP_MULTIPLY,
  KEY_KP_SUBTRACT,
  KEY_KP_ADD,
  KEY_KP_ENTER,
  KEY_KP_EQUAL,

  KEY_COUNT // sentinel — useful for array sizing
} gfx_key_t;

// modifier bitmask (separate from keys)
typedef enum
{
  MOD_SHIFT     = 1 << 0,
  MOD_CTRL      = 1 << 1,
  MOD_ALT       = 1 << 2,
  MOD_SUPER     = 1 << 3,
  MOD_CAPS_LOCK = 1 << 4,
  MOD_NUM_LOCK  = 1 << 5,
} gfx_key_mod_t;

#endif // GFX_KEYS_H_
