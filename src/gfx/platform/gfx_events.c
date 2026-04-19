#include "gfx_common.h"
#include "platform/gfx_events.h"

static _gfx_event_queue_t *q;

bool gfx_poll_event( gfx_event_t *out )
{
  GFX_UNUSED( out );
  GFX_ASSERT( out );

  return _gfx_event_queue_pop( out );
}

void _gfx_event_queue_init()
{
  q  = GFX_ALLOC( sizeof( _gfx_event_queue_t ) );
  *q = (_gfx_event_queue_t){ 0 };
}

bool _gfx_event_queue_push( const gfx_event_t *e )
{
  if ( q->count >= EVENT_QUEUE_CAPACITY )
  {
    // Queue is full
    return false;
  }

  q->items[q->tail] = *e; // copy
  q->tail           = ( q->tail + 1 ) & EVENT_QUEUE_MASK;
  q->count++;

  return true;
}

bool _gfx_event_queue_pop( gfx_event_t *out )
{
  if ( q->count == 0 )
  {
    return false;
  }

  *out    = q->items[q->head];
  q->head = ( q->head + 1 ) & EVENT_QUEUE_MASK;
  q->count--;

  return true;
}

bool _gfx_event_queue_empty()
{
  return q->count == 0;
}

int _gfx_event_queue_size()
{
  return q->count;
}
