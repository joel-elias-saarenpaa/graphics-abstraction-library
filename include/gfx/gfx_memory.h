#ifndef GFX_MEMORY_H_
#define GFX_MEMORY_H_

#include <stdint.h>

#define GFX_INVALID_POOL_ID 0
#define GFX_POOL_MAX_CHUNKS 1024

typedef struct {
  void *pool;        // raw memory for blocks
  size_t block_size; // size of each block
  uint32_t free_list[GFX_POOL_MAX_CHUNKS];
  uint8_t alive[GFX_POOL_MAX_CHUNKS]; // allocation state
  uint32_t free_count;
  uint32_t size; // number of chunks
} _gfx_mem_pool_t;

// block_size = size of the struct you want to store
// total_chunks = number of elements in the pool
void _gfx_mem_pool_init( _gfx_mem_pool_t *mp, size_t block_size,
                         uint32_t total_chunks );

// reset pool (all slots free, IDs start at 1 again)
void _gfx_mem_pool_reset( _gfx_mem_pool_t *mp,
                          void ( *destroy_element_func )( uint32_t id ) );

// allocate a slot and return its ID (1..size), or 0 if pool is full
uint32_t _gfx_pool_alloc( _gfx_mem_pool_t *mp );

// free a previously allocated slot by ID
void _gfx_pool_free( _gfx_mem_pool_t *mp, uint32_t id );

// get a pointer to the allocated struct by ID
void *_gfx_pool_ptr( _gfx_mem_pool_t *mp, uint32_t id );

void _gfx_mem_pool_destroy( _gfx_mem_pool_t *mp );

// void _gfx_mem_pool_foreach_alive(
//   _gfx_mem_pool_t *mp, void ( *func )( void *pool_ptr ) );

int _gfx_mem_pool_get_num_alive( _gfx_mem_pool_t *mp );

#define _GFX_POOL_GET( pool, id, type )                                        \
  ( (type *)_gfx_pool_ptr( ( pool ), ( id ) ) )

#endif // GFX_MEMORY_H_
