#ifndef GFX_MEMORY_H_
#define GFX_MEMORY_H_

#include <stdint.h>

#define GFX_INVALID_POOL_ID 0
#define GFX_POOL_MAX_CHUNKS 65536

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

/*
 * _gfx_heap_t — generic GPU-side slot allocator
 *
 * Manages a fixed array of integer indices (e.g. bindless descriptor slots).
 * Unlike _gfx_mem_pool_t, it owns no memory — it only tracks which
 * integer slots [0, size) are free or in use. Slots are 0-based so they
 * can be used directly as dstArrayElement, SRV table offsets, etc.
 *
 * Slot 0 is valid here (contrast with pool IDs where 0 == invalid).
 * Use GFX_INVALID_HEAP_SLOT to indicate "no slot".
 */

#define GFX_INVALID_HEAP_SLOT UINT32_MAX
#define GFX_HEAP_MAX_SLOTS 65536

typedef struct {
  uint32_t free_list[GFX_HEAP_MAX_SLOTS]; /* stack of free slot indices  */
  uint8_t alive[GFX_HEAP_MAX_SLOTS];      /* 1 if slot is allocated      */
  uint32_t free_count;                    /* top of free_list stack      */
  uint32_t size;                          /* total number of slots       */
} _gfx_heap_t;

/* Initialise heap with `total_slots` slots (must be <= GFX_HEAP_MAX_SLOTS) */
void _gfx_heap_init( _gfx_heap_t *h, uint32_t total_slots );

/* Reset all slots to free without re-initialising size */
void _gfx_heap_reset( _gfx_heap_t *h );

/* Allocate the next free slot. Returns GFX_INVALID_HEAP_SLOT if full */
uint32_t _gfx_heap_alloc( _gfx_heap_t *h );

/* Free a previously allocated slot */
void _gfx_heap_free( _gfx_heap_t *h, uint32_t slot );

/* Returns 1 if slot is currently allocated, 0 otherwise */
int _gfx_heap_is_alive( _gfx_heap_t *h, uint32_t slot );

/* Returns number of currently allocated slots */
int _gfx_heap_get_num_alive( _gfx_heap_t *h );

/* Destroy — no-op for now, here for symmetry with pool and future use */
void _gfx_heap_destroy( _gfx_heap_t *h );

#endif // GFX_MEMORY_H_
