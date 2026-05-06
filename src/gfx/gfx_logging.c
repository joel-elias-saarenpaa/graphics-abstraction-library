#include "gfx/gfx_logging.h"

void _gfx_log( _gfx_log_level level, const char *file, const char *func_name,
               uint32_t line, const char *fmt, ... ) {
#if defined( GFX_DEBUG )
  va_list args;
  va_start( args, fmt );

  printf( "[%s] [%s, %s, %u] ", LOG_TYPE_STR[level], file, func_name, line );

  vfprintf( stdout, fmt, args );
  printf( "\n" );

  va_end( args );
#endif
}
