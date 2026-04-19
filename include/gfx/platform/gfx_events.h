#ifndef GFX_EVENTS_H_
#define GFX_EVENTS_H_

#include "gfx_common.h"
#include "gfx_keys.h"

#define EVENT_QUEUE_CAPACITY 256 // must be power of 2 for the mask trick
#define EVENT_QUEUE_MASK ( EVENT_QUEUE_CAPACITY - 1 )

typedef enum
{
  EVENT_KEY_DOWN,
  EVENT_KEY_UP,
  EVENT_CHAR, // text input (for typing)

  EVENT_MOUSE_MOVE,
  EVENT_MOUSE_DOWN,
  EVENT_MOUSE_UP,
  EVENT_MOUSE_SCROLL,
  EVENT_MOUSE_ENTER,
  EVENT_MOUSE_LEAVE,

  // EVENT_TOUCH_BEGIN, // mobile
  // EVENT_TOUCH_MOVE,
  // EVENT_TOUCH_END,
  // EVENT_TOUCH_CANCEL,

  // EVENT_RESIZE,
  // EVENT_FOCUS_GAINED,
  // EVENT_FOCUS_LOST,
  // EVENT_SUSPEND, // mobile lifecycle
  // EVENT_RESUME,

  // EVENT_FILE_DROP,
  // EVENT_QUIT,
} gfx_event_type_t;

typedef struct
{
  gfx_event_type_t type;
  double timestamp; // seconds since init

  union
  {
    struct
    {
      gfx_key_t type;
      int mods; // shift/ctrl/alt bitmask
      bool repeat;
    } key;

    struct
    {
      uint32_t codepoint; // unicode
    } character;

    struct
    {
      float x, y;
      float dx, dy;
      int button; // for down/up
      int modifiers;
    } mouse;

    struct
    {
      float x, y;
    } scroll;

    // struct
    // {
    //   int id; // finger identifier
    //   float x, y;
    //   float pressure;
    // } touch;

    // struct
    // {
    //   int width, height;
    //   int framebuffer_width, framebuffer_height; // for HiDPI
    // } resize;

    // struct
    // {
    //   const char **paths;
    //   int count;
    // } file_drop;
  };

} gfx_event_t;

typedef struct
{
  gfx_event_t items[EVENT_QUEUE_CAPACITY];
  int head;  // next slot to read from
  int tail;  // next slot to write to
  int count; // number of items currently in queue
} _gfx_event_queue_t;

bool gfx_poll_event( gfx_event_t *out );
void _gfx_event_queue_init();
bool _gfx_event_queue_push( const gfx_event_t *e );
bool _gfx_event_queue_pop( gfx_event_t *out );
bool _gfx_event_queue_empty();
int _gfx_event_queue_size();

#endif // GFX_EVENTS_H_
