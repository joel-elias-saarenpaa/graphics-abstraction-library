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

// void _gfx_mem_pool_foreach_alive(
//   _gfx_mem_pool_t *mp, void ( *func )( void *pool_ptr ) )
// {
//   GFX_ASSERT( mp );
//   // uint32_t snapshot[GFX_POOL_MAX_CHUNKS];
//   // uint32_t count = 0;
//
//   for ( uint32_t i = 0; i < mp->size; i++ )
//   {
//     if ( mp->alive[i] )
//     {
//       _GFX_LOG_DEBUG( "alive!" );
//
//       func( _gfx_pool_ptr( mp, i + 1 ) );
//       // snapshot[count++] = i;
//     }
//   }
//
//   // for ( uint32_t j = 0; j < count; j++ )
//   // {
//   //   func( _gfx_pool_ptr( mp, snapshot[j] + 1 ) );
//   // }
// }

int _gfx_mem_pool_get_num_alive( _gfx_mem_pool_t *mp ) {
  GFX_ASSERT( mp );
  uint32_t count = 0;

  for ( uint32_t i = 0; i < mp->size; i++ ) {
    if ( mp->alive[i] )
      count++;
  }

  return count;
}
