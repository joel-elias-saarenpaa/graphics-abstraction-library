#ifndef GFX_MACROS_H_
#define GFX_MACROS_H_

#ifndef GFX_FILENAME
#include <string.h> // strrchr
#define GFX_FILENAME                                                           \
  ( strrchr( __FILE__, '/' ) ? strrchr( __FILE__, '/' ) + 1 : __FILE__ )
#endif

#ifndef GFX_ASSERT
#include <stdio.h>  // fprintf
#include <stdlib.h> // abort
#define GFX_ASSERT( condition )                                                \
  do {                                                                         \
    if ( !( condition ) ) {                                                    \
      fprintf( stderr, "[ASSERT_FAIL] [%s, %s, %d] (%s)\n", GFX_FILENAME,      \
               __func__, __LINE__, #condition );                               \
      abort();                                                                 \
    }                                                                          \
  } while ( 0 )
#endif

#ifndef GFX_UNUSED
#define GFX_UNUSED( x ) (void)x
#endif

#ifndef GFX_ALLOC
#define GFX_ALLOC( x ) malloc( x )
#endif

#ifndef GFX_FREE
#define GFX_FREE( x ) free( x )
#endif

#endif // GFX_MACROS_H_
