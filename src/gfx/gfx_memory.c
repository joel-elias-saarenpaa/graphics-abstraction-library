#include "gfx/gfx_memory.h"
#include "gfx/gfx_macros.h"

#include <stdint.h>

void _gfx_mem_pool_init( _gfx_mem_pool_t *mp, size_t block_size,
                         uint32_t total_chunks ) {
  GFX_UNUSED( mp );
  GFX_ASSERT( mp );

  if ( total_chunks > GFX_POOL_MAX_CHUNKS )
    total_chunks = GFX_POOL_MAX_CHUNKS;

  mp->size = total_chunks;
  mp->block_size = block_size;
  mp->free_count = total_chunks;

  // allocate memory for the pool
  mp->pool = GFX_ALLOC( block_size * total_chunks );
  GFX_ASSERT( mp->pool );

  // initialize free list IDs (start at 1) and alive flags
  for ( uint32_t i = 0; i < total_chunks; i++ ) {
    mp->free_list[i] = i + 1; // IDs 1..size
    mp->alive[i] = 0;
  }
}

void _gfx_mem_pool_reset( _gfx_mem_pool_t *mp,
                          void ( *destroy_element_func )( uint32_t id ) ) {
  GFX_UNUSED( mp );
  GFX_ASSERT( mp );

  for ( uint32_t i = 0; i < mp->size; i++ ) {
    if ( mp->alive[i] ) {
      destroy_element_func( i + 1 );
    }
  }

  mp->free_count = mp->size;
  for ( uint32_t i = 0; i < mp->size; i++ ) {
    mp->free_list[i] = i + 1;
    mp->alive[i] = 0;
  }
}

uint32_t _gfx_pool_alloc( _gfx_mem_pool_t *mp ) {
  GFX_UNUSED( mp );
  GFX_ASSERT( mp );

  if ( mp->free_count == 0 )
    return GFX_INVALID_POOL_ID;

  uint32_t id = mp->free_list[--mp->free_count];
  mp->alive[id - 1] = 1; // mark slot alive
  return id;
}

void _gfx_pool_free( _gfx_mem_pool_t *mp, uint32_t id ) {
  GFX_UNUSED( mp );
  GFX_UNUSED( id );
  GFX_ASSERT( mp );
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );
  GFX_ASSERT( id > 0 && id <= mp->size );
  GFX_ASSERT( mp->alive[id - 1] );

  mp->alive[id - 1] = 0;
  mp->free_list[mp->free_count++] = id;
}

void *_gfx_pool_ptr( _gfx_mem_pool_t *mp, uint32_t id ) {
  GFX_UNUSED( mp );
  GFX_UNUSED( id );
  GFX_ASSERT( mp );
  GFX_ASSERT( id != GFX_INVALID_POOL_ID );
  GFX_ASSERT( id > 0 && id <= mp->size );
  GFX_ASSERT( mp->alive[id - 1] );

  return (uint8_t *)mp->pool + ( id - 1 ) * mp->block_size;
}

void _gfx_mem_pool_destroy( _gfx_mem_pool_t *mp ) {
  GFX_ASSERT( mp );
  GFX_FREE( mp->pool );
  mp->pool = NULL;
  mp->size = 0;
  mp->free_count = 0;
}

int _gfx_mem_pool_get_num_alive( _gfx_mem_pool_t *mp ) {
  GFX_ASSERT( mp );
  uint32_t count = 0;

  for ( uint32_t i = 0; i < mp->size; i++ ) {
    if ( mp->alive[i] )
      count++;
  }

  return count;
}

void _gfx_heap_init( _gfx_heap_t *h, uint32_t total_slots ) {
  GFX_ASSERT( h );
  GFX_ASSERT( total_slots > 0 && total_slots <= GFX_HEAP_MAX_SLOTS );

  h->size = total_slots;
  _gfx_heap_reset( h );
}

void _gfx_heap_reset( _gfx_heap_t *h ) {
  GFX_ASSERT( h );

  memset( h->alive, 0, h->size * sizeof( h->alive[0] ) );
  h->free_count = h->size;

  /*
   * Push all slots onto the free stack in reverse order so that
   * the first alloc returns slot 0, second returns slot 1, etc.
   * (Mirrors _gfx_mem_pool_init's convention.)
   */
  for ( uint32_t i = 0; i < h->size; ++i )
    h->free_list[i] = h->size - 1 - i;
}

uint32_t _gfx_heap_alloc( _gfx_heap_t *h ) {
  GFX_ASSERT( h );

  if ( h->free_count == 0 )
    return GFX_INVALID_HEAP_SLOT;

  uint32_t slot = h->free_list[--h->free_count];
  GFX_ASSERT( slot < h->size );
  GFX_ASSERT( !h->alive[slot] && "double-alloc detected" );

  h->alive[slot] = 1;
  return slot;
}

void _gfx_heap_free( _gfx_heap_t *h, uint32_t slot ) {
  GFX_ASSERT( h );
  GFX_ASSERT( slot < h->size && "slot out of range" );
  GFX_ASSERT( h->alive[slot] && "double-free detected" );
  GFX_ASSERT( h->free_count < h->size );

  h->alive[slot] = 0;
  h->free_list[h->free_count++] = slot;
}

int _gfx_heap_is_alive( _gfx_heap_t *h, uint32_t slot ) {
  GFX_ASSERT( h );
  GFX_ASSERT( slot < h->size );
  return (int)h->alive[slot];
}

int _gfx_heap_get_num_alive( _gfx_heap_t *h ) {
  GFX_ASSERT( h );
  return (int)( h->size - h->free_count );
}

void _gfx_heap_destroy( _gfx_heap_t *h ) {
  /* Nothing to free — heap owns no memory. Wipe for safety. */
  GFX_ASSERT( h );
  memset( h, 0, sizeof( *h ) );
}
