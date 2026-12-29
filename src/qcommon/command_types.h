#ifndef QCOMMON_COMMAND_TYPES_H
#define QCOMMON_COMMAND_TYPES_H

#include "reference_static_assert.h"
#include <stddef.h>
#include <stdint.h>

enum {
    CBUF_TEXT_CAPACITY = 65536,
    CBUF_COMMAND_CAPACITY = 4096,
    CMD_ARGUMENT_CAPACITY = 512,
    CMD_TOKEN_BUFFER_CAPACITY = 8704
};

/* Canonical Quake-family command-buffer record.  CoDUOMP.exe and
 * coduo_lnxded agree on data +0x00, maxsize +0x04, and cursize +0x08. */
typedef struct cbuf_s {
    char *data;
    int32_t maxsize;
    int32_t cursize;
} cbuf_t;

typedef void (*com_redirect_flush_t)(char *buffer);

#if defined(__cplusplus)
#define COMMAND_TYPES_ALIGNOF alignof
#define COMMAND_TYPES_STATIC_ASSERT static_assert
#else
#define COMMAND_TYPES_ALIGNOF __alignof
#define COMMAND_TYPES_STATIC_ASSERT(expression, message) REFERENCE_STATIC_ASSERT_AT(qcommon_command_types_h, __LINE__, (expression))
#endif
COMMAND_TYPES_STATIC_ASSERT(COMMAND_TYPES_ALIGNOF(cbuf_t) == 4,
               "i386 command-buffer alignment changed");
COMMAND_TYPES_STATIC_ASSERT(offsetof(cbuf_t, data) == 0x00,
               "i386 command-buffer data pointer moved");
COMMAND_TYPES_STATIC_ASSERT(offsetof(cbuf_t, maxsize) == 0x04,
               "i386 command-buffer maximum size moved");
COMMAND_TYPES_STATIC_ASSERT(offsetof(cbuf_t, cursize) == 0x08,
               "i386 command-buffer current size moved");
COMMAND_TYPES_STATIC_ASSERT(sizeof(cbuf_t) == 0x0c,
               "i386 command-buffer size changed");
#undef COMMAND_TYPES_STATIC_ASSERT
#undef COMMAND_TYPES_ALIGNOF

#endif
