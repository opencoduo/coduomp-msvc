#ifndef SCRIPT_CPP_COMPAT_H
#define SCRIPT_CPP_COMPAT_H

/* NOT_FROM_ORIGINAL_SOURCE: VC7.1 (C++98) spellings for the shared headers'
 * C++11 layout checks, for the scripting units retail compiles as C++
 * (they throw ScriptErrorClass through _CxxThrowException 0x00580193).
 * Include first. C++ allows an identical typedef to be repeated, so one
 * line-named prefix serves every header. */
#ifdef __cplusplus
#include "reference_static_assert.h"
#define static_assert(condition, message) \
    REFERENCE_STATIC_ASSERT_AT(script_cpp_compat, __LINE__, (condition))
#define alignof __alignof
/* qcommon/com_command_handlers.h spells Com_Quit_f with C++11 [[noreturn]];
 * these units use none of its handlers, so its guard is taken here. */
#define QCOMMON_COM_COMMAND_HANDLERS_H
#endif

#endif
