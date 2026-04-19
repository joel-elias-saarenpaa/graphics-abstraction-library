#ifndef GFX_LOGGING_H_
#define GFX_LOGGING_H_

#include "gfx_common.h"

#include <stdarg.h>

typedef enum
{
  _GFX_LOG_LEVEL_DEBUG,
  _GFX_LOG_LEVEL_SUCCESS,
  _GFX_LOG_LEVEL_WARNING,
  _GFX_LOG_LEVEL_ERROR,
  _GFX_LOG_LEVEL_LEN
} _gfx_log_level;

static char *LOG_TYPE_STR[_GFX_LOG_LEVEL_LEN] = {
  "DEBUG",
  "SUCCESS",
  "WARNING",
  "ERROR",
};

void _gfx_log( _gfx_log_level level, const char *file, const char *func_name,
  uint32_t line, const char *fmt, ... );

#define _GFX_LOG_DEBUG( ... )                                                  \
  _gfx_log(                                                                    \
    _GFX_LOG_LEVEL_DEBUG, GFX_FILENAME, __func__, __LINE__, __VA_ARGS__ )

#define _GFX_LOG_SUCCESS( ... )                                                \
  _gfx_log(                                                                    \
    _GFX_LOG_LEVEL_SUCCESS, GFX_FILENAME, __func__, __LINE__, __VA_ARGS__ )

#define _GFX_LOG_WARN( ... )                                                   \
  _gfx_log(                                                                    \
    _GFX_LOG_LEVEL_WARNING, GFX_FILENAME, __func__, __LINE__, __VA_ARGS__ )

#define _GFX_LOG_ERR( ... )                                                    \
  _gfx_log(                                                                    \
    _GFX_LOG_LEVEL_ERROR, GFX_FILENAME, __func__, __LINE__, __VA_ARGS__ )

#endif // GFX_LOGGING_H_
